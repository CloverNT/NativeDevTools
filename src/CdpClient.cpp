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

    constexpr std::string_view kLiveMetricsWorldName = "DevTools Performance Metrics";
    constexpr std::string_view kLiveMetricsBinding   = "__chromium_devtools_metrics_reporter";
    constexpr std::int64_t     kKillCmdIdBase        = 2147400000LL;
    constexpr std::uint64_t    kDrainTimeoutMs       = 500u;
    constexpr std::string_view kKillLiveMetricsExpr =
            "(()=>{try{window.__chromium_devtools_kill_live_metrics?.();}catch{}"
            "try{delete window.__chromium_devtools_kill_live_metrics;delete window.getNodeForIndex;"
            "delete window.__chromium_devtools_metrics_reporter;}catch{}})()";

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
#if NDT_CHROMIUM_ALT_STRING_LAYOUT
        r[0]  = 'O';
        r[1]  = 't';
        r[2]  = 'h';
        r[3]  = 'e';
        r[4]  = 'r';
        r[23] = 5u;
#else
        r[0] = static_cast<std::uint8_t>(5u << 1);
        r[1] = 'O';
        r[2] = 't';
        r[3] = 'h';
        r[4] = 'e';
        r[5] = 'r';
#endif
        return retbuf;
    }

#if NDT_ABI_ARM64_ITANIUM
    RawOriginOpt cdpNavInitiatorOrigin(void* /*t*/) {
        RawOriginOpt out{};
        navInitiatorOrigin(out.bytes);
        return out;
    }
    RawStr24 cdpTypeForMetrics(void* /*t*/) {
        RawStr24 out{};
        typeForMetrics(out.bytes);
        return out;
    }
#elif NDT_ABI_ITANIUM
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

void NativeDevTools::sOnDrainTimerFire(void* handle) {
    auto* c = static_cast<CdpClient*>(UvTimer::userData(handle));
    if (!c || !c->self)
        return;
    c->self->finalizeDrainingCdpClient(c, false);
}

void NativeDevTools::sCdpDispatch(void* client, void* /*agentHost*/, SpanArg message) {
    auto* c = reinterpret_cast<CdpClient*>(client);
    if (!c || !c->self)
        return;
    const auto*         data = static_cast<const std::uint8_t*>(message.data);
    const std::uint64_t size = message.size;
    if (!data || !size)
        return;

    const std::string_view sv(reinterpret_cast<const char*>(data), static_cast<std::size_t>(size));
    if (c->draining) {
        if (sv.find("\"id\"") != std::string_view::npos) {
            const auto j = nlohmann::json::parse(sv, nullptr, false);
            if (j.is_object() && j.contains("id") && j["id"].is_number_integer()) {
                const auto respId = j["id"].get<std::int64_t>();
                std::erase(c->pendingKillIds, respId);
                if (c->pendingKillIds.empty())
                    c->drainTimer.restart(0u, &NativeDevTools::sOnDrainTimerFire);
            }
        }
        return;
    }

    c->self->noteIncomingCdp(c, sv);

    if (c->onMessage) {
        c->onMessage(c->user, reinterpret_cast<const char*>(data), static_cast<std::size_t>(size));
        return;
    }

    const std::string cdp(sv);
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

std::unique_ptr<NativeDevTools::CdpClient> NativeDevTools::takeCdpClient(const void* clientHandle) {
    if (!clientHandle)
        return {};
    auto it = std::find_if(mCdpClients.begin(), mCdpClients.end(), [clientHandle](const auto& p) {
        return p.get() == clientHandle;
    });
    if (it == mCdpClients.end())
        return {};
    auto owned = std::move(*it);
    mCdpClients.erase(it);
    return owned;
}

void NativeDevTools::destroyCdpClient(std::unique_ptr<CdpClient> owned, bool hostAlreadyClosed) {
    if (!owned)
        return;
    owned->drainTimer.reset();
    // Hold AgentHostRef on stack so host stays alive across DetachInternal and CdpClient deletion.
    AgentHostRef host = std::move(owned->agentHost);
    if (host && !hostAlreadyClosed)
        detachClientCleanup(host.get(), owned.get());
    owned.reset();
}

void NativeDevTools::sCdpAgentHostClosed(void* client, void* agentHost) {
    auto* c = reinterpret_cast<CdpClient*>(client);
    if (!c || !c->self)
        return;
    NativeDevTools* self = c->self;
    // QQNT guts DevToolsAgentHostImpl::DetachClient() to a no-op (xor eax,eax; ret).
    // If ForceDetachAllSessionsImpl() ever runs unhooked (e.g. during exit after plugin
    // hooks are removed), Chromium spins in `while (!sessions_.empty())` calling DetachClient
    // then AgentHostClosed. Always unlink `client` from `agentHost->sessions_` here so that
    // loop terminates on the first iteration without dangling client dereferences.
    void* const ah = agentHost ? agentHost : c->agentHost.get();
    if (ah && self->sessionByClient(static_cast<char*>(ah), client) != nullptr)
        self->detachClientCleanup(ah, client);
    self->logInfo("[cdp] AgentHostClosed (page={} client={} draining={})", c->pageId, client, c->draining);
    if (c->draining) {
        self->finalizeDrainingCdpClient(c, true);
        return;
    }
    if (c->onMessage) {
        if (c->onClosed) {
            auto* fn   = std::exchange(c->onClosed, nullptr);
            void* user = c->user;
            fn(user);
        }
        return;
    }

    void* const deadRfh = c->frontendRfh;
    auto        owned   = self->takeCdpClient(client);
    self->destroyCdpClient(std::move(owned), true);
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
    for (const auto& ex: mCdpClients) {
        if (ex && !ex->draining && ex->onMessage == nullptr && ex->pageId == pageId) {
            ex->frontendRfh = frontendRfh;
            logDebug("[cdp] page={} already attached — refreshed frontendRfh", pageId);
            return;
        }
    }

    void* rawHost = nullptr;
#if NDT_ABI_ITANIUM
    rawHost = mGetOrCreateFor(pageContentWc);
#else
    mGetOrCreateFor(&rawHost, pageContentWc);
#endif
    auto agentHost = AgentHostRef::adopt(this, rawHost);
    if (!agentHost) {
        logWarn("[cdp] GetOrCreateFor returned null");
        return;
    }

    auto c         = std::make_unique<CdpClient>();
    c->vtable      = gCdpVtable;
    c->self        = this;
    c->pageId      = pageId;
    c->agentHost   = std::move(agentHost);
    c->frontendRfh = frontendRfh;
    c->pageIswc    = pageIswc;
    CdpClient* raw = c.get();
    mCdpClients.push_back(std::move(c));

    if (!mAttachClientCall(raw->agentHost.get(), raw)) {
        destroyCdpClient(takeCdpClient(raw), true);
        logWarn("[cdp] frontend AttachClient rejected for page={}", pageId);
        return;
    }
    logInfo("[cdp] frontend client attached: page={} agentHost={} client={} rfh={}",
            pageId,
            raw->agentHost.get(),
            static_cast<void*>(raw),
            frontendRfh);
}

bool NativeDevTools::isCdpClientAlive(const CdpClient* c) const {
    if (!c)
        return false;
    return std::any_of(mCdpClients.begin(), mCdpClients.end(), [c](const auto& p) { return p.get() == c; });
}

ExternalCdpClientRef NativeDevTools::attachExternalCdpClient(void*             agentHost,
                                                             ExternalMsgFn*    onMsg,
                                                             ExternalClosedFn* onClosed,
                                                             void*             user) {
    if (!mCdp || !agentHost || !onMsg)
        return {};

    auto c         = std::make_unique<CdpClient>();
    c->vtable      = gCdpVtable;
    c->self        = this;
    c->pageId      = -1;
    c->agentHost   = AgentHostRef::retain(this, agentHost);
    c->onMessage   = onMsg;
    c->onClosed    = onClosed;
    c->user        = user;
    CdpClient* raw = c.get();
    mCdpClients.push_back(std::move(c));

    if (!mAttachClientCall(agentHost, raw)) {
        destroyCdpClient(takeCdpClient(raw), true);
        logWarn("[cdp] external AttachClient rejected for agentHost={}", agentHost);
        return {};
    }
    logInfo("[cdp] external client attached: agentHost={} client={}", agentHost, static_cast<void*>(raw));
    return ExternalCdpClientRef(this, raw);
}

void NativeDevTools::sendExternalCdp(void* clientHandle, const void* data, std::size_t len) {
    if (!mDispatchProtoSend || !clientHandle || !data || !len)
        return;
    auto* c = static_cast<CdpClient*>(clientHandle);
    if (!isCdpClientAlive(c) || c->draining || !c->agentHost)
        return;
    noteOutgoingCdp(c, std::string_view(static_cast<const char*>(data), len));
    mDispatchProtoSend(c->agentHost.get(), c, SpanArg{data, len});
}

void NativeDevTools::teardownExternalCdpClient(void* clientHandle, bool hostAlreadyClosed) {
    if (!clientHandle)
        return;
    auto* c = static_cast<CdpClient*>(clientHandle);
    if (!isCdpClientAlive(c) || c->draining)
        return;
    c->onMessage = nullptr;
    c->onClosed  = nullptr;
    if (!hostAlreadyClosed && beginDrainLiveMetrics(c))
        return;

    destroyCdpClient(takeCdpClient(c), hostAlreadyClosed);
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
    ChromiumU16StringBuf u16Buf(u16);
#if NDT_CALLBACK_BY_VALUE
    mExecJs(rfh, &u16Buf, nullptr, 0);
#else
    alignas(8) std::uint8_t cb[16] = {0};
    mExecJs(rfh, &u16Buf, cb, 0);
#endif
}

void NativeDevTools::sendCdpToPage(int pageId, const void* data, std::size_t len) {
    if (!mDispatchProtoSend || !data || !len)
        return;
    for (const auto& c: mCdpClients) {
        if (c && !c->draining && c->onMessage == nullptr && c->pageId == pageId && c->agentHost) {
            noteOutgoingCdp(c.get(), std::string_view(static_cast<const char*>(data), len));
            mDispatchProtoSend(c->agentHost.get(), c.get(), SpanArg{data, len});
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
    for (const auto& c: mCdpClients) {
        if (c && !c->draining && c->onMessage == nullptr && c->pageId == pageId)
            return true;
    }
    return false;
}

void NativeDevTools::teardownCdpClient(void* pageIswc) {
    if (!pageIswc)
        return;
    for (auto it = mCdpClients.begin(); it != mCdpClients.end(); ++it) {
        CdpClient* c = it->get();
        if (!c || c->draining || c->onMessage != nullptr || c->pageIswc != pageIswc)
            continue;
        const int   pid     = c->pageId;
        void* const deadRfh = c->frontendRfh;
        if (deadRfh)
            clearHostChannelRfh(deadRfh);
        if (beginDrainLiveMetrics(c)) {
            logInfo("[dock] teardownCdpClient page={} (draining LiveMetrics before detach)", pid);
            return;
        }
        destroyCdpClient(takeCdpClient(c), false);
        logInfo("[dock] teardownCdpClient page={} (devtools wc destroyed)", pid);
        return;
    }
}

void NativeDevTools::noteOutgoingCdp(CdpClient* c, std::string_view message) {
    if (!c || (message.find(kLiveMetricsWorldName) == std::string_view::npos &&
               message.find(kLiveMetricsBinding) == std::string_view::npos)) {
        return;
    }
    const auto j = nlohmann::json::parse(message, nullptr, false);
    if (!j.is_object() || !j.contains("method") || !j["method"].is_string())
        return;
    const auto& method = j["method"].get_ref<const std::string&>();
    const auto  params = (j.contains("params") && j["params"].is_object()) ? &j["params"] : nullptr;
    if (!params)
        return;

    bool activates    = false;
    bool isAddScript  = false;
    if (method == "Page.addScriptToEvaluateOnNewDocument") {
        isAddScript = params->contains("worldName") && (*params)["worldName"].is_string() &&
                      (*params)["worldName"].get_ref<const std::string&>() == kLiveMetricsWorldName;
        activates = isAddScript;
    } else if (method == "Runtime.addBinding") {
        activates = (params->contains("name") && (*params)["name"].is_string() &&
                     (*params)["name"].get_ref<const std::string&>() == kLiveMetricsBinding) ||
                    (params->contains("executionContextName") && (*params)["executionContextName"].is_string() &&
                     (*params)["executionContextName"].get_ref<const std::string&>() == kLiveMetricsWorldName);
    }
    if (!activates)
        return;

    const std::string sessionId =
            (j.contains("sessionId") && j["sessionId"].is_string()) ? j["sessionId"].get<std::string>() : std::string{};
    if (std::find(c->liveMetricsSessions.begin(), c->liveMetricsSessions.end(), sessionId) ==
        c->liveMetricsSessions.end()) {
        c->liveMetricsSessions.push_back(sessionId);
    }
    if (isAddScript && j.contains("id") && j["id"].is_number_integer()) {
        c->pendingLiveMetricsAddReqs.push_back({sessionId, j["id"].get<std::int64_t>()});
    }
}

void NativeDevTools::noteIncomingCdp(CdpClient* c, std::string_view message) {
    if (!c)
        return;
    if (!c->pendingLiveMetricsAddReqs.empty() && message.find("\"identifier\"") != std::string_view::npos) {
        const auto j = nlohmann::json::parse(message, nullptr, false);
        if (j.is_object() && j.contains("id") && j["id"].is_number_integer()) {
            const auto        reqId     = j["id"].get<std::int64_t>();
            const std::string sessionId = (j.contains("sessionId") && j["sessionId"].is_string())
                                                  ? j["sessionId"].get<std::string>()
                                                  : std::string{};
            const auto pit = std::find_if(c->pendingLiveMetricsAddReqs.begin(),
                                          c->pendingLiveMetricsAddReqs.end(),
                                          [&](const PendingLiveMetricsReq& r) {
                                              return r.sessionId == sessionId && r.id == reqId;
                                          });
            if (pit != c->pendingLiveMetricsAddReqs.end()) {
                c->pendingLiveMetricsAddReqs.erase(pit);
                if (j.contains("result") && j["result"].is_object() && j["result"].contains("identifier") &&
                    j["result"]["identifier"].is_string()) {
                    const auto& ident  = j["result"]["identifier"].get_ref<const std::string&>();
                    const bool  exists = std::any_of(c->liveMetricsScripts.begin(),
                                                     c->liveMetricsScripts.end(),
                                                     [&](const LiveMetricsScript& s) {
                                                         return s.sessionId == sessionId && s.identifier == ident;
                                                     });
                    if (!exists)
                        c->liveMetricsScripts.push_back({sessionId, ident});
                }
                return;
            }
        }
    }

    const bool hasWorld = message.find(kLiveMetricsWorldName) != std::string_view::npos;
    if (!hasWorld && c->liveMetricsContexts.empty() && c->liveMetricsScripts.empty() &&
        c->pendingLiveMetricsAddReqs.empty()) {
        return;
    }

    if (hasWorld && message.find("Runtime.executionContextCreated") != std::string_view::npos) {
        const auto j = nlohmann::json::parse(message, nullptr, false);
        if (!j.is_object() || !j.contains("method") || !j["method"].is_string() ||
            j["method"].get_ref<const std::string&>() != "Runtime.executionContextCreated") {
            return;
        }
        if (!j.contains("params") || !j["params"].is_object() || !j["params"].contains("context") ||
            !j["params"]["context"].is_object()) {
            return;
        }
        const auto& ctx = j["params"]["context"];
        if (!ctx.contains("id") || !ctx["id"].is_number_integer() || !ctx.contains("name") || !ctx["name"].is_string() ||
            ctx["name"].get_ref<const std::string&>() != kLiveMetricsWorldName) {
            return;
        }
        if (ctx.contains("auxData") && ctx["auxData"].is_object() && ctx["auxData"].contains("isDefault") &&
            ctx["auxData"]["isDefault"].is_boolean() && ctx["auxData"]["isDefault"].get<bool>()) {
            return;
        }
        const std::string sessionId = (j.contains("sessionId") && j["sessionId"].is_string())
                                              ? j["sessionId"].get<std::string>()
                                              : std::string{};
        const auto        ctxId     = ctx["id"].get<std::int64_t>();
        const bool        exists    = std::any_of(c->liveMetricsContexts.begin(),
                                                  c->liveMetricsContexts.end(),
                                                  [&](const LiveMetricsCtx& e) {
                                                      return e.sessionId == sessionId && e.contextId == ctxId;
                                                  });
        if (!exists)
            c->liveMetricsContexts.push_back({sessionId, ctxId});
        return;
    }

    if (c->liveMetricsContexts.empty() && c->liveMetricsScripts.empty() && c->pendingLiveMetricsAddReqs.empty())
        return;

    const bool isDestroyed =
            !c->liveMetricsContexts.empty() && message.find("Runtime.executionContextDestroyed") != std::string_view::npos;
    const bool isCleared = !isDestroyed && !c->liveMetricsContexts.empty() &&
                           message.find("Runtime.executionContextsCleared") != std::string_view::npos;
    const bool isDetached = !isDestroyed && !isCleared && message.find("Target.detachedFromTarget") != std::string_view::npos;
    if (!isDestroyed && !isCleared && !isDetached)
        return;

    const auto j = nlohmann::json::parse(message, nullptr, false);
    if (!j.is_object() || !j.contains("method") || !j["method"].is_string())
        return;
    const auto& method = j["method"].get_ref<const std::string&>();
    if (isDestroyed && method == "Runtime.executionContextDestroyed") {
        if (!j.contains("params") || !j["params"].is_object() || !j["params"].contains("executionContextId") ||
            !j["params"]["executionContextId"].is_number_integer()) {
            return;
        }
        const std::string sessionId = (j.contains("sessionId") && j["sessionId"].is_string())
                                              ? j["sessionId"].get<std::string>()
                                              : std::string{};
        const auto        ctxId     = j["params"]["executionContextId"].get<std::int64_t>();
        std::erase_if(c->liveMetricsContexts, [&](const LiveMetricsCtx& e) {
            return e.sessionId == sessionId && e.contextId == ctxId;
        });
    } else if (isCleared && method == "Runtime.executionContextsCleared") {
        const std::string sessionId = (j.contains("sessionId") && j["sessionId"].is_string())
                                              ? j["sessionId"].get<std::string>()
                                              : std::string{};
        std::erase_if(c->liveMetricsContexts, [&](const LiveMetricsCtx& e) { return e.sessionId == sessionId; });
    } else if (isDetached && method == "Target.detachedFromTarget") {
        if (!j.contains("params") || !j["params"].is_object() || !j["params"].contains("sessionId") ||
            !j["params"]["sessionId"].is_string()) {
            return;
        }
        const auto& detachedId = j["params"]["sessionId"].get_ref<const std::string&>();
        std::erase_if(c->liveMetricsContexts, [&](const LiveMetricsCtx& e) { return e.sessionId == detachedId; });
        std::erase_if(c->liveMetricsScripts, [&](const LiveMetricsScript& s) { return s.sessionId == detachedId; });
        std::erase_if(c->pendingLiveMetricsAddReqs,
                      [&](const PendingLiveMetricsReq& r) { return r.sessionId == detachedId; });
        std::erase(c->liveMetricsSessions, detachedId);
    }
}

NativeDevTools::CdpClient* NativeDevTools::findOtherRootLiveMetricsClient(void*            agentHost,
                                                                          const CdpClient* excludeClient) const {
    if (!agentHost)
        return nullptr;
    for (const auto& other: mCdpClients) {
        if (other && other.get() != excludeClient && !other->draining && other->agentHost.get() == agentHost &&
            std::find(other->liveMetricsSessions.begin(), other->liveMetricsSessions.end(), std::string{}) !=
                    other->liveMetricsSessions.end()) {
            return other.get();
        }
    }
    return nullptr;
}

bool NativeDevTools::beginDrainLiveMetrics(CdpClient* c) {
    if (!c || c->draining || !c->agentHost || !mDispatchProtoSend || c->liveMetricsSessions.empty() ||
        (c->liveMetricsContexts.empty() && c->liveMetricsScripts.empty())) {
        return false;
    }

    auto* const                 otherRoot = findOtherRootLiveMetricsClient(c->agentHost.get(), c);
    std::vector<LiveMetricsCtx> targets;
    targets.reserve(c->liveMetricsContexts.size());
    for (const auto& ctx: c->liveMetricsContexts) {
        if (ctx.sessionId.empty() && otherRoot) {
            // Transfer root-session LiveMetrics context ownership to the surviving client on the same host
            // so the last closing client drains all remaining isolated worlds without disrupting active peers.
            const bool exists = std::any_of(
                    otherRoot->liveMetricsContexts.begin(),
                    otherRoot->liveMetricsContexts.end(),
                    [&](const LiveMetricsCtx& e) {
                        return e.sessionId == ctx.sessionId && e.contextId == ctx.contextId;
                    });
            if (!exists)
                otherRoot->liveMetricsContexts.push_back(ctx);
            continue;
        }
        targets.push_back(ctx);
    }

    std::vector<LiveMetricsScript> scriptTargets;
    scriptTargets.reserve(c->liveMetricsScripts.size());
    for (const auto& script: c->liveMetricsScripts) {
        if (script.sessionId.empty() && otherRoot) {
            const bool exists = std::any_of(
                    otherRoot->liveMetricsScripts.begin(),
                    otherRoot->liveMetricsScripts.end(),
                    [&](const LiveMetricsScript& s) {
                        return s.sessionId == script.sessionId && s.identifier == script.identifier;
                    });
            if (!exists)
                otherRoot->liveMetricsScripts.push_back(script);
            continue;
        }
        scriptTargets.push_back(script);
    }

    std::vector<std::string> sessionsToUnbind;
    sessionsToUnbind.reserve(c->liveMetricsSessions.size());
    for (const auto& sid: c->liveMetricsSessions) {
        if (sid.empty() && otherRoot)
            continue;
        sessionsToUnbind.push_back(sid);
    }

    if (targets.empty() && scriptTargets.empty())
        return false;

    std::vector<std::string>  payloads;
    std::vector<std::int64_t> killIds;
    payloads.reserve(scriptTargets.size() + targets.size() + sessionsToUnbind.size());
    killIds.reserve(scriptTargets.size() + targets.size() + sessionsToUnbind.size());

    std::int64_t nextCmdId = kKillCmdIdBase;
    auto         pushCmd   = [&](nlohmann::json cmd, const std::string& sessionId) {
        const std::int64_t kid = nextCmdId++;
        cmd["id"]              = kid;
        if (!sessionId.empty())
            cmd["sessionId"] = sessionId;
        payloads.push_back(cmd.dump());
        killIds.push_back(kid);
    };

    for (const auto& script: scriptTargets) {
        pushCmd({{"method", "Page.removeScriptToEvaluateOnNewDocument"},
                 {"params", {{"identifier", script.identifier}}}},
                script.sessionId);
    }
    for (const auto& target: targets) {
        pushCmd({{"method", "Runtime.evaluate"},
                 {"params",
                  {
                          {"expression", kKillLiveMetricsExpr},
                          {"contextId", target.contextId},
                          {"silent", true},
                          {"returnByValue", true},
                  }}},
                target.sessionId);
    }
    for (const auto& sid: sessionsToUnbind) {
        pushCmd({{"method", "Runtime.removeBinding"}, {"params", {{"name", kLiveMetricsBinding}}}}, sid);
    }

    auto hostGuard = AgentHostRef::retain(this, c->agentHost.get());
    if (!c->drainTimer.start(this, browserUvLoop(), kDrainTimeoutMs, &NativeDevTools::sOnDrainTimerFire, c)) {
        // Fallback if libuv timers are unavailable: still enqueue kill commands before immediate detach.
        for (const auto& payload: payloads) {
            if (!isCdpClientAlive(c))
                break;
            mDispatchProtoSend(hostGuard.get(), c, SpanArg{payload.data(), payload.size()});
        }
        return false;
    }

    c->draining       = true;
    c->pageId         = -1;
    c->pageIswc       = nullptr;
    c->frontendRfh    = nullptr;
    c->onMessage      = nullptr;
    c->onClosed       = nullptr;
    c->pendingKillIds = std::move(killIds);

    logInfo("[cdp] draining LiveMetrics ({} context(s), {} script(s)) before detach (host={})",
            targets.size(),
            scriptTargets.size(),
            hostGuard.get());
    for (const auto& payload: payloads) {
        if (!isCdpClientAlive(c))
            break;
        mDispatchProtoSend(hostGuard.get(), c, SpanArg{payload.data(), payload.size()});
    }
    return true;
}

void NativeDevTools::finalizeDrainingCdpClient(CdpClient* c, bool hostAlreadyClosed) {
    auto owned = takeCdpClient(c);
    if (!owned)
        return;
    void* const host = owned->agentHost.get();
    destroyCdpClient(std::move(owned), hostAlreadyClosed);
    logInfo("[cdp] LiveMetrics drain finalized (host={} hostClosed={})", host, hostAlreadyClosed);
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
