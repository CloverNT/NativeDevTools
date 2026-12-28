#include "NativeDevTools.h"

#include <cstdint>

namespace ndt {

using namespace sym;

void NativeDevTools::virtualDelete(void* obj) {
    if (!obj)
        return;
    void** vt = *reinterpret_cast<void***>(obj);
    if (!vt)
        return;
#if NDT_ABI_ITANIUM
    reinterpret_cast<void (*)(void*)>(vt[1])(obj);
#else
    reinterpret_cast<void (*)(void*, int)>(vt[0])(obj, 1);
#endif
}

void NativeDevTools::releaseSieh(void** handle) {
    if (mSiehDtor && handle && *handle)
        mSiehDtor(handle);
}

void NativeDevTools::onAttachToAgent(void* session, void* agent, char forceIo) {
    if (!session || !agent)
        return;
    char*     s       = static_cast<char*>(session);
    Injected* tracked = nullptr;
    for (auto& slot: mInjected) {
        if (slot.session == session) {
            tracked = &slot;
            break;
        }
    }
    if (rd(s + kRecvEcOff)) {
        if (!tracked || tracked->boundAgent == agent)
            return; // already attached to this exact Blink DevToolsAgent
        // Cross-process navigation: tear down stale Mojo bindings before re-attaching to the new agent
        if (void* sp = rd(s + kSessProxyOff)) {
            *reinterpret_cast<void**>(s + kSessProxyOff) = nullptr;
            virtualDelete(sp);
        }
        if (void* sec = rd(s + kSessEcOff)) {
            *reinterpret_cast<void**>(s + kSessEcOff) = nullptr;
            virtualDelete(sec);
        }
        if (void* rec = rd(s + kRecvEcOff)) {
            *reinterpret_cast<void**>(s + kRecvEcOff) = nullptr;
            virtualDelete(rec);
        }
        if (!rd(s + kIoBaseOff)) {
            if (void* ip = rd(s + kIoProxyOff)) {
                *reinterpret_cast<void**>(s + kIoProxyOff) = nullptr;
                virtualDelete(ip);
            }
        }
    }
    buildRendererChannel(s, agent, forceIo);
    if (tracked)
        tracked->boundAgent = agent;
}

void NativeDevTools::buildRendererChannel(char* session, void* agent, char forceIo) {
    session[kUseIoOff]  = static_cast<char>(forceIo & 1);
    const auto nameHost = reinterpret_cast<const void*>(mNameSessionHost);
    const auto nameSess = reinterpret_cast<const void*>(mNameSession);
    const auto cbInfo   = reinterpret_cast<void*>(mCbInfo);
    const auto cbName   = reinterpret_cast<void*>(mCbName);

    std::uint64_t pipe0 = 0, pipe1 = 0;
    if (mMojoCreatePipe(nullptr, &pipe0, &pipe1) != 0)
        return;

    void* vHost = mNew(8);
    void* vSess = mNew(8);
    if (!vHost || !vSess) {
        if (vHost && mDelete)
            mDelete(vHost, 8);
        if (vSess && mDelete)
            mDelete(vSess, 8);
        return;
    }

    ScopedSieh hHostPass(this);
    ScopedSieh hHostBind(this);
    mCreatePair(hHostPass.slot(), hHostBind.slot());
    mPassThroughCtor(vHost); // RequestValidator(PassThroughFilter)
    mHostBind(session + kRecvEcOff,
              hHostBind.slot(),
              session + kRecvStubOff,
              &vHost,
              SpanArg{nullptr, 0}, // sync-method ordinals (none)
              nullptr,
              0u,
              nameHost,
              cbInfo,
              cbName);
    hHostBind.reset();

    ScopedSieh hSessPass(this);
    ScopedSieh hSessBind(this);
    mCreatePair(hSessPass.slot(), hSessBind.slot());
    mPassThroughCtor(vSess);
    mSessBind(session + kSessEcOff, hSessBind.slot(), 0u, &vSess, nullptr, nameSess, cbInfo, cbName);
    hSessBind.reset();
    void* sessEc = rd(session + kSessEcOff);
    if (sessEc) {
        if (void* sessProxy = mNew(16)) {
            mProxyCtor(sessProxy, sessEc);
            *reinterpret_cast<void**>(session + kSessProxyOff) = sessProxy;
        }
    }

    if (!rd(session + kIoBaseOff)) {
        if (!rd(session + kIoBaseOff + 16)) {
            std::uint64_t ioRemoteState[2] = {pipe0, 0};
            mIoBind(session + kIoBaseOff, ioRemoteState, nullptr);
        } else {
            *reinterpret_cast<std::uint64_t*>(session + kIoBaseOff + 16) = pipe0;
        }
    }
    std::uint64_t ioHolder[4] = {pipe1, 0, 0, 0};

    struct {
        void*         handle;
        std::uint32_t version;
        std::uint32_t pad;
    } hostPending{hHostPass.release(), 0, 0};
    auto  releaseHostPending = makeScopeExit([&] { releaseSieh(&hostPending.handle); });
    void* statePtr           = nullptr;
    mAttachSend(agent,
                &hostPending,
                hSessPass.slot(),
                ioHolder,
                &statePtr,
                session + kScriptToEvalOff,
                0,
                1,
                session + kSessionIdOff,
                0);

    session[kSuspendFlagOff] = 0; // suspended_sending_messages_to_agent_ = false
    logDebug("[channel] renderer channel attached: session={} agent={} force_io={}",
             static_cast<const void*>(session),
             static_cast<const void*>(agent),
             forceIo & 1);
}

} // namespace ndt
