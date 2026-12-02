#include "NativeDevTools.h"

#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <string>

#include <nlohmann/json.hpp>

namespace ndt {

using namespace sym;

namespace {

    struct CdpClient {
        const void*                       vtable; // DevToolsAgentHostClient vtable
        NativeDevTools*                   self;
        int                               pageId;      // >=0 for docked frontend, -1 for external WS/MCP client
        void*                             agentHost;   // DevToolsAgentHost* (+1 ref owned by this client)
        void*                             frontendRfh; // frontend RFH (docked only)
        void*                             pageIswc;    // inspected page ISWC (docked only)
        NativeDevTools::ExternalMsgFn*    onMessage;
        NativeDevTools::ExternalClosedFn* onClosed;
        void*                             user;
    };

    void* cdpDtor(void* thisp, unsigned int /*flags*/) {
        return thisp;
    }
    char cdpMayAttachUrl(void* /*t*/) {
        return 1;
    }
    char cdpMayAttachRfh(void* /*t*/) {
        return 1;
    }
    char cdpIsTrusted(void* /*t*/) {
        return 1;
    }
    char cdpMayReadLocal(void* /*t*/) {
        return 1;
    }
    char cdpMayWriteLocal(void* /*t*/) {
        return 1;
    }
    char cdpAllowUnsafe(void* /*t*/) {
        return 1;
    }
    char cdpUsesBinary(void* /*t*/) {
        return 0; // JSON UTF-8 text CDP
    }

    void* navInitiatorOrigin(void* retbuf) {
        if (retbuf) {
            *static_cast<std::uint64_t*>(retbuf)   = 0;
            static_cast<std::uint8_t*>(retbuf)[80] = 0;
        }
        return retbuf;
    }

    void* typeForMetrics(void* retbuf) {
        auto* r = static_cast<std::uint8_t*>(retbuf);
        for (int i = 0; i < 24; ++i)
            r[i] = 0;
        r[0] = static_cast<std::uint8_t>(5u << 1);
        r[1] = 'O';
        r[2] = 't';
        r[3] = 'h';
        r[4] = 'e';
        r[5] = 'r';
        return retbuf;
    }

#if NDT_ABI_ITANIUM
    void* cdpNavInitiatorOrigin(void* retbuf, void* /*t*/) {
        return navInitiatorOrigin(retbuf);
    }
    void* cdpTypeForMetrics(void* retbuf, void* /*t*/) {
        return typeForMetrics(retbuf);
    }
#else
    void* cdpNavInitiatorOrigin(void* /*t*/, void* retbuf) {
        return navInitiatorOrigin(retbuf);
    }
    void* cdpTypeForMetrics(void* /*t*/, void* retbuf) {
        return typeForMetrics(retbuf);
    }
#endif

    const void* gCdpVtable[kCdpClientVtableSlots] = {
            reinterpret_cast<const void*>(&cdpDtor),
#if NDT_ABI_ITANIUM
            reinterpret_cast<const void*>(&cdpDtor),
#endif
            reinterpret_cast<const void*>(&NativeDevTools::sCdpDispatch),
            reinterpret_cast<const void*>(&NativeDevTools::sCdpAgentHostClosed),
            reinterpret_cast<const void*>(&cdpMayAttachUrl),
            reinterpret_cast<const void*>(&cdpMayAttachRfh),
            reinterpret_cast<const void*>(&cdpIsTrusted),
            reinterpret_cast<const void*>(&cdpMayReadLocal),
            reinterpret_cast<const void*>(&cdpMayWriteLocal),
            reinterpret_cast<const void*>(&cdpAllowUnsafe),
            reinterpret_cast<const void*>(&cdpNavInitiatorOrigin),
            reinterpret_cast<const void*>(&cdpUsesBinary),
            reinterpret_cast<const void*>(&cdpTypeForMetrics),
    };

} // namespace

void NativeDevTools::sCdpDispatch(void* client, void* /*agentHost*/, SpanArg message) {
    auto* c = reinterpret_cast<CdpClient*>(client);
    if (!c || !c->self)
        return;
    const auto*         data = static_cast<const std::uint8_t*>(message.data);
    const std::uint64_t size = message.size;
    if (!data || !size)
        return;

    if (c->onMessage) {
        c->onMessage(c->user, reinterpret_cast<const char*>(data), static_cast<std::size_t>(size));
        return;
    }

    const std::string cdp(reinterpret_cast<const char*>(data), static_cast<std::size_t>(size));
    void* const       fresh = c->self->freshFrontendRfh(c->pageIswc);
    if (fresh) {
        std::string script = "DevToolsAPI.dispatchMessage(";
        script += nlohmann::json(cdp).dump(-1, ' ', true);
        script += ")";
        c->self->runFrontendJs(fresh, script);
        static int n = 0;
        if (++n <= 3 || n % 500 == 0)
            c->self->logInfo("[cdp] -> frontend #{} ({}B)", n, size);
    } else {
        c->self->logInfo("[cdp] recv (page={} client={} {}B): {}",
                         c->pageId,
                         client,
                         size,
                         size < 400 ? cdp : "<" + std::to_string(size) + " bytes>");
    }
}

void NativeDevTools::sCdpAgentHostClosed(void* client, void* /*agentHost*/) {
    auto* c = reinterpret_cast<CdpClient*>(client);
    if (!c || !c->self)
        return;
    NativeDevTools* self = c->self;
    self->logInfo("[cdp] AgentHostClosed (page={} client={})", c->pageId, client);
    if (c->onMessage) {
        if (c->onClosed) {
            auto* fn    = c->onClosed;
            void* user  = c->user;
            c->onClosed = nullptr;
            fn(user);
        }
        return;
    }

    auto it = std::find(self->mCdpClients.begin(), self->mCdpClients.end(), client);
    if (it != self->mCdpClients.end())
        self->mCdpClients.erase(it);
    void* const deadRfh = c->frontendRfh;
    void* const host    = c->agentHost;
    c->agentHost        = nullptr;
    delete c;
    if (host)
        self->releaseAgentHost(host);
    if (deadRfh)
        self->clearHostChannelRfh(deadRfh);
}

void NativeDevTools::setupCdpClient(int pageId, void* pageIswc, void* frontendRfh) {
    if (!mCdp || pageId < 0 || !pageIswc)
        return;

    void* pageContentWc = rd(static_cast<char*>(pageIswc) + kIswcWebContentsOff);
    if (!pageContentWc) {
        logWarn("[cdp] page content wc null — skip");
        return;
    }
    for (void* p: mCdpClients) {
        auto* ex = static_cast<CdpClient*>(p);
        if (ex && ex->onMessage == nullptr && ex->pageId == pageId) {
            ex->frontendRfh = frontendRfh;
            logDebug("[cdp] page={} already attached — refreshed frontendRfh", pageId);
            return;
        }
    }

    void* agentHost = nullptr;
#if NDT_ABI_ITANIUM
    agentHost = mGetOrCreateFor(pageContentWc);
#else
    mGetOrCreateFor(&agentHost, pageContentWc);
#endif
    if (!agentHost) {
        logWarn("[cdp] GetOrCreateFor returned null");
        return;
    }

    auto* c        = new CdpClient{};
    c->vtable      = gCdpVtable;
    c->self        = this;
    c->pageId      = pageId;
    c->agentHost   = agentHost;
    c->frontendRfh = frontendRfh;
    c->pageIswc    = pageIswc;
    mCdpClients.push_back(c);

    mAttachClientCall(agentHost, c);
    logInfo("[cdp] frontend client attached: page={} agentHost={} client={} rfh={}",
            pageId,
            agentHost,
            static_cast<void*>(c),
            frontendRfh);
}

void* NativeDevTools::attachExternalCdpClient(void*             agentHost,
                                              ExternalMsgFn*    onMsg,
                                              ExternalClosedFn* onClosed,
                                              void*             user) {
    if (!mCdp || !agentHost || !onMsg)
        return nullptr;

    addRefAgentHost(agentHost);
    auto* c      = new CdpClient{};
    c->vtable    = gCdpVtable;
    c->self      = this;
    c->pageId    = -1;
    c->agentHost = agentHost;
    c->onMessage = onMsg;
    c->onClosed  = onClosed;
    c->user      = user;
    mCdpClients.push_back(c);

    if (!mAttachClientCall(agentHost, c)) {
        std::erase(mCdpClients, static_cast<void*>(c));
        delete c;
        releaseAgentHost(agentHost);
        logWarn("[cdp] external AttachClient rejected for agentHost={}", agentHost);
        return nullptr;
    }
    logInfo("[cdp] external client attached: agentHost={} client={}", agentHost, static_cast<void*>(c));
    return c;
}

void NativeDevTools::sendExternalCdp(void* clientHandle, const void* data, std::size_t len) {
    if (!mDispatchProtoSend || !clientHandle || !data || !len)
        return;
    auto* c = static_cast<CdpClient*>(clientHandle);
    if (c->agentHost)
        mDispatchProtoSend(c->agentHost, c, SpanArg{data, len});
}

void NativeDevTools::teardownExternalCdpClient(void* clientHandle, bool hostAlreadyClosed) {
    if (!clientHandle)
        return;
    auto it = std::find(mCdpClients.begin(), mCdpClients.end(), clientHandle);
    if (it == mCdpClients.end())
        return;
    mCdpClients.erase(it);

    auto* c          = static_cast<CdpClient*>(clientHandle);
    c->onMessage     = nullptr;
    c->onClosed      = nullptr;
    void* const host = c->agentHost;
    c->agentHost     = nullptr;
    if (host && !hostAlreadyClosed)
        detachClientCleanup(host, c);
    delete c;
    if (host)
        releaseAgentHost(host);
}

void* NativeDevTools::freshFrontendRfh(void* pageIswc) {
    if (!pageIswc)
        return nullptr;
    void* devWc = rd(static_cast<char*>(pageIswc) + kIswcManagedDevtoolsOff);
    if (!devWc)
        return nullptr;
    return rd(static_cast<char*>(devWc) + kWcPrimaryMainFrameOff);
}

void NativeDevTools::runFrontendJs(void* rfh, const std::string& asciiScript) {
    if (!mExecJs || !rfh)
        return;
    std::u16string u16;
    u16.reserve(asciiScript.size());
    for (const char ch: asciiScript)
        u16.push_back(static_cast<char16_t>(static_cast<unsigned char>(ch)));
#if NDT_CALLBACK_BY_VALUE
    mExecJs(rfh, &u16, nullptr, 0);
#else
    alignas(8) std::uint8_t cb[16] = {0};
    mExecJs(rfh, &u16, cb, 0);
#endif
}

void NativeDevTools::sendCdpToPage(int pageId, const void* data, std::size_t len) {
    if (!mDispatchProtoSend || !data || !len)
        return;
    for (void* p: mCdpClients) {
        auto* c = static_cast<CdpClient*>(p);
        if (c && c->onMessage == nullptr && c->pageId == pageId && c->agentHost) {
            mDispatchProtoSend(c->agentHost, c, SpanArg{data, len});
            static int m = 0;
            if (++m <= 3 || m % 500 == 0)
                logInfo("[cdp] <- frontend #{} ({}B)", m, len);
            return;
        }
    }
    logWarn("[cdp] sendCdpToPage: page={} has no frontend client", pageId);
}

bool NativeDevTools::hasCdpClientForPage(int pageId) const {
    if (pageId < 0)
        return false;
    for (void* p: mCdpClients) {
        auto* c = static_cast<CdpClient*>(p);
        if (c && c->onMessage == nullptr && c->pageId == pageId)
            return true;
    }
    return false;
}

void NativeDevTools::teardownCdpClient(void* pageIswc) {
    if (!pageIswc)
        return;
    for (auto it = mCdpClients.begin(); it != mCdpClients.end(); ++it) {
        auto* c = static_cast<CdpClient*>(*it);
        if (!c || c->onMessage != nullptr || c->pageIswc != pageIswc)
            continue;
        const int   pid     = c->pageId;
        void* const deadRfh = c->frontendRfh;
        void* const host    = c->agentHost;
        mCdpClients.erase(it);
        if (host)
            detachClientCleanup(host, c);
        delete c;
        if (host)
            releaseAgentHost(host);
        if (deadRfh)
            clearHostChannelRfh(deadRfh);
        logInfo("[dock] teardownCdpClient page={} (devtools wc destroyed)", pid);
        return;
    }
}

void NativeDevTools::addRefAgentHost(void* host) {
    if (!host)
        return;
    auto* rc = reinterpret_cast<std::int32_t*>(static_cast<char*>(host) + kAgentHostRefCountOff);
    std::atomic_ref<std::int32_t>(*rc).fetch_add(1, std::memory_order_relaxed);
}

void NativeDevTools::releaseAgentHost(void* host) {
    if (!host)
        return;
    auto*              rc  = reinterpret_cast<std::int32_t*>(static_cast<char*>(host) + kAgentHostRefCountOff);
    const std::int32_t old = std::atomic_ref<std::int32_t>(*rc).fetch_sub(1, std::memory_order_acq_rel);
    if (old <= 0) {
        logWarn("[cdp] agent host ref_count={} (<=0) — not deleting", old);
        return;
    }
    if (old != 1)
        return;
    void** vt = *reinterpret_cast<void***>(host);
#if NDT_ABI_ITANIUM
    auto destruct = reinterpret_cast<void (*)(void*)>(vt[kAgentHostDeleteDtorVtOff / sizeof(void*)]);
    destruct(host);
#else
    auto destruct = reinterpret_cast<void (*)(void*, int)>(vt[kAgentHostDeleteDtorVtOff / sizeof(void*)]);
    destruct(host, 1);
#endif
    logInfo("[cdp] agent host last ref released -> deleted host={}", host);
}

} // namespace ndt
