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
#define NDT_CHROMIUM_ALT_STRING_LAYOUT 1

// DevToolsAgentHostImpl::AttachClient
inline constexpr SignatureView kAttachClient =
        "F4 4F BE A9 FD 7B 01 A9 FD 43 00 91 F3 03 01 AA 08 24 44 A9 2A 01 08 EB ?0 ?? ?? 54 4B FD 44 93 "
        "0A 00 80 92 6C FD 41 D3"_sigv;
// operator new(size)
inline constexpr SignatureView kOperatorNew =
        "F4 4F BE A9 FD 7B 01 A9 FD 43 00 91 F3 03 00 AA ?8 ?? ?? ?0 14 ?? ?? F9 88 02 40 F9 01 00 80 D2 "
        "00 01 3F D6 ?0 ?? ?? B5"_sigv;
// DevToolsSession::DevToolsSession(client, mode)
inline constexpr SignatureView kSessionCtor =
        "F6 57 BD A9 F4 4F 01 A9 FD 7B 02 A9 FD 83 00 91 F4 03 02 AA F5 03 01 AA F3 03 00 AA ?8 ?? ?? ?0 "
        "08 ?? ?? 91 09 E1 01 91"_sigv;
// WebContentsDevToolsAgentHost::AttachSession
inline constexpr SignatureView kAttachSession =
        "FF 43 01 D1 F4 4F 03 A9 FD 7B 04 A9 FD 03 01 91 F4 03 01 AA F3 03 00 AA A1 83 1E F8 00 20 06 91 "
        "?? ?? ?? 9? ?0 ?? ?? B4"_sigv;
// RenderFrameDevToolsAgentHost::AttachSession
inline constexpr SignatureView kAttachSessionFull =
        "FF 83 03 D1 F8 5F 0A A9 F6 57 0B A9 F4 4F 0C A9 FD 7B 0D A9 FD 43 03 91 F4 03 01 AA F3 03 00 AA "
        "15 E4 40 F9 ?5 ?? ?? B4"_sigv;
// DevToolsSession D0 (deleting dtor)
inline constexpr SignatureView kSessionDtor =
        "FD 7B BF A9 FD 03 00 91 ?? ?? ?? 9? 01 38 80 52 FD 7B C1 A8 ?? ?? ?? 1? F8 5F BC A9 F6 57 01 A9 "
        "F4 4F 02 A9 FD 7B 03 A9 FD C3 00 91 F3 03 00 AA"_sigv;
// sized operator delete(ptr, size)
inline constexpr RelRef kOperatorDelete = {
        "FD 7B BF A9 FD 03 00 91 ?? ?? ?? 9? 01 38 80 52 FD 7B C1 A8 ?? ?? ?? 1? F8 5F BC A9 F6 57 01 A9 "
        "F4 4F 02 A9 FD 7B 03 A9 FD C3 00 91 F3 03 00 AA"_sigv,
        20,
        Ref::Bl};
// DevToolsAgentHostImpl::ForceDetachAllSessionsImpl
inline constexpr SignatureView kForceDetachAll =
        "F4 4F BE A9 FD 7B 01 A9 FD 43 00 91 F3 03 00 AA ?0 ?? ?? B4 60 22 00 91 ?? ?? ?? 9? 68 A6 42 A9 "
        "1F 01 09 EB ?1 ?? ?? 54"_sigv;
// electron::api::Debugger::Detach
inline constexpr SignatureView kDebuggerDetach =
        "F4 4F BE A9 FD 7B 01 A9 FD 43 00 91 F3 03 00 AA 00 20 40 F9 ?0 ?? ?? B4 08 00 40 F9 08 09 40 F9 "
        "61 42 00 91 00 01 3F D6"_sigv;
// DevToolsSession::AddHandler
inline constexpr SignatureView kAddHandler =
        "F4 4F BE A9 FD 7B 01 A9 FD 43 00 91 F3 03 01 AA F4 03 00 AA 20 00 40 F9 81 7A 40 F9 08 00 40 F9 "
        "08 0D 40 F9 00 01 3F D6"_sigv;
// StorageHandler::ctor
inline constexpr RelRef kStorageCtorCall = {
        "F6 03 00 AA 00 1F 80 52 ?? ?? ?? 9? E1 03 13 AA E2 03 16 AA ?? ?? ?? 9? E0 0B 00 F9 E1 43 00 91 "
        "E0 03 14 AA ?? ?? ?? 9?"_sigv,
        20,
        Ref::Bl};
// ServiceWorkerHandler::ctor
inline constexpr RelRef kSvcWorkerCtorCall = {
        "?0 ?? ?? 34 00 0E 80 52 ?? ?? ?? 9? ?? ?? ?? 9? E0 0B 00 F9 E1 43 00 91 E0 03 14 AA ?? ?? ?? 9? "
        "E0 0B 40 F9 FF 0B 00 F9 ?0 ?? ?? B4 08 00 40 F9"_sigv,
        12,
        Ref::Bl};
// InspectorHandler::ctor
inline constexpr RelRef kInspectorCtorCall = {
        "00 01 3F D6 00 09 80 52 ?? ?? ?? 9? ?? ?? ?? 9? E0 0B 00 F9 E1 43 00 91 E0 03 14 AA ?? ?? ?? 9? "
        "E0 0B 40 F9 FF 0B 00 F9 ?0 ?? ?? B4 08 00 40 F9 08 05 40 F9 00 01 3F D6"_sigv,
        12,
        Ref::Bl};

// RFDAH::UpdateRendererChannel
inline constexpr SignatureView kUpdateRenderer =
        "FF 43 02 D1 F4 4F 07 A9 FD 7B 08 A9 FD 03 02 91 F4 03 01 AA F3 03 00 AA 1F D4 03 79 BF 7F 3D A9 "
        "A0 C3 00 D1 ?? ?? ?? 9?"_sigv;
// DevToolsRendererChannel::SetRendererInternal(agent, process_id, rfh, force_using_io)
inline constexpr SignatureView kSetRendererInternal =
        "FF 83 01 D1 FA 67 01 A9 F8 5F 02 A9 F6 57 03 A9 F4 4F 04 A9 FD 7B 05 A9 FD 43 01 91 F3 03 04 AA "
        "F6 03 03 AA F4 03 01 AA"_sigv;
// ScopedInterfaceEndpointHandle default ctor
inline constexpr SignatureView kSiehCtor =
        "F4 4F BE A9 FD 7B 01 A9 FD 43 00 91 F3 03 00 AA 00 15 80 52 ?? ?? ?? 9? 00 E4 00 6F 00 00 00 AD "
        "00 00 01 AD 00 00 02 AD"_sigv;
// ScopedInterfaceEndpointHandle dtor
inline constexpr RelRef kSiehDtor = {
        "E0 C3 00 91 A1 83 00 D1 ?? ?? ?? 9? A0 83 00 D1 ?? ?? ?? 9? A0 63 00 D1 ?? ?? ?? 9? A0 E3 00 D1 "
        "E1 C3 00 91 ?? ?? ?? 9?"_sigv,
        16,
        Ref::Bl};
// SIEH::CreatePairPendingAssociation
inline constexpr SignatureView kCreatePair =
        "FF 43 01 D1 F8 5F 01 A9 F6 57 02 A9 F4 4F 03 A9 FD 7B 04 A9 FD 03 01 91 F3 03 01 AA F4 03 00 AA "
        "00 15 80 52 ?? ?? ?? 9?"_sigv;
// AssociatedReceiverBase::BindImpl
inline constexpr SignatureView kHostBind =
        "FF 83 02 D1 FC 6F 04 A9 FA 67 05 A9 F8 5F 06 A9 F6 57 07 A9 F4 4F 08 A9 FD 7B 09 A9 FD 43 02 91 "
        "F5 03 07 AA F6 03 05 AA"_sigv;
// AssociatedInterfacePtrStateBase::Bind
inline constexpr SignatureView kSessBind =
        "FF 03 02 D1 FA 67 03 A9 F8 5F 04 A9 F6 57 05 A9 F4 4F 06 A9 FD 7B 07 A9 FD C3 01 91 F5 03 07 AA "
        "F6 03 06 AA F7 03 05 AA F8 03 03 AA"_sigv;
// InterfacePtrStateBase::Bind
inline constexpr SignatureView kIoBind =
        "FF C3 00 D1 F4 4F 01 A9 FD 7B 02 A9 FD 83 00 91 F3 03 00 AA 08 40 00 91 3F 00 08 EB ?0 ?? ?? 54 "
        "00 01 40 F9 ?0 ?? ?? B5"_sigv;
// MojoCreateMessagePipe
inline constexpr SignatureView kMojoCreatePipe =
        "?8 ?? ?? ?0 08 ?? ?? B9 1F A5 00 71 ?3 ?? ?? 54 ?8 ?? ?? ?0 03 ?? ?? F9 60 00 1F D6 FD 7B BF A9 "
        "FD 03 00 91 ?? ?? ?? 9?"_sigv;
// mojo::internal::PassThroughFilter ctor
inline constexpr SignatureView kPassThroughCtor =
        "?8 ?? ?? ?0 08 ?? ?? 91 08 00 00 F9 C0 03 5F D6 ?8 ?? ?? ?0 08 ?? ?? 91 08 04 00 A9 C0 03 5F D6 "
        "08 14 40 F9 ?8 ?? ?? B4"_sigv;
// DevToolsSession::Proxy ctor
inline constexpr SignatureView kProxyCtor =
        "?8 ?? ?? ?0 08 ?? ?? 91 08 04 00 A9 C0 03 5F D6 FF 83 01 D1 F6 57 03 A9 F4 4F 04 A9 FD 7B 05 A9 "
        "FD 43 01 91 F4 03 01 AA F3 03 00 AA 28 0C 40 F9"_sigv;
// DevToolsAgent::Proxy::AttachDevToolsSession
inline constexpr SignatureView kAttachSend =
        "FF 43 04 D1 FC 6F 0B A9 FA 67 0C A9 F8 5F 0D A9 F6 57 0E A9 F4 4F 0F A9 FD 7B 10 A9 FD 03 04 91 "
        "F5 03 07 AA F6 03 06 AA F7 03 05 AA F8 03 04 AA F9 03 03 AA FA 03 02 AA FB 03 01 AA E0 07 00 F9"_sigv;

// NavigationRequest::ReadyToCommitNavigation
inline constexpr SignatureView kReadyToCommit =
        "FC 6F BA A9 FA 67 01 A9 F8 5F 02 A9 F6 57 03 A9 F4 4F 04 A9 FD 7B 05 A9 FD 43 01 91 FF 03 0B D1 "
        "F5 03 01 AA F3 03 00 AA"_sigv;
// NavigationRequest::GetRenderFrameHost
inline constexpr SignatureView kGetRenderFrameHost =
        "F4 4F BE A9 FD 7B 01 A9 FD 43 00 91 F3 03 00 AA 08 C0 41 39 ?8 ?? ?? 37 68 CA 40 B9 1F 11 00 71 "
        "?D ?? ?? 54 68 22 42 39"_sigv;
// RenderFrameHostImpl::GetRemoteAssociatedInterfaces
inline constexpr SignatureView kGetRemoteAssoc =
        "FF 43 06 D1 F6 57 16 A9 F4 4F 17 A9 FD 7B 18 A9 FD 03 06 91 F3 03 00 AA 00 B0 45 F9 ?0 ?? ?? B4 "
        "FD 7B 58 A9 F4 4F 57 A9"_sigv;
// AssociatedInterfaceProvider_Proxy::GetAssociatedInterface
inline constexpr RelRef kGetAssocProxyCall = {
        "E1 03 14 AA ?? ?? ?? 9? E0 43 00 91 E1 23 00 91 ?? ?? ?? 9? E2 43 00 91 E0 03 16 AA E1 03 13 AA "
        "?? ?? ?? 9? E0 43 00 91 ?? ?? ?? 9? E0 03 15 AA"_sigv,
        32,
        Ref::Bl};
// mojo::Message::Message
inline constexpr SignatureView kMojoMsgCtor =
        "FF 83 03 D1 FC 6F 08 A9 FA 67 09 A9 F8 5F 0A A9 F6 57 0B A9 F4 4F 0C A9 FD 7B 0D A9 FD 43 03 91 "
        "F7 03 03 AA F4 03 02 AA"_sigv;
// Message::AllocPayload
inline constexpr SignatureView kMsgAlloc =
        "FF 03 01 D1 F6 57 01 A9 F4 4F 02 A9 FD 7B 03 A9 FD C3 00 91 28 1C 00 91 13 F1 7D 92 15 10 40 F9 "
        "B6 02 13 AB ?2 ?? ?? 54"_sigv;
// write mojo struct header {num_bytes=24, version=0}
inline constexpr RelRef kHdrInit24 = {
        "F6 03 00 91 E0 03 00 91 01 DA 81 52 61 98 A5 72 02 00 80 52 03 00 80 D2 ?? ?? ?? 9? C0 02 7D B2 "
        "01 03 80 52 ?? ?? ?? 9? F6 03 00 AA E8 0F 40 F9 00 01 00 8B ?? ?? ?? 9? E8 0F 40 F9 17 01 16 8B"_sigv,
        52,
        Ref::Bl};
// mojo Serialize(std::string)
inline constexpr SignatureView kSerString =
        "FF 43 01 D1 F6 57 02 A9 F4 4F 03 A9 FD 7B 04 A9 FD 03 01 91 F3 03 01 AA FF 7F 00 A9 FF 0B 00 F9 "
        "08 5C C0 39 ?8 ?? ?? 37 00 00 C0 3D E0 03 80 3D 08 08 40 F9 E8 0B 00 F9 E8 5F 40 39 E9 07 40 F9 "
        "1F 01 19 72 34 11 88 9A E8 00 80 12 9F 02 08 EB ?2 ?? ?? 54 95 22 00 11 68 02 40 F9 00 21 00 91 "
        "81 22 00 11 ?? ?? ?? 9? 60 06 00 F9 68 02 40 F9 08 0D 40 F9 08 01 00 8B 15 51 00 29 E9 5F 40 39"_sigv;
// mojo Serialize(pending_associated_remote)
inline constexpr SignatureView kSerRemote =
        "FF 03 01 D1 F6 57 01 A9 F4 4F 02 A9 FD 7B 03 A9 FD C3 00 91 F3 03 03 AA F5 03 02 AA F4 03 01 AA "
        "E1 03 00 AA E0 23 00 91"_sigv;
// InterfaceEndpointClient::Send
inline constexpr SignatureView kSendMsg =
        "FF 83 01 D1 F8 5F 02 A9 F6 57 03 A9 F4 4F 04 A9 FD 7B 05 A9 FD 43 01 91 F4 03 01 AA F5 03 00 AA "
        "E0 03 01 AA ?? ?? ?? 9?"_sigv;
// ScopedInterfaceEndpointHandle move ctor
inline constexpr SignatureView kSiehCopy =
        "F4 4F BE A9 FD 7B 01 A9 FD 43 00 91 F4 03 01 AA F3 03 00 AA 00 15 80 52 ?? ?? ?? 9? 00 E4 00 6F "
        "00 00 00 AD 00 00 01 AD"_sigv;
// mojo::Message::~Message
inline constexpr SignatureView kMsgDtor =
        "FF C3 00 D1 F4 4F 01 A9 FD 7B 02 A9 FD 83 00 91 F3 03 00 AA 00 30 40 F9 08 74 5E 92 ?9 ?? ?? ?0 "
        "1F 20 03 D5 29 ?? ?? F9 1F 01 09 EB ?0 ?? ?? 54"_sigv;
// base::Value::Dict::~Dict
inline constexpr SignatureView kDictDtor =
        "FF 43 01 D1 F8 5F 01 A9 F6 57 02 A9 F4 4F 03 A9 FD 7B 04 A9 FD 03 01 91 F3 03 00 AA 15 00 40 F9 "
        "?5 ?? ?? B5 E0 03 13 AA FD 7B 44 A9 F4 4F 43 A9 F6 57 42 A9 F8 5F 41 A9 FF 43 01 91 C0 03 5F D6 "
        "77 06 40 F9"_sigv;
// DevToolsFrontendHost stub vtable
inline constexpr RelRef kFhStubVtableRef = {
        "80 C2 00 91 E1 03 13 AA ?? ?? ?? 9? 80 E2 00 91 ?? ?? ?? 9? ?8 ?? ?? ?0 08 ?? ?? 91 88 22 00 F9 "
        "80 42 01 91 81 E2 00 91 ?? ?? ?? 9? 95 26 00 F9"_sigv,
        20,
        Ref::Adrp,
        24};
// stub vtable Accept wrapper
inline constexpr SignatureView kFhAcceptWrapper =
        "00 04 40 F9 ?0 ?? ?? B4 ?? ?? ?? 1? C0 03 5F D6 F4 4F BE A9 FD 7B 01 A9 FD 43 00 91 ?0 ?? ?? B4 "
        "F3 03 01 AA F4 03 00 AA 01 02 80 52 E2 03 13 AA"_sigv;
// RenderFrameHostImpl::ExecuteJavaScriptForTests
inline constexpr SignatureView kExecJsForTests =
        "FF 03 01 D1 F6 57 01 A9 F4 4F 02 A9 FD 7B 03 A9 FD C3 00 91 F3 03 03 AA F4 03 01 AA F5 03 00 AA "
        "FF 07 00 F9 E0 03 02 AA ?? ?? ?? 9? E6 03 00 AA E0 03 15 AA E1 03 14 AA 02 00 80 52"_sigv;

// IDMap<api::WebContents*>::Lookup
inline constexpr SignatureView kFromId =
        "09 18 40 F9 ?9 ?? ?? B4 08 20 40 F9 ?8 ?? ?? B4 2A 7C 40 93 2B 05 00 D1 3F 01 0B EA ?0 ?? ?? 54 "
        "EC 03 0A AA 3F 01 0A EB"_sigv;
// api::WebContents id->* table
inline constexpr RelRef kWebContentsTableRef = {
        "E1 03 00 AA ?8 ?? ?? ?0 08 ?? ?? 91 08 C1 BF 38 ?8 ?? ?? 36 ?0 ?? ?? ?0 00 ?? ?? 91 ?? ?? ?? 1? "
        "FF 83 00 D1 FD 7B 01 A9 FD 43 00 91 ?0 ?? ?? ?0 00 ?? ?? 91 A1 C3 1F B8"_sigv,
        20,
        Ref::Adrp,
        24};
// InspectableWebContentsView::ShowDevTools
inline constexpr SignatureView kIswcShowDevTools =
        "F6 57 BD A9 F4 4F 01 A9 FD 7B 02 A9 FD 83 00 91 08 30 4D 39 ?8 ?? ?? 36 FD 7B 42 A9 F4 4F 41 A9 "
        "F6 57 C3 A8 C0 03 5F D6"_sigv;
// views::View::LayoutImmediately
inline constexpr SignatureView kIswcLayout =
        "FF 43 02 D1 FC 6F 03 A9 FA 67 04 A9 F8 5F 05 A9 F6 57 06 A9 F4 4F 07 A9 FD 7B 08 A9 FD 03 02 91 "
        "F3 03 00 AA 48 14 80 52"_sigv;
// InspectableWebContentsView::CloseDevTools
inline constexpr SignatureView kIswcCloseDevTools =
        "FF C3 00 D1 F4 4F 01 A9 FD 7B 02 A9 FD 83 00 91 08 30 4D 39 1F 05 00 71 ?1 ?? ?? 54 F3 03 00 AA "
        "1F 30 0D 39 00 88 41 F9"_sigv;
// InspectableWebContentsView::SetIsDocked
inline constexpr SignatureView kIswcSetIsDocked =
        "F8 5F BC A9 F6 57 01 A9 F4 4F 02 A9 FD 7B 03 A9 FD C3 00 91 FF 83 08 D1 F3 03 02 AA F5 03 01 AA "
        "F4 03 00 AA ?? ?? ?? 9?"_sigv;
// InspectableWebContents::CloseDevTools
inline constexpr SignatureView kIswcCloseDevToolsOrch =
        "F4 4F BE A9 FD 7B 01 A9 FD 43 00 91 F3 03 00 AA 08 A4 4B A9 ?9 ?? ?? B4 7F 62 03 39 ?8 ?? ?? B4 "
        "60 6A 40 F9 ?? ?? ?? 9?"_sigv;
// api::WebContents::CloseDevTools (inspectable_web_contents_ offset)
inline constexpr ImmRef kApiWcIswcOffAnchor = {
        "F4 4F BE A9 FD 7B 01 A9 FD 43 00 91 08 E4 40 B9 1F 0D 00 71 ?0 ?? ?? 54 F3 03 00 AA 00 ?? ?? F9 "
        "?0 ?? ?? B4 ?? ?? ?? 9? ?0 ?? ?? 34 68 E6 40 B9 1F 0D 00 71 ?1 ?? ?? 54"_sigv,
        28,
        Imm::LdrImm};
// api::WebContents::FromOrCreate
inline constexpr SignatureView kFromOrCreate =
        "FF 83 01 D1 F6 57 03 A9 F4 4F 04 A9 FD 7B 05 A9 FD 43 01 91 F5 03 01 AA F3 03 00 AA ?1 ?? ?? B4 "
        "?8 ?? ?? ?0 01 ?? ?? F9"_sigv;
// api::WebContents::PreHandleKeyboardEvent
inline constexpr SignatureView kPreHandleKeyboard =
        "FF C3 02 D1 F4 4F 09 A9 FD 7B 0A A9 FD 83 02 91 F4 03 02 AA F3 03 00 AA 00 A0 04 91 E1 03 02 AA "
        "?? ?? ?? 9? ?0 ?? ?? 37"_sigv;

// DevToolsAgentHost::GetOrCreateFor
inline constexpr SignatureView kGetOrCreateFor =
        "00 40 11 B1 ?0 ?? ?? 54 ?? ?? ?? 1? C0 03 5F D6"_sigv;
// DevToolsAgentHostImpl::DispatchProtocolMessage(client, span)
inline constexpr SignatureView kDispatchProtoSend =
        "08 24 44 A9 2A 01 08 EB ?0 ?? ?? 54 4B FD 44 93 0A 00 80 92 6C FD 41 D3 0D 11 0C 8B AE 05 41 F8 "
        "4F 05 4B CA 6B 01 0F 8B DF 01 01 EB 6B 31 8C 9A"_sigv;

// WebContentsImpl::GetBrowserContext
inline constexpr SignatureView kGetBrowserContext =
        "FD 7B BF A9 FD 03 00 91 08 00 40 F9 08 15 40 F9 ?9 ?? ?? ?0 29 ?? ?? 91 1F 01 09 EB ?1 ?? ?? 54 "
        "00 A0 08 91 08 00 40 F9 01 09 40 F9"_sigv;
// WebContents::CreateParams::CreateParams
inline constexpr SignatureView kCreateParams =
        "FF 03 01 D1 F4 4F 02 A9 FD 7B 03 A9 FD C3 00 91 F3 03 01 AA F4 03 00 AA E0 03 00 91 E1 03 02 AA "
        "?? ?? ?? 9? E3 03 00 91"_sigv;
// WebContents::Create
inline constexpr SignatureView kWcCreate =
        "FF C3 00 D1 F4 4F 01 A9 FD 7B 02 A9 FD 83 00 91 F4 03 00 AA F3 03 08 AA 01 14 40 B9 3F 08 00 31 "
        "?0 ?? ?? 54 80 12 40 B9"_sigv;
// GURL::GURL(std::string_view)
inline constexpr SignatureView kGurlCtor =
        "FF 03 02 D1 F8 5F 04 A9 F6 57 05 A9 F4 4F 06 A9 FD 7B 07 A9 FD C3 01 91 F5 03 02 AA F6 03 01 AA "
        "F3 03 00 AA 1F 7C 00 A9"_sigv;
// LoadURLParams::LoadURLParams(GURL)
inline constexpr SignatureView kLoadUrlParams =
        "F4 4F BE A9 FD 7B 01 A9 FD 43 00 91 F3 03 00 AA ?? ?? ?? 9? 1F E0 01 39 1F 20 02 39 08 00 80 12 "
        "08 90 00 B9 1F 60 02 39"_sigv;
// NavigationControllerImpl::LoadURLWithParams
inline constexpr SignatureView kLoadUrlWithParams =
        "FF C3 01 D1 F8 5F 03 A9 F6 57 04 A9 F4 4F 05 A9 FD 7B 06 A9 FD 83 01 91 F4 03 01 AA F3 03 00 AA "
        "?? ?? ?? 9? F5 03 00 AA 68 26 80 52"_sigv;

// BundledDataSource::StartBundledDataRequest
inline constexpr SignatureView kBundledStartDataReq =
        "FF 43 06 D1 FC 6F 14 A9 F8 5F 15 A9 F6 57 16 A9 F4 4F 17 A9 FD 7B 18 A9 FD 03 06 91 F3 03 01 AA "
        "FF 0B 01 A9 FF 7F 00 A9"_sigv;
// RefCountedStaticMemory(span)
inline constexpr SignatureView kRefCountedMemCtor =
        "1F 08 00 B9 ?8 ?? ?? ?0 08 ?? ?? 91 08 00 00 F9 28 74 5E 92 ?9 ?? ?? ?0 1F 20 03 D5 29 ?? ?? F9 "
        "1F 01 09 EB ?0 ?? ?? 54 01 08 01 A9 C0 03 5F D6"_sigv;
// OnceCallback<void(scoped_refptr<RefCountedMemory>)>::Run
inline constexpr SignatureView kCallbackRun =
        "FF 83 00 D1 FD 7B 01 A9 FD 43 00 91 E8 03 00 AA E1 07 00 F9 00 00 40 F9 ?0 ?? ?? B4 E0 03 00 F9 "
        "1F 01 00 F9 08 04 40 F9 E1 23 00 91 00 01 3F D6 E0 03 00 91 ?? ?? ?? 9? E0 07 40 F9 ?0 ?? ?? B4 "
        "08 20 00 91 09 00 80 12 08 01 E9 B8 1F 05 00 71 ?1 ?? ?? 54 08 00 40 F9 08 05 40 F9"_sigv;
// BrotliDecoderDecompress
inline constexpr SignatureView kBrotliDecompress =
        "FC 6F BC A9 F6 57 01 A9 F4 4F 02 A9 FD 7B 03 A9 FD C3 00 91 FF 07 40 D1 FF 43 11 D1 F4 03 03 AA "
        "F3 03 02 AA F5 03 01 AA"_sigv;

// RawPtrBackupRefImpl::AcquireInternal
inline constexpr SignatureView kBrpAcquire =
        "08 84 55 D3 ?9 ?? ?? ?0 29 ?? ?? 91 2D 79 68 78 0C A8 6B 92 AA A9 6B D3 ?8 ?? ?? ?0 1F 20 03 D5 "
        "0B ?? ?? F9 ?8 ?? ?? ?0 08 ?? ?? F9 08 01 80 B9 ?9 ?? ?? ?0 29 ?? ?? F9 29 01 40 F9 CE FF 9F 52"_sigv;
// BRP pool base global
inline constexpr RelRef kBrpPoolBaseRef = {
        "E1 03 13 AA ?? ?? ?? 9? F3 03 00 AA ?0 ?? ?? B4 88 76 5E 92 ?9 ?? ?? ?0 1F 20 03 D5 29 ?? ?? F9 "
        "1F 01 09 EB ?1 ?? ?? 54 E0 03 14 AA ?? ?? ?? 9? ?? ?? ?? 1? 14 00 80 D2 ?? ?? ?? 1?"_sigv,
        20,
        Ref::Adrp,
        28};

// AttachSession auto_attacher_ (LDR X8, [X19, #0x1A8] -> LDR X8, [X19, #0x1C0])
inline constexpr BytePatch kAutoAttachWiring = {
        "68 02 40 F9 09 19 40 F9 E8 43 00 91 E0 03 13 AA 20 01 3F D6 68 ?? ?? F9 E8 07 00 F9 E1 03 00 91 "
        "E2 43 00 91 E3 23 00 91 A4 63 00 D1 E0 03 14 AA"_sigv,
        20,
        4,
        {0x68, 0xD6, 0x40, 0xF9},
        {0x68, 0xE2, 0x40, 0xF9}};

inline constexpr const char* kNameDevToolsSessionHost  = "blink.mojom.DevToolsSessionHost";
inline constexpr const char* kNameDevToolsSession      = "blink.mojom.DevToolsSession";
inline constexpr const char* kNameDevToolsFrontend     = "blink.mojom.DevToolsFrontend";
inline constexpr const char* kNameDevToolsFrontendHost = "blink.mojom.DevToolsFrontendHost";

// generic mojo MessageToMethodName_
inline constexpr SignatureView kCbMethodName =
        "08 0C 40 F9 ?9 ?? ?? ?0 29 ?? ?? 91 08 41 40 39 ?A ?? ?? ?0 4A ?? ?? 91 1F 01 1F 72"_sigv;
// SSLConfigClient MessageToMethodInfo_
inline constexpr SignatureView kCbMethodInfo =
        "08 0C 40 F9 08 0D 40 B9 ?9 ?? ?? ?0 1F 20 03 D5 AA 74 82 52 4A 6F AE 72 1F 01 0A 6B 20 01 9F 9A"_sigv;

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
        "08 50 40 B9 1F 09 00 71 ?1 ?? ?? 54 F5 03 01 AA F6 03 00 AA FF 03 00 F9 E1 03 00 91 00 00 80 D2 "
        "?? ?? ?? 9? F4 03 00 AA E0 03 00 91 ?? ?? ?? 9?"_sigv,
        32,
        Ref::Bl};
inline constexpr SignatureView kGetForId =
        "F8 5F BC A9 F6 57 01 A9 F4 4F 02 A9 FD 7B 03 A9 FD C3 00 91 F3 03 00 AA ?4 ?? ?? ?0 94 ?? ?? 91 "
        "88 C2 BF 38 ?8 ?? ?? 36"_sigv;
inline constexpr SignatureView kDetachInternal =
        "FF C3 01 D1 F8 5F 03 A9 F6 57 04 A9 F4 4F 05 A9 FD 7B 06 A9 FD 83 01 91 F4 03 01 AA F3 03 00 AA "
        "28 00 40 F9 08 1D 40 F9"_sigv;
inline constexpr RelRef kAddAllAgentHostsCall = {
        "FF FF 00 A9 FF 0F 00 F9 F7 23 00 91 E0 23 00 91 ?? ?? ?? 9? F8 E7 40 A9 ?? ?? ?? 1? 01 87 40 F8 "
        "E0 03 14 AA ?? ?? ?? 9?"_sigv,
        16,
        Ref::Bl};
inline constexpr SignatureView kAddObserver =
        "FF 43 01 D1 F6 57 02 A9 F4 4F 03 A9 FD 7B 04 A9 FD 03 01 91 F3 03 00 AA 08 00 40 F9 08 09 40 F9 "
        "00 01 3F D6 ?0 ?? ?? 35"_sigv;
inline constexpr SignatureView kRemoveObserver =
        "F4 4F BE A9 FD 7B 01 A9 FD 43 00 91 F3 03 00 AA 08 00 40 F9 08 09 40 F9 00 01 3F D6 ?0 ?? ?? 35 "
        "?8 ?? ?? ?0 08 ?? ?? 91"_sigv;
inline constexpr SignatureView kCreateChildSession =
        "FF 03 03 D1 FA 67 07 A9 F8 5F 08 A9 F6 57 09 A9 F4 4F 0A A9 FD 7B 0B A9 FD C3 02 91 F6 03 05 AA "
        "F7 03 04 AA F8 03 03 AA F9 03 02 AA F5 03 01 AA F4 03 00 AA"_sigv;
inline constexpr RelRef kChildSessionCtorCall = {
        "00 38 80 52 ?? ?? ?? 9? F3 03 00 AA E1 03 18 AA E2 03 15 AA E3 03 14 AA E4 03 17 AA ?? ?? ?? 9? "
        "BF 83 1B F8 F6 1B 00 F9 00 A0 05 91 E1 C3 00 91"_sigv,
        28,
        Ref::Bl};
inline constexpr RelRef kChildSessionMapIdxCall = {
        "FA 67 47 A9 FF 03 03 91 C0 03 5F D6 80 42 05 91 E1 03 15 AA ?? ?? ?? 9? F5 03 00 AA 68 76 5E 92 "
        "?6 ?? ?? ?0 D6 ?? ?? 91 C9 06 40 F9 1F 01 09 EB"_sigv,
        20,
        Ref::Bl};
inline constexpr SignatureView kTargetSessionDetach =
        "FF C3 01 D1 F6 57 04 A9 F4 4F 05 A9 FD 7B 06 A9 FD 83 01 91 F4 03 01 AA F3 03 00 AA 08 80 40 A9 "
        "15 45 40 F9 08 00 40 F9"_sigv;
inline constexpr SignatureView kTargetSessionDtor =
        "F6 57 BD A9 F4 4F 01 A9 FD 7B 02 A9 FD 83 00 91 F3 03 00 AA ?8 ?? ?? ?0 08 ?? ?? 91 08 00 00 F9 "
        "00 08 40 F9 ?0 ?? ?? B4"_sigv;
inline constexpr SignatureView kTargetGetTargets =
        "FF 03 02 D1 F8 5F 04 A9 F6 57 05 A9 F4 4F 06 A9 FD 7B 07 A9 FD C3 01 91 F3 03 08 AA 08 50 40 B9 "
        "?8 ?? ?? 34 F4 03 02 AA"_sigv;
inline constexpr RelRef kTargetFilterDefaultCall = {
        "?? ?? ?? 1? 3F 00 00 F9 E8 03 00 91 ?? ?? ?? 9? ?? ?? ?? 1? 3F 00 00 F9 00 03 80 52 ?? ?? ?? 9? "
        "A8 0A 40 F9 A0 02 C0 3D"_sigv,
        12,
        Ref::Bl};
inline constexpr RelRef kTargetFilterMatchTypeCall = {
        "E9 AB 40 A9 1F 01 00 F1 21 41 94 9A 1F 01 00 71 42 41 88 9A E0 03 13 AA ?? ?? ?? 9? F3 03 00 AA "
        "E8 7F C0 39 ?8 ?? ?? 36 E0 07 40 F9 E8 0F 40 F9 01 F9 40 92 ?? ?? ?? 9? E0 03 13 AA FD 7B 43 A9 "
        "F4 4F 42 A9 FF 03 01 91 C0 03 5F D6 FF C3 01 D1"_sigv,
        24,
        Ref::Bl};
inline constexpr RelRef kCreateTargetInfoCall = {
        "96 02 40 F9 E0 02 40 F9 E8 E3 00 91 ?? ?? ?? 9? C0 A2 40 A9 1F 00 08 EB ?2 ?? ?? 54 ?0 ?? ?? B4 "
        "E8 1F 40 F9 FF 1F 00 F9"_sigv,
        12,
        Ref::Bl};
inline constexpr SignatureView kTargetSetDiscover =
        "FF C3 02 D1 FA 67 06 A9 F8 5F 07 A9 F6 57 08 A9 F4 4F 09 A9 FD 7B 0A A9 FD 83 02 91 F3 03 08 AA "
        "08 50 40 B9 ?8 ?? ?? 34"_sigv;
inline constexpr RelRef kTargetHostCreatedCall = {
        "?3 ?? ?? 54 ?0 ?? ?? 54 E8 06 40 F9 ?8 ?? ?? B5 F6 22 00 91 ?? ?? ?? 1? 20 00 20 D4 00 C0 00 D1 "
        "?? ?? ?? 1?"_sigv,
        32,
        Ref::Bl};
inline constexpr SignatureView kGetOrCreateWcFor =
        "F4 4F BE A9 FD 7B 01 A9 FD 43 00 91 F3 03 00 AA ?? ?? ?? 9? ?0 ?? ?? B4 FD 7B 41 A9 F4 4F C2 A8 "
        "C0 03 5F D6 00 36 80 52"_sigv;
inline constexpr char kNodeGetCurrentEventLoopExport[] = "_ZN4node19GetCurrentEventLoopEPN2v87IsolateE";

} // namespace ndt::sym
