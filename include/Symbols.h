#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include <CloverNT/API/Memory/Memory.hpp>


#if defined(CloverNT_SYSTEM_LINUX)
    #define NDT_ABI_ITANIUM 1
#else
    #define NDT_ABI_ITANIUM 0
#endif

namespace ndt::sym {

using CloverNT::Memory::SignatureView;
using namespace CloverNT::Memory::literals;

enum class Ref : std::uint8_t {
    Rel32,
    Bl,
    Adrp,
};

struct RelRef {
    SignatureView sig;
    std::size_t   rel;
    Ref           kind = Ref::Rel32;
    std::size_t   rel2 = 0;
};

enum class Imm : std::uint8_t {
    Disp32,
    LdrImm,
};

struct ImmRef {
    SignatureView sig;
    std::size_t   rel;
    Imm           kind = Imm::Disp32;
};

struct BytePatch {
    SignatureView               sig;
    std::size_t                 rel;
    std::size_t                 len;
    std::array<std::uint8_t, 4> bug;
    std::array<std::uint8_t, 4> fix;
};

struct SpanArg {
    const void* data;
    std::size_t size;
};

struct TwoWords {
    void* a;
    void* b;
};

} // namespace ndt::sym

#if defined(CloverNT_SYSTEM_WINDOWS) && defined(CloverNT_ARCH_X64)
    #include "symbols/Windows.x64.h"
#elif defined(CloverNT_SYSTEM_WINDOWS) && defined(CloverNT_ARCH_ARM64)
    #include "symbols/Windows.arm64.h"
#elif defined(CloverNT_SYSTEM_LINUX) && defined(CloverNT_ARCH_X64)
    #include "symbols/Linux.x64.h"
#else
    #error "NativeDevTools: unsupported platform (supported: Windows x64, Windows ARM64, Linux x64)"
#endif

namespace ndt::sym {

using NewFn                 = void*(std::uint64_t);
using CtorFn                = void(void*, void*, std::uint32_t); // DevToolsSession::ctor(session, client, mode)
using AttachSessionFn       = char(void*, void*);                // (agent_host, session)
using BrpAcquireFn          = void(void*);
using DtorFn                = void(void*, int);            // session deleting dtor (MSVC: flags; Itanium D0 ignores it)
using DeleteFn              = void(void*, std::uint64_t);  // operator delete(ptr, size)
using StorageCtorFn         = void(void*, void*, void*);   // StorageHandler::ctor(this, agentHost, session client_)
using SvcWorkerCtorFn       = void(void*);                 // ServiceWorkerHandler::ctor(this)
using InspectorCtorFn       = void(void*);                 // InspectorHandler::ctor(this)
using AddHandlerFn          = void(void*, void**);         // DevToolsSession::AddHandler(session, &handlerSlot)
using AttachClientFn        = std::uint64_t(void*, void*); // (agent_host, client)
using UpdateRendererFn      = std::uint64_t(void*, char);  // RFDAH::UpdateRendererChannel(this, should_connect)
using AttachToAgentFn       = void(void*, void*, char);    // DevToolsSession::AttachToAgent(session, agent, force_io)
using SetRendererInternalFn = void(void*, void*, int, void*, int); // (channel, agent, process_id, rfh, force_io)
using ForceDetachAllFn      = void*(void*, void*);  // ForceDetachAllSessions[Impl](agent_host[, out]) -> passthrough
using DebuggerDetachFn      = std::uint64_t(void*); // api::Debugger::Detach(dbg)
using SiehCtorFn            = void(void**);         // ScopedInterfaceEndpointHandle default ctor(*slot)
using SiehDtorFn            = void(void**);         // ScopedInterfaceEndpointHandle dtor(*slot)
using CreatePairFn          = void(void**, void**); // fill two SIEH holders as peers
using HostBindFn = void(void*, void*, void*, void*, SpanArg, void*, std::uint32_t, const void*, void*, void*);
// (&ec, &sieh, stub, &validator, sync_method_ordinals span, taskrunner, version, name, cbInfo, cbName)
using SessBindFn = void(void*, void*, std::uint32_t, void*, void*, const void*, void*, void*);
// (&state16{ec,version}, &sieh, version, &validator, taskrunner, name, cbInfo, cbName)
using IoBindFn          = void(void*, void*, void*);                           // (io_base, &remote_state16, taskrunner)
using MojoCreatePipeFn  = std::int32_t(void*, std::uint64_t*, std::uint64_t*); // ipcz MojoHandle = 8-byte pointer
using PassThroughCtorFn = void(void*);
using ProxyCtorFn       = void(void*, void*); // (self16, endpoint_client)
using AttachSendFn      = void(void*, void*, void*, void*, void*, void*, char, char, void*, char);
// (agent, &hostPending16, &sessPending8, &ioHolder, &statePtr, &scriptStr,
//  usesBinary, isTrusted, &sessIdStr, waitForDebugger)
using GetRemoteAssocFn        = void*(void*);              // GetRemoteAssociatedInterfaces(rfh) -> provider
using ReadyToCommitFn         = void(void*, char);         // NavigationRequest::ReadyToCommitNavigation(navReq, b)
using GetRenderFrameHostFn    = void*(void*);              // NavigationRequest::GetRenderFrameHost(navReq)
using GetAssocProxyFn         = void(void*, void*, void*); // GetAssociatedInterface(proxy, &name, &receiver_sieh)
using MojoMsgCtorFn           = void(void*, std::uint32_t, int, std::uint64_t); // (msg, ordinal, flags, size hint)
using MsgAllocFn              = std::uint64_t(void*, std::uint64_t);            // (msg+8, size)
using HdrInitFn               = void(void*);                                    // (payload) write struct header
using SerStringFn             = void(void*, void*);                             // (std::string*, &state{msg,pos})
using SerRemoteFn             = void(void*, std::uint32_t, void*, void*);       // (sieh_copy, version, msg, out)
using SiehCopyFn              = void(void*, void*);                             // (dest, src)
using SendMsgFn               = void(void*, void*);                             // (endpoint_client, msg)
using MsgDtorFn               = void(void*);                                    // (msg)
using DictDtorFn              = void(void*);                                    // base::Value::Dict::~Dict(dict)
using FhImplDispatchFn        = void(void*, void*);    // DevToolsFrontendHostImpl::DispatchEmbedderMessage(this, &dict)
using FromIdFn                = void*(void*, int);     // (table, id) -> api::WebContents* (null if absent)
using IswcShowDevToolsFn      = void(void*, int);      // (view, activate)
using IswcLayoutFn            = void(void*);           // (view) relayout
using IswcCloseDevToolsFn     = void(void*);           // (view)
using IswcSetIsDockedFn       = void(void*, int, int); // (view, docked, activate)
using IswcCloseDevToolsOrchFn = void(void*);           // (iswc) orchestration
using BundledStartDataReqFn   = void(void*,
                                     void*,
                                     void*); // (self, &path std::string, GotDataCallback; see kCallbackByValue)
using RefCountedMemCtorFn     = void(void*, SpanArg); // RefCountedStaticMemory(obj, base::span<const uint8_t>)
using CallbackRunFn           = void(void*, void*);   // (&callback, bytes) — callee releases bytes
// BrotliDecoderDecompress: (encoded_size, encoded_buffer, in/out decoded_size, decoded_buffer)
using BrotliDecompressFn  = int(std::size_t, const unsigned char*, std::size_t*, unsigned char*);
using IsolateGetCurrentFn = void*();                            // v8::Isolate::GetCurrent
using PreHandleKeyboardFn = std::uint64_t(void*, void*, void*); // (api_wc delegate, content_wc, &event)
using DispatchProtoSendFn = void(void*, void*, SpanArg);        // DevToolsAgentHostImpl::DispatchProtocolMessage
using GetBrowserContextFn = void*(void*);                       // (wc) -> content::BrowserContext*
using CreateParamsFn      = void(void*, void*, void*);          // (cp, ctx, &base::Location)
using WcCreateFn          = void(void*, void*);                 // (&out unique_ptr<WC>, &CreateParams)
using GurlCtorFn          = void(void*, SpanArg);               // GURL::GURL(gurl, std::string_view)
using LoadUrlParamsFn     = void(void*, void*);                 // (lp, &GURL)
using ExecJsForTestsFn    = void(void*, void*, void*, int);     // (rfh, &u16js, JavaScriptResultCallback, world_id)
using HandleScopeCtorFn   = void(void*, void*);                 // (hsBuf>=24B, isolate)
using HandleScopeDtorFn   = void(void*);
using ContextEnterFn      = void(void*); // this = context Local value
using ContextExitFn       = void(void*);
using GetCurrentEnvFn     = void*(void*);       // node::GetCurrentEnvironment(Local<Context>) -> Environment*
using GetEventLoopFn      = void*(void*);       // node::GetCurrentEventLoop(v8::Isolate*) -> uv_loop_t*
using DeleteExtensionsFn  = void(void*, void*); // v8::HandleScope::DeleteExtensions(scope, isolate)

using DetachInternalFn        = void(void*, void*);      // DevToolsAgentHostImpl::DetachInternal(host, session)
using ClientAgentHostClosedFn = void(void*, void*);      // DevToolsAgentHostClient::AgentHostClosed(client, host)
using HandlerSetRendererFn    = void(void*, int, void*); // DevToolsDomainHandler::SetRenderer(this, process_id, rfh)
using AddAllAgentHostsFn      = void(void*);             // RFDAH::AddAllAgentHosts(&DevToolsAgentHost::List)
using WcGetOrCreateForFn      = void*(void*);            // WCDAH::GetOrCreateFor(content::WebContents*)
using AddObserverFn           = void(void*);             // DevToolsAgentHost::AddObserver(observer)
using RemoveObserverFn        = void(void*);             // DevToolsAgentHost::RemoveObserver(observer)
using TargetSessionDetachFn   = void(void*, char);       // TargetHandler::Session::Detach(session, host_closed)
using TargetSessionDtorFn     = void(void*);             // TargetHandler::Session::~Session(session)
using CreateTargetInfoFn      = void*(void*, void*);     // CreateTargetInfo(&out_uptr, agent_host)

inline constexpr std::size_t kAhIsAttachedVtOff     = 0x18;
inline constexpr std::size_t kAhGetIdVtOff          = 0x30;
inline constexpr std::size_t kAhGetParentIdVtOff    = 0x38;
inline constexpr std::size_t kAhGetWebContentsVtOff = 0x60;
inline constexpr std::size_t kAhGetTypeVtOff        = 0x80;
inline constexpr std::size_t kAhGetTitleVtOff       = 0x88;
inline constexpr std::size_t kAhGetDescriptionVtOff = 0x90;
inline constexpr std::size_t kAhGetUrlVtOff         = 0x98;
inline constexpr std::size_t kAhGetFaviconUrlVtOff  = 0xA0;
inline constexpr std::size_t kAhGetFrontendUrlVtOff = 0xA8;
inline constexpr std::size_t kAhActivateVtOff       = 0xB0;
inline constexpr std::size_t kAhReloadVtOff         = 0xB8;
inline constexpr std::size_t kAhCloseVtOff          = 0xC0;
inline constexpr std::size_t kAhAttachSessionVtOff  = kAgentHostDeleteDtorVtOff + 0x40;
inline constexpr std::size_t kAhDetachSessionVtOff  = kAgentHostDeleteDtorVtOff + 0x48;
inline constexpr std::size_t kAhUpdateRendererVtOff = kAgentHostDeleteDtorVtOff + 0x50;

inline constexpr std::size_t kTargetSessionHostOff = 0x10;
inline constexpr std::size_t kChannelAgentPtrOff   = 0x90;  // DevToolsRendererChannel::agent_ptr_ (worker remote)
inline constexpr std::size_t kChannelProcessIdOff  = 0xB0;  // DevToolsRendererChannel::child_process_id_
inline constexpr std::size_t kChannelFrameHostOff  = 0xB8;  // DevToolsRendererChannel::frame_host_
inline constexpr std::size_t kChannelForceIoOff    = 0xE0;  // DevToolsRendererChannel::force_using_io_
inline constexpr std::size_t kSessionHandlersOff   = 0xD8;  // DevToolsSession::handlers_ {begin, end, cap}
inline constexpr std::size_t kSessionIdOff         = 0x30;  // DevToolsSession::session_id_ (std::string, 48)
inline constexpr std::size_t kScriptToEvalOff      = 0x138; // DevToolsSession::script_to_evaluate_on_load_ (312)
inline constexpr std::size_t kChildSessionsMapOff  = 0x150; // DevToolsSession::child_sessions_ (336)
inline constexpr std::size_t kSessionThrottleOff   = 0x168; // DevToolsSession::resume_callback_ (360)
inline constexpr std::size_t kIoProxyOff           = kIoBaseOff + 0x28;

#if NDT_ABI_ITANIUM
inline constexpr std::size_t kClientAgentHostClosedVtOff = 0x18;
inline constexpr std::size_t kHandlerSetRendererVtOff    = 0x10;
inline constexpr std::size_t kAhObserverVtableSlots      = 9;
inline constexpr std::size_t kTargetHandlerObserverOff   = 0x30;
inline constexpr std::size_t kTargetHandlerAccessModeOff = 0x50;
inline constexpr std::size_t kTargetHandlerFilterOff     = 0xE0;

using FromOrCreateFn             = TwoWords(void*, void*); // gin::Handle<WebContents>{wrapper, raw_ptr} in RAX:RDX
using GetOrCreateForFn           = void*(void*);           // scoped_refptr<DevToolsAgentHost> in RAX
using CreateForBrowserFn         = void*(void*, void*);    // (tethering, &socket_cb) -> DevToolsAgentHost* (+1 ref)
using GetForIdFn                 = void*(const void*);     // (&id_str) -> DevToolsAgentHost* (+1 ref)
using CreateChildSessionFn       = void*(void*, const void*, void*, void*, std::uint32_t, void*);
using ChildSessionCtorFn         = void(void*, void*, const void*, void*, std::uint32_t);
using ChildSessionMapIdxFn       = void**(void*, const void*);
using TargetGetTargetsFn         = void*(void*, void*, void**, void**);
using TargetSetDiscoverFn        = void*(void*, void*, char, void**);
using TargetFilterDefaultFn      = void*(void**);
using TargetFilterMatchTypeFn    = char(void*, const char*, std::size_t);
using TargetHostCreatedFn        = void(void*, void*);
using LoadUrlWithParamsFn        = TwoWords(void*, void*); // (navctrl, &LoadURLParams) -> WeakPtr in RAX:RDX
using IsolateGetCurrentContextFn = void*(void*);           // (isolate) -> Local<Context> in RAX
using GetMainContextFn           = void*(void*);           // (Environment*) -> Local<Context> in RAX
#else
inline constexpr std::size_t kClientAgentHostClosedVtOff = 0x10;
inline constexpr std::size_t kHandlerSetRendererVtOff    = 0x08;
inline constexpr std::size_t kAhObserverVtableSlots      = 8;
inline constexpr std::size_t kTargetHandlerObserverOff   = 0x08;
inline constexpr std::size_t kTargetHandlerAccessModeOff = 0x28;
inline constexpr std::size_t kTargetHandlerFilterOff     = 0xC0;

using FromOrCreateFn             = void(void*, void*, void*);  // (&gin::Handle sret 16B, isolate, wc)
using GetOrCreateForFn           = void(void*, void*);         // (&scoped_refptr out, content::WebContents*)
using CreateForBrowserFn         = void*(void*, void*, void*); // (&scoped_refptr out, tethering, &socket_cb)
using GetForIdFn                 = void*(void*, const void*);  // (&scoped_refptr out, &id_str)
using InnerAttachClientFn        = char(void*, void**);        // (agent_host, &unique_ptr<DevToolsSession>)
using TargetGetTargetsFn         = void*(void*, void*, void**, void**);
using TargetSetDiscoverFn        = void*(void*, void*, char, void**);
using TargetFilterCreateFn       = void*(void**, void**);
using TargetFilterMatchFn        = char(void*, void*);
using LoadUrlWithParamsFn        = void(void*, void*, void*); // (navctrl, &out WeakPtr sret, &LoadURLParams)
using IsolateGetCurrentContextFn = void(void*, void*);        // (isolate, &out Local<Context> sret)
using GetMainContextFn           = void(void*, void*);        // (&out Local<Context> sret, Environment*)
#endif

} // namespace ndt::sym
