#include "NativeDevTools.h"
#include "Platform.h"

#include <cstring>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

#include <CloverNT/API/Plugin/PluginManager.hpp>
#include <CloverNT/API/Plugin/RegisterHelper.hpp>

namespace ndt {

namespace {

    std::int64_t signExtend(std::uint64_t v, unsigned bits) {
        const std::uint64_t m = std::uint64_t{1} << (bits - 1);
        return static_cast<std::int64_t>((v ^ m) - m);
    }

    std::uint32_t word(Memory::Address a) {
        std::uint32_t w;
        std::memcpy(&w, reinterpret_cast<const void*>(a), sizeof(w));
        return w;
    }

    std::int64_t arm64Lo12(std::uint32_t insn) {
        if ((insn & 0x7F800000u) == 0x11000000u) // ADD Xd, Xn, #imm{, LSL #12}
            return static_cast<std::int64_t>((insn >> 10) & 0xFFF) << (((insn >> 22) & 1) ? 12 : 0);
        if ((insn & 0x3B000000u) == 0x39000000u) // LDR/STR Rt, [Xn, #imm] (scaled by the access size)
            return static_cast<std::int64_t>((insn >> 10) & 0xFFF) << (insn >> 30);
        return -1;
    }

    Memory::Address decodeRef(Memory::Address match, const sym::RelRef& ref) {
        const Memory::Address at = match + ref.rel;
        switch (ref.kind) {
        case sym::Ref::Rel32: {
            std::int32_t disp;
            std::memcpy(&disp, reinterpret_cast<const void*>(at), sizeof(disp));
            return at + 4 + static_cast<Memory::Address>(static_cast<std::int64_t>(disp));
        }
        case sym::Ref::Bl: {
            const std::uint32_t insn = word(at);
            if ((insn & 0x7C000000u) != 0x14000000u) // B / BL
                return 0;
            return at + static_cast<Memory::Address>(signExtend(insn & 0x3FFFFFFu, 26) * 4);
        }
        case sym::Ref::Adrp: {
            const std::uint32_t insn = word(at);
            if ((insn & 0x9F000000u) != 0x90000000u)
                return 0;
            const std::uint64_t   imm = (((insn >> 5) & 0x7FFFFu) << 2) | ((insn >> 29) & 3u);
            const Memory::Address pg =
                    (at & ~Memory::Address{0xFFF}) + static_cast<Memory::Address>(signExtend(imm, 21) * 4096);
            const std::int64_t lo = arm64Lo12(word(match + ref.rel2));
            return lo < 0 ? 0 : pg + static_cast<Memory::Address>(lo);
        }
        }
        return 0;
    }

    const char* moduleLabel() {
        return sym::kModule[0] ? sym::kModule : "main executable";
    }

} // namespace

Memory::Address NativeDevTools::scanText(const Memory::SignatureView sig, const std::string_view what) {
    const auto r = Memory::findFirstInSection(sym::kModule, sym::kTextSection, sig);
    if (!r) {
        logError("signature not found: {}", what);
        mResolveFailed = true;
        return 0;
    }
    return r.get();
}

Memory::Address NativeDevTools::scanRel(const sym::RelRef& ref, const std::string_view what) {
    const auto r = Memory::findFirstInSection(sym::kModule, sym::kTextSection, ref.sig);
    if (!r) {
        logError("anchor not found: {}", what);
        mResolveFailed = true;
        return 0;
    }
    const Memory::Address target = decodeRef(r.get(), ref);
    if (!target) {
        logError("anchor decode failed: {}", what);
        mResolveFailed = true;
        return 0;
    }
    return target;
}

std::ptrdiff_t NativeDevTools::scanImm(const sym::ImmRef& ref, const std::string_view what) {
    const auto r = Memory::findFirstInSection(sym::kModule, sym::kTextSection, ref.sig);
    if (!r) {
        logError("offset anchor not found: {}", what);
        return 0;
    }
    const Memory::Address at = r.get() + ref.rel;
    if (ref.kind == sym::Imm::Disp32) {
        std::int32_t disp;
        std::memcpy(&disp, reinterpret_cast<const void*>(at), sizeof(disp));
        return disp;
    }
    const std::int64_t lo = arm64Lo12(word(at));
    if (lo < 0)
        logError("offset anchor is not an LDR/STR: {}", what);
    return lo < 0 ? 0 : static_cast<std::ptrdiff_t>(lo);
}

Memory::Address NativeDevTools::scanPatchSite(const sym::BytePatch& patch, const std::string_view what) {
    const auto r = Memory::findFirstInSection(sym::kModule, sym::kTextSection, patch.sig);
    if (!r) {
        logError("patch site not found: {}", what);
        return 0;
    }
    return r.get() + patch.rel;
}

Memory::Address NativeDevTools::scanAsciiz(const std::string_view text, const std::string_view what) {
    static constexpr char kHex[] = "0123456789ABCDEF";
    std::string           pattern;
    pattern.reserve(text.size() * 3 + 2);
    for (const char c: text) {
        const auto b = static_cast<unsigned char>(c);
        pattern.push_back(kHex[b >> 4]);
        pattern.push_back(kHex[b & 0xF]);
        pattern.push_back(' ');
    }
    pattern += "00";
    const auto sig = Memory::parseSignature(pattern);
    if (!sig) {
        logError("bad asciiz pattern: {}", what);
        mResolveFailed = true;
        return 0;
    }
    const auto r = Memory::findFirstInSection(sym::kModule, sym::kRdataSection, *sig);
    if (!r) {
        logError("string not found: {}", what);
        mResolveFailed = true;
        return 0;
    }
    return r.get();
}

bool NativeDevTools::resolveSessionSymbols() {
    mResolveFailed = false;
    mNew           = scanFn<sym::NewFn>(sym::kOperatorNew, "operator new");
    mCtor          = scanFn<sym::CtorFn>(sym::kSessionCtor, "DevToolsSession ctor");
    mAttachSession = scanFn<sym::AttachSessionFn>(sym::kAttachSession, "AttachSession");
    mBrpAcquire    = scanFn<sym::BrpAcquireFn>(sym::kBrpAcquire, "raw_ptr acquire");
    mDtor          = scanFn<sym::DtorFn>(sym::kSessionDtor, "session dtor");
    mDelete        = scanFn<sym::DeleteFn>(sym::kOperatorDelete, "operator delete");
    mBrpPoolBase   = scanRel(sym::kBrpPoolBaseRef, "BRP pool base");
    return !mResolveFailed;
}

bool NativeDevTools::resolveChannelSymbols() {
    mResolveFailed  = false;
    mUpdateRenderer = scanFn<sym::UpdateRendererFn>(sym::kUpdateRenderer, "UpdateRendererChannel");
    mSiehCtor       = scanFn<sym::SiehCtorFn>(sym::kSiehCtor, "SIEH ctor");
#if NDT_HAS_SIEH_DTOR
    mSiehDtor = scanFn<sym::SiehDtorFn>(sym::kSiehDtor, "SIEH dtor");
#endif
    mCreatePair      = scanFn<sym::CreatePairFn>(sym::kCreatePair, "CreatePair");
    mHostBind        = scanFn<sym::HostBindFn>(sym::kHostBind, "HostBind");
    mSessBind        = scanFn<sym::SessBindFn>(sym::kSessBind, "SessBind");
    mIoBind          = scanFn<sym::IoBindFn>(sym::kIoBind, "IoBind");
    mMojoCreatePipe  = scanFn<sym::MojoCreatePipeFn>(sym::kMojoCreatePipe, "MojoCreateMessagePipe");
    mPassThroughCtor = scanFn<sym::PassThroughCtorFn>(sym::kPassThroughCtor, "PassThroughFilter ctor");
    mProxyCtor       = scanFn<sym::ProxyCtorFn>(sym::kProxyCtor, "DevToolsSession::Proxy ctor");
    mAttachSend      = scanFn<sym::AttachSendFn>(sym::kAttachSend, "AttachDevToolsSession");
    mNameSessionHost = scanAsciiz(sym::kNameDevToolsSessionHost, "name DevToolsSessionHost");
    mNameSession     = scanAsciiz(sym::kNameDevToolsSession, "name DevToolsSession");
    mCbInfo          = scanText(sym::kCbMethodInfo, "CbMethodInfo (mojo trace method-info cb)");
    mCbName          = scanText(sym::kCbMethodName, "CbMethodName (mojo trace method-name cb)");
    return !mResolveFailed;
}

bool NativeDevTools::resolveAppHandlers() {
    const bool saved = mResolveFailed;
    mStorageCtor     = scanRelFn<sym::StorageCtorFn>(sym::kStorageCtorCall, "StorageHandler ctor");
    mSvcWorkerCtor   = scanRelFn<sym::SvcWorkerCtorFn>(sym::kSvcWorkerCtorCall, "ServiceWorkerHandler ctor");
    mInspectorCtor   = scanRelFn<sym::InspectorCtorFn>(sym::kInspectorCtorCall, "InspectorHandler ctor");
    mAddHandler      = scanFn<sym::AddHandlerFn>(sym::kAddHandler, "AddHandler");
    const bool ok    = mStorageCtor && mSvcWorkerCtor && mInspectorCtor && mAddHandler;
    mResolveFailed   = saved;
    return ok;
}

bool NativeDevTools::load() {
    logInfo("load from {}", directory().string());

    const auto mod = Memory::findModule(sym::kModule);
    if (!mod) {
        logInfo("{} not present — safe exit (not the browser process)", moduleLabel());
        return true;
    }
    if (!platform::isBrowserProcess()) {
        logInfo("child process — safe exit (not the browser process)");
        return true;
    }
    mBase = mod->base();
    logInfo("{} @ {:#x} ({} bytes)", moduleLabel(), mBase, mod->size());

    platform::pinSelfModule();

    mApiWcIswcOff = static_cast<std::size_t>(
            scanImm(sym::kApiWcIswcOffAnchor, "api::WebContents inspectable_web_contents_ offset"));
    logInfo("api::WebContents->ISWC offset = {:#x}", mApiWcIswcOff);
#if NDT_SESSION_MODE_FROM_ANCHOR
    if (const std::ptrdiff_t off = scanImm(sym::kSessionModeAnchor, "session mode displacement"); off != 0)
        mSessionModeOff = off;
    logInfo("session mode = *(u32*)(vptr {:+#x})", mSessionModeOff);
#endif

    if (!resolveSessionSymbols()) {
        logWarn("core signatures not found — installing no hooks, safe exit");
        return true;
    }

    {
        const bool saved   = mResolveFailed;
        mAttachSessionFull = scanFn<sym::AttachSessionFn>(sym::kAttachSessionFull, "full AttachSession builder");
        mDetachInternal = scanFn<sym::DetachInternalFn>(sym::kDetachInternal, "DevToolsAgentHostImpl::DetachInternal");
        mResolveFailed  = saved;
    }
    mAppHandlers = resolveAppHandlers();

    mRendererChannel = resolveChannelSymbols();
    if (mRendererChannel) {
#if NDT_HOOK_ATTACH_TO_AGENT_CALL
        installAttachToAgentHook();
        mRendererChannel = static_cast<bool>(mAttachHook);
#else
        installSetRendererInternalHook();
        mRendererChannel = static_cast<bool>(mSetRendererHook);
#endif
    }
    if (!mRendererChannel)
        logWarn("renderer channel unavailable — session bookkeeping only");

    installDrainHook();         // unlink injected sessions before the close storm
    installDetachHook();        // rebuild the gutted DetachClient cleanup
    installChildSessionHooks(); // restore InnerAttachClient / child session attach & detach
    if (resolveDiscoverySymbols())
        installDiscoveryHooks(); // restore AddObserver / GetTargets / SetDiscoverTargets
    else
        logWarn("discovery symbols incomplete — Target discovery hooks partially disabled");
    if (!mAttachSessionFull)
        installAutoAttachWiringFix(); // legacy fallback only when RFDAH::AttachSession is unavailable
    installReadyToCommitHook();       // rebuild DevToolsFrontendHost::Create
    installCloseDevToolsHook();       // close funnel, CDP teardown before native teardown
    installBundledDataSourceHook();   // devtools:// bundled resource supply
    installF12Hook();                 // F12 toggle devtools
    installAttachClientHook();
    startRemoteDebuggingServer(); // native-backed CDP / MCP remote debugging server
    return true;
}

void NativeDevTools::installAttachClientHook() {
    const Memory::Address entry = scanText(sym::kAttachClient, "AttachClient");
    if (!entry)
        return;
    const auto owner = Plugin::PluginManager::getPlugin(name());
    auto       hook  = Memory::Hook::Inline::create<sym::AttachClientFn>(
            entry,
            [this](auto& /*original*/, void* agentHost, void* client) -> std::uint64_t {
                return restoreAttach(agentHost, client); // rebuild the gutted session bookkeeping
            },
            Memory::Hook::Options{.owner = owner});
    if (!hook) {
        logError("hook AttachClient failed: {}", hook.error().message);
        return;
    }
    mHook = std::make_unique<decltype(hook)::value_type>(std::move(hook.value()));
    logInfo("hooked AttachClient @ {:#x}", entry);
}

void NativeDevTools::installDrainHook() {
    const Memory::Address entry = scanText(sym::kForceDetachAll, "ForceDetachAllSessions");
    if (!entry) {
        logWarn("ForceDetachAllSessions not found — drain fix disabled");
        return;
    }
    const auto owner = Plugin::PluginManager::getPlugin(name());
    auto       hook  = Memory::Hook::Inline::create<sym::ForceDetachAllFn>(
            entry,
            [this](auto& original, void* ah, void* out) -> void* {
                if (ah) {
                    addRefAgentHost(ah);
                    forceDetachAllSessions(ah);
                    void* ret = original(ah, out);
                    releaseAgentHost(ah);
                    return ret;
                }
                return original(ah, out);
            },
            Memory::Hook::Options{.owner = owner});
    if (!hook) {
        logError("hook ForceDetachAllSessions failed: {}", hook.error().message);
        return;
    }
    mDrainHook = std::make_unique<decltype(hook)::value_type>(std::move(hook.value()));
    logInfo("hooked ForceDetachAllSessions @ {:#x}", entry);

#if NDT_HOOK_FORCE_DETACH_ALL_SESSIONS
    const Memory::Address virt = scanText(sym::kForceDetachAllSessions, "ForceDetachAllSessions (virtual)");
    if (!virt)
        return;
    auto vhook = Memory::Hook::Inline::create<sym::ForceDetachAllFn>(
            virt,
            [this](auto& original, void* ah, void* out) -> void* {
                if (ah) {
                    addRefAgentHost(ah);
                    forceDetachAllSessions(ah);
                    void* ret = original(ah, out);
                    releaseAgentHost(ah);
                    return ret;
                }
                return original(ah, out);
            },
            Memory::Hook::Options{.owner = owner});
    if (!vhook) {
        logError("hook ForceDetachAllSessions (virtual) failed: {}", vhook.error().message);
        return;
    }
    mDrainVirtualHook = std::make_unique<decltype(vhook)::value_type>(std::move(vhook.value()));
    logInfo("hooked ForceDetachAllSessions (virtual) @ {:#x}", virt);
#endif
}

void NativeDevTools::installAttachToAgentHook() {
#if NDT_HOOK_ATTACH_TO_AGENT_CALL
    const Memory::Address entry = scanRel(sym::kAttachToAgentCall, "AttachToAgent");
    if (!entry)
        return;
    const auto owner = Plugin::PluginManager::getPlugin(name());
    auto       hook  = Memory::Hook::Inline::create<sym::AttachToAgentFn>(
            entry,
            [this](auto& original, void* session, void* agent, char forceIo) -> void {
                if (isInjectedSession(session))
                    onAttachToAgent(session, agent, forceIo);
                original(session, agent, forceIo);
            },
            Memory::Hook::Options{.owner = owner});
    if (!hook) {
        logError("hook AttachToAgent failed: {}", hook.error().message);
        return;
    }
    mAttachHook = std::make_unique<decltype(hook)::value_type>(std::move(hook.value()));
    logInfo("hooked AttachToAgent @ {:#x}", entry);
#endif
}

void NativeDevTools::installSetRendererInternalHook() {
#if !NDT_HOOK_ATTACH_TO_AGENT_CALL
    const Memory::Address entry = scanText(sym::kSetRendererInternal, "DevToolsRendererChannel::SetRendererInternal");
    if (!entry)
        return;
    const auto owner = Plugin::PluginManager::getPlugin(name());
    auto       hook  = Memory::Hook::Inline::create<sym::SetRendererInternalFn>(
            entry,
            [this](auto& original, void* channel, void* agent, int processId, void* rfh, int forceIo) -> void {
                original(channel, agent, processId, rfh, forceIo);
                if (!channel)
                    return;
                const char* ch  = static_cast<const char*>(channel);
                char* const ah  = static_cast<char*>(rd(ch + 8)); // channel->owner_
                const char  fio = ((forceIo & 1) != 0 || rd(ch + sym::kChannelAgentPtrOff) != nullptr)
                                          ? char{1}
                                          : (*reinterpret_cast<const char*>(ch + sym::kChannelForceIoOff) & 1);
                for (auto& slot: mInjected) {
                    if (slot.ah == ah && slot.session) {
                        if (!agent)
                            slot.boundAgent = nullptr;
                        else
                            onAttachToAgent(slot.session, agent, fio);
                    }
                }
            },
            Memory::Hook::Options{.owner = owner});
    if (!hook) {
        logError("hook SetRendererInternal failed: {}", hook.error().message);
        return;
    }
    mSetRendererHook = std::make_unique<decltype(hook)::value_type>(std::move(hook.value()));
    logInfo("hooked DevToolsRendererChannel::SetRendererInternal @ {:#x}", entry);
#endif
}

void NativeDevTools::installDetachHook() {
    const Memory::Address entry = scanText(sym::kDebuggerDetach, "Debugger::Detach");
    if (!entry) {
        logWarn("Debugger::Detach not found — DetachClient restoration disabled");
        return;
    }
    const auto owner = Plugin::PluginManager::getPlugin(name());
    auto       hook  = Memory::Hook::Inline::create<sym::DebuggerDetachFn>(
            entry,
            [this](auto& original, void* dbg) -> std::uint64_t {
                if (dbg) {
                    void* ah = rd(static_cast<char*>(dbg) + sym::kDbgAgentHostOff);
                    if (ah)
                        detachClientCleanup(ah, static_cast<char*>(dbg) + sym::kDbgClientOff);
                }
                return original(dbg);
            },
            Memory::Hook::Options{.owner = owner});
    if (!hook) {
        logError("hook Debugger::Detach failed: {}", hook.error().message);
        return;
    }
    mDetachHook = std::make_unique<decltype(hook)::value_type>(std::move(hook.value()));
    logInfo("hooked Debugger::Detach @ {:#x}", entry);
}

void NativeDevTools::installAutoAttachWiringFix() {
    const auto&           fix  = sym::kAutoAttachWiring;
    const Memory::Address site = scanPatchSite(fix, "AttachSession auto_attacher wiring");
    if (!site)
        return;
    if (std::memcmp(reinterpret_cast<const void*>(site), fix.bug.data(), fix.len) != 0) {
        logWarn("[autoattach] unexpected bytes @ {:#x} — skip (already fixed?)", site);
        return;
    }
    const auto owner = Plugin::PluginManager::getPlugin(name());
    auto       patch = Memory::createPatch(site,
                                           std::vector<std::uint8_t>(fix.fix.begin(), fix.fix.begin() + fix.len),
                                           Memory::ResourceOptions{.owner = owner});
    if (!patch) {
        logError("[autoattach] patch failed: {}", patch.error().message);
        return;
    }
    mAutoAttachPatch = std::move(patch.value());
    logInfo("[autoattach] auto_attacher wiring fixed @ {:#x}", site);
}

void NativeDevTools::installCloseDevToolsHook() {
    const Memory::Address entry = scanText(sym::kIswcCloseDevToolsOrch, "ISWC::CloseDevTools(orch)");
    if (!entry) {
        logWarn("ISWC::CloseDevTools(orch) not found — close-funnel teardown disabled");
        return;
    }
    const auto owner = Plugin::PluginManager::getPlugin(name());
    auto       hook  = Memory::Hook::Inline::create<sym::IswcCloseDevToolsOrchFn>(
            entry,
            [this](auto& original, void* iswc) -> void {
                teardownCdpClient(iswc);
                original(iswc);
            },
            Memory::Hook::Options{.owner = owner});
    if (!hook) {
        logError("hook ISWC::CloseDevTools failed: {}", hook.error().message);
        return;
    }
    mCloseDevToolsHook = std::make_unique<decltype(hook)::value_type>(std::move(hook.value()));
    logInfo("hooked ISWC::CloseDevTools(orch) @ {:#x}", entry);
}

} // namespace ndt

using ndt::NativeDevTools;
CloverNT_REGISTER_PLUGIN(NativeDevTools)
