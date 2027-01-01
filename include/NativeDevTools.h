#pragma once

#include <array>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <format>
#include <map>
#include <memory>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <CloverNT/API/Logger.hpp>
#include <CloverNT/API/Memory/Hook.hpp>
#include <CloverNT/API/Memory/Memory.hpp>
#include <CloverNT/API/Plugin/PluginBase.hpp>

#include "Platform.h"
#include "ScopedResources.h"
#include "Symbols.h"

namespace ndt {

using namespace CloverNT;

class NativeDevTools : public Plugin::PluginBase {
public:
    NativeDevTools();
    ~NativeDevTools();

    bool load();

    using ExternalMsgFn    = void(void* user, const char* data, std::size_t size);
    using ExternalClosedFn = void(void* user);

    static void sHostImplDispatch(void* implThis, void* dictValue); // DispatchEmbedderMessage
    static void sHostImplDtor(void* implThis);                      // dtor

    static void sCdpDispatch(void* client, void* agentHost, sym::SpanArg message); // DispatchProtocolMessage
    static void sCdpAgentHostClosed(void* client, void* agentHost);                // AgentHostClosed
    static void sEnumObserverCreated(void* observer, void* agentHost);
    static void sOnDrainTimerFire(void* handle);

    AgentHostRef              createBrowserAgentHost();
    AgentHostRef              getAgentHostForId(std::string_view id);
    void                      materializeAllAgentHosts();
    std::vector<AgentHostRef> enumerateAllAgentHosts();
    std::string               agentHostString(void* host, std::size_t vtOff);
    std::string               agentHostGurl(void* host, std::size_t vtOff);
    bool                      agentHostBool(void* host, std::size_t vtOff);
    void*                     agentHostPtr(void* host, std::size_t vtOff);
    void                      addRefAgentHost(void* host);
    void                      releaseAgentHost(void* host);
    const std::string*        decodeResource(const std::string& rel);

    ExternalCdpClientRef attachExternalCdpClient(void*             agentHost,
                                                 ExternalMsgFn*    onMsg,
                                                 ExternalClosedFn* onClosed,
                                                 void*             user);

    static void virtualDelete(void* obj);
    void        freeGurlStorage(void* gurl) const;

private:
    friend class AgentHostRef;
    friend class DeferredVirtualPtr;
    friend class ScopedSieh;
    friend class UvTimer;
    friend class ExternalCdpClientRef;

    struct LiveMetricsCtx {
        std::string  sessionId;
        std::int64_t contextId{};
    };

    struct PendingLiveMetricsReq {
        std::string  sessionId;
        std::int64_t id{};
    };

    struct LiveMetricsScript {
        std::string sessionId;
        std::string identifier;
    };

    struct HostChannel {
        const void*        implVtable{}; // MUST stay at offset 0: impl vtable = gHostImplVtable; stub.sink_ target
        NativeDevTools*    self{};
        DeferredVirtualPtr hostEc;      // InterfaceEndpointClient (written by HostBind)
        ScopedVirtualPtr   frontendEc;  // InterfaceEndpointClient (outbound DevToolsFrontend remote)
        std::string        targetKey;   // route key (devtools target webContents id, from the URL)
        const void*        stubVtable{};// QQ DevToolsFrontendHost stub vtable
        void*              stubSink{};  // == this (the impl)
        void*              frontendRfh{};

        void clearEndpoints() {
            frontendRfh = nullptr;
            frontendEc.reset();
            hostEc.reset();
        }
    };

    struct CdpClient {
        const void*                       vtable{}; // MUST stay at offset 0: DevToolsAgentHostClient vtable
        NativeDevTools*                   self{};
        int                               pageId{-1}; // >=0 for docked frontend, -1 for external WS/MCP client
        AgentHostRef                      agentHost;  // DevToolsAgentHost* (+1 ref owned by this client)
        void*                             frontendRfh{};
        void*                             pageIswc{};
        NativeDevTools::ExternalMsgFn*    onMessage{};
        NativeDevTools::ExternalClosedFn* onClosed{};
        void*                             user{};
        std::vector<std::string>          liveMetricsSessions;
        std::vector<LiveMetricsCtx>       liveMetricsContexts;
        std::vector<PendingLiveMetricsReq> pendingLiveMetricsAddReqs;
        std::vector<LiveMetricsScript>    liveMetricsScripts;
        std::vector<std::int64_t>         pendingKillIds;
        UvTimer                           drainTimer;
        bool                              draining{};
    };
    bool  resolveSessionSymbols();
    bool  resolveChannelSymbols();
    bool  resolveAppHandlers();
    bool  resolveDiscoverySymbols();
    void  resolveUvTimerApi();
    void* browserUvLoop();
    void  deferVirtualDelete(void* obj);
    void  installAttachClientHook();
    void  installChildSessionHooks();
    void  installDiscoveryHooks();
    void  installDrainHook();
    void  installAttachToAgentHook();
    void  installSetRendererInternalHook();
    void  installFrontendImplDispatchHook();
    void  installDetachHook();
    void  installAutoAttachWiringFix();
    void  installReadyToCommitHook();
    void  installCloseDevToolsHook();
    void  installBundledDataSourceHook();
    void  installF12Hook();
    void  startRemoteDebuggingServer();
    void  tryStartRemoteDebuggingOnLoop(void* isolate);
    void  resolveContextEntry();
    bool  resolveHandleScopeLayout();
    void  openHandleScope(void* isolate, void* hsBuf);
    void  closeHandleScope(void* hsBuf);
    void* currentContext(void* isolate);
    void  releaseSieh(void** handle);
    bool  isHostChannel(void* p) const;
    bool  enterNodeContext(void* isolate, void* hsBuf, void*& ctxOut);
    void  exitNodeContext(void* ctxLocalVal, void* hsBuf);

    bool                 loadBundledPak();
    std::string          committingUrl(void* navReq) const;
    static std::string   readLibcxxString(const void* strPtr);
    void                 freeLibcxxString(const void* strPtr) const;
    static std::uint32_t valueTag(const void* value);
    static const void*   dictFindValue(const void* dict, std::string_view key);
    const std::string&   compatScript();
    void                 onFrontendFrameCommitted(void* rfh, const std::string& url);
    void                 sendSetupDevToolsFrontend(void* frontendEc, const std::string& apiScript, ScopedSieh hHostPass);
    void                 runFrontendJs(void* rfh, const std::string& asciiScript);
    void*                freshFrontendRfh(void* pageIswc);
    void                 sendCdpToPage(int pageId, const void* data, std::size_t len);
    void                 applyInspectedPageBounds(int pageId, int x, int y, int w, int h);
    void                 closeDock(int pageId);
    void                 clearHostChannelRfh(void* deadRfh);

    bool          attachSessionCommon(void* agentHost, void* session, bool isChildSession);
    void          setSessionHandlersRenderer(void* session, int processId, void* frameHost);
    std::uint64_t restoreAttach(void* agentHost, void* client);
    bool          restoreInnerAttach(void* agentHost, void* session);
    void          restoreAppHandlers(void* agentHost, void* session);
    void*         ensureDefaultTargetFilter();
    void*         sessionByClient(char* ah, void* client);
    void          brpAssign(void** dst, void* ptr);
    void          pushSession(char* ah, void* session);
    void          emplaceByClient(char* ah, void* client, void* session);
    void          eraseVec8(char* base, void* val);
    void          eraseMap16(char* base, void* key);
    void          destroySession(void* session);
    bool          isInjectedSession(void* session) const;
    void          detachSessionCleanup(void* agentHost, void* session, void* client);
    void          detachClientCleanup(void* agentHost, void* client);
    void          forceDetachAllSessions(void* agentHost);

    void onAttachToAgent(void* session, void* agent, char forceIo);
    void buildRendererChannel(char* session, void* agent, char forceIo);

    void                       sendExternalCdp(void* clientHandle, const void* data, std::size_t len);
    void                       teardownExternalCdpClient(void* clientHandle, bool hostAlreadyClosed = false);
    void                       setupCdpClient(int pageId, void* pageIswc, void* frontendRfh);
    void                       teardownCdpClient(void* pageIswc);
    bool                       hasCdpClientForPage(int pageId) const;
    bool                       isCdpClientAlive(const CdpClient* c) const;
    bool                       beginDrainLiveMetrics(CdpClient* c);
    void                       finalizeDrainingCdpClient(CdpClient* c, bool hostAlreadyClosed);
    std::unique_ptr<CdpClient> takeCdpClient(const void* clientHandle);
    void                       destroyCdpClient(std::unique_ptr<CdpClient> owned, bool hostAlreadyClosed);
    void                       noteOutgoingCdp(CdpClient* c, std::string_view message);
    void                       noteIncomingCdp(CdpClient* c, std::string_view message);
    CdpClient*                 findOtherRootLiveMetricsClient(void* agentHost, const CdpClient* excludeClient) const;

    void* createDevToolsWc(void* pageWc, void* pageIswc, const std::string& url);
    void  createAndDockDevTools(int pageId);

    Memory::Address scanText(Memory::SignatureView sig, std::string_view what);
    template <class Fn>
    Fn* scanFn(const Memory::SignatureView sig, const std::string_view what) {
        return reinterpret_cast<Fn*>(scanText(sig, what));
    }
    Memory::Address scanRel(const sym::RelRef& ref, std::string_view what);
    template <class Fn>
    Fn* scanFn(const sym::RelRef& ref, const std::string_view what) { // function reached through a call-site anchor
        return reinterpret_cast<Fn*>(scanRel(ref, what));
    }

    std::ptrdiff_t  scanImm(const sym::ImmRef& ref, std::string_view what);
    Memory::Address scanPatchSite(const sym::BytePatch& patch, std::string_view what);
    template <class Fn>
    Fn* scanRelFn(const sym::RelRef& ref, const std::string_view what) {
        return reinterpret_cast<Fn*>(scanRel(ref, what));
    }
    Memory::Address scanAsciiz(std::string_view text, std::string_view what);

    template <class T = void*>
    static T rd(const void* p) {
        return *reinterpret_cast<const T*>(p);
    }

    template <class... Args>
    void logInfo(std::format_string<Args...> fmt, Args&&... args) const {
        logger().info(fmt, std::forward<Args>(args)...);
    }
    template <class... Args>
    void logWarn(std::format_string<Args...> fmt, Args&&... args) const {
        logger().warn(fmt, std::forward<Args>(args)...);
    }
    template <class... Args>
    void logError(std::format_string<Args...> fmt, Args&&... args) const {
        logger().error(fmt, std::forward<Args>(args)...);
    }
    template <class... Args>
    void logDebug([[maybe_unused]] std::format_string<Args...> fmt, [[maybe_unused]] Args&&... args) const {
#ifdef CloverNT_DEBUG
        logger().debug(fmt, std::forward<Args>(args)...);
#endif
    }

    Memory::Address mBase{};
    std::size_t     mApiWcIswcOff{}; // api::WebContents -> inspectable_web_contents_ (derived)
#if !NDT_SESSION_MODE_VIRTUAL
    std::ptrdiff_t  mSessionModeOff{sym::kSessionModeVptrOff}; // vptr-relative GetSessionMode() constant
#endif
    bool            mResolveFailed{};
    bool            mRendererChannel{};
    bool            mAppHandlers{};

    sym::NewFn*           mNew{};
    sym::CtorFn*          mCtor{};
    sym::AttachSessionFn* mAttachSession{};
    sym::AttachSessionFn* mAttachSessionFull{};
    sym::BrpAcquireFn*    mBrpAcquire{};
    sym::DtorFn*          mDtor{};
    sym::DeleteFn*        mDelete{};
    sym::StorageCtorFn*   mStorageCtor{};
    sym::SvcWorkerCtorFn* mSvcWorkerCtor{};
    sym::InspectorCtorFn* mInspectorCtor{};
    sym::AddHandlerFn*    mAddHandler{};

    sym::UpdateRendererFn*  mUpdateRenderer{};
    sym::SiehCtorFn*        mSiehCtor{};
    sym::SiehDtorFn*        mSiehDtor{}; // Itanium only: by-value SIEH args are caller-destroyed
    sym::CreatePairFn*      mCreatePair{};
    sym::HostBindFn*        mHostBind{};
    sym::SessBindFn*        mSessBind{};
    sym::IoBindFn*          mIoBind{};
    sym::MojoCreatePipeFn*  mMojoCreatePipe{};
    sym::PassThroughCtorFn* mPassThroughCtor{};
    sym::ProxyCtorFn*       mProxyCtor{};
    sym::AttachSendFn*      mAttachSend{};

    sym::GetRenderFrameHostFn* mGetRenderFrameHost{};
    sym::GetRemoteAssocFn*     mGetRemoteAssoc{};
    sym::GetAssocProxyFn*      mGetAssocProxy{};
    sym::MojoMsgCtorFn*        mMojoMsgCtor{};
    sym::MsgAllocFn*           mMsgAlloc{};
    sym::HdrInitFn*            mHdrInit24{};
    sym::SerStringFn*          mSerString{};
    sym::SerRemoteFn*          mSerRemote{};
    sym::SiehCopyFn*           mSiehCopy{};
    sym::SendMsgFn*            mSendMsg{};
    sym::MsgDtorFn*            mMsgDtor{};
    sym::DictDtorFn*           mDictDtor{};

    sym::FromIdFn*                mFromId{};
    sym::IswcShowDevToolsFn*      mIswcShowDevTools{};
    sym::IswcLayoutFn*            mIswcLayout{};
    sym::IswcCloseDevToolsFn*     mIswcCloseDevTools{};
    sym::IswcSetIsDockedFn*       mIswcSetIsDocked{};
    sym::IswcCloseDevToolsOrchFn* mIswcCloseDevToolsOrch{};

    sym::RefCountedMemCtorFn*                                        mRefCountedMemCtor{};
    sym::CallbackRunFn*                                              mCallbackRun{};
    sym::BrotliDecompressFn*                                         mBrotli{};
    std::string                                                      mPakData;
    std::map<std::uint16_t, std::pair<std::uint32_t, std::uint32_t>> mPakIndex;
    std::map<std::string, std::uint16_t>                             mPathToId;

    sym::FromOrCreateFn*      mFromOrCreate{};
    sym::IsolateGetCurrentFn* mIsolateGetCurrent{};

    sym::IsolateGetCurrentContextFn* mGetCurrentContext{};
    sym::HandleScopeCtorFn*          mHandleScopeCtor{};
    sym::HandleScopeDtorFn*          mHandleScopeDtor{};
    sym::DeleteExtensionsFn*         mDeleteExtensions{}; // Linux: inline HandleScope emulation
    std::uint32_t                    mHsNextOff{};
    std::uint32_t                    mHsLimitOff{};
    std::uint32_t                    mHsLevelOff{};
    sym::ContextEnterFn*             mContextEnter{};
    sym::ContextExitFn*              mContextExit{};
    sym::GetCurrentEnvFn*            mGetCurrentEnv{};
    sym::GetMainContextFn*           mGetMainContext{};
    sym::GetEventLoopFn*             mGetEventLoop{};
    std::atomic<void*>               mNodeEnv{nullptr};

    sym::CreateForBrowserFn* mCreateForBrowser{};
    sym::GetForIdFn*         mGetForId{};
    sym::DetachInternalFn*   mDetachInternal{};
    sym::AddAllAgentHostsFn* mAddAllAgentHosts{};
    sym::WcGetOrCreateForFn* mGetOrCreateWcFor{};
    sym::AddObserverFn*      mAddObserver{};
    sym::RemoveObserverFn*   mRemoveObserver{};
    sym::CreateTargetInfoFn* mCreateTargetInfo{};
    void*                    mDefaultTargetFilter{};
#if NDT_ABI_ITANIUM
    sym::ChildSessionCtorFn*      mChildSessionCtor{};
    sym::ChildSessionMapIdxFn*    mChildSessionMapIdx{};
    sym::TargetFilterDefaultFn*   mTargetFilterDefault{};
    sym::TargetFilterMatchTypeFn* mTargetFilterMatchType{};
    sym::TargetHostCreatedFn*     mTargetHostCreated{};
#else
    sym::TargetFilterCreateFn* mTargetFilterCreate{};
    sym::TargetFilterMatchFn*  mTargetFilterMatch{};
#endif

    sym::GetOrCreateForFn*    mGetOrCreateFor{};
    sym::DispatchProtoSendFn* mDispatchProtoSend{};
    sym::AttachClientFn*      mAttachClientCall{};
    bool                      mCdp{};

    sym::GetBrowserContextFn* mGetBrowserContext{};
    sym::CreateParamsFn*      mCreateParams{};
    sym::WcCreateFn*          mWcCreate{};
    sym::GurlCtorFn*          mGurlCtor{};
    sym::LoadUrlParamsFn*     mLoadUrlParams{};
    sym::LoadUrlWithParamsFn* mLoadUrlWithParams{};
    sym::ExecJsForTestsFn*    mExecJs{};
    bool                      mNativeWcPrims{};

    Memory::Address mWebContentsTable{};
    Memory::Address mBrpPoolBase{};
    Memory::Address mFhStubVtable{};
    Memory::Address mFhAcceptWrapper{};
    Memory::Address mCbInfo{};
    Memory::Address mCbName{};
    Memory::Address mNameSessionHost{};
    Memory::Address mNameSession{};
    Memory::Address mNameFrontend{};
    Memory::Address mNameFrontendHost{};

    std::string mCompatScript;
    bool        mCompatLoaded{};

    struct RemoteServerState;
    std::unique_ptr<RemoteServerState> mRemoteServer;
    bool                               mRemoteServerWanted{};

    struct Injected {
        char* ah{};
        void* session{};
        bool  isChild{};
        void* boundAgent{};
    };
    std::vector<Injected> mInjected;

    std::vector<std::unique_ptr<HostChannel>> mHostChannels;
    std::vector<std::unique_ptr<CdpClient>>   mCdpClients;

    using UvLoopFn       = void*();
    using UvSizeFn       = std::size_t(int);
    using UvTimerCb      = void(void*);
    using UvTimerInitFn  = int(void*, void*);
    using UvTimerStartFn = int(void*, UvTimerCb*, std::uint64_t, std::uint64_t);
    using UvTimerStopFn  = int(void*);
    using UvCloseCb      = void(void*);
    using UvCloseFn      = void(void*, UvCloseCb*);
    using UvIsClosingFn  = int(const void*);

    UvLoopFn*       mUvDefaultLoop{};
    UvSizeFn*       mUvHandleSize{};
    UvTimerInitFn*  mUvTimerInit{};
    UvTimerStartFn* mUvTimerStart{};
    UvTimerStopFn*  mUvTimerStop{};
    UvCloseFn*      mUvClose{};
    UvIsClosingFn*  mUvIsClosing{};
    std::size_t     mUvTimerBytes{256};
    void*           mBrowserUvLoop{};

    // Hooks and patches are declared last so C++ reverse destruction removes all hooks
    // before any state containers or libuv/Mojo fields are torn down.
    Memory::Hook::InlineHandle<sym::AttachClientFn>          mHook;
    Memory::Hook::InlineHandle<sym::AttachToAgentFn>         mAttachHook;
    Memory::Hook::InlineHandle<sym::ForceDetachAllFn>        mDrainHook;
    Memory::Hook::InlineHandle<sym::ForceDetachAllFn>        mDrainVirtualHook;
    Memory::Hook::InlineHandle<sym::SetRendererInternalFn>   mSetRendererHook;
    Memory::Hook::InlineHandle<sym::FhImplDispatchFn>        mFhImplDispatchHook;
    Memory::Hook::InlineHandle<sym::DebuggerDetachFn>        mDetachHook;
    Memory::PatchHandle                                      mAutoAttachPatch;
    Memory::Hook::InlineHandle<sym::ReadyToCommitFn>         mReadyToCommitHook;
    Memory::Hook::InlineHandle<sym::IswcCloseDevToolsOrchFn> mCloseDevToolsHook;
    Memory::Hook::InlineHandle<sym::BundledStartDataReqFn>   mBundledHook;
    Memory::Hook::InlineHandle<sym::PreHandleKeyboardFn>     mF12Hook;
    Memory::Hook::InlineHandle<sym::ContextEnterFn>          mCtxEnterHook;
    Memory::Hook::InlineHandle<sym::AddAllAgentHostsFn>      mAddAllHostsHook;
    Memory::Hook::InlineHandle<sym::AddObserverFn>           mAddObserverHook;
    Memory::Hook::InlineHandle<sym::TargetGetTargetsFn>      mGetTargetsHook;
    Memory::Hook::InlineHandle<sym::TargetSetDiscoverFn>     mSetDiscoverHook;
    Memory::Hook::InlineHandle<sym::TargetSessionDetachFn>   mTargetSessDetachHook;
    Memory::Hook::InlineHandle<sym::TargetSessionDtorFn>     mTargetSessDtorHook;
#if NDT_ABI_ITANIUM
    Memory::Hook::InlineHandle<sym::CreateChildSessionFn> mChildSessionHook;
#else
    Memory::Hook::InlineHandle<sym::InnerAttachClientFn> mInnerAttachHook;
#endif
};

} // namespace ndt
