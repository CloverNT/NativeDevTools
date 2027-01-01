#pragma once

namespace ndt::sym {

inline constexpr const char* kModule       = "QQNT";
inline constexpr const char* kTextSection  = "__TEXT,__text";
inline constexpr const char* kRdataSection = "__TEXT,__cstring";

#define NDT_HOOK_ATTACH_TO_AGENT_CALL 0
#define NDT_HOOK_FORCE_DETACH_ALL_SESSIONS 0
#define NDT_HOOK_FH_IMPL_DISPATCH 0
#define NDT_CALLBACK_BY_VALUE 1
#define NDT_SESSION_MODE_FROM_ANCHOR 0
#define NDT_SESSION_MODE_VIRTUAL 1
#define NDT_HAS_SIEH_DTOR 1
#define NDT_CHROMIUM_ALT_STRING_LAYOUT 0

// DevToolsAgentHostImpl::AttachClient
inline constexpr SignatureView kAttachClient =
        "55 48 89 E5 41 57 41 56 53 50 48 89 F3 48 8B 47 40 48 8B 4F 48 48 89 CE"_sigv;
// operator new(size)
inline constexpr SignatureView kOperatorNew =
        "55 48 89 E5 41 57 41 56 53 50 49 89 FE 4C 8B 3D ?? ?? ?? ?? 31 F6 41 FF 17"_sigv;
// DevToolsSession::DevToolsSession(client, mode)
inline constexpr SignatureView kSessionCtor =
        "55 48 89 E5 41 57 41 56 41 54 53 41 89 D6 49 89 F7 48 89 FB 4C 8D 67 08"_sigv;
// WebContentsDevToolsAgentHost::AttachSession
inline constexpr SignatureView kAttachSession =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 83 EC 28 48 89 F3 49 89 FE 4C 8D BF 88 01 00 00"_sigv;
// RenderFrameDevToolsAgentHost::AttachSession
inline constexpr SignatureView kAttachSessionFull =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 81 EC A8 00 00 00 49 89 F6 48 89 FB 4C 8B BF C8 01 00 00"_sigv;
// DevToolsSession D0 (deleting dtor)
inline constexpr SignatureView kSessionDtor =
        "55 48 89 E5 53 50 48 89 FB E8 ?? ?? ?? ?? BE C0 01 00 00 48 89 DF 48 83 C4 08 5B 5D E9 ?? ?? ?? ?? "
        "66 66 66 66 66 66 2E 0F 1F 84 00 00 00 00 00 55 48 89 E5 41 57 41 56 41 55 41 54 53 50"_sigv;
// sized operator delete(ptr, size)
inline constexpr RelRef kOperatorDelete = {
        "55 48 89 E5 53 50 48 89 FB E8 ?? ?? ?? ?? BE C0 01 00 00 48 89 DF 48 83 C4 08 5B 5D E9 ?? ?? ?? ?? "
        "66 66 66 66 66 66 2E 0F 1F 84 00 00 00 00 00 55 48 89 E5 41 57 41 56 41 55 41 54 53 50"_sigv,
        29};
// DevToolsAgentHostImpl::ForceDetachAllSessionsImpl
inline constexpr SignatureView kForceDetachAll =
        "55 48 89 E5 41 56 53 48 89 FB 48 85 FF 74 ?? 48 8D 7B 08 E8 ?? ?? ?? ??"_sigv;
// electron::api::Debugger::Detach
inline constexpr SignatureView kDebuggerDetach =
        "55 48 89 E5 53 50 48 89 FB 48 8B 7F 40 48 85 FF 74 ?? 48 8D 73 10 48 8B 07"_sigv;
// DevToolsSession::AddHandler
inline constexpr SignatureView kAddHandler =
        "55 48 89 E5 41 56 53 48 89 F3 49 89 FE 48 8B 3E 49 8B B6 F0 00 00 00 48 8B 07"_sigv;
// StorageHandler::ctor
inline constexpr RelRef kStorageCtorCall = {
        "49 89 C5 48 89 C7 48 89 DE 4C 89 FA E8 ?? ?? ?? ?? 4C 8D BD 48 FF FF FF"_sigv,
        13};
// ServiceWorkerHandler::ctor
inline constexpr RelRef kSvcWorkerCtorCall = {
        "BF 70 00 00 00 E8 ?? ?? ?? ?? 49 89 C5 48 89 C7 E8 ?? ?? ?? ?? 4C 8D BD 48 FF FF FF"_sigv,
        17};
// InspectorHandler::ctor
inline constexpr RelRef kInspectorCtorCall = {
        "BF 48 00 00 00 E8 ?? ?? ?? ?? 49 89 C7 48 89 C7 E8 ?? ?? ?? ?? 4C 8D A5 48 FF FF FF 4D 89 3C 24 "
        "4C 89 F7 4C 89 E6 E8 ?? ?? ?? ?? 49 8B 3C 24 49 C7 04 24 00 00 00 00 48 85 FF 74 ?? 48 8B 07 FF "
        "50 08 4C 8D 7B 58"_sigv,
        17};

// RFDAH::UpdateRendererChannel
inline constexpr SignatureView kUpdateRenderer =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 81 EC 88 00 00 00 41 89 F6 48 89 FB 66 C7 87 EA 01 00 "
        "00 00 00"_sigv;
// DevToolsRendererChannel::SetRendererInternal(agent, process_id, rfh, force_using_io)
inline constexpr SignatureView kSetRendererInternal =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 83 EC 28 45 89 C7 49 89 CC 41 89 D5"_sigv;
// ScopedInterfaceEndpointHandle default ctor
inline constexpr SignatureView kSiehCtor =
        "55 48 89 E5 53 50 48 89 FB BF A8 00 00 00 E8 ?? ?? ?? ?? 0F 57 C0 0F 11 80 90 00 00 00"_sigv;
// ScopedInterfaceEndpointHandle dtor
inline constexpr SignatureView kSiehDtor =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 83 EC 28 48 89 F9 4C 8B 37 C6 45 B0 00"_sigv;
// SIEH::CreatePairPendingAssociation
inline constexpr SignatureView kCreatePair =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 83 EC 48 49 89 F6 49 89 FC BF A8 00 00 00"_sigv;
// AssociatedReceiverBase::BindImpl
inline constexpr SignatureView kHostBind =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 83 EC 58 4C 89 4D B8 4C 89 45 C0 49 89 CF"_sigv;
// AssociatedInterfacePtrStateBase::Bind
inline constexpr SignatureView kSessBind =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 83 EC 48 4C 89 4D C8 49 89 CC"_sigv;
// InterfacePtrStateBase::Bind
inline constexpr SignatureView kIoBind =
        "55 48 89 E5 41 57 41 56 41 54 53 49 89 D6 49 89 F7 48 89 FB 4C 8D 67 10"_sigv;
// MojoCreateMessagePipe
inline constexpr SignatureView kMojoCreatePipe =
        "83 3D ?? ?? ?? ?? 29 72 ?? 48 8B 05 ?? ?? ?? ?? FF E0 55 48 89 E5 E8 ?? ?? ?? ??"_sigv;
// mojo::internal::PassThroughFilter ctor
inline constexpr SignatureView kPassThroughCtor =
        "55 48 89 E5 48 8D 05 ?? ?? ?? ?? 48 89 07 5D C3 55 48 89 E5 48 8D 05 ?? ?? ?? ?? 48 89 07 48 89 "
        "77 08"_sigv;
// DevToolsSession::Proxy ctor
inline constexpr SignatureView kProxyCtor =
        "55 48 89 E5 48 8D 05 ?? ?? ?? ?? 48 89 07 48 89 77 08 5D C3 66 66 66 2E 0F 1F 84 00 00 00 00 00 "
        "55 48 89 E5 41 57 41 56 41 54 53 48 83 EC 30"_sigv;
// DevToolsAgent::Proxy::AttachDevToolsSession
inline constexpr SignatureView kAttachSend =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 81 EC C8 00 00 00 4C 89 4D D0 4C 89 45 A8"_sigv;

// NavigationRequest::ReadyToCommitNavigation
inline constexpr SignatureView kReadyToCommit =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 81 EC E8 02 00 00 41 89 F7 48 89 FB"_sigv;
// NavigationRequest::GetRenderFrameHost
inline constexpr SignatureView kGetRenderFrameHost =
        "55 48 89 E5 53 50 48 89 FB 80 7F 70 00 75 ?? 83 BB C8 00 00 00 04 7E ??"_sigv;
// RenderFrameHostImpl::GetRemoteAssociatedInterfaces
inline constexpr SignatureView kGetRemoteAssoc =
        "48 8B 87 60 0B 00 00 48 85 C0 74 ?? C3 55 48 89 E5 41 57 41 56 41 54 53"_sigv;
// AssociatedInterfaceProvider_Proxy::GetAssociatedInterface
inline constexpr RelRef kGetAssocProxyCall = {
        "E8 ?? ?? ?? ?? 4C 89 E7 48 89 DE 4C 89 F2 E8 ?? ?? ?? ?? 4C 89 F7 E8 ?? ?? ?? ?? 4C 89 FF"_sigv,
        15};
// mojo::Message::Message
inline constexpr SignatureView kMojoMsgCtor =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 83 EC 78 49 89 CE 89 55 CC 41 89 F4"_sigv;
// Message::AllocPayload
inline constexpr SignatureView kMsgAlloc =
        "55 48 89 E5 41 57 41 56 41 54 53 48 83 EC 10 48 89 F3 48 83 C3 07 48 83 E3 F8"_sigv;
// write mojo struct header {num_bytes=24, version=0}
inline constexpr RelRef kHdrInit24 = {
        "48 89 DF BE D0 0E C3 2C 31 D2 31 C9 E8 ?? ?? ?? ?? 4C 8D BD 48 FF FF FF BE 18 00 00 00 4C 89 FF "
        "E8 ?? ?? ?? ?? 49 89 C6 49 8B 7F 10 48 01 C7 E8 ?? ?? ?? ??"_sigv,
        48};
// mojo Serialize(std::string)
inline constexpr SignatureView kSerString =
        "55 48 89 E5 41 57 41 56 53 48 83 EC 18 48 89 F3 0F 57 C0 0F 29 45 D0 48 C7 45 E0 00 00 00 00"_sigv;
// mojo Serialize(pending_associated_remote)
inline constexpr SignatureView kSerRemote =
        "55 48 89 E5 41 57 41 56 41 54 53 48 83 EC 10 48 89 CB 49 89 D7 41 89 F6"_sigv;
// InterfaceEndpointClient::Send
inline constexpr SignatureView kSendMsg =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 83 EC 18 49 89 F6 49 89 FF 48 89 F7"_sigv;
// ScopedInterfaceEndpointHandle move ctor
inline constexpr SignatureView kSiehCopy =
        "55 48 89 E5 41 56 53 48 89 F3 49 89 FE BF A8 00 00 00 E8 ?? ?? ?? ?? 0F 57 C0"_sigv;
// mojo::Message::~Message
inline constexpr SignatureView kMsgDtor =
        "55 48 89 E5 41 57 41 56 53 50 48 89 FB 48 8B 7F 60 48 B8 00 00 00 00 FC FF FF FF"_sigv;
// base::Value::Dict::~Dict
inline constexpr SignatureView kDictDtor =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 50 4C 8B 27 4D 85 E4 75 ?? 48 83 C4 08 5B 41 5C 41 5D 41 "
        "5E 41 5F 5D C3 48 89 FB 4C 8B 6F 08 4C 89 E7 4D 39 EC 74 ?? 49 83 C5 E0 4C 8D 75 D7 EB ??"_sigv;
// DevToolsFrontendHost stub vtable
inline constexpr RelRef kFhStubVtableRef = {
        "E8 ?? ?? ?? ?? 4C 8D 73 38 4C 89 F7 E8 ?? ?? ?? ?? 48 8D 05 ?? ?? ?? ??"_sigv,
        20};
// stub vtable Accept wrapper
inline constexpr SignatureView kFhAcceptWrapper =
        "55 48 89 E5 48 8B 7F 08 48 85 FF 74 ?? 5D E9 ?? ?? ?? ?? 31 C0 5D C3 66 0F 1F 84 00 00 00 00 00 "
        "55 48 89 E5 41 56 53 48 85 FF"_sigv;
// RenderFrameHostImpl::ExecuteJavaScriptForTests
inline constexpr SignatureView kExecJsForTests =
        "55 48 89 E5 41 57 41 56 41 54 53 48 83 EC 10 89 CB 49 89 F6 49 89 FF 4C 8D 65 D8 49 C7 04 24 00 "
        "00 00 00 48 89 D7 E8 ?? ?? ?? ?? 48 89 04 24 4C 89 FF 4C 89 F6 31 D2"_sigv;

// IDMap<api::WebContents*>::Lookup
inline constexpr SignatureView kFromId =
        "4C 8B 5F 30 4D 85 DB 74 ?? 48 83 7F 40 00 74 ?? 55 48 89 E5 53 48 63 CE 49 8D 5B FF 49 85 DB 74 "
        "?? 49 89 C9 49 39 CB 77 ?? 48 89 C8 31 D2 49 F7 F3 49 89 D1 EB ??"_sigv;
// api::WebContents id->* table
inline constexpr RelRef kWebContentsTableRef = {
        "49 89 FE 8A 05 ?? ?? ?? ?? 84 C0 74 ?? 48 8D 3D ?? ?? ?? ?? 89 DE E8 ?? ?? ?? ??"_sigv,
        16};
// InspectableWebContentsView::ShowDevTools
inline constexpr SignatureView kIswcShowDevTools =
        "55 48 89 E5 41 57 41 56 53 50 80 BF 4C 03 00 00 00 74 ?? 48 83 C4 08 5B"_sigv;
// views::View::LayoutImmediately
inline constexpr SignatureView kIswcLayout =
        "55 48 89 E5 5D E9 ?? ?? ?? ?? 66 0F 1F 44 00 00 55 48 89 E5 41 57 41 56 41 55 41 54 53 50 4C 8B "
        "77 08 4D 85 F6 74 ?? 48 89 FB"_sigv;
// InspectableWebContentsView::CloseDevTools
inline constexpr SignatureView kIswcCloseDevTools =
        "55 48 89 E5 41 57 41 56 53 48 83 EC 18 80 BF 4C 03 00 00 01 0F 85 ?? ?? ?? ??"_sigv;
// InspectableWebContentsView::SetIsDocked
inline constexpr SignatureView kIswcSetIsDocked =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 81 EC 18 02 00 00 89 D3 41 89 F7"_sigv;
// InspectableWebContents::CloseDevTools
inline constexpr SignatureView kIswcCloseDevToolsOrch =
        "55 48 89 E5 53 50 48 89 FB 48 83 BF C0 00 00 00 00 48 8B 87 B8 00 00 00"_sigv;
// api::WebContents::CloseDevTools (inspectable_web_contents_ offset)
inline constexpr ImmRef kApiWcIswcOffAnchor = {
        "55 48 89 E5 53 50 83 BF E4 00 00 00 03 74 ?? 48 89 FB 48 8B BF ?? ?? ?? ??"_sigv,
        21,
        Imm::Disp32};
// api::WebContents::FromOrCreate
inline constexpr SignatureView kFromOrCreate =
        "55 48 89 E5 41 57 41 56 53 48 83 EC 38 49 89 F7 48 89 FB 48 85 F6 74 ??"_sigv;
// api::WebContents::PreHandleKeyboardEvent
inline constexpr SignatureView kPreHandleKeyboard =
        "55 48 89 E5 41 57 41 56 53 48 81 EC 88 00 00 00 49 89 D7 49 89 FE 48 81 C7 28 01 00 00"_sigv;

// DevToolsAgentHost::GetOrCreateFor
inline constexpr SignatureView kGetOrCreateFor =
        "55 48 89 E5 48 81 C7 50 04 00 00 74 ?? 5D E9 ?? ?? ?? ?? 31 C0 5D C3 66 0F 1F 84 00 00 00 00 00"_sigv;
// DevToolsAgentHostImpl::DispatchProtocolMessage(client, span)
inline constexpr SignatureView kDispatchProtoSend =
        "55 48 89 E5 48 8B 47 40 48 8B 7F 48 49 89 F9 49 29 C1 74 ?? 49 C1 F9 04"_sigv;

// WebContentsImpl::GetBrowserContext
inline constexpr SignatureView kGetBrowserContext =
        "55 48 89 E5 48 8B 07 48 8B 40 28 48 8D 0D ?? ?? ?? ?? 48 39 C8 75 ?? 48 81 C7 28 02 00 00 48 8B "
        "07 5D"_sigv;
// WebContents::CreateParams::CreateParams
inline constexpr SignatureView kCreateParams =
        "55 48 89 E5 41 57 41 56 53 48 83 EC 28 48 89 F3 49 89 FE 4C 8D 7D C8 4C 89 FF 48 89 D6 E8 ?? ?? "
        "?? ?? 4C 89 F7 48 89 DE 31 D2"_sigv;
// WebContents::Create
inline constexpr SignatureView kWcCreate =
        "55 48 89 E5 41 57 41 56 53 50 49 89 F6 48 89 FB 8B 76 14 83 FE FE 74 ??"_sigv;
// GURL::GURL(std::string_view)
inline constexpr SignatureView kGurlCtor =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 83 EC 38 49 89 D7 49 89 F4 48 89 FB 0F 57 C0"_sigv;
// LoadURLParams::LoadURLParams(GURL)
inline constexpr SignatureView kLoadUrlParams =
        "55 48 89 E5 41 56 53 48 89 FB E8 ?? ?? ?? ?? 45 31 F6 44 88 73 78 44 88 B3 88 00 00 00"_sigv;
// NavigationControllerImpl::LoadURLWithParams
inline constexpr SignatureView kLoadUrlWithParams =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 83 EC 38 49 89 F6 48 89 FB E8 ?? ?? ?? ?? 49 89 C7 48 "
        "C7 45 B0 33 01 00 00"_sigv;

// BundledDataSource::StartBundledDataRequest
inline constexpr SignatureView kBundledStartDataReq =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 81 EC 58 01 00 00 48 89 F3 48 89 55 D0"_sigv;
// RefCountedStaticMemory(span)
inline constexpr SignatureView kRefCountedMemCtor =
        "55 48 89 E5 41 57 41 56 53 50 48 89 D3 49 89 F7 49 89 FE C7 47 08 00 00 00 00 48 8D 05 ?? ?? ?? "
        "?? 48 89 07 48 B8 00 00 00 00 FC FF FF FF 48 21 F0 48 8D 0D ?? ?? ?? ?? 48 3B 41 08 74 ??"_sigv;
// OnceCallback<void(scoped_refptr<RefCountedMemory>)>::Run
inline constexpr SignatureView kCallbackRun =
        "55 48 89 E5 41 56 53 48 83 EC 10 48 89 F8 48 89 75 E8 48 8B 3F 48 85 FF 74 ?? 48 8D 5D E0 48 89 "
        "3B 48 C7 00 00 00 00 00 4C 8D 75 E8 4C 89 F6 FF 57 08 48 89 DF E8 ?? ?? ?? ?? 49 8B 3E 48 85 FF "
        "74 ?? F0 FF 4F 08 75 ?? 48 8B 07 FF 50 08"_sigv;
// BrotliDecoderDecompress
inline constexpr SignatureView kBrotliDecompress =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 81 EC 58 14 00 00 49 89 CE 48 89 D3"_sigv;

// RawPtrBackupRefImpl::AcquireInternal
inline constexpr SignatureView kBrpAcquire =
        "55 48 89 E5 41 56 53 48 89 F8 48 C1 E8 15 25 FF 1F 00 00 48 8D 0D ?? ?? ?? ??"_sigv;
// BRP pool base global
inline constexpr RelRef kBrpPoolBaseRef = {
        "48 85 C0 0F 84 ?? ?? ?? ?? 48 BB 00 00 00 00 04 00 00 00 48 01 D8 48 89 05 ?? ?? ?? ??"_sigv,
        25};

// AttachSession auto_attacher_ (mov r13, [r14+1A8h] -> [r14+1C0h])
inline constexpr BytePatch kAutoAttachWiring = {
        "44 0F B6 F8 49 8B 06 48 8D 7D C0 4C 89 F6 FF 50 30 4D 8B AE A8 01 00 00 BF F0 02 00 00 E8 ?? ?? "
        "?? ?? 49 89 C4"_sigv,
        20,
        1,
        {0xA8},
        {0xC0}};

inline constexpr const char* kNameDevToolsSessionHost  = "blink.mojom.DevToolsSessionHost";
inline constexpr const char* kNameDevToolsSession      = "blink.mojom.DevToolsSession";
inline constexpr const char* kNameDevToolsFrontend     = "blink.mojom.DevToolsFrontend";
inline constexpr const char* kNameDevToolsFrontendHost = "blink.mojom.DevToolsFrontendHost";

// generic mojo MessageToMethodName_
inline constexpr SignatureView kCbMethodName =
        "55 48 89 E5 48 8B 47 18 F6 40 10 02 48 8D 0D ?? ?? ?? ?? 48 8D 05 ?? ?? ?? ?? 48 0F 44 C1"_sigv;
// SSLConfigClient MessageToMethodInfo_
inline constexpr SignatureView kCbMethodInfo =
        "55 48 89 E5 48 8B 4F 18 31 C0 81 79 0C A5 13 7A 73 48 8D 0D ?? ?? ?? ??"_sigv;

inline constexpr std::size_t   kSessionsVecOff      = 0x28;
inline constexpr std::size_t   kByClientMapOff      = 0x40;
inline constexpr std::size_t   kSessionAgentHostOff = 0xC8;
inline constexpr std::size_t   kRendererChannelOff  = 0x80;
inline constexpr std::size_t   kAgentProxyOff       = 0xA8;
inline constexpr std::uint64_t kSessionSize         = 448;
inline constexpr std::uint64_t kBrpMask             = 0xFFFFFFFC00000000ULL;
inline constexpr std::size_t   kSuspendFlagOff      = 0xF8;

inline constexpr std::size_t kRecvEcOff    = 0x50;
inline constexpr std::size_t kRecvStubOff  = 0x58;
inline constexpr std::size_t kSessEcOff    = 0x78;
inline constexpr std::size_t kSessProxyOff = 0x88;
inline constexpr std::size_t kIoBaseOff    = 0x90;
inline constexpr std::size_t kUseIoOff     = 0xC0;

inline constexpr std::uint64_t kStorageHandlerSize   = 248;
inline constexpr std::uint64_t kSvcWorkerHandlerSize = 112;
inline constexpr std::uint64_t kInspectorHandlerSize = 72;
inline constexpr std::size_t   kSessionClientOff     = 0x20;
inline constexpr std::size_t   kSessionModeVtOff     = 0xF8;

inline constexpr std::size_t kDbgAgentHostOff = 0x40;
inline constexpr std::size_t kDbgClientOff    = 0x10;

inline constexpr std::size_t kProviderProxyOff = 16;
inline constexpr std::size_t kDictElemStride   = 32;
inline constexpr std::size_t kNavReqUrlOff     = 0x90;

inline constexpr std::size_t kKbEventTypeOff = 40;
inline constexpr std::size_t kKbKeyCodeOff   = 0x54;
inline constexpr int         kVkF12          = 0x7B;

inline constexpr std::size_t kCdpClientVtableSlots = 13;   // D1 + D0
inline constexpr std::size_t kFhStubAcceptSlotOff  = 0x18; // D1, D0, PrefersSerializedMessages, Accept

inline constexpr std::size_t kIswcViewOff            = 0xD0;
inline constexpr std::size_t kIswcWebContentsOff     = 0xB0;
inline constexpr std::size_t kIswcManagedDevtoolsOff = 0xB8;
inline constexpr std::size_t kIswcExtDevtoolsOff     = 0xC0;
inline constexpr std::size_t kIswcDelegateOff        = 0x28;
inline constexpr std::size_t kWcSetDelegateVtOff     = 0x20;
inline constexpr std::size_t kViewStrategyBoundsOff  = 0x338;
inline constexpr std::size_t kViewHideContentsOff    = 0x348;

inline constexpr std::size_t kAgentHostRefCountOff     = 0x8;
inline constexpr std::size_t kAgentHostDeleteDtorVtOff = 0xE8;

inline constexpr std::size_t kNavControllerOff      = 0x228;
inline constexpr std::size_t kWcPrimaryMainFrameOff = 0x9B0;

inline constexpr char kV8IsolateGetCurrentExport[]           = "_ZN2v87Isolate10GetCurrentEv";
inline constexpr char kV8IsolateGetCurrentContextExport[]    = "_ZN2v87Isolate17GetCurrentContextEv";
inline constexpr char kV8ContextEnterExport[]                = "_ZN2v87Context5EnterEv";
inline constexpr char kV8ContextExitExport[]                 = "_ZN2v87Context4ExitEv";
inline constexpr char kNodeGetCurrentEnvExport[]             = "_ZN4node21GetCurrentEnvironmentEN2v85LocalINS0_7ContextEEE";
inline constexpr char kNodeGetMainContextExport[]            = "_ZN4node14GetMainContextEPNS_11EnvironmentE";
inline constexpr char kV8EscapableHandleScopeCtorExport[]    = "_ZN2v824EscapableHandleScopeBaseC2EPNS_7IsolateE";
inline constexpr char kV8HandleScopeDeleteExtensionsExport[] = "_ZN2v811HandleScope16DeleteExtensionsEPNS_7IsolateE";

inline constexpr RelRef kCreateForBrowserCall = {
        "4C 8D 6D A8 49 C7 45 00 00 00 00 00 31 FF 4C 89 EE E8 ?? ?? ?? ?? 49 89 C6"_sigv,
        18};
inline constexpr SignatureView kGetForId =
        "55 48 89 E5 41 57 41 56 41 54 53 49 89 FE 8A 05 ?? ?? ?? ?? 84 C0 0F 84 ?? ?? ?? ??"_sigv;
inline constexpr SignatureView kDetachInternal =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 83 EC 28 49 89 F7 48 89 FB 48 8B 06 48 89 F7 FF 50 38"_sigv;
inline constexpr RelRef kAddAllAgentHostsCall = {
        "4C 8D 7D A0 41 0F 29 07 49 C7 47 10 00 00 00 00 4C 89 FF E8 ?? ?? ?? ?? 4D 8B 27"_sigv,
        20};
inline constexpr SignatureView kAddObserver =
        "55 48 89 E5 41 57 41 56 53 48 83 EC 28 48 89 FB 48 8B 07 FF 50 10 84 C0"_sigv;
inline constexpr SignatureView kRemoveObserver =
        "55 48 89 E5 41 56 53 48 89 FB 48 8B 07 FF 50 10 84 C0 75 ?? 8A 05 ?? ?? ?? ??"_sigv;
inline constexpr SignatureView kCreateChildSession =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 81 EC 88 00 00 00 4C 89 4D 98 45 89 C6"_sigv;
inline constexpr RelRef kChildSessionCtorCall = {
        "4C 89 EA 4C 89 65 A0 4C 89 E1 45 89 F0 E8 ?? ?? ?? ?? 45 31 FF 4C 89 7D 88"_sigv,
        14};
inline constexpr RelRef kChildSessionMapIdxCall = {
        "49 BE 00 00 00 00 FC FF FF FF 4C 8B 6D A0 49 8D BD 50 01 00 00 48 8B 75 A8 E8 ?? ?? ?? ??"_sigv,
        26};
inline constexpr SignatureView kTargetSessionDetach =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 83 EC 48 89 75 D4 49 89 FE 48 8B 47 08"_sigv;
inline constexpr SignatureView kTargetSessionDtor =
        "55 48 89 E5 41 57 41 56 41 54 53 48 89 FB 48 8D 05 ?? ?? ?? ?? 48 89 07 48 8B 7F 10"_sigv;
inline constexpr SignatureView kTargetGetTargets =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 83 EC 68 49 89 FD 83 7E 50 00 0F 84 ?? ?? ?? ?? 48 89 "
        "CB"_sigv;
inline constexpr RelRef kTargetFilterDefaultCall = {
        "4C 8D 65 B0 E9 ?? ?? ?? ?? 48 C7 02 00 00 00 00 48 8D 7D D0 E8 ?? ?? ?? ??"_sigv,
        21};
inline constexpr RelRef kTargetFilterMatchTypeCall = {
        "48 8D 45 B1 48 0F 44 F0 48 0F 45 55 B8 4C 89 FF E8 ?? ?? ?? ?? 41 89 C5"_sigv,
        17};
inline constexpr RelRef kCreateTargetInfoCall = {
        "48 8B 45 A8 4C 8B 28 48 8B 33 4C 89 E7 E8 ?? ?? ?? ?? 49 8B 45 08 49 3B 45 10"_sigv,
        14};
inline constexpr SignatureView kTargetSetDiscover =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 83 EC 68 49 89 FD 83 7E 50 00 0F 84 ?? ?? ?? ?? 41 89 "
        "D7"_sigv;
inline constexpr RelRef kTargetHostCreatedCall = {
        "55 48 89 E5 48 83 C7 D0 5D E9 ?? ?? ?? ?? 66 90 55 48 89 E5 48 8B 47 D0"_sigv,
        10};
inline constexpr SignatureView kGetOrCreateWcFor =
        "55 48 89 E5 41 56 53 48 89 FB E8 ?? ?? ?? ?? 49 89 C6 48 85 C0 74 ?? 4C 89 F0"_sigv;
inline constexpr char kNodeGetCurrentEventLoopExport[] = "_ZN4node19GetCurrentEventLoopEPN2v87IsolateE";

} // namespace ndt::sym
