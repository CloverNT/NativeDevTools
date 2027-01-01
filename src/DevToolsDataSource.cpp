
#include "NativeDevTools.h"

#include <cstdlib>
#include <fstream>
#include <iterator>
#include <map>
#include <mutex>
#include <string>

namespace ndt {

using namespace sym;

bool NativeDevTools::loadBundledPak() {
    const auto pakPath = directory() / "devtools_resources.pak";
    const auto mapPath = directory() / "devtools_resources.map";

    std::ifstream pf(pakPath, std::ios::binary);
    if (!pf) {
        logWarn("[dock] devtools_resources.pak missing: {}", pakPath.string());
        return false;
    }
    mPakData.assign(std::istreambuf_iterator<char>(pf), std::istreambuf_iterator<char>());
    const std::size_t n    = mPakData.size();
    const auto* const p    = reinterpret_cast<const unsigned char*>(mPakData.data());
    const auto        rd16 = [&](std::size_t o) -> std::uint16_t {
        return static_cast<std::uint16_t>(p[o] | (p[o + 1] << 8));
    };
    const auto rd32 = [&](std::size_t o) -> std::uint32_t {
        return std::uint32_t(p[o]) | (std::uint32_t(p[o + 1]) << 8) | (std::uint32_t(p[o + 2]) << 16) |
               (std::uint32_t(p[o + 3]) << 24);
    };
    if (n < 12 || rd32(0) != 5) {
        logWarn("[dock] devtools_resources.pak: not a v5 pak ({} bytes)", n);
        return false;
    }
    const std::uint16_t   rc     = rd16(8);  // resource_count
    const std::uint16_t   ac     = rd16(10); // alias_count
    constexpr std::size_t kIndex = 12;
    if (kIndex + (std::size_t(rc) + 1) * 6 + std::size_t(ac) * 4 > n) {
        logWarn("[dock] devtools_resources.pak: index truncated");
        return false;
    }
    // (id u16, offset u32) x (rc+1); data[id_i] spans [offset_i, offset_{i+1}).
    for (std::uint16_t i = 0; i < rc; ++i) {
        const std::size_t   eo = kIndex + std::size_t(i) * 6;
        const std::uint32_t s  = rd32(eo + 2);
        const std::uint32_t e  = rd32(eo + 8); // next entry's offset
        if (s > e || e > n) {
            logWarn("[dock] devtools_resources.pak: entry {} out of range", rd16(eo));
            return false;
        }
        mPakIndex.emplace(rd16(eo), std::pair{s, e});
    }

    const std::size_t aliasOff = kIndex + (std::size_t(rc) + 1) * 6;
    for (std::uint16_t i = 0; i < ac; ++i) {
        const std::size_t   ao  = aliasOff + std::size_t(i) * 4;
        const std::uint16_t idx = rd16(ao + 2);
        if (idx < rc) {
            const std::size_t eo = kIndex + std::size_t(idx) * 6;
            mPakIndex.emplace(rd16(ao), std::pair{rd32(eo + 2), rd32(eo + 8)});
        }
    }

    std::ifstream mf(mapPath);
    if (!mf) {
        logWarn("[dock] devtools_resources.map missing: {}", mapPath.string());
        return false;
    }
    std::string line;
    while (std::getline(mf, line)) {
        if (!line.empty() && line.back() == '\r')
            line.pop_back();
        const auto sp = line.find(' ');
        if (sp == std::string::npos)
            continue;
        const unsigned long id = std::strtoul(line.c_str(), nullptr, 10);
        if (id && sp + 1 < line.size())
            mPathToId.emplace(line.substr(sp + 1), static_cast<std::uint16_t>(id));
    }
    logInfo("[dock] bundled DevTools pak: {} resources, {} paths ({} bytes)", mPakIndex.size(), mPathToId.size(), n);
    return !mPakIndex.empty() && !mPathToId.empty();
}

const std::string* NativeDevTools::decodeResource(const std::string& rel) {
    // Immortal cache: RefCountedStaticMemory points directly into std::string buffers, so the map
    // must outlive Chromium IO threads at process exit. std::map guarantees node pointer stability.
    static NoDestructor<std::mutex>                         cacheMu;
    static NoDestructor<std::map<std::string, std::string>> cache;
    {
        std::lock_guard lock(*cacheMu);
        if (auto it = cache->find(rel); it != cache->end())
            return it->second.empty() ? nullptr : &it->second;
    }
    const auto fail = [&]() -> const std::string* {
        std::lock_guard lock(*cacheMu);
        cache->emplace(rel, std::string{});
        return nullptr;
    };

    const auto pit = mPathToId.find(rel);
    if (pit == mPathToId.end()) {
        logWarn("[dock] devtools:// path not bundled: {}", rel);
        return fail();
    }
    const auto xit = mPakIndex.find(pit->second);
    if (xit == mPakIndex.end())
        return fail();
    const auto* const blob = reinterpret_cast<const unsigned char*>(mPakData.data()) + xit->second.first;
    const std::size_t len  = xit->second.second - xit->second.first;

    std::string out;
    if (len >= 8 && blob[0] == 0x1e && blob[1] == 0x9b) { // magic
        std::uint64_t dec = 0;
        for (int i = 0; i < 6; ++i)
            dec |= std::uint64_t(blob[2 + i]) << (8 * i);
        out.resize(static_cast<std::size_t>(dec));
        std::size_t cap = out.size();
        const int   ok  = mBrotli(len - 8, blob + 8, &cap, reinterpret_cast<unsigned char*>(out.data()));
        if (ok != 1 || cap != out.size()) {
            logWarn("[dock] brotli decode failed: {} (ok={} got={} want={})", rel, ok, cap, out.size());
            return fail();
        }
    } else {
        out.assign(reinterpret_cast<const char*>(blob), len); // raw (uncompressed) entry
    }
    if (rel == "models/live-metrics/web-vitals-injected/web-vitals-injected.generated.js") {
        // Bound Document.prototype.addEventListener tracking while DevTools stays open, and remove on removeEventListener.
        static constexpr std::string_view kOrigDocHook =
                "const De=Document.prototype.addEventListener;Document.prototype.addEventListener=function(...e){return "
                "be.push(e),De.call(this,...e)};";
        static constexpr std::string_view kFixedDocHook =
                "const De=Document.prototype.addEventListener,Dr=Document.prototype.removeEventListener;"
                "Document.prototype.addEventListener=function(...e){"
                "if(be.length>=64){const old=be.shift();if(old)try{Dr.call(this,...old)}catch{}}"
                "be.push(e);return De.call(this,...e)};"
                "Document.prototype.removeEventListener=function(...e){"
                "for(let i=be.length-1;i>=0;--i){if(be[i][0]===e[0]&&be[i][1]===e[1]){be.splice(i,1);break}}"
                "return Dr.call(this,...e)};";
        if (const auto docPos = out.find(kOrigDocHook); docPos != std::string::npos) {
            out.replace(docPos, kOrigDocHook.size(), kFixedDocHook);
        }

        // Ensure kill-switch releases retained PerformanceEventTiming/observer arrays and restores prototypes.
        static constexpr std::string_view kOrigKill =
                "window.__chromium_devtools_kill_live_metrics=()=>{if(!Ie){for(const e of Se)e.disconnect();"
                "for(const e of Ee)window.removeEventListener(...e);for(const e of be)document.removeEventListener(...e);"
                "Ie=!0}};";
        static constexpr std::string_view kFixedKill =
                "window.__chromium_devtools_kill_live_metrics=()=>{if(!Ie){for(const e of Se)e.disconnect();"
                "for(const e of Ee)window.removeEventListener(...e);for(const e of be)document.removeEventListener(...e);"
                "Se.length=0;Ee.length=0;be.length=0;Pe.length=0;F.length=0;w.length=0;P.clear();"
                "ee.length=0;te.length=0;ie.clear();Z=void 0;"
                "if(Window.prototype.addEventListener!==Le)Window.prototype.addEventListener=Le;"
                "if(Document.prototype.addEventListener!==De)Document.prototype.addEventListener=De;"
                "if(typeof Dr==='function'&&Document.prototype.removeEventListener!==Dr)"
                "Document.prototype.removeEventListener=Dr;"
                "if(globalThis.PerformanceObserver===Ce)globalThis.PerformanceObserver=Object.getPrototypeOf(Ce);"
                "Ie=!0}};";
        if (const auto pos = out.find(kOrigKill); pos != std::string::npos) {
            out.replace(pos, kOrigKill.size(), kFixedKill);
            logInfo("[dock] patched web-vitals-injected for bounded listeners and full GC release");
        } else {
            logWarn("[dock] web-vitals-injected kill switch pattern not found (pak updated?)");
        }
    }
    const std::string* cachedPtr = nullptr;
    std::size_t        cachedSz  = 0;
    int                decodedNo = 0;
    {
        std::lock_guard lock(*cacheMu);
        auto [it, inserted] = cache->emplace(rel, std::move(out));
        cachedPtr           = it->second.empty() ? nullptr : &it->second;
        cachedSz            = it->second.size();
        static int n        = 0;
        if (inserted)
            decodedNo = ++n;
    }
    if (decodedNo > 0 && (decodedNo <= 6 || decodedNo % 100 == 0))
        logInfo("[dock] devtools:// decoded #{} {} ({}B)", decodedNo, rel, cachedSz);
    return cachedPtr;
}

void NativeDevTools::installBundledDataSourceHook() {
    const Memory::Address entry = scanText(kBundledStartDataReq, "BundledDataSource::StartBundledDataRequest");
    if (!entry) {
        logWarn("[dock] StartBundledDataRequest not found — devtools:// resource supply disabled");
        return;
    }
    mRefCountedMemCtor = scanFn<RefCountedMemCtorFn>(kRefCountedMemCtor, "RefCountedStaticMemory ctor");
    mCallbackRun       = scanFn<CallbackRunFn>(kCallbackRun, "GotDataCallback::Run");
    mBrotli            = scanFn<BrotliDecompressFn>(kBrotliDecompress, "BrotliDecoderDecompress");
    if (!mRefCountedMemCtor || !mCallbackRun || !mBrotli || !mNew) {
        logWarn("[dock] supply primitives not found — devtools:// resource supply disabled");
        return;
    }
    if (!loadBundledPak()) {
        logWarn("[dock] bundled DevTools pak unavailable — devtools:// resource supply disabled");
        return;
    }
    auto hook = Memory::Hook::Inline::Create<BundledStartDataReqFn>(
            entry,
            [this](auto& original, void* self, void* pathStr, void* callback) -> void {
                std::string rel = readLibcxxString(pathStr);
                if (!rel.empty())
                    if (auto q = rel.find_first_of("?#"); q != std::string::npos)
                        rel.resize(q);
                const std::string* content = rel.empty() ? nullptr : decodeResource(rel);
                if (!content) {
                    original(self, pathStr, callback);
                    return;
                }
                void* obj = mNew(32);
                if (!obj) {
                    original(self, pathStr, callback);
                    return;
                }
                mRefCountedMemCtor(obj, SpanArg{content->data(), content->size()});         // stores {data,size}
                *reinterpret_cast<volatile std::int32_t*>(static_cast<char*>(obj) + 8) = 1; // refcount = 1
#if NDT_CALLBACK_BY_VALUE
                void* cbSlot = callback;
                mCallbackRun(&cbSlot, obj);
#else
                mCallbackRun(callback, obj); // callback = caller temp; consumes it, releases bytes
#endif
            });
    if (!hook) {
        logError("[dock] hook StartBundledDataRequest failed: {}", hook.error().message);
        return;
    }
    mBundledHook = std::move(hook.value());
    logInfo("[dock] hooked BundledDataSource::StartBundledDataRequest @ {:#x} ({} bundled resources)",
            entry,
            mPathToId.size());
}

} // namespace ndt
