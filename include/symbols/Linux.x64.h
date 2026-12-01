#pragma once

namespace ndt::sym {

inline constexpr const char* kModule       = ""; // main executable
inline constexpr const char* kTextSection  = ".text";
inline constexpr const char* kRdataSection = ".rodata";

#define NDT_HOOK_ATTACH_TO_AGENT_CALL 0
#define NDT_HOOK_FORCE_DETACH_ALL_SESSIONS 1
#define NDT_HOOK_FH_IMPL_DISPATCH 1
#define NDT_CALLBACK_BY_VALUE 1
#define NDT_SESSION_MODE_FROM_ANCHOR 1
#define NDT_HAS_SIEH_DTOR 1

// DevToolsAgentHostImpl::AttachClient
inline constexpr SignatureView kAttachClient =
        "55 48 89 E5 41 57 41 56 53 50 48 89 F3 48 8B 47 ?? 48 8B 4F ?? 48 89 CE 48 29 C6 74 ?? 48 C1 FE "
        "04 48 89 F2 48 D1 EA 49 89 D0 49 C1 E0 04 4A 39 1C 00 73 ?? 48 F7 D2 48 01 F2 4C 01 C0 48 83 C0 "
        "10 48 89 D6 48 85 D2 75 ?? 48 39 C8 74 ?? 48 3B 18 72 ?? 48 83 78 08 00 75 ?? 48 8B 07 B9 ?? ?? "
        "?? ?? 48 63 C9 44 8B 3C 08"_sigv;
// operator new(size)
inline constexpr SignatureView kOperatorNew =
        "55 48 89 E5 41 57 41 56 53 50 49 89 FE 4C 8B 3D ?? ?? ?? ?? 31 F6 41 FF 17 48 85 C0 74 ?? 48 89 "
        "C3"_sigv;
// DevToolsSession::DevToolsSession(client, mode)
inline constexpr SignatureView kSessionCtor =
        "55 48 89 E5 41 57 41 56 41 54 53 41 89 D6 49 89 F7 48 89 FB 4C 8D 67 08 48 8D 05 ?? ?? ?? ?? 48 "
        "89 07 48 8D 05 ?? ?? ?? ?? 48 89 47 08 48 8D 05 ?? ?? ?? ?? 48 89 47 10 48 8D 05 ?? ?? ?? ?? 48 "
        "89 47 18"_sigv;
// WebContentsDevToolsAgentHost::AttachSession
inline constexpr SignatureView kAttachSession =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 83 EC 28 48 89 F3 49 89 FE 4C 8D BF ?? ?? ?? ?? 4C 89 "
        "FF E8 ?? ?? ?? ?? 48 85 C0 74 ?? 4C 89 FF E8 ?? ?? ?? ?? 48 89 C7 E8 ?? ?? ?? ?? 48 89 C7 48 89 "
        "DE E8 ?? ?? ?? ?? 84 C0 75 ?? 31 C0 E9 ?? ?? ?? ?? 48 89 DF BE 01 00 00 00 E8"_sigv;
// RenderFrameDevToolsAgentHost::AttachSession
inline constexpr SignatureView kAttachSessionFull =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 81 EC ?? ?? ?? ?? 49 89 F6 48 89 FB 4C 8B BF ?? ?? ?? "
        "?? 4D 85 FF 74 ?? E8 ?? ?? ?? ?? 48 8B 78 08 48 85 FF 74 ?? 4C 89 FE E8 ?? ?? ?? ?? 84 C0 74 ?? "
        "4C 89 F7 E8 ?? ?? ?? ?? 48 89 C7 4C 89 FE E8"_sigv;
// DevToolsSession D0 (deleting dtor)
inline constexpr RelRef kSessionDtor = {
        "48 8B 07 B9 ?? ?? ?? ?? 48 63 C9 44 8B 3C 08 BF ?? ?? ?? ?? E8 ?? ?? ?? ?? 49 89 C6 48 89 C7 48 "
        "89 DE 44 89 FA E8 ?? ?? ?? ?? 4D 85 F6 74 ?? 4C 89 F7 E8 ?? ?? ?? ?? 31 C0"_sigv,
        51};
// GetSessionMode()
inline constexpr ImmRef kSessionModeAnchor = {
        "48 8B 07 B9 ?? ?? ?? ?? 48 63 C9 44 8B 3C 08 BF ?? ?? ?? ?? E8 ?? ?? ?? ?? 49 89 C6 48 89 C7 48 "
        "89 DE 44 89 FA E8 ?? ?? ?? ?? 4D 85 F6 74 ?? 4C 89 F7 E8 ?? ?? ?? ?? 31 C0"_sigv,
        4,
        Imm::Disp32};
// sized operator delete(ptr, size)
inline constexpr SignatureView kOperatorDelete = "55 48 89 E5 48 8B 05 ?? ?? ?? ?? 48 8B 40 40 31 D2 5D FF E0"_sigv;
// DevToolsAgentHostImpl::ForceDetachAllSessionsImpl
inline constexpr SignatureView kForceDetachAll =
        "55 48 89 E5 41 56 53 48 89 FB 48 85 FF 74 ?? 48 8D 7B 08 E8 ?? ?? ?? ?? EB ?? 48 8B 38 E8 ?? ?? "
        "?? ?? 49 89 C6 48 89 DF 48 89 C6 E8 ?? ?? ?? ?? 49 8B 06 4C 89 F7 48 89 DE FF 50 18 48 8B 43 28 "
        "48 3B 43 30 75 ?? 48 89 D8 5B 41 5E 5D C3"_sigv;
// DevToolsAgentHostImpl::ForceDetachAllSessions
inline constexpr SignatureView kForceDetachAllSessions =
        "55 48 89 E5 41 56 53 48 89 FB 48 85 FF 74 ?? 48 8D 7B 08 E8 ?? ?? ?? ?? EB ?? 48 8B 38 E8 ?? ?? "
        "?? ?? 49 89 C6 48 89 DF 48 89 C6 E8 ?? ?? ?? ?? 49 8B 06 4C 89 F7 48 89 DE FF 50 18 48 8B 43 28 "
        "48 3B 43 30 75 ?? 48 85 DB 74 ?? 48 8D 7B 08 E8 ?? ?? ?? ?? 83 7B 08 00 74 ?? 5B 41 5E 5D C3 48 "
        "8B 03 48 89 DF 5B 41 5E 5D FF A0"_sigv;
// electron::api::Debugger::Detach
inline constexpr SignatureView kDebuggerDetach =
        "55 48 89 E5 53 50 48 89 FB 48 8B 7F ?? 48 85 FF 74 ?? 48 8D 73 10 E8 ?? ?? ?? ?? 48 89 DF 48 83 "
        "C4 08 5B 5D E9"_sigv;
// DevToolsSession::AddHandler
inline constexpr SignatureView kAddHandler =
        "55 48 89 E5 41 56 53 48 89 F3 49 89 FE 48 8B 3E 49 8B B6 ?? ?? ?? ?? 48 8B 07 FF 50 18 48 8B 3B "
        "4C 89 F6 E8 ?? ?? ?? ?? 49 81 C6 ?? ?? ?? ?? 48 8B 3B E8"_sigv;
// StorageHandler::ctor
inline constexpr RelRef kStorageCtorCall = {
        "BF F8 00 00 00 E8 ?? ?? ?? ?? 49 89 C5 48 89 C7 48 8B 75 ?? 4C 89 FA E8 ?? ?? ?? ??"_sigv, 24};
// ServiceWorkerHandler::ctor
inline constexpr RelRef kSvcWorkerCtorCall = {
        "BF 70 00 00 00 E8 ?? ?? ?? ?? 49 89 C7 48 89 C7 E8 ?? ?? ?? ?? 4C 8D AD ?? ?? ?? ?? 4D 89 7D 00 "
        "4C 89 F7 4C 89 EE E8"_sigv,
        17};
// InspectorHandler::ctor
inline constexpr RelRef kInspectorCtorCall = {
        "BF 48 00 00 00 E8 ?? ?? ?? ?? 49 89 C7 48 89 C7 E8 ?? ?? ?? ?? 4C 8D A5 ?? ?? ?? ?? 4D 89 3C 24 "
        "4C 89 F7 4C 89 E6 E8 ?? ?? ?? ?? 49 8B 3C 24 49 C7 04 24 00 00 00 00 48 85 FF 4C 8B 6D ?? 74 ?? "
        "48 8B 07 FF 50 08 49 8D 5D ?? BF 60 00 00 00 E8"_sigv,
        17};

// RFDAH::UpdateRendererChannel
inline constexpr SignatureView kUpdateRenderer =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 81 EC ?? ?? ?? ?? 41 89 F7 48 89 FB 66 C7 87 ?? ?? ?? "
        "?? 00 00 0F 57 C0 4C 8D 75 ?? 41 0F 29 06 4C 89 F7 E8 ?? ?? ?? ?? 41 C7 46 08 00 00 00 00"_sigv;
// DevToolsRendererChannel::SetRendererInternal(agent, process_id, rfh, force_using_io)
inline constexpr SignatureView kSetRendererInternal =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 83 EC 28 44 89 45 ?? 49 89 CC 41 89 D5 48 89 75 ?? 49 "
        "89 FE 48 8B BF ?? ?? ?? ?? 48 85 FF 74 ??"_sigv;
// ScopedInterfaceEndpointHandle default ctor
inline constexpr SignatureView kSiehCtor =
        "55 48 89 E5 41 56 53 48 89 FB BF 90 00 00 00 E8 ?? ?? ?? ?? 49 89 C6 BA 88 00 00 00 48 89 C7 31 "
        "F6 E8 ?? ?? ?? ?? 41 C7 86 80 00 00 00 FF FF FF FF 49 C7 86 88 00 00 00 00 00 00 00 4D 85 F6 74 "
        "?? B8 01 00 00 00 F0 41 0F C1 06 3D FF FF FF 7F 74 ?? 4C 89 33 5B 41 5E 5D C3"_sigv;
// ScopedInterfaceEndpointHandle dtor
inline constexpr SignatureView kSiehDtor =
        "55 48 89 E5 41 56 53 48 83 EC 30 48 89 FB 48 8B 3F 31 C0 4C 8D 75 ?? 41 88 06 41 88 46 20 4C 89 "
        "F6 E8"_sigv;
// SIEH::CreatePairPendingAssociation
inline constexpr SignatureView kCreatePair =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 83 EC ?? 48 89 F3 49 89 FE BF 90 00 00 00 E8 ?? ?? ?? "
        "?? 49 89 C4 BA 88 00 00 00 48 89 C7 31 F6 E8 ?? ?? ?? ?? 41 C7 84 24 80 00 00 00 FF FF FF FF 49 "
        "C7 84 24 88 00 00 00 00 00 00 00 4D 85 E4 74 ?? B8 01 00 00 00 F0 41 0F C1 04 24 3D FF FF FF 7F "
        "0F 84 ?? ?? ?? ?? BF 90 00 00 00 E8"_sigv;
// AssociatedReceiverBase::BindImpl
inline constexpr SignatureView kHostBind =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 83 EC ?? 4C 89 4D ?? 4C 89 45 ?? 49 89 CF 48 89 55 ?? "
        "49 89 F4 48 89 FB 48 8B 7D 10 E8 ?? ?? ?? ?? 49 89 C5 BF ?? ?? 00 00 E8"_sigv;
// AssociatedInterfacePtrStateBase::Bind
inline constexpr SignatureView kSessBind =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 83 EC ?? 4C 89 4D ?? 49 89 CC 49 89 F5 48 89 FB 89 57 "
        "08 4C 89 C7 E8 ?? ?? ?? ?? 49 89 C7 BF ?? ?? 00 00 E8"_sigv;
// InterfacePtrStateBase::Bind
inline constexpr SignatureView kIoBind =
        "55 48 89 E5 41 57 41 56 41 54 53 49 89 D6 49 89 F7 48 89 FB 4C 8D 67 10 4C 39 E6 74 ?? 49 8B 3C "
        "24 48 85 FF 75 ?? 49 8B 07 49 C7 07 00 00 00 00 49 89 04 24 41 8B 47 08 89 43 20 4C 89 F7 E8"_sigv;
// MojoCreateMessagePipe
inline constexpr SignatureView kMojoCreatePipe =
        "83 3D ?? ?? ?? ?? 29 72 ?? 48 8B 05 ?? ?? ?? ?? FF E0 55 48 89 E5 E8 ?? ?? ?? ?? B8 0C 00 00 00 "
        "5D C3"_sigv;
// mojo::internal::PassThroughFilter ctor
inline constexpr SignatureView kPassThroughCtor =
        "55 48 89 E5 48 8D 05 ?? ?? ?? ?? 48 89 07 5D C3 55 48 89 E5 53 48 83 EC 18 48 C7 45 F0 ?? ?? 00 "
        "00 48 8D 1D ?? ?? ?? ?? 48 8B 43 10 8A 88"_sigv;
// DevToolsSession::Proxy ctor
inline constexpr SignatureView kProxyCtor =
        "55 48 89 E5 48 8D 05 ?? ?? ?? ?? 48 89 07 48 89 77 08 5D C3 CC CC CC CC CC CC CC CC CC CC CC CC "
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 81 EC ?? ?? ?? ?? 4D 89 C6 49 89 CF 48 89 55 ?? 89 75 "
        "??"_sigv;
// DevToolsAgent::Proxy::AttachDevToolsSession
inline constexpr SignatureView kAttachSend =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 81 EC ?? ?? ?? ?? 4C 89 4D ?? 4C 89 45 ?? 48 89 4D ?? "
        "48 89 55 ?? 48 89 F3 48 89 7D ?? 0F 57 C0 4C 8D BD ?? ?? ?? ?? 41 0F 29 47 60 41 0F 29 47 50 41 "
        "0F 29 47 40 41 0F 29 47 30 41 0F 29 47 20 41 0F 29 47 10 41 0F 29 07 31 C0 49 89 47 70 4C 89 FF "
        "31 F6 31 D2 31 C9 E8 ?? ?? ?? ?? 4C 8D AD ?? ?? ?? ?? BE 38 00 00 00"_sigv;

// NavigationRequest::ReadyToCommitNavigation
inline constexpr SignatureView kReadyToCommit =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 81 EC ?? ?? ?? ?? 41 89 F7 48 89 FB 48 C7 45 ?? ?? 00 "
        "00 00 48 8D 05 ?? ?? ?? ?? 48 8B 40 10 8A 40 ?? 84 C0 0F 85 ?? ?? ?? ?? 48 8D 3D ?? ?? ?? ?? 48 "
        "89 DE E8 ?? ?? ?? ?? 48 89 DF E8 ?? ?? ?? ?? 48 89 C7 E8 ?? ?? ?? ?? 84 C0 0F 84"_sigv;
// NavigationRequest::GetRenderFrameHost
inline constexpr SignatureView kGetRenderFrameHost =
        "55 48 89 E5 53 50 48 89 FB 80 7F ?? 00 75 ?? 83 BB ?? ?? ?? ?? 04 7E ?? 80 BB ?? ?? ?? ?? 01 75 "
        "?? 48 8D 7B ?? E8 ?? ?? ?? ?? 84 C0 74 ?? 48 8B 83 ?? ?? ?? ?? 48 83 C4 08 5B 5D C3"_sigv;
// RenderFrameHostImpl::GetRemoteAssociatedInterfaces
inline constexpr SignatureView kGetRemoteAssoc =
        "48 8B 87 ?? ?? ?? ?? 48 85 C0 74 ?? C3 55 48 89 E5 41 57 41 56 41 54 53 48 81 EC ?? ?? ?? ?? 48 "
        "89 FB 0F 57 C0 4C 8D 75 ?? 41 0F 29 06 45 31 FF 4D 89 7E 10 4C 89 F7 E8 ?? ?? ?? ?? 4D 89 7E 10 "
        "48 89 DF E8"_sigv;
// AssociatedInterfaceProvider_Proxy::GetAssociatedInterface
inline constexpr RelRef kGetAssocProxyCall = {
        "4C 8B 6F 18 4D 85 ED 75 ?? 4D 8B 67 10 4C 8D 7D ?? 4C 89 FF 4C 89 F6 E8 ?? ?? ?? ?? 4C 8D 75 ?? "
        "4C 89 F7 4C 89 FE E8 ?? ?? ?? ?? 4C 89 E7 48 89 DE 4C 89 F2 E8 ?? ?? ?? ??"_sigv,
        53};
inline constexpr SignatureView kMojoMsgCtor =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 83 EC ?? 49 89 CE 89 55 ?? 41 89 F4 48 89 FB 48 C7 07 "
        "00 00 00 00 48 83 C7 08 E8 ?? ?? ?? ?? 48 C7 43 70 00 00 00 00 0F 57 C0 0F 11 43 30 0F 11 43 40 "
        "0F 11 43 50 0F 11 43 5A E8"_sigv;
// Message::AllocPayload
inline constexpr SignatureView kMsgAlloc =
        "55 48 89 E5 41 57 41 56 41 54 53 48 83 EC 10 48 89 F3 48 83 C3 07 48 83 E3 F8 4C 8B 7F 20 4D 89 "
        "FC 49 01 DC 72 ?? 49 89 FE 4C 3B 67 18 76"_sigv;
// mojo Serialize(std::string)
inline constexpr SignatureView kSerString =
        "55 48 89 E5 41 57 41 56 53 48 83 EC 18 48 89 F3 0F 57 C0 0F 29 45 ?? 48 C7 45 ?? 00 00 00 00 F6 "
        "07 01 74 ?? 48 8B 57 08 48 8B 77 10"_sigv;
// mojo Serialize(pending_associated_remote)
inline constexpr SignatureView kSerRemote =
        "55 48 89 E5 41 57 41 56 41 54 53 48 83 EC 10 48 89 CB 49 89 D7 41 89 F6 48 89 FE 4C 8D 65 ?? 4C "
        "89 E7 E8 ?? ?? ?? ?? 4C 89 E7 E8 ?? ?? ?? ?? 84 C0 74 ?? 49 8B 47 50 49 2B 47 48 48 C1 F8 03"_sigv;
// InterfaceEndpointClient::Send
inline constexpr SignatureView kSendMsg =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 83 EC 18 49 89 F6 49 89 FF 48 89 F7 E8 ?? ?? ?? ?? 48 "
        "89 C3 49 8B 46 18 44 8B 68 10 41 83 E5 06"_sigv;
// write mojo struct header {num_bytes=24, version=0}
inline constexpr SignatureView kHdrInit24 = "55 48 89 E5 48 C7 07 18 00 00 00 5D C3"_sigv;
// ScopedInterfaceEndpointHandle move ctor
inline constexpr SignatureView kSiehCopy =
        "55 48 89 E5 41 56 53 48 89 F3 49 89 FE BF ?? ?? ?? ?? E8 ?? ?? ?? ?? 0F 57 C0 0F 11 80 ?? ?? ?? "
        "?? 0F 11 00 0F 11 40 10"_sigv;
// mojo::Message::~Message
inline constexpr SignatureView kMsgDtor =
        "55 48 89 E5 41 57 41 56 53 50 48 89 FB 48 8B 7F 60 48 B8 00 00 00 00 FC FF FF FF 48 21 F8 48 8D "
        "0D ?? ?? ?? ?? 48 3B 41 08 0F 84"_sigv;
// base::Value::Dict::~Dict
inline constexpr SignatureView kDictDtor =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 50 4C 8B 27 4D 85 E4 75 ?? 48 83 C4 08 5B 41 5C 41 5D 41 "
        "5E 41 5F 5D C3 48 89 FB 4C 8B 6F 08 4C 89 E7 4D 39 EC 74 ?? 49 83 C5 E0 41 BE FF FF FF FF"_sigv;
// DevToolsFrontendHost stub vtable
inline constexpr RelRef kFhStubVtableRef = {
        "48 8D 7B ?? 4C 89 F6 E8 ?? ?? ?? ?? 4C 8D 73 ?? 4C 89 F7 E8 ?? ?? ?? ?? 48 8D 05 ?? ?? ?? ?? 48 "
        "89 43 ?? 48 8D 7B ?? 4C 89 F6 E8 ?? ?? ?? ?? 4C 89 63 ??"_sigv,
        27};
// stub vtable Accept wrapper
inline constexpr SignatureView kFhAcceptWrapper =
        "55 48 89 E5 48 8B 7F 08 48 85 FF 74 ?? 5D E9 ?? ?? ?? ?? 31 C0 5D C3 CC CC CC CC CC CC CC CC CC "
        "55 48 89 E5 48 8D 05 ?? ?? ?? ?? 5D C3"_sigv;
// DevToolsFrontendHostImpl::DispatchEmbedderMessage
inline constexpr SignatureView kFhImplDispatch =
        "55 48 89 E5 41 56 53 48 83 EC 20 48 89 FB 48 83 C3 28 4C 8D 75 ?? 4C 89 F7 E8 ?? ?? ?? ?? 48 89 "
        "DF 4C 89 F6 E8 ?? ?? ?? ?? 4C 89 F7 E8 ?? ?? ?? ?? 48 83 C4 20 5B 41 5E 5D C3"_sigv;
// RenderFrameHostImpl::ExecuteJavaScriptForTests
inline constexpr SignatureView kExecJsForTests =
        "55 48 89 E5 41 57 41 56 41 54 53 48 83 EC 10 89 CB 49 89 F6 49 89 FF 4C 8D 65 ?? 49 C7 04 24 00 "
        "00 00 00 48 89 D7 E8 ?? ?? ?? ?? 48 89 04 24 4C 89 FF 4C 89 F6 31 D2 31 C9 45 31 C0 41 89 D9 E8"_sigv;

// IDMap<api::WebContents*>::Lookup
inline constexpr SignatureView kFromId =
        "4C 8B 5F ?? 4D 85 DB 74 ?? 48 83 7F ?? ?? 74 ?? 55 48 89 E5 53 48 63 CE 49 8D 5B FF 49 85 DB 74 "
        "?? 49 89 C9 49 39 CB 77 ?? 48 89 C8 31 D2 49 F7 F3 49 89 D1 EB"_sigv;
// api::WebContents id->* table
inline constexpr RelRef kWebContentsTableRef = {
        "48 8D 3D ?? ?? ?? ?? 89 DE E8 ?? ?? ?? ?? 48 85 C0 74 ?? 48 89 C3 48 8D 78 08 48 8D 15"_sigv, 3};
// InspectableWebContentsView::ShowDevTools
inline constexpr SignatureView kIswcShowDevTools =
        "55 48 89 E5 41 57 41 56 53 50 80 BF ?? ?? ?? ?? 00 74 ?? 48 83 C4 08 5B 41 5E 41 5F 5D C3 48 89 "
        "FB C6 87 ?? ?? ?? ?? 01 48 83 BF ?? ?? ?? ?? 00"_sigv;
// views::View::LayoutImmediately
inline constexpr SignatureView kIswcLayout =
        "55 48 89 E5 41 57 41 56 53 48 83 EC ?? 48 89 FB 48 C7 45 ?? ?? ?? ?? ?? 4C 8D 35 ?? ?? ?? ?? 49 "
        "8B 46 10 8A 80 ?? ?? ?? ?? 84 C0 0F 85 ?? ?? ?? ?? C7 83 ?? ?? ?? ?? 00 00 00 00 FF 83"_sigv;
// InspectableWebContentsView::CloseDevTools
inline constexpr SignatureView kIswcCloseDevTools =
        "55 48 89 E5 41 57 41 56 53 48 83 EC ?? 80 BF ?? ?? ?? ?? 01 0F 85 ?? ?? ?? ?? 48 89 FB C6 87 ?? "
        "?? ?? ?? 00 48 8B BF ?? ?? ?? ?? 48 85 FF 0F 84"_sigv;
// InspectableWebContentsView::SetIsDocked
inline constexpr SignatureView kIswcSetIsDocked =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 81 EC ?? ?? ?? ?? 89 D3 41 89 F7 49 89 FE E8 ?? ?? ?? "
        "?? 45 85 FF 0F 85"_sigv;
// InspectableWebContents::CloseDevTools
inline constexpr SignatureView kIswcCloseDevToolsOrch =
        "55 48 89 E5 53 50 48 89 FB 48 83 BF C0 00 00 00 00 48 8B 87 B8 00 00 00 74 ?? C6 83 ?? ?? ?? ?? "
        "00 48 85 C0 74 ?? 48 8B BB"_sigv;
// api::WebContents::ToggleDevTools
inline constexpr ImmRef kApiWcIswcOffAnchor = {
        "55 48 89 E5 53 50 83 BF ?? ?? ?? ?? 03 74 ?? 48 89 FB 48 8B BF ?? ?? ?? ?? 48 85 FF 74 ?? E8"_sigv,
        21,
        Imm::Disp32};
// api::WebContents::FromOrCreate
inline constexpr SignatureView kFromOrCreate =
        "55 48 89 E5 41 57 41 56 53 48 83 EC ?? 49 89 F7 48 89 FB 48 85 F6 74 ?? 49 8D 7F 08 48 8B 35 ?? "
        "?? ?? ?? E8 ?? ?? ?? ?? 48 85 C0 74 ?? 49 89 C6 48 8D 78 08 E8 ?? ?? ?? ?? 84 C0 74 ?? 4D 8B 76 "
        "10 4D 85 F6 75 ?? BF ?? ?? ?? ?? E8"_sigv;
// api::WebContents::PreHandleKeyboardEvent
inline constexpr SignatureView kPreHandleKeyboard =
        "55 48 89 E5 41 57 41 56 41 54 53 48 81 EC ?? ?? ?? ?? 49 89 D7 48 89 FB 48 81 C7 ?? ?? ?? ?? 48 "
        "89 D6 E8 ?? ?? ?? ?? 45 31 F6 84 C0 75 ?? 41 8B 47 28 83 F8 09 74 ?? 83 F8 07 75 ?? 48 83 C3 ??"_sigv;

// DevToolsAgentHost::GetOrCreateFor
inline constexpr SignatureView kGetOrCreateFor =
        "55 48 89 E5 48 81 C7 ?? ?? ?? ?? 74 ?? 5D E9 ?? ?? ?? ?? 31 C0 5D C3"_sigv;
// DevToolsAgentHostImpl::DispatchProtocolMessage(client, span)
inline constexpr SignatureView kDispatchProtoSend =
        "55 48 89 E5 48 8B 47 ?? 48 8B 7F ?? 49 89 F9 49 29 C1 74 ?? 49 C1 F9 04 4D 89 C8 49 D1 E8 4D 89 "
        "C2 49 C1 E2 04 4A 39 34 10 73 ?? 49 F7 D0 4D 01 C8 4C 01 D0 48 83 C0 10 4D 89 C1 4D 85 C0 75 ?? "
        "48 39 F8 74 ?? 48 3B 30 72 ?? 48 8B 78 08 48 85 FF 74 ?? 48 89 D6 48 89 CA 5D E9"_sigv;

// WebContentsImpl::GetBrowserContext
inline constexpr SignatureView kGetBrowserContext =
        "55 48 89 E5 E8 ?? ?? ?? ?? 48 89 C7 5D E9 ?? ?? ?? ?? CC CC CC CC CC CC CC CC CC CC CC CC CC CC "
        "55 48 89 E5 41 57 41 56 53 48 83 EC ?? 48 89 FB 48 81 C7 ?? ?? ?? ?? E8"_sigv;
// WebContents::CreateParams::CreateParams
inline constexpr SignatureView kCreateParams =
        "55 48 89 E5 41 57 41 56 53 48 83 EC ?? 48 89 F3 49 89 FE 4C 8D 7D ?? 4C 89 FF 48 89 D6 E8 ?? ?? "
        "?? ?? 4C 89 F7 48 89 DE 31 D2 4C 89 F9 E8"_sigv;
// WebContents::Create
inline constexpr SignatureView kWcCreate =
        "55 48 89 E5 41 57 41 56 53 50 49 89 F6 48 89 FB 8B 76 14 83 FE FE 74 ?? 41 8B 7E 10 E8"_sigv;
// GURL::GURL(std::string_view)
inline constexpr SignatureView kGurlCtor =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 83 EC ?? 49 89 D7 49 89 F4 48 89 FB 0F 57 C0 0F 11 07 "
        "48 C7 47 10 00 00 00 00 4C 8D 77 20 4C 89 F7 E8 ?? ?? ?? ?? 48 C7 43 70 00 00 00 00"_sigv;
// LoadURLParams::LoadURLParams(GURL)
inline constexpr SignatureView kLoadUrlParams =
        "55 48 89 E5 41 56 53 48 89 FB E8 ?? ?? ?? ?? 45 31 F6 44 88 73 78 44 88 B3 88 00 00 00 B8 FF FF "
        "FF FF 89 83 90 00 00 00"_sigv;
// NavigationControllerImpl::LoadURLWithParams
inline constexpr SignatureView kLoadUrlWithParams =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 83 EC ?? 49 89 F6 48 89 FB E8 ?? ?? ?? ?? 49 89 C7 48 "
        "C7 45 ?? ?? ?? 00 00 4C 8D 25 ?? ?? ?? ?? 49 8B 44 24 10 8A 80 ?? ?? 00 00 84 C0 0F 85 ?? ?? ?? "
        "?? 4C 89 F7 E8 ?? ?? ?? ?? 84 C0 0F 84"_sigv;

// BundledDataSource::StartBundledDataRequest
inline constexpr SignatureView kBundledStartDataReq =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 81 EC ?? ?? 00 00 49 89 F6 48 89 55 ?? 48 89 55 ?? 0F "
        "57 C0 0F 29 45 ?? 48 C7 45 ?? 00 00 00 00 48 8D 35 ?? ?? ?? ?? 4C 8D BD ?? ?? ?? ?? BA 03 00 00 "
        "00 4C 89 FF E8"_sigv;
// RefCountedStaticMemory(span)
inline constexpr SignatureView kRefCountedMemCtor =
        "55 48 89 E5 41 57 41 56 53 50 48 89 D3 49 89 F7 49 89 FE C7 47 08 00 00 00 00 48 8D 05 ?? ?? ?? "
        "?? 48 89 07 48 B8 00 00 00 00 FC FF FF FF 48 21 F0 48 8D 0D ?? ?? ?? ?? 48 3B 41 08 74 ?? 4D 89 "
        "7E 10 49 89 5E 18 48 83 C4 08 5B 41 5E 41 5F 5D C3"_sigv;
// OnceCallback<void(scoped_refptr<RefCountedMemory>)>::Run
inline constexpr SignatureView kCallbackRun =
        "55 48 89 E5 41 56 53 48 83 EC 10 48 89 F8 48 89 75 E8 48 8B 3F 48 85 FF 74 ?? 48 8D 5D E0 48 89 "
        "3B 48 C7 00 00 00 00 00 4C 8D 75 E8 4C 89 F6 FF 57 08 48 89 DF E8 ?? ?? ?? ?? 49 8B 3E 48 85 FF "
        "74 ?? F0 FF 4F 08 75 ?? 48 8B 07 FF 50 08 48 83 C4 10 5B 41 5E 5D C3"_sigv;
// BrotliDecoderDecompress
inline constexpr SignatureView kBrotliDecompress =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 81 EC ?? ?? 00 00 49 89 CF 48 89 D3 49 89 F4 49 89 FD "
        "64 48 8B 04 25 28 00 00 00 48 89 45 D0 48 8D BD ?? ?? ?? ?? 45 31 F6 BA 20 14 00 00 31 F6 E8"_sigv;

// RawPtrBackupRefImpl::AcquireInternal
inline constexpr SignatureView kBrpAcquire =
        "55 48 89 E5 48 89 F8 48 C1 E8 15 25 FF 1F 00 00 48 8D 0D ?? ?? ?? ?? 44 0F B7 04 41 48 89 F9 48 "
        "81 E1 00 00 E0 FF 4C 89 C0 48 C1 E0 15 48 89 CA 48 29 C2 0F 94 C0 40 B6 01 49 81 F8 FE FF 00 00 "
        "0F 85 ?? ?? ?? ?? 48 8D 05 ?? ?? ?? ?? 48 8B 40 ?? 40 84 F6 0F 84 ?? ?? ?? ?? 48 01 C1 89 FA C1 "
        "EA 09 81 E2 E0 0F 00 00 48 8D 34 11 0F B6 4C 0A 1E 83 E1 3F C1 E1 05 48 29 CE 89 F1 48 8B 56 10 "
        "48 29 C6 48 81 E6 00 00 E0 FF C1 E1 09 81 E1 00 C0 1F 00 48 09 F1 48 29 CF 8B 42 18 48 0F AF 7A "
        "20 48 C1 EF 2A 48 0F AF F8 48 01 CF 48 89 FE 48 89 F1 48 C1 E1 34 74 ?? 48 01 F0 48 83 C0 FC B9 "
        "02 00 00 00 F0 0F C1 08 81 E1 FE FF FF 7F 81 F9 FE FF FF 3F"_sigv;
// BRP pool base global
inline constexpr RelRef kBrpPoolBaseRef = {"49 BE 00 00 00 00 04 00 00 00 4C 01 F0 48 89 05 ?? ?? ?? ?? E8"_sigv, 16};

// AttachSession auto_attacher_
inline constexpr BytePatch kAutoAttachWiring = {
        "FF 51 30 44 0F B6 F8 48 8D 7D ?? 4C 89 F6 E8 ?? ?? ?? ?? 4D 8B AE A8 01 00 00 BF ?? ?? 00 00 E8 "
        "?? ?? ?? ?? 49 89 C4 48 89 C7 44 89 FE 48 8D 55 ?? 4C 89 E9 49 89 D8 E8"_sigv,
        22,
        1,
        {0xA8},
        {0xC0}};

inline constexpr const char* kNameDevToolsSessionHost  = "blink.mojom.DevToolsSessionHost";
inline constexpr const char* kNameDevToolsSession      = "blink.mojom.DevToolsSession";
inline constexpr const char* kNameDevToolsFrontend     = "blink.mojom.DevToolsFrontend";
inline constexpr const char* kNameDevToolsFrontendHost = "blink.mojom.DevToolsFrontendHost";

// generic mojo MessageToMethodName_
inline constexpr SignatureView kCbMethodName =
        "55 48 89 E5 48 8B 47 18 F6 40 10 02 48 8D 0D ?? ?? ?? ?? 48 8D 05 ?? ?? ?? ?? 48 0F 44 C1 5D C3"_sigv;
// SSLConfigClient MessageToMethodInfo_
inline constexpr SignatureView kCbMethodInfo =
        "55 48 89 E5 48 8B 4F 18 31 C0 81 79 0C A5 13 7A 73 48 8D 0D ?? ?? ?? ?? 48 0F 44 C1 5D C3"_sigv;

inline constexpr std::size_t   kSessionsVecOff      = 0x28;
inline constexpr std::size_t   kByClientMapOff      = 0x40;
inline constexpr std::size_t   kSessionAgentHostOff = 0xC8;
inline constexpr std::size_t   kRendererChannelOff  = 0x80; // Windows 0x88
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

inline constexpr std::uint64_t  kStorageHandlerSize   = 248;
inline constexpr std::uint64_t  kSvcWorkerHandlerSize = 112;
inline constexpr std::uint64_t  kInspectorHandlerSize = 72;
inline constexpr std::size_t    kSessionClientOff     = 0x20;
inline constexpr std::ptrdiff_t kSessionModeVptrOff   = -0x14;

inline constexpr std::size_t kDbgAgentHostOff = 0x40; // Windows 0x48
inline constexpr std::size_t kDbgClientOff    = 0x10;

inline constexpr std::size_t kProviderProxyOff = 16;
inline constexpr std::size_t kDictElemStride   = 32;
inline constexpr std::size_t kNavReqUrlOff     = 0x90; // Windows 0xA0

inline constexpr std::size_t kKbEventTypeOff = 40;
inline constexpr std::size_t kKbKeyCodeOff   = 0x54; // Windows 0x58
inline constexpr int         kVkF12          = 0x7B;

inline constexpr std::size_t kCdpClientVtableSlots = 13;   // D1 + D0
inline constexpr std::size_t kFhStubAcceptSlotOff  = 0x18; // D1, D0, PrefersSerializedMessages, Accept

inline constexpr std::size_t kIswcViewOff            = 0xD0;
inline constexpr std::size_t kIswcWebContentsOff     = 0xB0;
inline constexpr std::size_t kIswcManagedDevtoolsOff = 0xB8;
inline constexpr std::size_t kIswcExtDevtoolsOff     = 0xC0;
inline constexpr std::size_t kIswcDelegateOff        = 0x28;
inline constexpr std::size_t kWcSetDelegateVtOff     = 0x20;  // Windows 0x18
inline constexpr std::size_t kViewStrategyBoundsOff  = 0x338; // Windows 0x348
inline constexpr std::size_t kViewHideContentsOff    = 0x348; // Windows 0x358

inline constexpr std::size_t kAgentHostRefCountOff     = 0x8;
inline constexpr std::size_t kAgentHostDeleteDtorVtOff = 0xE8; // D0, takes only this (Windows 0xE0 + flag)

inline constexpr std::size_t kNavControllerOff      = 0x228; // Windows 0x248
inline constexpr std::size_t kWcPrimaryMainFrameOff = 0x9B0; // Windows 0x9E0

inline constexpr char kV8IsolateGetCurrentExport[]        = "_ZN2v87Isolate10GetCurrentEv";
inline constexpr char kV8IsolateGetCurrentContextExport[] = "_ZN2v87Isolate17GetCurrentContextEv";
inline constexpr char kV8ContextEnterExport[]             = "_ZN2v87Context5EnterEv";
inline constexpr char kV8ContextExitExport[]              = "_ZN2v87Context4ExitEv";
inline constexpr char kNodeGetCurrentEnvExport[]  = "_ZN4node21GetCurrentEnvironmentEN2v85LocalINS0_7ContextEEE";
inline constexpr char kNodeGetMainContextExport[] = "_ZN4node14GetMainContextEPNS_11EnvironmentE";
inline constexpr char kV8EscapableHandleScopeCtorExport[]    = "_ZN2v824EscapableHandleScopeBaseC1EPNS_7IsolateE";
inline constexpr char kV8HandleScopeDeleteExtensionsExport[] = "_ZN2v811HandleScope16DeleteExtensionsEPNS_7IsolateE";


inline constexpr RelRef kCreateForBrowserCall = {
        "00 49 89 D7 49 89 F4 4C 8D 6D A8 49 C7 45 00 00 00 00 00 31 FF 4C 89 EE E8 96 6B F4"_sigv, 25};
inline constexpr SignatureView kGetForId =
        "55 48 89 E5 41 57 41 56 41 54 53 49 89 FE 8A 05 ?? ?? ?? ?? 84 C0 0F 84 ?? ?? ?? ??"_sigv;
inline constexpr SignatureView kDetachInternal =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 83 EC 28 49 89 F5 48 89 FB 48 89 F7 E8 F1"_sigv;
inline constexpr RelRef kAddAllAgentHostsCall = {
        "5D C3 0F 57 C0 4C 8D 75 ?? 41 0F 29 06 49 C7 46 10 00 00 00 00 4C 89 F7 E8 CA 9B 0C"_sigv, 25};
inline constexpr SignatureView kAddObserver =
        "55 48 89 E5 41 57 41 56 53 50 48 89 FB 48 8B 07 FF 50 10 84 C0 74 ?? FF 05 83 45 06"_sigv;
inline constexpr SignatureView kRemoveObserver =
        "55 48 89 E5 41 56 53 48 89 FB 48 8B 07 FF 50 10 84 C0 74 ?? FF 0D ?? ?? ?? ?? 8A 05"_sigv;
inline constexpr SignatureView kCreateChildSession =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 81 EC 88 00 00 00 4C 89 4D 98 45 89 C6 49"_sigv;
inline constexpr RelRef kChildSessionCtorCall = {
        "C3 48 89 C7 4C 89 FE 4C 89 6D A8 4C 89 EA 4C 89 65 A0 4C 89 E1 45 89 F0 E8 5F CE FF"_sigv, 25};
inline constexpr RelRef kChildSessionMapIdxCall = {
        "01 00 00 EB ?? 4C 8B 6D A0 49 8D BD 50 01 00 00 48 8B 75 ?? E8 ?? ?? ?? ?? 49 89 C7"_sigv, 21};
inline constexpr SignatureView kTargetSessionDetach =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 83 EC 48 89 75 ?? 49 89 FE 48 8B 47 08 4C"_sigv;
inline constexpr SignatureView kTargetSessionDtor =
        "55 48 89 E5 41 57 41 56 41 54 53 48 89 FB 48 8D 05 ?? ?? ?? ?? 48 89 07 48 8B 7F ?? 48 85 FF 74 ?? 80 7B ??"_sigv;
inline constexpr SignatureView kTargetGetTargets =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 83 EC 68 48 89 4D B0 49 89 FD 83 7E ?? 00"_sigv;
inline constexpr RelRef kTargetFilterDefaultCall = {
        "E9 ?? ?? ?? ?? 48 C7 02 00 00 00 00 48 8D 7D ?? E8 ?? ?? ?? ?? EB ?? 49 8B 3F 49 89"_sigv, 17};
inline constexpr RelRef kTargetFilterMatchTypeCall = {
        "48 8B 75 ?? 48 8D 45 B9 48 0F 44 F0 48 0F 45 55 C0 4C 89 FF E8 ?? ?? ?? ?? 41 89 C5"_sigv, 21};
inline constexpr RelRef kCreateTargetInfoCall = {
        "B8 EB ?? 48 8B 45 B0 4C 8B 28 48 8B 33 4C 89 E7 E8 ?? ?? ?? ?? 49 8B 45 08 49 3B 45"_sigv, 17};
inline constexpr SignatureView kTargetSetDiscover =
        "55 48 89 E5 41 57 41 56 41 55 41 54 53 48 83 EC 68 48 89 FB 83 7E ?? 00 0F 84 22 02"_sigv;
inline constexpr RelRef kTargetHostCreatedCall = {
        "FD 4D 8B 27 49 8B 5F 08 49 39 DC 74 ?? 49 8B 34 24 4C 89 F7 E8 ?? ?? ?? ?? 49 83 C4"_sigv, 21};
inline constexpr SignatureView kGetOrCreateWcFor =
        "55 48 89 E5 41 56 53 48 89 FB E8 ?? ?? ?? ?? 49 89 C6 48 85 C0 74 ?? 4C 89 F0 5B 41 5E 5D C3 BF B0 01 00 00 E8 ?? ?? ?? ?? 49 89 C6 48 89 C7 48"_sigv;
inline constexpr char kNodeGetCurrentEventLoopExport[] = "_ZN4node19GetCurrentEventLoopEPN2v87IsolateE";
} // namespace ndt::sym
