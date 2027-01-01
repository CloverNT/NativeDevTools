#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>

#include <CloverNT/API/Memory/Memory.hpp>


#if defined(CloverNT_SYSTEM_LINUX) || defined(CloverNT_SYSTEM_MACOS)
    #define NDT_ABI_ITANIUM 1
#else
    #define NDT_ABI_ITANIUM 0
#endif

#if NDT_ABI_ITANIUM && defined(CloverNT_ARCH_ARM64)
    #define NDT_ABI_ARM64_ITANIUM 1
#else
    #define NDT_ABI_ARM64_ITANIUM 0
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
#elif defined(CloverNT_SYSTEM_MACOS) && defined(CloverNT_ARCH_X64)
    #include "symbols/Darwin.x64.h"
#elif defined(CloverNT_SYSTEM_MACOS) && defined(CloverNT_ARCH_ARM64)
    #include "symbols/Darwin.arm64.h"
#else
    #error "NativeDevTools: unsupported platform (supported: Windows x64/ARM64, Linux x64, macOS x64/ARM64)"
#endif

#ifndef NDT_SESSION_MODE_VIRTUAL
    #define NDT_SESSION_MODE_VIRTUAL 0
#endif
#ifndef NDT_CHROMIUM_ALT_STRING_LAYOUT
    #define NDT_CHROMIUM_ALT_STRING_LAYOUT 0
#endif

namespace ndt::sym {

// Indirect-return wrappers for AAPCS64 (X8 return slot: non-trivial dtor or >16B composite).
struct RawUptr {
    void* ptr{};
    ~RawUptr() {}
};

struct DispatchResp {
    alignas(8) std::uint8_t bytes[32]{};
};

struct RawStr24 {
    alignas(8) std::uint8_t bytes[24]{};
};

struct RawGurl {
    alignas(8) std::uint8_t bytes[0x78]{};
};

struct RawOriginOpt {
    alignas(8) std::uint8_t bytes[0x58]{};
};

// Non-owning 24B std::string / std::u16string buffer matching QQNT's Chromium libc++ layout.
// Caller must keep the backing std::string / std::u16string alive across the call.
struct ChromiumStringBuf {
    alignas(8) std::uint8_t bytes[24]{};

    explicit ChromiumStringBuf(const std::string& s) noexcept {
        const std::size_t n = s.size();
#if NDT_CHROMIUM_ALT_STRING_LAYOUT
        if (n <= 22) {
            if (n)
                std::memcpy(bytes, s.data(), n);
            bytes[23] = static_cast<std::uint8_t>(n);
        } else {
            const char*         data = s.c_str();
            const std::uint64_t size = n;
            const std::uint64_t cap  = (static_cast<std::uint64_t>(n) + 1u) | (std::uint64_t{1} << 63);
            std::memcpy(bytes, &data, 8);
            std::memcpy(bytes + 8, &size, 8);
            std::memcpy(bytes + 16, &cap, 8);
        }
#else
        if (n <= 22) {
            bytes[0] = static_cast<std::uint8_t>(n << 1);
            if (n)
                std::memcpy(bytes + 1, s.data(), n);
        } else {
            const std::uint64_t cap  = ((static_cast<std::uint64_t>(n) + 16u) & ~std::uint64_t{1}) | 1u;
            const std::uint64_t size = n;
            const char*         data = s.c_str();
            std::memcpy(bytes, &cap, 8);
            std::memcpy(bytes + 8, &size, 8);
            std::memcpy(bytes + 16, &data, 8);
        }
#endif
    }
    ChromiumStringBuf(const ChromiumStringBuf&)            = delete;
    ChromiumStringBuf& operator=(const ChromiumStringBuf&) = delete;
};

struct ChromiumU16StringBuf {
    alignas(8) std::uint8_t bytes[24]{};

    explicit ChromiumU16StringBuf(const std::u16string& s) noexcept {
        const std::size_t n = s.size();
#if NDT_CHROMIUM_ALT_STRING_LAYOUT
        if (n <= 10) {
            if (n)
                std::memcpy(bytes, s.data(), n * sizeof(char16_t));
            bytes[23] = static_cast<std::uint8_t>(n);
        } else {
            const char16_t*     data = s.c_str();
            const std::uint64_t size = n;
            const std::uint64_t cap  = (static_cast<std::uint64_t>(n) + 1u) | (std::uint64_t{1} << 63);
            std::memcpy(bytes, &data, 8);
            std::memcpy(bytes + 8, &size, 8);
            std::memcpy(bytes + 16, &cap, 8);
        }
#else
        if (n <= 10) {
            bytes[0] = static_cast<std::uint8_t>(n << 1);
            if (n)
                std::memcpy(bytes + 2, s.data(), n * sizeof(char16_t));
        } else {
            const std::uint64_t cap  = ((static_cast<std::uint64_t>(n) + 16u) & ~std::uint64_t{1}) | 1u;
            const std::uint64_t size = n;
            const char16_t*     data = s.c_str();
            std::memcpy(bytes, &cap, 8);
            std::memcpy(bytes + 8, &size, 8);
            std::memcpy(bytes + 16, &data, 8);
        }
#endif
    }
    ChromiumU16StringBuf(const ChromiumU16StringBuf&)            = delete;
    ChromiumU16StringBuf& operator=(const ChromiumU16StringBuf&) = delete;
};

static_assert(sizeof(ChromiumStringBuf) == 24);
static_assert(sizeof(ChromiumU16StringBuf) == 24);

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
#if NDT_ABI_ARM64_ITANIUM
using WcCreateFn          = RawUptr(void*);                     // (&CreateParams) -> unique_ptr<WC> in X8
#else
using WcCreateFn          = void(void*, void*);                 // (&out unique_ptr<WC>, &CreateParams)
#endif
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
#if NDT_ABI_ARM64_ITANIUM
using CreateTargetInfoFn      = RawUptr(void*);          // CreateTargetInfo(agent_host) -> unique_ptr in X8
#else
using CreateTargetInfoFn      = void*(void*, void*);     // CreateTargetInfo(&out_uptr, agent_host)
#endif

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
#if NDT_ABI_ARM64_ITANIUM
using TargetGetTargetsFn         = DispatchResp(void*, void**, void**);
using TargetSetDiscoverFn        = DispatchResp(void*, char, void**);
using TargetFilterDefaultFn      = RawUptr();
#else
using TargetGetTargetsFn         = void*(void*, void*, void**, void**);
using TargetSetDiscoverFn        = void*(void*, void*, char, void**);
using TargetFilterDefaultFn      = void*(void**);
#endif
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
