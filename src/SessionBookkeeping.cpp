#include "NativeDevTools.h"

#include <algorithm>
#include <cstring>

namespace ndt {

using namespace sym;

namespace {

    void* obsDtor(void* self, unsigned int /*flags*/) {
        return self;
    }
    char obsShouldForce(void* /*self*/) {
        return 0;
    }
    void obsNoop1(void* /*self*/, void* /*host*/) {}
    void obsNoop2(void* /*self*/, void* /*host*/, int /*status*/) {}

    const void* gEnumObserverVtable[kAhObserverVtableSlots] = {
            reinterpret_cast<const void*>(&obsDtor),
#if NDT_ABI_ITANIUM
            reinterpret_cast<const void*>(&obsDtor),
#endif
            reinterpret_cast<const void*>(&obsShouldForce),
            reinterpret_cast<const void*>(&NativeDevTools::sEnumObserverCreated),
            reinterpret_cast<const void*>(&obsNoop1),
            reinterpret_cast<const void*>(&obsNoop1),
            reinterpret_cast<const void*>(&obsNoop2),
            reinterpret_cast<const void*>(&obsNoop1),
            reinterpret_cast<const void*>(&obsNoop1),
    };

    struct EnumObserver {
        const void*                vtable;
        NativeDevTools*            self;
        std::vector<AgentHostRef>* out;
    };

    thread_local bool gInInternalEnum = false;

} // namespace

void NativeDevTools::setSessionHandlersRenderer(void* session, int processId, void* frameHost) {
    if (!session)
        return;
    char* s     = static_cast<char*>(session);
    char* begin = rd<char*>(s + kSessionHandlersOff);
    char* end   = rd<char*>(s + kSessionHandlersOff + sizeof(void*));
    if (!begin || !end || end < begin || (end - begin) >= 0x4000)
        return;
    for (char* p = begin; p + 32 <= end; p += 32) {
        void* handler = rd(p + 24);
        if (!handler)
            continue;
        void** vtbl = *reinterpret_cast<void***>(handler);
        if (!vtbl)
            continue;
        auto* setRenderer = reinterpret_cast<HandlerSetRendererFn*>(vtbl[kHandlerSetRendererVtOff / sizeof(void*)]);
        if (setRenderer)
            setRenderer(handler, processId, frameHost);
    }
}

bool NativeDevTools::attachSessionCommon(void* agentHost, void* session, bool isChildSession) {
    if (!agentHost || !session)
        return false;
    char* ah     = static_cast<char*>(agentHost);
    void* client = rd(static_cast<char*>(session) + kSessionClientOff);
    if (!client)
        return false;

    if (void* existing = sessionByClient(ah, client)) {
        logInfo("[restore] client {} already has session {} — noop", client, existing);
        return false;
    }

    brpAssign(reinterpret_cast<void**>(static_cast<char*>(session) + kSessionAgentHostOff), agentHost);

    void** vtbl     = *reinterpret_cast<void***>(agentHost);
    auto*  attachFn = vtbl ? reinterpret_cast<AttachSessionFn*>(vtbl[kAhAttachSessionVtOff / sizeof(void*)]) : nullptr;
    if (attachFn) {
        if (!attachFn(agentHost, session)) {
            logWarn("virtual AttachSession returned false (ah={} session={})", agentHost, session);
            return false;
        }
    } else {
        if (!mAttachSessionFull || !mAttachSessionFull(agentHost, session)) {
            if (!mAttachSession || !mAttachSession(agentHost, session)) {
                logWarn("fallback AttachSession returned false");
                return false;
            }
            restoreAppHandlers(agentHost, session);
        }
    }

    const bool wasEmpty = (rd(ah + kSessionsVecOff) == rd(ah + kSessionsVecOff + 8));
    pushSession(ah, session);
    emplaceByClient(ah, client, session);

    bool stored = false;
    for (auto& slot: mInjected) {
        if (!slot.session) {
            slot   = {ah, session, isChildSession, nullptr};
            stored = true;
            break;
        }
    }
    if (!stored)
        mInjected.push_back({ah, session, isChildSession, nullptr});

    // Mirror DevToolsRendererChannel::AttachSession(session) before/alongside UpdateRendererChannel:
    char*       ch     = ah + kRendererChannelOff;
    const int   procId = rd<std::int32_t>(ch + kChannelProcessIdOff);
    void* const rfh    = rd(ch + kChannelFrameHostOff);
    setSessionHandlersRenderer(session, procId, rfh);

    if (mRendererChannel) {
        auto* updateFn = vtbl ? reinterpret_cast<UpdateRendererFn*>(vtbl[kAhUpdateRendererVtOff / sizeof(void*)])
                              : mUpdateRenderer;
        if (wasEmpty && updateFn)
            updateFn(ah, 1);

        if (!rd(static_cast<char*>(session) + kRecvEcOff)) {
            void* agent   = rd(ch + kChannelAgentPtrOff);
            char  forceIo = 1;
            if (!agent) {
                agent   = rd(ch + kAgentProxyOff);
                forceIo = *reinterpret_cast<const char*>(ch + kChannelForceIoOff);
            }
            if (agent)
                onAttachToAgent(session, agent, forceIo);
        }
    }

    logInfo("attached ({}): ah={} session={} client={}", isChildSession ? "child" : "root", agentHost, session, client);
    return true;
}

std::uint64_t NativeDevTools::restoreAttach(void* agentHost, void* client) {
    if (!agentHost || !client)
        return 0;
    char* ah = static_cast<char*>(agentHost);
    if (sessionByClient(ah, client))
        return 0;

#if NDT_SESSION_MODE_VIRTUAL
    void**              vtbl = *reinterpret_cast<void***>(ah);
    const std::uint32_t mode =
            vtbl ? reinterpret_cast<std::uint32_t (*)(void*)>(vtbl[kSessionModeVtOff / sizeof(void*)])(agentHost) : 0u;
#else
    const std::uint32_t mode =
            *reinterpret_cast<std::uint32_t*>(*reinterpret_cast<std::uintptr_t*>(ah) + mSessionModeOff);
#endif

    void* session = mNew(kSessionSize);
    if (!session) {
        logError("operator new({}) failed", kSessionSize);
        return 0;
    }
    mCtor(session, client, mode);
    auto sessGuard = makeScopeExit([&] { destroySession(session); });
    if (!attachSessionCommon(agentHost, session, false))
        return 0;
    sessGuard.dismiss();
    return 1;
}

bool NativeDevTools::restoreInnerAttach(void* agentHost, void* session) {
    return attachSessionCommon(agentHost, session, true);
}

void NativeDevTools::restoreAppHandlers(void* agentHost, void* session) {
    if (!mAppHandlers || !session)
        return;
    void* client = rd(static_cast<char*>(session) + kSessionClientOff);

    if (void* sh = mNew(kStorageHandlerSize)) {
        mStorageCtor(sh, agentHost, client);
        void* slot = sh;
        mAddHandler(session, &slot);
        logInfo("[apph] + StorageHandler {} -> session {}", sh, session);
    }
    if (void* swh = mNew(kSvcWorkerHandlerSize)) {
        mSvcWorkerCtor(swh);
        void* slot = swh;
        mAddHandler(session, &slot);
        logInfo("[apph] + ServiceWorkerHandler {} -> session {}", swh, session);
    }
    if (void* ih = mNew(kInspectorHandlerSize)) {
        mInspectorCtor(ih);
        void* slot = ih;
        mAddHandler(session, &slot);
        logInfo("[apph] + InspectorHandler {} -> session {}", ih, session);
    }
}

void* NativeDevTools::sessionByClient(char* ah, void* client) {
    char*               v3  = *reinterpret_cast<char**>(ah + kByClientMapOff);
    char*               end = *reinterpret_cast<char**>(ah + kByClientMapOff + 8);
    const std::uint64_t key = reinterpret_cast<std::uint64_t>(client);
    std::uint64_t       v4  = static_cast<std::uint64_t>(end - v3);
    if (v4 != 0) {
        std::uint64_t v5 = v4 >> 4, v6 = v5;
        do {
            v6 >>= 1;
            const std::uint64_t v7 = 16 * v6;
            if (*reinterpret_cast<std::uint64_t*>(v3 + v7) < key) {
                v6 = v5 + ~v6;
                v3 += v7 + 16;
            }
            v5 = v6;
        } while (v6 != 0);
    }
    if (v3 != end && *reinterpret_cast<std::uint64_t*>(v3) == key && *reinterpret_cast<std::uint64_t*>(v3 + 8) != 0) {
        return *reinterpret_cast<void**>(v3 + 8);
    }
    return nullptr;
}

void NativeDevTools::brpAssign(void** dst, void* ptr) {
    const std::uint64_t pool = *reinterpret_cast<std::uint64_t*>(mBrpPoolBase);
    if ((reinterpret_cast<std::uint64_t>(ptr) & kBrpMask) == pool)
        mBrpAcquire(ptr);
    *dst = ptr;
}

void NativeDevTools::pushSession(char* ah, void* session) {
    char* begin = *reinterpret_cast<char**>(ah + kSessionsVecOff);
    char* end   = *reinterpret_cast<char**>(ah + kSessionsVecOff + 8);
    char* cap   = *reinterpret_cast<char**>(ah + kSessionsVecOff + 16);
    if (end >= cap) {
        const std::size_t oldBytes = static_cast<std::size_t>(end - begin);
        const std::size_t cnt      = oldBytes / 8;
        const std::size_t newCnt   = cnt ? cnt * 2 : 1;
        char* nb = static_cast<char*>(mNew(newCnt * 8));
        if (!nb)
            return;
        std::memcpy(nb, begin, oldBytes);
        if (begin)
            mDelete(begin, static_cast<std::size_t>(cap - begin));
        begin                                                = nb;
        end                                                  = nb + oldBytes;
        cap                                                  = nb + newCnt * 8;
        *reinterpret_cast<char**>(ah + kSessionsVecOff)      = begin;
        *reinterpret_cast<char**>(ah + kSessionsVecOff + 16) = cap;
    }
    brpAssign(reinterpret_cast<void**>(end), session);
    *reinterpret_cast<char**>(ah + kSessionsVecOff + 8) = end + 8;
}

void NativeDevTools::emplaceByClient(char* ah, void* client, void* session) {
    char*               v3    = *reinterpret_cast<char**>(ah + kByClientMapOff);
    char*               end   = *reinterpret_cast<char**>(ah + kByClientMapOff + 8);
    char*               cap   = *reinterpret_cast<char**>(ah + kByClientMapOff + 16);
    char*               begin = v3;
    const std::uint64_t key   = reinterpret_cast<std::uint64_t>(client);
    {
        std::uint64_t v4 = static_cast<std::uint64_t>(end - v3);
        if (v4 != 0) {
            std::uint64_t v5 = v4 >> 4, v6 = v5;
            do {
                v6 >>= 1;
                const std::uint64_t v7 = 16 * v6;
                if (*reinterpret_cast<std::uint64_t*>(v3 + v7) < key) {
                    v6 = v5 + ~v6;
                    v3 += v7 + 16;
                }
                v5 = v6;
            } while (v6 != 0);
        }
    }
    char* pos = v3;

    if (end < cap) {
        std::memmove(pos + 16, pos, static_cast<std::size_t>(end - pos));
        *reinterpret_cast<std::uint64_t*>(pos)              = key;
        *reinterpret_cast<std::uint64_t*>(pos + 8)          = reinterpret_cast<std::uint64_t>(session);
        *reinterpret_cast<char**>(ah + kByClientMapOff + 8) = end + 16;
    } else {
        const std::size_t oldBytes = static_cast<std::size_t>(end - begin);
        const std::size_t pre      = static_cast<std::size_t>(pos - begin);
        const std::size_t cnt      = oldBytes / 16;
        const std::size_t newCnt   = cnt ? cnt * 2 : 1;
        char* nb = static_cast<char*>(mNew(newCnt * 16));
        if (!nb)
            return;
        std::memcpy(nb, begin, pre);
        *reinterpret_cast<std::uint64_t*>(nb + pre)     = key;
        *reinterpret_cast<std::uint64_t*>(nb + pre + 8) = reinterpret_cast<std::uint64_t>(session);
        std::memcpy(nb + pre + 16, pos, oldBytes - pre);
        if (begin)
            mDelete(begin, static_cast<std::size_t>(cap - begin));
        *reinterpret_cast<char**>(ah + kByClientMapOff)      = nb;
        *reinterpret_cast<char**>(ah + kByClientMapOff + 8)  = nb + oldBytes + 16;
        *reinterpret_cast<char**>(ah + kByClientMapOff + 16) = nb + newCnt * 16;
    }
}

void NativeDevTools::eraseVec8(char* base, void* val) {
    char* begin = *reinterpret_cast<char**>(base);
    char* end   = *reinterpret_cast<char**>(base + 8);
    if (!begin || !end || end < begin || (end - begin) >= 0x4000)
        return;
    for (char* p = begin; p + 8 <= end; p += 8) {
        if (*reinterpret_cast<void**>(p) == val) {
            std::memmove(p, p + 8, static_cast<std::size_t>(end - (p + 8)));
            *reinterpret_cast<char**>(base + 8) = end - 8;
            return;
        }
    }
}

void NativeDevTools::eraseMap16(char* base, void* key) {
    char* begin = *reinterpret_cast<char**>(base);
    char* end   = *reinterpret_cast<char**>(base + 8);
    if (!begin || !end || end < begin || (end - begin) >= 0x8000)
        return;
    for (char* p = begin; p + 16 <= end; p += 16) {
        if (*reinterpret_cast<void**>(p) == key) {
            std::memmove(p, p + 16, static_cast<std::size_t>(end - (p + 16)));
            *reinterpret_cast<char**>(base + 8) = end - 16;
            return;
        }
    }
}

void NativeDevTools::destroySession(void* session) {
    if (!session)
        return;
    if (!platform::guardedDestroy(mDtor, session))
        logWarn("destroying session {} threw — leaking to stay safe", session);
}

bool NativeDevTools::isInjectedSession(void* session) const {
    if (!session)
        return false;
    for (const auto& slot: mInjected)
        if (slot.session == session)
            return true;
    return false;
}

void NativeDevTools::detachSessionCleanup(void* agentHost, void* session, void* client) {
    if (!agentHost || !session)
        return;
    char* ah = static_cast<char*>(agentHost);
    for (auto& slot: mInjected)
        if (slot.session == session)
            slot = {};

    if (mDetachInternal) {
        mDetachInternal(agentHost, session);
        eraseVec8(ah + kSessionsVecOff, session);
        if (client)
            eraseMap16(ah + kByClientMapOff, client);
        logInfo("[detach] native DetachInternal completed: session={} ah={} client={}", session, agentHost, client);
        return;
    }

    eraseVec8(ah + kSessionsVecOff, session);
    if (client)
        eraseMap16(ah + kByClientMapOff, client);
    destroySession(session);
    logInfo("[detach] fallback DetachClient cleanup: session={} ah={} client={}", session, agentHost, client);
}

void NativeDevTools::detachClientCleanup(void* agentHost, void* client) {
    if (!agentHost || !client)
        return;
    char* ah      = static_cast<char*>(agentHost);
    void* session = sessionByClient(ah, client);
    if (!session)
        return;
    detachSessionCleanup(agentHost, session, client);
}

void NativeDevTools::forceDetachAllSessions(void* agentHost) {
    if (!agentHost)
        return;
    char*       ah          = static_cast<char*>(agentHost);
    void*       prevSession = nullptr;
    std::size_t prevLen     = 0;
    while (true) {
        char* sb = *reinterpret_cast<char**>(ah + kSessionsVecOff);
        char* se = *reinterpret_cast<char**>(ah + kSessionsVecOff + sizeof(void*));
        if (!sb || !se || sb + sizeof(void*) > se || (se - sb) >= 0x4000)
            break;
        const std::size_t curLen  = static_cast<std::size_t>(se - sb);
        void*             session = *reinterpret_cast<void**>(sb);
        if (session == prevSession && curLen == prevLen) {
            // Safety valve: force-pop head element so we can never spin forever.
            eraseVec8(ah + kSessionsVecOff, session);
            break;
        }
        prevSession = session;
        prevLen     = curLen;
        if (!session) {
            eraseVec8(ah + kSessionsVecOff, nullptr);
            continue;
        }
        void* client = rd(static_cast<char*>(session) + kSessionClientOff);
        detachSessionCleanup(agentHost, session, client);
        if (client) {
            void** vtbl = *reinterpret_cast<void***>(client);
            if (vtbl) {
                auto* closedFn =
                        reinterpret_cast<ClientAgentHostClosedFn*>(vtbl[kClientAgentHostClosedVtOff / sizeof(void*)]);
                if (closedFn)
                    closedFn(client, agentHost);
            }
        }
    }
    for (auto& slot: mInjected) {
        if (slot.ah == ah)
            slot = {};
    }
}

AgentHostRef NativeDevTools::createBrowserAgentHost() {
    if (!mCreateForBrowser)
        return {};
    alignas(8) void* socketCb = nullptr;
#if NDT_ABI_ITANIUM
    return AgentHostRef::adopt(this, mCreateForBrowser(nullptr, &socketCb));
#else
    void* out = nullptr;
    mCreateForBrowser(&out, nullptr, &socketCb);
    return AgentHostRef::adopt(this, out);
#endif
}

AgentHostRef NativeDevTools::getAgentHostForId(std::string_view id) {
    if (!mGetForId || id.empty())
        return {};
    const std::string       idStr(id);
    const ChromiumStringBuf idBuf(idStr);
#if NDT_ABI_ITANIUM
    return AgentHostRef::adopt(this, mGetForId(&idBuf));
#else
    void* out = nullptr;
    mGetForId(&out, &idBuf);
    return AgentHostRef::adopt(this, out);
#endif
}

void NativeDevTools::materializeAllAgentHosts() {
    if (mAddAllAgentHosts && mDelete) {
        void* list[3] = {nullptr, nullptr, nullptr};
        auto  freeBuf = makeScopeExit([&] {
            auto** begin = static_cast<void**>(list[0]);
            auto** end   = static_cast<void**>(list[1]);
            auto** cap   = static_cast<void**>(list[2]);
            if (begin) {
                for (void** p = begin; p < end; ++p)
                    if (*p)
                        releaseAgentHost(*p); // balance +1 ref from AddAllAgentHosts
                mDelete(begin, static_cast<std::uint64_t>((cap - begin) * sizeof(void*)));
            }
        });
        mAddAllAgentHosts(list);
    }
}

void NativeDevTools::sEnumObserverCreated(void* observer, void* agentHost) {
    auto* obs = static_cast<EnumObserver*>(observer);
    if (!obs || !obs->self || !obs->out || !agentHost)
        return;
    obs->out->push_back(AgentHostRef::retain(obs->self, agentHost));
}

std::vector<AgentHostRef> NativeDevTools::enumerateAllAgentHosts() {
    materializeAllAgentHosts();
    std::vector<AgentHostRef> hosts;
    if (mAddObserver && mRemoveObserver) {
        EnumObserver obs{gEnumObserverVtable, this, &hosts};
        const bool   prev = gInInternalEnum;
        gInInternalEnum   = true;
        auto restoreFlag  = makeScopeExit([&] { gInInternalEnum = prev; });
        mAddObserver(&obs);
        mRemoveObserver(&obs);
    } else if (mAddAllAgentHosts && mDelete) {
        void* list[3] = {nullptr, nullptr, nullptr};
        auto  freeBuf = makeScopeExit([&] {
            auto** begin = static_cast<void**>(list[0]);
            auto** end   = static_cast<void**>(list[1]);
            auto** cap   = static_cast<void**>(list[2]);
            if (begin) {
                for (void** p = begin; p < end; ++p)
                    if (*p)
                        releaseAgentHost(*p);
                mDelete(begin, static_cast<std::uint64_t>((cap - begin) * sizeof(void*)));
            }
        });
        mAddAllAgentHosts(list);
        auto** begin = static_cast<void**>(list[0]);
        auto** end   = static_cast<void**>(list[1]);
        if (begin) {
            hosts.reserve(static_cast<std::size_t>(end - begin));
            for (void** p = begin; p < end; ++p)
                if (void* raw = std::exchange(*p, nullptr))
                    hosts.push_back(AgentHostRef::adopt(this, raw));
        }
    }
    return hosts;
}

void* NativeDevTools::ensureDefaultTargetFilter() {
    if (mDefaultTargetFilter)
        return mDefaultTargetFilter;
#if NDT_ABI_ARM64_ITANIUM
    if (mTargetFilterDefault)
        mDefaultTargetFilter = mTargetFilterDefault().ptr;
#elif NDT_ABI_ITANIUM
    if (mTargetFilterDefault)
        mTargetFilterDefault(&mDefaultTargetFilter);
#else
    if (mTargetFilterCreate) {
        void* nullEntries = nullptr;
        mTargetFilterCreate(&mDefaultTargetFilter, &nullEntries);
    }
#endif
    return mDefaultTargetFilter;
}

void NativeDevTools::freeLibcxxString(const void* strPtr) const {
    if (!strPtr || !mDelete)
        return;
    const auto* s = static_cast<const std::uint8_t*>(strPtr);
#if NDT_CHROMIUM_ALT_STRING_LAYOUT
    if ((s[23] & 0x80u) != 0) {
        void*               ptr = rd(s);
        const std::uint64_t cap = rd<std::uint64_t>(s + 16) & 0x7FFFFFFFFFFFFFFFULL;
        if (ptr && cap)
            mDelete(ptr, cap);
    }
#else
    if ((s[0] & 1u) != 0) {
        const std::uint64_t cap = rd<std::uint64_t>(s) & ~std::uint64_t{1};
        void*               ptr = rd(s + 16);
        if (ptr && cap)
            mDelete(ptr, cap);
    }
#endif
}

std::string NativeDevTools::agentHostString(void* host, std::size_t vtOff) {
    if (!host)
        return {};
    void** vtbl = *reinterpret_cast<void***>(host);
    if (!vtbl)
        return {};
#if NDT_ABI_ARM64_ITANIUM
    using Fn     = RawStr24(void*);
    RawStr24 raw = reinterpret_cast<Fn*>(vtbl[vtOff / sizeof(void*)])(host);
    auto     freeBuf = makeScopeExit([&] { freeLibcxxString(raw.bytes); });
    return readLibcxxString(raw.bytes);
#else
    alignas(16) std::uint8_t buf[32] = {};
    auto                     freeBuf = makeScopeExit([&] { freeLibcxxString(buf); });
#if NDT_ABI_ITANIUM
    using Fn = void*(void*, void*);
    reinterpret_cast<Fn*>(vtbl[vtOff / sizeof(void*)])(buf, host);
#else
    using Fn = void*(void*, void*);
    reinterpret_cast<Fn*>(vtbl[vtOff / sizeof(void*)])(host, buf);
#endif
    return readLibcxxString(buf);
#endif
}

void NativeDevTools::freeGurlStorage(void* gurlPtr) const {
    if (!gurlPtr || !mDelete)
        return;
    auto* gurl = static_cast<std::uint8_t*>(gurlPtr);
    if (auto* inner = static_cast<std::uint8_t*>(rd(gurl + 0x70))) {
        freeLibcxxString(inner);
        mDelete(inner, 0x78);
    }
    freeLibcxxString(gurl);
}

std::string NativeDevTools::agentHostGurl(void* host, std::size_t vtOff) {
    if (!host)
        return {};
    void** vtbl = *reinterpret_cast<void***>(host);
    if (!vtbl)
        return {};
#if NDT_ABI_ARM64_ITANIUM
    using Fn      = RawGurl(void*);
    RawGurl r     = reinterpret_cast<Fn*>(vtbl[vtOff / sizeof(void*)])(host);
    auto freeGurl = makeScopeExit([&] { freeGurlStorage(r.bytes); });
    return readLibcxxString(r.bytes);
#else
    alignas(16) std::uint8_t gurl[0x88] = {};
    auto                     freeGurl   = makeScopeExit([&] { freeGurlStorage(gurl); });
#if NDT_ABI_ITANIUM
    using Fn = void*(void*, void*);
    reinterpret_cast<Fn*>(vtbl[vtOff / sizeof(void*)])(gurl, host);
#else
    using Fn = void*(void*, void*);
    reinterpret_cast<Fn*>(vtbl[vtOff / sizeof(void*)])(host, gurl);
#endif
    return readLibcxxString(gurl);
#endif
}

bool NativeDevTools::agentHostBool(void* host, std::size_t vtOff) {
    if (!host)
        return false;
    void** vtbl = *reinterpret_cast<void***>(host);
    if (!vtbl)
        return false;
    using Fn = char(void*);
    return reinterpret_cast<Fn*>(vtbl[vtOff / sizeof(void*)])(host) != 0;
}

void* NativeDevTools::agentHostPtr(void* host, std::size_t vtOff) {
    if (!host)
        return nullptr;
    void** vtbl = *reinterpret_cast<void***>(host);
    if (!vtbl)
        return nullptr;
    using Fn = void*(void*);
    return reinterpret_cast<Fn*>(vtbl[vtOff / sizeof(void*)])(host);
}

bool NativeDevTools::resolveDiscoverySymbols() {
    const bool saved  = mResolveFailed;
    mCreateForBrowser = scanRelFn<CreateForBrowserFn>(kCreateForBrowserCall, "DevToolsAgentHost::CreateForBrowser");
    mGetForId         = scanFn<GetForIdFn>(kGetForId, "DevToolsAgentHost::GetForId");
    if (!mDetachInternal)
        mDetachInternal = scanFn<DetachInternalFn>(kDetachInternal, "DevToolsAgentHostImpl::DetachInternal");
    mAddAllAgentHosts = scanRelFn<AddAllAgentHostsFn>(kAddAllAgentHostsCall, "RFDAH::AddAllAgentHosts");
    mGetOrCreateWcFor = scanFn<WcGetOrCreateForFn>(kGetOrCreateWcFor, "WCDAH::GetOrCreateFor");
    mAddObserver      = scanFn<AddObserverFn>(kAddObserver, "DevToolsAgentHost::AddObserver");
    mRemoveObserver   = scanFn<RemoveObserverFn>(kRemoveObserver, "DevToolsAgentHost::RemoveObserver");
    mCreateTargetInfo = scanRelFn<CreateTargetInfoFn>(kCreateTargetInfoCall, "TargetHandler::CreateTargetInfo");
#if NDT_ABI_ITANIUM
    mChildSessionCtor      = scanRelFn<ChildSessionCtorFn>(kChildSessionCtorCall, "DevToolsSession child ctor");
    mChildSessionMapIdx    = scanRelFn<ChildSessionMapIdxFn>(kChildSessionMapIdxCall, "child_sessions_ operator[]");
    mTargetFilterDefault   = scanRelFn<TargetFilterDefaultFn>(kTargetFilterDefaultCall, "TargetFilter::CreateDefault");
    mTargetFilterMatchType = scanRelFn<TargetFilterMatchTypeFn>(kTargetFilterMatchTypeCall, "TargetFilter::MatchType");
    mTargetHostCreated     = scanRelFn<TargetHostCreatedFn>(kTargetHostCreatedCall, "TargetHandler::HostCreated");
#else
    mTargetFilterCreate = scanRelFn<TargetFilterCreateFn>(kTargetFilterCreateCall, "TargetFilter::Create");
    mTargetFilterMatch  = scanRelFn<TargetFilterMatchFn>(kTargetFilterMatchCall, "TargetFilter::Match");
#endif
    mResolveFailed = saved;
    return mCreateForBrowser && mGetForId && mDetachInternal && mAddAllAgentHosts && mAddObserver && mRemoveObserver;
}

void NativeDevTools::installChildSessionHooks() {
#if NDT_ABI_ITANIUM
    if (mChildSessionCtor && mChildSessionMapIdx) {
        if (const Memory::Address entry = scanText(kCreateChildSession, "CreateAndAttachChildSession")) {
            auto hook = Memory::Hook::Inline::Create<CreateChildSessionFn>(
                    entry,
                    [this](auto& /*original*/,
                           void*         parent,
                           const void*   sessionId,
                           void*         agentHost,
                           void*         client,
                           std::uint32_t mode,
                           void*         resumeClosure) -> void* {
                        void* session = mNew(kSessionSize);
                        if (!session)
                            return nullptr;
                        mChildSessionCtor(session, client, sessionId, parent, mode);
                        auto sessGuard = makeScopeExit([&] { destroySession(session); });
                        *reinterpret_cast<void**>(static_cast<char*>(session) + kSessionThrottleOff) = resumeClosure;
                        if (!restoreInnerAttach(agentHost, session))
                            return nullptr;
                        sessGuard.dismiss();
                        if (void** slot =
                                    mChildSessionMapIdx(static_cast<char*>(parent) + kChildSessionsMapOff, sessionId)) {
                            brpAssign(slot, session);
                        }
                        return session;
                    });
            if (hook) {
                mChildSessionHook = std::move(hook.value());
                logInfo("hooked CreateAndAttachChildSession @ {:#x}", entry);
            } else {
                logError("hook CreateAndAttachChildSession failed: {}", hook.error().message);
            }
        }
    }
#else
    if (const Memory::Address entry = scanRel(kInnerAttachClientCall, "InnerAttachClient")) {
        auto hook = Memory::Hook::Inline::Create<InnerAttachClientFn>(
                entry,
                [this](auto& /*original*/, void* agentHost, void** sessionUptr) -> char {
                    void* session = sessionUptr ? *sessionUptr : nullptr;
                    if (!session)
                        return 0;
                    *sessionUptr   = nullptr;
                    auto sessGuard = makeScopeExit([&] { destroySession(session); });
                    if (!restoreInnerAttach(agentHost, session))
                        return 0;
                    sessGuard.dismiss();
                    return 1;
                });
        if (hook) {
            mInnerAttachHook = std::move(hook.value());
            logInfo("hooked InnerAttachClient @ {:#x}", entry);
        } else {
            logError("hook InnerAttachClient failed: {}", hook.error().message);
        }
    }
#endif

    if (const Memory::Address detEntry = scanText(kTargetSessionDetach, "TargetHandler::Session::Detach")) {
        auto hook = Memory::Hook::Inline::Create<TargetSessionDetachFn>(
                detEntry,
                [this](auto& original, void* targetSess, char hostClosed) -> void {
                    void* host = (!hostClosed && targetSess)
                                         ? rd(static_cast<char*>(targetSess) + kTargetSessionHostOff)
                                         : nullptr;
                    if (host) {
                        auto guard = AgentHostRef::retain(this, host);
                        detachClientCleanup(host, targetSess);
                    }
                    original(targetSess, hostClosed);
                });
        if (hook) {
            mTargetSessDetachHook = std::move(hook.value());
            logInfo("hooked TargetHandler::Session::Detach @ {:#x}", detEntry);
        } else {
            logError("hook TargetHandler::Session::Detach failed: {}", hook.error().message);
        }
    }

    if (const Memory::Address dtorEntry = scanText(kTargetSessionDtor, "TargetHandler::Session::~Session")) {
        auto hook = Memory::Hook::Inline::Create<TargetSessionDtorFn>(
                dtorEntry,
                [this](auto& original, void* targetSess) -> void {
                    void* host = targetSess ? rd(static_cast<char*>(targetSess) + kTargetSessionHostOff) : nullptr;
                    if (host) {
                        auto guard = AgentHostRef::retain(this, host);
                        detachClientCleanup(host, targetSess);
                    }
                    original(targetSess);
                });
        if (hook) {
            mTargetSessDtorHook = std::move(hook.value());
            logInfo("hooked TargetHandler::Session::~Session @ {:#x}", dtorEntry);
        } else {
            logError("hook TargetHandler::Session::~Session failed: {}", hook.error().message);
        }
    }
}

void NativeDevTools::installDiscoveryHooks() {
    if (mAddAllAgentHosts && mGetOrCreateWcFor && mNew && mDelete) {
        const auto entry = reinterpret_cast<Memory::Address>(mAddAllAgentHosts);
        auto       hook  = Memory::Hook::Inline::Create<AddAllAgentHostsFn>(
                entry,
                [this](auto& original, void* listPtr) -> void {
                    original(listPtr);
                    if (!listPtr)
                        return;
                    auto***            vec   = static_cast<void***>(listPtr);
                    void**             begin = vec[0];
                    void**             end   = vec[1];
                    std::vector<void*> tabs;
                    for (void** p = begin; p < end; ++p) {
                        void* host = *p;
                        if (!host || agentHostString(host, kAhGetTypeVtOff) != "page")
                            continue;
                        void* wc = agentHostPtr(host, kAhGetWebContentsVtOff);
                        if (!wc)
                            continue;
                        if (void* tabHost = mGetOrCreateWcFor(wc)) {
                            if (std::find(tabs.begin(), tabs.end(), tabHost) == tabs.end())
                                tabs.push_back(tabHost);
                        }
                    }
                    if (tabs.empty())
                        return;
                    const std::size_t oldCnt = static_cast<std::size_t>(end - begin);
                    const std::size_t capCnt = static_cast<std::size_t>(vec[2] - begin);
                    const std::size_t need   = oldCnt + tabs.size();
                    if (need > capCnt) {
                        const std::size_t newCap = std::max<std::size_t>(need, capCnt ? capCnt * 2u : 4u);
                        auto*             nb     = static_cast<void**>(mNew(newCap * sizeof(void*)));
                        if (!nb)
                            return;
                        if (oldCnt)
                            std::memcpy(nb, begin, oldCnt * sizeof(void*));
                        if (begin)
                            mDelete(begin, static_cast<std::uint64_t>(capCnt * sizeof(void*)));
                        begin  = nb;
                        end    = nb + oldCnt;
                        vec[0] = begin;
                        vec[2] = nb + newCap;
                    }
                    for (void* tabHost: tabs) {
                        addRefAgentHost(tabHost);
                        *end++ = tabHost;
                    }
                    vec[1] = end;
                });
        if (hook) {
            mAddAllHostsHook = std::move(hook.value());
            logInfo("hooked RFDAH::AddAllAgentHosts (+WCDAH tab hosts) @ {:#x}", entry);
        } else {
            logError("hook RFDAH::AddAllAgentHosts failed: {}", hook.error().message);
        }
    }

    if (mAddObserver) {
        const auto entry = reinterpret_cast<Memory::Address>(mAddObserver);
        auto       hook  = Memory::Hook::Inline::Create<AddObserverFn>(
                entry,
                [this](auto& original, void* observer) -> void {
                    if (!gInInternalEnum)
                        materializeAllAgentHosts();
                    original(observer);
                });
        if (hook) {
            mAddObserverHook = std::move(hook.value());
            logInfo("hooked DevToolsAgentHost::AddObserver @ {:#x}", entry);
        } else {
            logError("hook AddObserver failed: {}", hook.error().message);
        }
    }

    if (mCreateTargetInfo) {
        if (const Memory::Address entry = scanText(kTargetGetTargets, "TargetHandler::GetTargets")) {
#if NDT_ABI_ARM64_ITANIUM
            auto hook = Memory::Hook::Inline::Create<TargetGetTargetsFn>(
                    entry,
                    [this](auto& original, void* th, void** inFilterUptr, void** outInfosUptr) -> DispatchResp {
                        if (!th || !inFilterUptr || !outInfosUptr ||
                            rd<std::int32_t>(static_cast<char*>(th) + kTargetHandlerAccessModeOff) == 0) {
                            return original(th, inFilterUptr, outInfosUptr);
                        }

                        void* rawEntries   = *inFilterUptr;
                        void* activeFilter = rawEntries;
                        if (!activeFilter)
                            activeFilter = rd(static_cast<char*>(th) + kTargetHandlerFilterOff);
                        if (!activeFilter)
                            activeFilter = ensureDefaultTargetFilter();

                        std::vector<AgentHostRef> matchedHosts;
                        for (auto& host: enumerateAllAgentHosts()) {
                            bool matched = true;
                            if (activeFilter && mTargetFilterMatchType) {
                                const std::string t = agentHostString(host.get(), kAhGetTypeVtOff);
                                matched             = mTargetFilterMatchType(activeFilter, t.data(), t.size()) != 0;
                            }
                            if (matched)
                                matchedHosts.push_back(std::move(host));
                        }

                        DispatchResp ret = original(th, inFilterUptr, outInfosUptr);
                        if (*outInfosUptr && !matchedHosts.empty()) {
                            auto** vec = static_cast<void**>(*outInfosUptr);
                            if (!vec[0]) {
                                std::vector<void*> infos;
                                infos.reserve(matchedHosts.size());
                                for (const auto& host: matchedHosts) {
                                    if (void* info = mCreateTargetInfo(host.get()).ptr)
                                        infos.push_back(info);
                                }
                                if (!infos.empty()) {
                                    if (auto* buf = static_cast<void**>(mNew(infos.size() * sizeof(void*)))) {
                                        std::memcpy(buf, infos.data(), infos.size() * sizeof(void*));
                                        vec[0] = buf;
                                        vec[1] = buf + infos.size();
                                        vec[2] = buf + infos.size();
                                    }
                                }
                            }
                        }
                        return ret;
                    });
#else
            auto hook = Memory::Hook::Inline::Create<TargetGetTargetsFn>(
                    entry,
                    [this](auto& original, void* a1, void* a2, void** inFilterUptr, void** outInfosUptr) -> void* {
#if NDT_ABI_ITANIUM
                        void* th = a2;
#else
                        void* th = a1;
#endif
                        if (!th || !inFilterUptr || !outInfosUptr ||
                            rd<std::int32_t>(static_cast<char*>(th) + kTargetHandlerAccessModeOff) == 0) {
                            return original(a1, a2, inFilterUptr, outInfosUptr);
                        }

                        void* rawEntries   = *inFilterUptr;
                        void* activeFilter = rawEntries;
                        if (!activeFilter)
                            activeFilter = rd(static_cast<char*>(th) + kTargetHandlerFilterOff);
                        if (!activeFilter)
                            activeFilter = ensureDefaultTargetFilter();

                        // Evaluate filter before original() consumes *inFilterUptr, but defer
                        // TargetInfo allocation until after original() so nothing is wasted or leaked.
                        std::vector<AgentHostRef> matchedHosts;
                        for (auto& host: enumerateAllAgentHosts()) {
                            bool matched = true;
                            if (activeFilter) {
#if NDT_ABI_ITANIUM
                                if (mTargetFilterMatchType) {
                                    const std::string t = agentHostString(host.get(), kAhGetTypeVtOff);
                                    matched             = mTargetFilterMatchType(activeFilter, t.data(), t.size()) != 0;
                                }
#else
                                if (mTargetFilterMatch)
                                    matched = mTargetFilterMatch(activeFilter, host.get()) != 0;
#endif
                            }
                            if (matched)
                                matchedHosts.push_back(std::move(host));
                        }

                        void* ret = original(a1, a2, inFilterUptr, outInfosUptr);
                        if (*outInfosUptr && !matchedHosts.empty()) {
                            auto** vec = static_cast<void**>(*outInfosUptr);
                            if (!vec[0]) {
                                std::vector<void*> infos;
                                infos.reserve(matchedHosts.size());
                                for (const auto& host: matchedHosts) {
                                    void* info = nullptr;
                                    mCreateTargetInfo(&info, host.get());
                                    if (info)
                                        infos.push_back(info);
                                }
                                if (!infos.empty()) {
                                    if (auto* buf = static_cast<void**>(mNew(infos.size() * sizeof(void*)))) {
                                        std::memcpy(buf, infos.data(), infos.size() * sizeof(void*));
                                        vec[0] = buf;
                                        vec[1] = buf + infos.size();
                                        vec[2] = buf + infos.size();
                                    }
                                }
                            }
                        }
                        return ret;
                    });
#endif
            if (hook) {
                mGetTargetsHook = std::move(hook.value());
                logInfo("hooked TargetHandler::GetTargets @ {:#x}", entry);
            } else {
                logError("hook TargetHandler::GetTargets failed: {}", hook.error().message);
            }
        }
    }

    if (const Memory::Address entry = scanText(kTargetSetDiscover, "TargetHandler::SetDiscoverTargets")) {
#if NDT_ABI_ARM64_ITANIUM
        auto hook = Memory::Hook::Inline::Create<TargetSetDiscoverFn>(
                entry,
                [this](auto& original, void* th, char discover, void** inFilterUptr) -> DispatchResp {
                    const bool   wasDiscovering = th && (rd(static_cast<char*>(th) + kTargetHandlerFilterOff) != nullptr);
                    DispatchResp ret            = original(th, discover, inFilterUptr);
                    if (wasDiscovering && discover && th &&
                        rd(static_cast<char*>(th) + kTargetHandlerFilterOff) != nullptr) {
                        for (const auto& host: enumerateAllAgentHosts()) {
                            if (mTargetHostCreated)
                                mTargetHostCreated(th, host.get());
                        }
                    }
                    return ret;
                });
#else
        auto hook = Memory::Hook::Inline::Create<TargetSetDiscoverFn>(
                entry,
                [this](auto& original, void* a1, void* a2, char discover, void** inFilterUptr) -> void* {
#if NDT_ABI_ITANIUM
                    void* th = a2;
#else
                    void* th = a1;
#endif
                    const bool wasDiscovering = th && (rd(static_cast<char*>(th) + kTargetHandlerFilterOff) != nullptr);
                    void*      ret            = original(a1, a2, discover, inFilterUptr);
                    if (wasDiscovering && discover && th &&
                        rd(static_cast<char*>(th) + kTargetHandlerFilterOff) != nullptr) {
                        for (const auto& host: enumerateAllAgentHosts()) {
#if NDT_ABI_ITANIUM
                            if (mTargetHostCreated)
                                mTargetHostCreated(th, host.get());
#else
                            void*  obs  = static_cast<char*>(th) + kTargetHandlerObserverOff;
                            void** vtbl = *reinterpret_cast<void***>(obs);
                            if (vtbl) {
                                using CreatedFn = void(void*, void*);
                                reinterpret_cast<CreatedFn*>(vtbl[2])(obs, host.get());
                            }
#endif
                        }
                    }
                    return ret;
                });
#endif
        if (hook) {
            mSetDiscoverHook = std::move(hook.value());
            logInfo("hooked TargetHandler::SetDiscoverTargets @ {:#x}", entry);
        } else {
            logError("hook TargetHandler::SetDiscoverTargets failed: {}", hook.error().message);
        }
    }
}

} // namespace ndt
