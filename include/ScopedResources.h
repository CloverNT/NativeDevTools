#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>
#include <new>
#include <string_view>
#include <type_traits>
#include <utility>

namespace ndt {

class NativeDevTools;

template <class Fn>
class ScopeExit {
public:
    explicit ScopeExit(Fn fn) noexcept(std::is_nothrow_move_constructible_v<Fn>) : mFn(std::move(fn)) {}
    ~ScopeExit() {
        if (mActive)
            mFn();
    }

    ScopeExit(const ScopeExit&)            = delete;
    ScopeExit& operator=(const ScopeExit&) = delete;

    ScopeExit(ScopeExit&& o) noexcept(std::is_nothrow_move_constructible_v<Fn>)
        : mFn(std::move(o.mFn)), mActive(std::exchange(o.mActive, false)) {}
    ScopeExit& operator=(ScopeExit&&) = delete;

    void dismiss() noexcept {
        mActive = false;
    }

private:
    Fn   mFn;
    bool mActive{true};
};

template <class Fn>
[[nodiscard]] ScopeExit<std::decay_t<Fn>> makeScopeExit(Fn&& fn) {
    return ScopeExit<std::decay_t<Fn>>(std::forward<Fn>(fn));
}

// Immortal storage for process-lifetime caches whose elements may be referenced by background threads at exit.
template <class T>
class NoDestructor {
public:
    template <class... Args>
    explicit NoDestructor(Args&&... args) {
        std::construct_at(reinterpret_cast<T*>(mStorage), std::forward<Args>(args)...);
    }
    ~NoDestructor() = default;

    NoDestructor(const NoDestructor&)            = delete;
    NoDestructor& operator=(const NoDestructor&) = delete;

    [[nodiscard]] T& get() noexcept {
        return *std::launder(reinterpret_cast<T*>(mStorage));
    }
    [[nodiscard]] const T& get() const noexcept {
        return *std::launder(reinterpret_cast<const T*>(mStorage));
    }
    [[nodiscard]] T* operator->() noexcept {
        return &get();
    }
    [[nodiscard]] T& operator*() noexcept {
        return get();
    }

private:
    alignas(T) std::byte mStorage[sizeof(T)];
};

// Move-only intrusive smart pointer for content::DevToolsAgentHost*.
class AgentHostRef {
public:
    AgentHostRef() noexcept = default;
    ~AgentHostRef() {
        reset();
    }

    AgentHostRef(const AgentHostRef&)            = delete;
    AgentHostRef& operator=(const AgentHostRef&) = delete;

    AgentHostRef(AgentHostRef&& o) noexcept
        : mSelf(std::exchange(o.mSelf, nullptr)), mHost(std::exchange(o.mHost, nullptr)) {}

    AgentHostRef& operator=(AgentHostRef&& o) noexcept {
        if (this != &o) {
            reset();
            mSelf = std::exchange(o.mSelf, nullptr);
            mHost = std::exchange(o.mHost, nullptr);
        }
        return *this;
    }

    [[nodiscard]] static AgentHostRef adopt(NativeDevTools* self, void* host) noexcept {
        return AgentHostRef(self, host);
    }
    [[nodiscard]] static AgentHostRef retain(NativeDevTools* self, void* host);

    [[nodiscard]] void* get() const noexcept {
        return mHost;
    }
    explicit operator bool() const noexcept {
        return mHost != nullptr;
    }

    void* release() noexcept {
        mSelf = nullptr;
        return std::exchange(mHost, nullptr);
    }

    void reset();

private:
    AgentHostRef(NativeDevTools* self, void* host) noexcept : mSelf(self), mHost(host) {}

    NativeDevTools* mSelf{};
    void*           mHost{};
};

// Stateless deleter for foreign objects whose deleting destructor sits at vtable slot 0 (MSVC) / slot 1 (Itanium D0).
struct VirtualDeleter {
    void operator()(void* ptr) const noexcept;
};
using ScopedVirtualPtr = std::unique_ptr<void, VirtualDeleter>;

// Move-only owner for foreign Mojo endpoints that must be deleted asynchronously on the next libuv tick
// (e.g. hostEc while sHostImplDispatch is still on its call stack).
class DeferredVirtualPtr {
public:
    DeferredVirtualPtr() noexcept = default;
    DeferredVirtualPtr(NativeDevTools& self, void* ptr) noexcept : mSelf(ptr ? &self : nullptr), mPtr(ptr) {}
    ~DeferredVirtualPtr() {
        reset();
    }

    DeferredVirtualPtr(const DeferredVirtualPtr&)            = delete;
    DeferredVirtualPtr& operator=(const DeferredVirtualPtr&) = delete;

    DeferredVirtualPtr(DeferredVirtualPtr&& o) noexcept
        : mSelf(std::exchange(o.mSelf, nullptr)), mPtr(std::exchange(o.mPtr, nullptr)) {}

    DeferredVirtualPtr& operator=(DeferredVirtualPtr&& o) noexcept {
        if (this != &o) {
            reset();
            mSelf = std::exchange(o.mSelf, nullptr);
            mPtr  = std::exchange(o.mPtr, nullptr);
        }
        return *this;
    }

    [[nodiscard]] void* get() const noexcept {
        return mPtr;
    }
    explicit operator bool() const noexcept {
        return mPtr != nullptr;
    }

    void* release() noexcept {
        mSelf = nullptr;
        return std::exchange(mPtr, nullptr);
    }

    void reset();
    void reset(NativeDevTools& self, void* next);

private:
    NativeDevTools* mSelf{};
    void*           mPtr{};
};

// Move-only RAII wrapper for Mojo ScopedInterfaceEndpointHandle (by-value caller-destroyed on Itanium).
class ScopedSieh {
public:
    ScopedSieh() noexcept = default;
    explicit ScopedSieh(NativeDevTools* self, bool callCtor = true);
    ~ScopedSieh() {
        reset();
    }

    ScopedSieh(const ScopedSieh&)            = delete;
    ScopedSieh& operator=(const ScopedSieh&) = delete;

    ScopedSieh(ScopedSieh&& o) noexcept
        : mSelf(std::exchange(o.mSelf, nullptr)), mHandle(std::exchange(o.mHandle, nullptr)) {}

    ScopedSieh& operator=(ScopedSieh&& o) noexcept {
        if (this != &o) {
            reset();
            mSelf   = std::exchange(o.mSelf, nullptr);
            mHandle = std::exchange(o.mHandle, nullptr);
        }
        return *this;
    }

    [[nodiscard]] void* get() const noexcept {
        return mHandle;
    }
    [[nodiscard]] void** slot() noexcept {
        return &mHandle;
    }
    explicit operator bool() const noexcept {
        return mHandle != nullptr;
    }

    void* release() noexcept {
        mSelf = nullptr;
        return std::exchange(mHandle, nullptr);
    }

    void reset();

private:
    NativeDevTools* mSelf{};
    void*           mHandle{};
};

// Move-only RAII wrapper for a dynamically-sized libuv uv_timer_t handle with async uv_close cleanup.
class UvTimer {
public:
    using Callback = void(void*);

    UvTimer() noexcept = default;
    ~UvTimer() {
        reset();
    }

    UvTimer(const UvTimer&)            = delete;
    UvTimer& operator=(const UvTimer&) = delete;

    UvTimer(UvTimer&& o) noexcept
        : mSelf(std::exchange(o.mSelf, nullptr)), mHandle(std::exchange(o.mHandle, nullptr)) {}

    UvTimer& operator=(UvTimer&& o) noexcept {
        if (this != &o) {
            reset();
            mSelf   = std::exchange(o.mSelf, nullptr);
            mHandle = std::exchange(o.mHandle, nullptr);
        }
        return *this;
    }

    bool start(NativeDevTools* self, void* loop, std::uint64_t timeoutMs, Callback* cb, void* user);
    bool restart(std::uint64_t timeoutMs, Callback* cb);
    void reset();

    // Disarm without touching a torn-down uv_loop during CRT process-exit teardown.
    void abandon() noexcept {
        mSelf   = nullptr;
        mHandle = nullptr;
    }

    explicit operator bool() const noexcept {
        return mHandle != nullptr;
    }

    [[nodiscard]] static void* userData(const void* handle) noexcept {
        return handle ? *reinterpret_cast<void* const*>(handle) : nullptr;
    }

private:
    static void onClosedFree(void* handle) {
        std::unique_ptr<std::uint8_t[]> owned(static_cast<std::uint8_t*>(handle));
    }

    NativeDevTools* mSelf{};
    std::uint8_t*   mHandle{};
};

// Move-only RAII handle for an external CDP client attached via attachExternalCdpClient().
class ExternalCdpClientRef {
public:
    ExternalCdpClientRef() noexcept = default;
    ExternalCdpClientRef(NativeDevTools* self, void* client) noexcept : mSelf(self), mClient(client) {}
    ~ExternalCdpClientRef() {
        reset(false);
    }

    ExternalCdpClientRef(const ExternalCdpClientRef&)            = delete;
    ExternalCdpClientRef& operator=(const ExternalCdpClientRef&) = delete;

    ExternalCdpClientRef(ExternalCdpClientRef&& o) noexcept
        : mSelf(std::exchange(o.mSelf, nullptr)), mClient(std::exchange(o.mClient, nullptr)) {}

    ExternalCdpClientRef& operator=(ExternalCdpClientRef&& o) noexcept {
        if (this != &o) {
            reset(false);
            mSelf   = std::exchange(o.mSelf, nullptr);
            mClient = std::exchange(o.mClient, nullptr);
        }
        return *this;
    }

    [[nodiscard]] void* get() const noexcept {
        return mClient;
    }
    explicit operator bool() const noexcept {
        return mClient != nullptr;
    }

    void send(std::string_view message) const;

    void* release() noexcept {
        mSelf = nullptr;
        return std::exchange(mClient, nullptr);
    }

    void reset(bool hostAlreadyClosed = false);

private:
    NativeDevTools* mSelf{};
    void*           mClient{};
};

} // namespace ndt
