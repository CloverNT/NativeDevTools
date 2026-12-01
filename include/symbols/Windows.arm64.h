#pragma once
namespace ndt::sym {

inline constexpr const char* kModule       = "QQNT.dll";
inline constexpr const char* kTextSection  = ".text";
inline constexpr const char* kRdataSection = ".rdata";

#define NDT_HOOK_ATTACH_TO_AGENT_CALL 0
#define NDT_HOOK_FORCE_DETACH_ALL_SESSIONS 0
#define NDT_HOOK_FH_IMPL_DISPATCH 0
#define NDT_CALLBACK_BY_VALUE 0
#define NDT_SESSION_MODE_FROM_ANCHOR 0
#define NDT_HAS_SIEH_DTOR 0

// DevToolsAgentHostImpl::AttachClient
inline constexpr SignatureView kAttachClient =
        "F3 53 BE A9 FD 7B 01 A9 FD 43 00 91 08 24 44 A9 F3 03 01 AA 2A 01 08 EB ?? ?? ?? 54 4B FD 44 93"_sigv;
// operator new(size)
inline constexpr SignatureView kOperatorNew =
        "7F 23 03 D5 F3 0F 1F F8 FD 7B BF A9 FD 03 00 91 F3 03 00 AA ?? ?? ?? 1? E0 03 13 AA ?? ?? ?? 9? "
        "?0 ?? ?? 34 E0 03 13 AA ?? ?? ?? 9? ?0 ?? ?? B4"_sigv;
// DevToolsSession::DevToolsSession(client, mode)
inline constexpr SignatureView kSessionCtor =
        "F3 53 BD A9 F5 5B 01 A9 FD 7B 02 A9 FD 83 00 91 ?8 ?? ?? ?0 08 ?? ?? 91 F6 03 00 AA C8 8E 00 F8 "
        "?8 ?? ?? ?0 08 ?? ?? 91 29 74 5E 92 F4 03 02 2A"_sigv;
// WebContentsDevToolsAgentHost::AttachSession
inline constexpr SignatureView kAttachSession =
        "FF 83 01 D1 F3 53 03 A9 F5 5B 04 A9 FD 7B 05 A9 FD 43 01 91 ?8 ?? ?? ?0 F4 03 00 AA 00 40 06 91 "
        "08 ?? ?? F9 F3 03 01 AA"_sigv;
// RenderFrameDevToolsAgentHost::AttachSession
inline constexpr SignatureView kAttachSessionFull =
        "FF C3 04 D1 F3 53 0D A9 F5 5B 0E A9 F7 63 0F A9 F9 6B 10 A9 FB 73 11 A9 FD 7B 12 A9 FD 83 04 91 "
        "?8 ?? ?? ?0 F3 03 00 AA F4 03 01 AA 08 ?? ?? F9 A8 03 1A F8 15 ?? ?? F9"_sigv;
// DevToolsSession deleting dtor, via its BL in AttachClient
inline constexpr RelRef kSessionDtor = {
        "08 00 40 F9 00 38 80 52 14 C1 5F B8 ?? ?? ?? 9? E1 03 13 AA E2 03 14 2A ?? ?? ?? 9? ?0 ?? ?? B4 "
        "21 00 80 52 ?? ?? ?? 9? E0 03 1F 2A"_sigv,
        36,
        Ref::Bl};
// sized operator delete(ptr, size)
inline constexpr SignatureView kOperatorDelete =
        "FD 7B BF A9 FD 03 00 91 ?8 ?? ?? ?0 ?9 ?? ?? ?0 08 ?? ?? F9 03 21 40 F9 28 ?? ?? F9 EF 03 03 AA "
        "00 01 3F D6 E2 03 1F AA FD 7B C1 A8 60 00 1F D6"_sigv;
// DevToolsAgentHostImpl::ForceDetachAllSessionsImpl
inline constexpr SignatureView kForceDetachAll =
        "F3 53 BD A9 F5 5B 01 A9 FD 7B 02 A9 FD 83 00 91 F3 03 01 AA F4 03 00 AA 20 00 00 F9 ?0 ?? ?? B4 "
        "80 22 00 91 ?? ?? ?? 9? 88 A6 42 A9 1F 01 09 EB"_sigv;
// electron::api::Debugger::Detach
inline constexpr SignatureView kDebuggerDetach =
        "F3 0F 1E F8 FD FB 00 A9 FD 23 00 91 F3 03 00 AA 00 24 40 F9 ?0 ?? ?? B4 61 42 00 91 ?? ?? ?? 9? "
        "60 42 00 91"_sigv;
// DevToolsSession::AddHandler
inline constexpr SignatureView kAddHandler =
        "F3 53 BD A9 F5 0B 00 F9 FD FB 01 A9 FD 63 00 91 F4 03 00 AA 20 00 40 F9 ?5 ?? ?? ?0 A9 ?? ?? F9 "
        "F3 03 01 AA 81 7A 40 F9 08 00 40 F9 08 09 40 F9 EF 03 08 AA 20 01 3F D6 00 01 3F D6"_sigv;
// StorageHandler::ctor
inline constexpr RelRef kStorageCtorCall = {
        "00 1F 80 52 ?? ?? ?? 9? E1 03 13 AA E2 03 18 AA ?? ?? ?? 9? E0 ?? ?? F9 E1 ?? ?? 91 E0 03 14 AA "
        "?? ?? ?? 9? 80 12 40 F9"_sigv,
        16,
        Ref::Bl};
// ServiceWorkerHandler::ctor
inline constexpr RelRef kSvcWorkerCtorCall = {
        "00 0E 80 52 ?? ?? ?? 9? ?? ?? ?? 9? E0 ?? ?? F9 E1 ?? ?? 91 E0 03 14 AA ?? ?? ?? 9? 80 62 00 91 "
        "?? ?? ?? 9? F8 03 00 AA 00 1F 80 52"_sigv,
        8,
        Ref::Bl};
// InspectorHandler::ctor
inline constexpr RelRef kInspectorCtorCall = {
        "00 09 80 52 ?? ?? ?? 9? ?? ?? ?? 9? E0 ?? ?? F9 E1 ?? ?? 91 E0 03 14 AA ?? ?? ?? 9? 00 0C 80 52 "
        "?? ?? ?? 9? 61 62 01 91"_sigv,
        8,
        Ref::Bl};

// RFDAH::UpdateRendererChannel
inline constexpr SignatureView kUpdateRenderer =
        "FF C3 02 D1 F3 53 08 A9 F5 4B 00 F9 FD FB 09 A9 FD 63 02 91 ?? ?? ?? ?? F3 03 00 AA F4 03 01 2A "
        "08 ?? ?? F9 A8 03 1E F8 1F ?? ?? 79 A0 03 01 D1 BF 7F 3C A9 ?? ?? ?? 9?"_sigv;
// DevToolsRendererChannel::SetRendererInternal(agent, process_id, rfh, force_using_io)
inline constexpr SignatureView kSetRendererInternal =
        "FF 03 02 D1 F3 53 02 A9 F5 5B 03 A9 F7 63 04 A9 F9 6B 05 A9 FB 33 00 F9 FD FB 06 A9 FD A3 01 91 "
        "?? ?? ?? ?? F4 03 00 AA F3 03 04 2A 08 ?? ?? F9 F6 03 03 AA F5 03 01 AA E8 0F 00 F9 00 74 40 F9"_sigv;
// ScopedInterfaceEndpointHandle default ctor
inline constexpr SignatureView kSiehCtor =
        "F3 0F 1E F8 FD FB 00 A9 FD 23 00 91 F3 03 00 AA 00 0E 80 52 ?? ?? ?? 9? 00 E4 00 6F 08 00 80 12 "
        "1F 7C 06 A9 08 60 00 B9 60 02 00 F9"_sigv;
// SIEH::CreatePairPendingAssociation
inline constexpr SignatureView kCreatePair =
        "FF 83 02 D1 F3 53 04 A9 F5 5B 05 A9 F7 63 06 A9 F9 6B 07 A9 FB 73 08 A9 FD 7B 09 A9 FD 43 02 91 "
        "?? ?? ?? ?? F6 03 00 AA 00 0E 80 52 08 ?? ?? F9 F4 03 01 AA E8 1F 00 F9 ?? ?? ?? 9? 00 E4 00 6F "
        "F7 03 00 AA 13 00 80 12"_sigv;
// AssociatedReceiverBase::BindImpl
inline constexpr SignatureView kHostBind =
        "FF C3 02 D1 F3 53 05 A9 F5 5B 06 A9 F7 63 07 A9 F9 6B 08 A9 FB 73 09 A9 FD 7B 0A A9 FD 83 02 91 "
        "?? ?? ?? ?? A0 07 C0 3D F4 03 01 AA 08 ?? ?? F9 F9 03 00 AA BC 13 40 F9 E0 C3 00 91 E1 03 06 AA "
        "F5 03 07 2A F6 03 05 AA F7 03 04 AA F3 03 03 AA F8 03 02 AA"_sigv;
// AssociatedInterfacePtrStateBase::Bind
inline constexpr SignatureView kSessBind =
        "FF 43 02 D1 F3 53 04 A9 F5 5B 05 A9 F7 63 06 A9 F9 6B 07 A9 FD 7B 08 A9 FD 03 02 91 ?? ?? ?? ?? "
        "F8 03 00 AA F4 03 01 AA 08 ?? ?? F9 E1 03 04 AA F5 03 07 AA F6 03 06 AA F7 03 05 AA F3 03 03 AA "
        "E8 1F 00 F9 02 08 00 B9"_sigv;
// InterfacePtrStateBase::Bind
inline constexpr SignatureView kIoBind =
        "FF 03 01 D1 F3 13 00 F9 FD FB 02 A9 FD A3 00 91 ?? ?? ?? ?? 08 40 00 91 F3 03 00 AA 29 ?? ?? F9 "
        "3F 00 08 EB A9 03 1F F8 ?0 ?? ?? 54 00 01 40 F9 ?0 ?? ?? B5 29 00 40 F9 3F 00 00 F9 09 01 00 F9 "
        "28 08 40 B9"_sigv;
// MojoCreateMessagePipe
inline constexpr SignatureView kMojoCreatePipe =
        "FD 7B BF A9 FD 03 00 91 ?? ?? ?? ?? 08 ?? ?? B9 1F A5 00 71 ?3 ?? ?? 54 ?? ?? ?? ?? ?? ?? ?? ?? "
        "03 ?? ?? F9 28 ?? ?? F9 EF 03 03 AA 00 01 3F D6 FD 7B C1 A8 60 00 1F D6 ?? ?? ?? 9? 80 01 80 52 "
        "FD 7B C1 A8 C0 03 5F D6"_sigv;
// mojo::internal::PassThroughFilter ctor
inline constexpr SignatureView kPassThroughCtor =
        "?8 ?? ?? ?0 08 ?? ?? 91 08 00 00 F9 C0 03 5F D6 FF C3 01 D1 F3 53 03 A9 F5 5B 04 A9 F7 63 05 A9 "
        "FD 7B 06 A9 FD 83 01 91 ?? ?? ?? ?? F3 03 00 AA ?? ?? ?? ?? 00 ?? ?? 91 08 ?? ?? F9 F4 03 01 AA"_sigv;
// DevToolsSession::Proxy ctor
inline constexpr SignatureView kProxyCtor =
        "?8 ?? ?? ?0 08 ?? ?? 91 08 04 00 A9 C0 03 5F D6 FF 83 01 D1 F3 53 03 A9 F5 5B 04 A9 FD 7B 05 A9 "
        "FD 43 01 91 ?? ?? ?? ?? F4 03 01 AA F3 03 00 AA 08 ?? ?? F9 E8 17 00 F9 28 0C 40 F9 08 0D 40 B9 "
        "1F 05 00 71"_sigv;
// DevToolsAgent::Proxy::AttachDevToolsSession
inline constexpr SignatureView kAttachSend =
        "FF C3 04 D1 F3 53 0D A9 F5 5B 0E A9 F7 63 0F A9 F9 6B 10 A9 FB 73 11 A9 FD 7B 12 A9 FD 83 04 91 "
        "?? ?? ?? ?? 00 E4 00 6F E7 1F 00 B9 08 ?? ?? F9 E6 07 00 B9 F4 03 03 AA FC 03 02 AA F6 03 01 AA "
        "FB 03 00 AA"_sigv;

// NavigationRequest::ReadyToCommitNavigation
inline constexpr SignatureView kReadyToCommit =
        "F3 53 BA A9 F5 5B 01 A9 F7 63 02 A9 F9 6B 03 A9 FB 73 04 A9 FD 7B 05 A9 FD 43 01 91 FF 83 0B D1 "
        "?8 ?? ?? ?0 ?8 ?? ?? ?0 F5 03 01 2A 08 ?? ?? F9 F3 03 00 AA"_sigv;
// NavigationRequest::GetRenderFrameHost
inline constexpr SignatureView kGetRenderFrameHost =
        "F3 0F 1E F8 FD FB 00 A9 FD 23 00 91 08 ?? ?? 39 F3 03 00 AA ?8 ?? 0? 37 68 ?? ?? B9 1F 11 00 71 "
        "?D ?? ?? 54 68 ?? ?? 39 1F 05 00 71 ?1 ?? ?? 54 60 ?? ?? 91 ?? ?? ?? 9? ?0 ?? 0? 36 60 ?? ?? F9"_sigv;
// RenderFrameHostImpl::GetRemoteAssociatedInterfaces
inline constexpr SignatureView kGetRemoteAssoc =
        "FF 83 06 D1 F3 53 17 A9 FC C3 00 F9 FD FB 18 A9 FD 23 06 91 ?8 ?? ?? ?0 F3 03 00 AA 08 ?? ?? F9 "
        "A8 03 1E F8 00 ?? ?? F9 ?0 ?? ?? B4 ?8 ?? ?? ?0"_sigv;
// AssociatedInterfaceProvider_Proxy::GetAssociatedInterface
inline constexpr RelRef kGetAssocProxyCall = {
        "B5 0A 40 F9 E0 03 00 91 E1 03 13 AA ?? ?? ?? 9? E0 23 00 91 E1 03 00 91 ?? ?? ?? 9? E0 03 00 91 "
        "?? ?? ?? 9? E2 23 00 91 E0 03 15 AA E1 03 14 AA ?? ?? ?? 9? E0 03 13 AA ?? ?? ?? 9?"_sigv,
        48,
        Ref::Bl};
// mojo::Message::Message
inline constexpr SignatureView kMojoMsgCtor =
        "FF C3 03 D1 F3 53 09 A9 F5 5B 0A A9 F7 63 0B A9 F9 6B 0C A9 FB 6B 00 F9 FD FB 0D A9 FD 63 03 91 "
        "?8 ?? ?? ?0 F6 03 03 AA F4 03 02 2A 08 ?? ?? F9 F5 03 01 2A F3 03 00 AA A8 03 1B F8 1F 84 00 F8"_sigv;
// Message::AllocPayload
inline constexpr SignatureView kMsgAlloc =
        "FF 03 01 D1 F3 53 01 A9 F5 5B 02 A9 FD 7B 03 A9 FD C3 00 91 ?8 ?? ?? ?0 29 1C 00 91 08 ?? ?? F9 "
        "34 F1 7D 92 E8 07 00 F9 15 10 40 F9 B6 02 14 AB ?2 ?? ?? 54 08 0C 40 F9"_sigv;
// mojo Serialize(std::string)
inline constexpr SignatureView kSerString =
        "FF 43 01 D1 F3 53 02 A9 F5 1B 00 F9 FD FB 03 A9 FD E3 00 91 ?8 ?? ?? ?0 F3 03 01 AA 08 ?? ?? F9 "
        "E8 0F 00 F9 08 00 40 39 FF 7F 00 A9 FF 0B 00 F9 ?8 ?? 0? 36 02 84 40 A9 E0 03 00 91 ?? ?? ?? 9?"_sigv;
// mojo Serialize(pending_associated_remote)
inline constexpr SignatureView kSerRemote =
        "FF 43 01 D1 F3 53 01 A9 F5 5B 02 A9 F7 1B 00 F9 FD FB 03 A9 FD E3 00 91 ?8 ?? ?? ?0 F4 03 00 AA "
        "F5 03 01 2A 08 ?? ?? F9 E0 03 00 91 E1 03 14 AA F3 03 03 AA F6 03 02 AA E8 07 00 F9 ?? ?? ?? 9? "
        "E0 03 00 91 ?? ?? ?? 9? ?0 ?? 0? 36"_sigv;
// InterfaceEndpointClient::Send
inline constexpr SignatureView kSendMsg =
        "FF 83 01 D1 F3 53 02 A9 F5 5B 03 A9 F7 23 00 F9 FD FB 04 A9 FD 23 01 91 ?8 ?? ?? ?0 F5 03 00 AA "
        "E0 03 01 AA 08 ?? ?? F9 F4 03 01 AA E8 0F 00 F9 ?? ?? ?? 9? 88 0E 40 F9"_sigv;
// write mojo struct header
inline constexpr SignatureView kHdrInit24 = "08 03 80 52 08 00 00 F9 C0 03 5F D6 FF ?? ?? D1"_sigv;
// ScopedInterfaceEndpointHandle move ctor
inline constexpr SignatureView kSiehCopy =
        "F3 53 BE A9 FD 7B 01 A9 FD 43 00 91 F4 03 00 AA 00 0E 80 52 F3 03 01 AA ?? ?? ?? 9? 00 E4 00 6F "
        "08 00 80 12 1F 7C 06 A9 08 60 00 B9 80 02 00 F9"_sigv;
// mojo::Message::~Message
inline constexpr SignatureView kMsgDtor =
        "F3 53 BD A9 F5 0B 00 F9 FD FB 01 A9 FD 63 00 91 F3 03 00 AA ?8 ?? ?? ?0 00 30 40 F9 08 ?? ?? F9 "
        "09 74 5E 92 3F 01 08 EB ?0 ?? ?? 54 75 26 40 F9"_sigv;
// base::Value::Dict::~Dict
inline constexpr SignatureView kDictDtor =
        "FF 43 01 D1 F3 53 01 A9 F5 5B 02 A9 F7 63 03 A9 FD 7B 04 A9 FD 03 01 91 ?8 ?? ?? ?0 08 ?? ?? F9 "
        "E8 07 00 F9 15 00 40 F9 ?5 ?? ?? B5 ?8 ?? ?? ?0 E9 07 40 F9 08 ?? ?? F9 1F 01 09 EB ?1 ?? ?? 54 "
        "FD 7B 44 A9 F7 63 43 A9 F5 5B 42 A9 F3 53 41 A9 FF 43 01 91 C0 03 5F D6 08 04 40 F9 F3 03 00 AA "
        "E0 03 15 AA BF 02 08 EB ?0 ?? ?? 54 16 81 00 D1 ?7 ?? ?? ?0 F7 ?? ?? 91 ?8 ?? ?? ?0 ?? ?? ?? 1?"_sigv;
// DevToolsFrontendHost stub vtable
inline constexpr RelRef kFhStubVtableRef = {
        "?8 ?? ?? ?0 08 ?? ?? 91 80 ?? ?? 91 81 ?? ?? 91 88 ?? ?? F9 ?? ?? ?? 9? E0 03 14 AA 95 ?? ?? F9"_sigv,
        0,
        Ref::Adrp,
        4};
// stub vtable Accept wrapper
inline constexpr SignatureView kFhAcceptWrapper =
        "00 04 40 F9 40 00 00 B4 ?? ?? ?? 1? C0 03 5F D6 F3 53 BE A9 FD 7B 01 A9 FD 43 00 91 ?0 ?? ?? B4 "
        "F3 03 01 AA 01 02 80 52 F4 03 00 AA E2 03 13 AA"_sigv;
// RenderFrameHostImpl::ExecuteJavaScriptForTests
inline constexpr SignatureView kExecJsForTests =
        "FF 43 01 D1 F3 53 02 A9 F5 5B 03 A9 FD 7B 04 A9 FD 03 01 91 ?8 ?? ?? ?0 F5 03 01 AA F6 03 00 AA "
        "08 ?? ?? F9 E0 43 00 91 E1 23 00 91 F3 03 03 2A F4 03 02 AA E8 0F 00 F9 48 00 40 F9 5F 00 00 F9 "
        "E8 07 00 F9 ?? ?? ?? 9? E6 43 00 91 E0 03 16 AA E1 03 15 AA E2 03 1F 2A E3 03 1F 2A E4 03 1F 2A "
        "E5 03 13 2A ?? ?? ?? 9?"_sigv;

// IDMap<api::WebContents*>::Lookup
inline constexpr SignatureView kFromId =
        "09 18 40 F9 ?9 ?? ?? B4 08 20 40 F9 ?8 ?? ?? B4 2A 05 00 D1 2B 7C 40 93 3F 01 0A EA ?0 ?? ?? 54 "
        "3F 01 0B EB EC 03 0B AA"_sigv;
// api::WebContents id->* table
inline constexpr RelRef kWebContentsTableRef = {
        "F3 0F 1E F8 FD FB 00 A9 FD 23 00 91 ?8 ?? ?? ?0 49 2E 40 F9 E1 03 00 2A 08 ?? ?? B9 28 79 68 F8 "
        "?9 ?? ?? ?0 29 ?? ?? B9 08 ?? ?? 91 08 ?? ?? B9 3F 01 08 6B ?C ?? ?? 54 ?0 ?? ?? ?0 00 ?? ?? 91 "
        "FD FB 40 A9 F3 07 42 F8 ?? ?? ?? 1?"_sigv,
        56,
        Ref::Adrp,
        60};
// InspectableWebContentsView::ShowDevTools
inline constexpr SignatureView kIswcShowDevTools =
        "F3 53 BD A9 F5 0B 00 F9 FD FB 01 A9 FD 63 00 91 08 70 4D 39 ?8 ?? 0? 36 FD FB 41 A9 F5 0B 40 F9 "
        "F3 53 C3 A8 C0 03 5F D6 08 90 41 F9 F3 03 00 AA 29 00 80 52 09 70 0D 39"_sigv;
// views::View::DeprecatedLayoutImmediately
inline constexpr SignatureView kIswcLayout =
        "FF 83 02 D1 F3 53 04 A9 F5 5B 05 A9 F7 63 06 A9 F9 6B 07 A9 FB 43 00 F9 FD FB 08 A9 FD 23 02 91 "
        "?8 ?? ?? ?0 ?6 ?? ?? ?0 F3 03 00 AA 08 ?? ?? F9 E8 1F 00 F9 ?8 ?? 8? 52 C9 ?? ?? F9 E8 0F 00 F9 "
        "28 ?? ?? 39 ?8 ?? ?? 35"_sigv;
// InspectableWebContentsView::CloseDevTools
inline constexpr SignatureView kIswcCloseDevTools =
        "FF 03 01 D1 F3 53 02 A9 FD 7B 03 A9 FD C3 00 91 ?8 ?? ?? ?0 08 ?? ?? F9 E8 0F 00 F9 08 70 4D 39 "
        "1F 05 00 71 ?1 ?? ?? 54 F3 03 00 AA 00 90 41 F9 7F 72 0D 39 ?0 ?? ?? B4"_sigv;
// InspectableWebContentsView::SetIsDocked
inline constexpr SignatureView kIswcSetIsDocked =
        "F3 53 BC A9 F5 5B 01 A9 FC 13 00 F9 FD FB 02 A9 FD A3 00 91 FF 43 08 D1 ?8 ?? ?? ?0 F3 03 02 2A "
        "F5 03 01 2A 08 ?? ?? F9 F4 03 00 AA A8 03 1D F8 ?? ?? ?? 9? ?5 ?? 0? 37"_sigv;
// InspectableWebContents::CloseDevTools
inline constexpr SignatureView kIswcCloseDevToolsOrch =
        "F3 53 BE A9 FD 7B 01 A9 FD 43 00 91 08 A4 4B A9 F3 03 00 AA ?4 ?? ?? ?0 ?9 ?? ?? B4 7F 62 03 39 "
        "?8 ?? ?? B4 60 6A 40 F9 ?? ?? ?? 9?"_sigv;
// api::WebContents::CloseDevTools
inline constexpr ImmRef kApiWcIswcOffAnchor = {
        "08 ?? ?? B9 1F 0D 00 71 ?1 ?? ?? 54 C0 03 5F D6 00 ?? ?? F9 ?0 ?? ?? B4 ?? ?? ?? 1?"_sigv, 16, Imm::LdrImm};
// api::WebContents::FromOrCreate
inline constexpr SignatureView kFromOrCreate =
        "FF 03 02 D1 F3 53 05 A9 F5 5B 06 A9 FD 7B 07 A9 FD C3 01 91 ?8 ?? ?? ?0 F6 03 02 AA F4 03 01 AA "
        "08 ?? ?? F9 F3 03 00 AA A8 83 1D F8 ?2 ?? ?? B4"_sigv;
// api::WebContents::PreHandleKeyboardEvent
inline constexpr SignatureView kPreHandleKeyboard =
        "FF 03 03 D1 F3 53 0A A9 FD 7B 0B A9 FD C3 02 91 ?8 ?? ?? ?0 F3 03 00 AA 00 ?? ?? 91 08 ?? ?? F9 "
        "E1 03 02 AA F4 03 02 AA A8 83 1E F8 ?? ?? ?? 9? ?0 ?? 0? 37 88 2A 40 B9 1F 25 00 71"_sigv;

// DevToolsAgentHost::GetOrCreateFor
inline constexpr SignatureView kGetOrCreateFor = "21 00 12 B1 40 00 00 54 ?? ?? ?? 1? 1F 00 00 F9 C0 03 5F D6"_sigv;
// DevToolsAgentHostImpl::DispatchProtocolMessage(client, span in x2:x3)
inline constexpr SignatureView kDispatchProtoSend =
        "08 24 44 A9 2A 01 08 EB ?? ?? ?? 54 4B FD 44 93 0A 00 80 92 6C FD 41 D3 4F 05 4B CA 0D 11 0C 8B "
        "6B 01 0F 8B AE 05 41 F8 DF 01 01 EB 6B 31 8C 9A A8 31 88 9A ?? ?? ?? B5 1F 01 09 EB ?? ?? ?? 54 "
        "09 01 40 F9 3F 00 09 EB ?? ?? ?? 54 00 05 40 F9 ?0 ?? ?? B4 E1 03 02 AA E2 03 03 AA ?? ?? ?? 1? "
        "C0 03 5F D6"_sigv;

// WebContentsImpl::GetBrowserContext
inline constexpr SignatureView kGetBrowserContext =
        "FD 7B BF A9 FD 03 00 91 08 00 40 F9 ?9 ?? ?? ?0 29 ?? ?? 91 08 15 40 F9 1F 01 09 EB ?1 ?? ?? 54 "
        "00 20 09 91 FD 7B C1 A8 ?? ?? ?? 1?"_sigv;
// WebContents::CreateParams::CreateParams
inline constexpr SignatureView kCreateParams =
        "FF 43 01 D1 F3 53 03 A9 FD 7B 04 A9 FD 03 01 91 ?8 ?? ?? ?0 F4 03 01 AA F3 03 00 AA 08 ?? ?? F9 "
        "E0 23 00 91 E1 03 02 AA A8 83 1E F8 ?? ?? ?? 9? E3 23 00 91 E0 03 13 AA E1 03 14 AA E2 03 1F AA "
        "?? ?? ?? 9?"_sigv;
// WebContents::Create
inline constexpr SignatureView kWcCreate =
        "FF 03 01 D1 F3 13 00 F9 FD FB 02 A9 FD A3 00 91 ?8 ?? ?? ?0 F3 03 00 AA 08 ?? ?? F9 A8 03 1F F8 "
        "28 14 40 B9 1F 09 00 31 ?1 ?? ?? 54 E2 03 1F AA E0 43 00 91 ?? ?? ?? 9?"_sigv;
// GURL::GURL(std::string_view)
inline constexpr SignatureView kGurlCtor =
        "FF 03 02 D1 F3 53 03 A9 F5 5B 04 A9 F7 63 05 A9 F9 33 00 F9 FD FB 06 A9 FD A3 01 91 ?8 ?? ?? ?0 "
        "F3 03 00 AA F4 03 02 AA 08 ?? ?? F9 F5 03 01 AA E8 17 00 F9 1F 7C 00 A9 1F 08 00 F9 00 80 00 91 "
        "?? ?? ?? 9? 00 E4 00 6F E0 03 00 91 E1 03 13 AA 7F 3A 00 F9"_sigv;
// LoadURLParams::LoadURLParams(GURL)
inline constexpr SignatureView kLoadUrlParams =
        "F3 0F 1E F8 FD FB 00 A9 FD 23 00 91 F3 03 00 AA ?? ?? ?? 9? 00 E4 00 6F 08 00 80 12 1F E0 01 39 "
        "1F 20 02 39 08 90 00 B9 1F 60 02 39"_sigv;
// NavigationControllerImpl::LoadURLWithParams
inline constexpr SignatureView kLoadUrlWithParams =
        "FF 83 01 D1 F3 53 03 A9 F5 5B 04 A9 FD 7B 05 A9 FD 43 01 91 ?8 ?? ?? ?0 F5 03 00 AA E0 23 00 91 "
        "08 ?? ?? F9 F4 03 02 AA F3 03 01 AA E8 17 00 F9 FF 07 00 F9 ?? ?? ?? 9?"_sigv;

// BundledDataSource::StartBundledDataRequest
inline constexpr SignatureView kBundledStartDataReq =
        "FF 43 06 D1 F3 53 14 A9 F5 5B 15 A9 F7 63 16 A9 F9 BB 00 F9 FC BF 00 F9 FD 7B 18 A9 FD 03 06 91 "
        "?8 ?? ?? ?0 F3 03 02 AA F4 03 01 AA 08 ?? ?? F9 ?1 ?? ?? ?0 21 ?? ?? 91 E0 63 00 91 62 00 80 52"_sigv;
// RefCountedStaticMemory(span)
inline constexpr SignatureView kRefCountedMemCtor =
        "FF C3 00 D1 FD 7B 02 A9 FD 83 00 91 ?A ?? ?? ?0 4A ?? ?? 91 ?9 ?? ?? ?0 1F 08 00 B9 E8 03 00 AA "
        "0A 00 00 F9 2A 74 5E 92 29 ?? ?? F9 5F 01 09 EB ?0 ?? ?? 54 01 09 01 A9 E0 03 08 AA FD 7B 42 A9"_sigv;
// GotDataCallback::Run
inline constexpr SignatureView kCallbackRun =
        "FF 03 01 D1 F3 53 02 A9 FD 7B 03 A9 FD C3 00 91 ?9 ?? ?? ?0 E8 03 00 AA 29 ?? ?? F9 E9 0F 00 F9 "
        "00 00 40 F9 E1 0B 00 F9 ?0 ?? ?? B4 E0 07 00 F9 ?4 ?? ?? ?0 1F 01 00 F9 08 04 40 F9 89 ?? ?? F9 "
        "EF 03 08 AA 20 01 3F D6 E1 43 00 91 00 01 3F D6 E0 23 00 91 ?? ?? ?? 9? F3 0B 40 F9 ?3 ?? ?? B4 "
        "60 22 00 91 ?? ?? ?? 9? ?0 ?? ?? 36 68 02 40 F9 89 ?? ?? F9 08 01 40 F9"_sigv;
// BrotliDecoderDecompress
inline constexpr SignatureView kBrotliDecompress =
        "F3 53 BC A9 F5 5B 01 A9 FC 13 00 F9 FD FB 02 A9 FD A3 00 91 AF 28 80 D2 ?? ?? ?? 9? FF 73 2F CB "
        "?8 ?? ?? ?0 F3 03 02 AA F5 03 01 AA 08 ?? ?? F9 F6 03 00 AA E0 A3 00 91 E1 03 1F 2A 02 84 82 52"_sigv;

// RawPtrBackupRefImpl::AcquireInternal
inline constexpr SignatureView kBrpAcquire =
        "08 84 55 D3 ?9 ?? ?? ?0 29 ?? ?? 91 CB FF 9F 52 ?C ?? ?? ?0 0A A8 6B 92 29 79 68 78 28 A9 6B D3 "
        "3F 01 0B EB 89 ?? ?? F9 44 11 48 FA ?0 ?? ?? 54 48 01 08 CB 08 01 09 8B 0B F9 40 39 6B 15 40 92 "
        "0B 15 0B 8B 68 81 00 91 0C FD 45 D3 08 01 09 CB 08 A9 6B 92 88 19 72 B3 ?8 ?? ?? B5 08 50 4E D3 "
        "2A 01 0A 8B 48 15 08 8B 0A 79 40 39 4A 15 40 92 08 15 0A CB 0A FD 45 D3 09 01 09 CB 08 09 40 F9 "
        "2B A9 6B 92 4B 19 72 B3 09 11 40 F9 0A 00 0B CB 4A 7D 09 9B 09 19 40 B9 48 FD 6A D3 08 2D A9 9B "
        "0A FD 49 D3 0B A9 6B 92 09 01 09 8B 29 11 00 D1 1F 2D 40 F2 4A 21 7D 92 4A 01 0B AA 4A 01 73 B2 "
        "48 01 89 9A 09 7D 5F 88 2A 09 00 11 0A 7D 0B 88 ?B ?? ?? 35 28 75 1F 12 E9 73 1F 32 1F 01 09 6B "
        "?0 ?? ?? 54 C0 03 5F D6"_sigv;
// BRP pool base global
inline constexpr RelRef kBrpPoolBaseRef = {
        "FF C3 00 D1 FD 7B 02 A9 FD 83 00 91 ?A ?? ?? ?0 4A ?? ?? 91 ?9 ?? ?? ?0 1F 08 00 B9 E8 03 00 AA "
        "0A 00 00 F9 2A 74 5E 92 29 ?? ?? F9 5F 01 09 EB ?0 ?? ?? 54 01 09 01 A9 E0 03 08 AA FD 7B 42 A9"_sigv,
        20,
        Ref::Adrp,
        40};

// AttachSession auto_attacher_
inline constexpr BytePatch kAutoAttachWiring = {
        "95 ?? 40 F9 F6 03 00 2A E1 23 00 91 E0 03 14 AA ?? ?? ?? 9? 00 60 80 52 ?? ?? ?? 9? C1 02 00 12 "
        "E2 23 00 91 E3 03 15 AA E4 03 13 AA ?? ?? ?? 9?"_sigv,
        0,
        4,
        {0x95, 0xDA, 0x40, 0xF9},
        {0x95, 0xE6, 0x40, 0xF9}};

inline constexpr const char* kNameDevToolsSessionHost  = "blink.mojom.DevToolsSessionHost";
inline constexpr const char* kNameDevToolsSession      = "blink.mojom.DevToolsSession";
inline constexpr const char* kNameDevToolsFrontend     = "blink.mojom.DevToolsFrontend";
inline constexpr const char* kNameDevToolsFrontendHost = "blink.mojom.DevToolsFrontendHost";

// generic mojo MessageToMethodName_
inline constexpr SignatureView kCbMethodName =
        "09 0C 40 F9 ?? ?? ?? ?0 08 ?? ?? 91 29 41 40 39 3F 01 1F 72 ?? ?? ?? ?0 29 ?? ?? 91 20 01 88 9A "
        "C0 03 5F D6 ?8 ?? ?? ?0 08 ?? ?? 91 08 04 00 A9"_sigv;
// SSLConfigClient MessageToMethodInfo_
inline constexpr SignatureView kCbMethodInfo =
        "08 0C 40 F9 A9 74 82 52 49 6F AE 72 08 0D 40 B9 1F 01 09 6B ?8 ?? ?? ?0 08 ?? ?? 91 00 01 9F 9A "
        "C0 03 5F D6"_sigv;

inline constexpr std::size_t   kSessionsVecOff      = 0x28;
inline constexpr std::size_t   kByClientMapOff      = 0x40;
inline constexpr std::size_t   kSessionAgentHostOff = 0xC8;
inline constexpr std::size_t   kRendererChannelOff  = 0x88;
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
inline constexpr std::ptrdiff_t kSessionModeVptrOff   = -4;

inline constexpr std::size_t kDbgAgentHostOff = 0x48;
inline constexpr std::size_t kDbgClientOff    = 0x10;

inline constexpr std::size_t kProviderProxyOff = 16;
inline constexpr std::size_t kDictElemStride   = 32;
inline constexpr std::size_t kNavReqUrlOff     = 0xA0;

inline constexpr std::size_t kKbEventTypeOff = 40;
inline constexpr std::size_t kKbKeyCodeOff   = 0x58;
inline constexpr int         kVkF12          = 0x7B;

inline constexpr std::size_t kCdpClientVtableSlots = 12;
inline constexpr std::size_t kFhStubAcceptSlotOff  = 0x10;

inline constexpr std::size_t kIswcViewOff            = 0xD0;
inline constexpr std::size_t kIswcWebContentsOff     = 0xB0;
inline constexpr std::size_t kIswcManagedDevtoolsOff = 0xB8;
inline constexpr std::size_t kIswcExtDevtoolsOff     = 0xC0;
inline constexpr std::size_t kIswcDelegateOff        = 0x28;
inline constexpr std::size_t kWcSetDelegateVtOff     = 0x18;
inline constexpr std::size_t kViewStrategyBoundsOff  = 0x348;
inline constexpr std::size_t kViewHideContentsOff    = 0x358;

inline constexpr std::size_t kAgentHostRefCountOff     = 0x8;
inline constexpr std::size_t kAgentHostDeleteDtorVtOff = 0xE0;

inline constexpr std::size_t kNavControllerOff      = 0x248;
inline constexpr std::size_t kWcPrimaryMainFrameOff = 0x9E0;

inline constexpr char kV8IsolateGetCurrentExport[] = "?GetCurrent@Isolate@v8@@SAPEAV12@XZ";
inline constexpr char kV8IsolateGetCurrentContextExport[] =
        "?GetCurrentContext@Isolate@v8@@QEAA?AV?$Local@VContext@v8@@@2@XZ";
inline constexpr char kV8HandleScopeCtorExport[] = "??0HandleScope@v8@@QEAA@PEAVIsolate@1@@Z";
inline constexpr char kV8HandleScopeDtorExport[] = "??1HandleScope@v8@@QEAA@XZ";
inline constexpr char kV8ContextEnterExport[]    = "?Enter@Context@v8@@QEAAXXZ";
inline constexpr char kV8ContextExitExport[]     = "?Exit@Context@v8@@QEAAXXZ";
inline constexpr char kNodeGetCurrentEnvExport[] =
        "?GetCurrentEnvironment@node@@YAPEAVEnvironment@1@V?$Local@VContext@v8@@@v8@@@Z";
inline constexpr char kNodeGetMainContextExport[] =
        "?GetMainContext@node@@YA?AV?$Local@VContext@v8@@@v8@@PEAVEnvironment@1@@Z";


inline constexpr RelRef kCreateForBrowserCall = {
        "15 A0 00 D1 E0 63 00 91 E2 03 00 91 E1 03 1F AA FF 0F 00 F9 FF 03 00 F9 ?? ?? ?? 9? E0 03 00 91 ?? ?? ?? 9?"_sigv,
        24,
        Ref::Bl};
inline constexpr SignatureView kGetForId =
        "F3 53 BB A9 F5 5B 01 A9 F7 63 02 A9 F9 1B 00 F9 FD FB 03 A9 FD E3 00 91 ?7 ?? ?? ?0 49 2E 40 F9 ?6 ?? ?? ?0"_sigv;
inline constexpr SignatureView kDetachInternal =
        "FF 03 02 D1 F3 53 02 A9 F5 5B 03 A9 F7 63 04 A9 F9 6B 05 A9 FB 33 00 F9 FD FB 06 A9 FD A3 01 91 ?8 ?? ?? ?0 F3 03 00 AA 20 60 00 91"_sigv;
inline constexpr RelRef kAddAllAgentHostsCall = {
        "A9 02 00 39 ?8 ?? ?? 36 E0 23 00 91 FF FF 00 A9 F7 23 00 91 FF 0F 00 F9 ?? ?? ?? 9? F8 E7 40 A9 ?? ?? ?? 1?"_sigv,
        24,
        Ref::Bl};
inline constexpr SignatureView kAddObserver =
        "F3 53 BC A9 F5 5B 01 A9 F7 13 00 F9 FD FB 02 A9 FD A3 00 91 08 00 40 F9 ?5 ?? ?? ?0 F3 03 00 AA A9 ?? ?? F9 08 05 40 F9 EF 03 08 AA"_sigv;
inline constexpr SignatureView kRemoveObserver =
        "F3 53 BE A9 FD 7B 01 A9 FD 43 00 91 08 00 40 F9 ?9 ?? ?? ?0 F3 03 00 AA 29 ?? ?? F9 08 05 40 F9 EF 03 08 AA"_sigv;
inline constexpr RelRef kInnerAttachClientCall = {
        "?? ?? ?? 9? A0 23 01 D1 ?? ?? ?? 9? A1 43 01 D1 E0 03 19 AA B7 03 1B F8 ?? ?? ?? 9? F4 03 1F AA ?0 ?? ?? 37"_sigv,
        24,
        Ref::Bl};
inline constexpr SignatureView kTargetSessionDetach =
        "FF 03 02 D1 F3 53 05 A9 F5 33 00 F9 FD FB 06 A9 FD A3 01 91 ?8 ?? ?? ?0 F3 03 00 AA F4 03 01 2A 08 21 40 F9"_sigv;
inline constexpr SignatureView kTargetSessionDtor =
        "F3 53 BD A9 F5 0B 00 F9 FD FB 01 A9 FD 63 00 91 F3 03 00 AA 00 08 40 F9 ?8 ?? ?? ?0 08 ?? ?? 91 68 02 00 F9"_sigv;
inline constexpr SignatureView kTargetGetTargets =
        "FF 83 02 D1 F3 53 05 A9 F5 5B 06 A9 F7 63 07 A9 F9 6B 08 A9 FD 7B 09 A9 FD ?? ?? 91 ?8 ?? ?? ?0 F4 03 02 AA F3 03 01 AA 08 21 40 F9 E8 27 00 F9 08 28 40 B9"_sigv;
inline constexpr RelRef kTargetFilterCreateCall = {
        "?8 ?? ?? B4 E0 83 00 91 E1 63 00 91 9F 02 00 F9 E8 0F 00 F9 ?? ?? ?? 9? F6 13 40 F9 ?6 ?? ?? B5 F6 62 40 F9"_sigv,
        20,
        Ref::Bl};
inline constexpr RelRef kTargetFilterMatchCall = {
        "3F 03 1A EB ?0 ?? ?? 54 21 03 40 F9 E0 03 16 AA ?? ?? ?? 9? ?0 ?? ?? 36 21 03 40 F9 B7 02 40 F9 E0 03 01 91"_sigv,
        16,
        Ref::Bl};
inline constexpr RelRef kCreateTargetInfoCall = {
        "?? ?? ?? 9? ?0 ?? ?? 36 21 03 40 F9 B7 02 40 F9 E0 03 01 91 ?? ?? ?? 9? E0 A2 40 A9 1F 00 08 EB ?2 ?? ?? 54"_sigv,
        20,
        Ref::Bl};
inline constexpr SignatureView kTargetSetDiscover =
        "FF 03 03 D1 F3 53 06 A9 F5 5B 07 A9 F7 63 08 A9 F9 6B 09 A9 FB 53 00 F9 FD FB 0A A9 FD ?? ?? 91 ?8 ?? ?? ?0 F4 03 03 AA F3 03 01 AA"_sigv;
inline constexpr SignatureView kGetOrCreateWcFor =
        "F3 0F 1E F8 FD FB 00 A9 FD 23 00 91 F3 03 00 AA ?? ?? ?? 9? ?0 ?? ?? B4 FD FB 40 A9 F3 07 42 F8 C0 03 5F D6 00 37 80 52 ?? ?? ?? 9? E1 03 13 AA"_sigv;
inline constexpr char kNodeGetCurrentEventLoopExport[] =
        "?GetCurrentEventLoop@node@@YAPEAUuv_loop_s@@PEAVIsolate@v8@@@Z";
} // namespace ndt::sym
