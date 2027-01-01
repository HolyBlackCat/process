#pragma once

#include <atomic>
#include <cassert>
#include <chrono> // For `std::this_thread::sleep_for()`, to pass the duration.
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstdint>
#include <cwchar> // For `std::swprintf()`, `std::wcslen()`.
#include <functional>
#include <initializer_list>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <ranges>
#include <span>
#include <string_view>
#include <string>
#include <thread> // For `std::this_thread::sleep_for()`.
#include <type_traits>
#include <unordered_set>
#include <utility>
#include <variant>
#include <vector>

#ifndef EM_PROC_EXCEPTIONS
#  ifdef __cpp_exceptions
#    define EM_PROC_EXCEPTIONS 1
#  else
#    define EM_PROC_EXCEPTIONS 0
#  endif
#endif
#if EM_PROC_EXCEPTIONS
#include <stdexcept>
#endif


#ifdef _WIN32

#include <cinttypes>
#pragma push_macro("NOMINMAX")
#pragma push_macro("WIN32_LEAN_AND_MEAN")
#define NOMINMAX 1 // Using `1` instead of empty to avoid redefinition warnings on GCC, since some MinGW internals also define this.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#pragma pop_macro("NOMINMAX")
#pragma pop_macro("WIN32_LEAN_AND_MEAN")

#else // if POSIX

#include <cstring> // For `std::strerror()`.
#include <dirent.h>
#include <fcntl.h> // For `fcntl()`.
#include <poll.h>
#include <signal.h> // For `sigaction()`.
#include <spawn.h> // For `posix_spawn()` and friends.
#include <sys/types.h> // For `pid_t`.
#include <sys/wait.h> // For `waitpid()`.
#include <unistd.h>

#if __APPLE__
#  include <crt_externs.h> // For `_NSGetEnviron()`.
#  include <Availability.h> // For SDK version macros.
#endif

#endif // POSIX


#ifndef _WIN32

// MacOS version checking BS.
#ifdef __APPLE__

// Do we have `__builtin_available`? Should be true on Clang and false on GCC.
#ifndef EM_PROC_HAVE_MACOS_BUILTIN_AVAILABLE
#  ifdef __has_builtin
#    if __has_builtin(__builtin_available)
#      define EM_PROC_HAVE_MACOS_BUILTIN_AVAILABLE 1
#    else
#      define EM_PROC_HAVE_MACOS_BUILTIN_AVAILABLE 0
#    endif
#  else
#    define EM_PROC_HAVE_MACOS_BUILTIN_AVAILABLE 0
#  endif
#endif

#if EM_PROC_HAVE_MACOS_BUILTIN_AVAILABLE
// Checks at runtime that MacOS version is at least this number.
// Note that apparently compilers can optimize this away if the min version is set high enough, so don't bother doing that manually.
#  define DETAIL_EM_PROC_MACOS_BUILTIN_AVAILABLE(x) __builtin_available(macOS x##.0, iOS x##.0, tvOS x##.0, watchOS x##.0, visionOS x##.0, *)
#endif

// Is min targeted Apple OS version at least `x`?
#define DETAIL_EM_PROC_MACOS_VERSION_MIN_REQUIRED_AT_LEAST(x) \
    __MAC_OS_X_VERSION_MIN_REQUIRED  >= (x##0000) || \
    __IPHONE_OS_VERSION_MIN_REQUIRED >= (x##0000) || \
    __TV_OS_VERSION_MIN_REQUIRED     >= (x##0000) || \
    __WATCH_OS_VERSION_MIN_REQUIRED  >= (x##0000) || \
    __VISION_OS_VERSION_MIN_REQUIRED >= (x##0000)
// Is max targeted Apple OS version at least `x`?
#define DETAIL_EM_PROC_MACOS_VERSION_MAX_ALLOWED_AT_LEAST(x) \
    __MAC_OS_X_VERSION_MAX_ALLOWED  >= (x##0000) || \
    __IPHONE_OS_VERSION_MAX_ALLOWED >= (x##0000) || \
    __TV_OS_VERSION_MAX_ALLOWED     >= (x##0000) || \
    __WATCH_OS_VERSION_MAX_ALLOWED  >= (x##0000) || \
    __VISION_OS_VERSION_MAX_ALLOWED >= (x##0000)

// If we have `__builtin_available`, then we check the min version, and then do runtime checks. Otherwise we check the max version and don't do runtime checks.
#if EM_PROC_HAVE_MACOS_BUILTIN_AVAILABLE
#  define DETAIL_EM_PROC_MACOS_VERSION_FOR_FEATURES_AT_LEAST(x) DETAIL_EM_PROC_MACOS_VERSION_MIN_REQUIRED_AT_LEAST(x)
#else
#  define DETAIL_EM_PROC_MACOS_VERSION_FOR_FEATURES_AT_LEAST(x) DETAIL_EM_PROC_MACOS_VERSION_MIN_REQUIRED_AT_LEAST(x)
#endif

#else // if not __APPLE__
#  define DETAIL_EM_PROC_MACOS_VERSION_FOR_FEATURES_AT_LEAST(x) false
#endif // __APPLE__


// Do we have `WCOREDUMP`?
#ifndef EM_PROC_CAN_DETECT_CORE_DUMPS
#  ifdef WCOREDUMP // Manual says to ifdef this: https://linux.die.net/man/2/waitpid
#    define EM_PROC_CAN_DETECT_CORE_DUMPS 1
#  else
#    define EM_PROC_CAN_DETECT_CORE_DUMPS 0
#  endif
#endif


// Do we have `pipe2()`?

#ifndef EM_PROC_HAVE_PIPE2
#  if defined(__linux__) && defined(_GNU_SOURCE)
#    define EM_PROC_HAVE_PIPE2 1
#  elif DETAIL_EM_PROC_MACOS_VERSION_FOR_FEATURES_AT_LEAST(27)
#    define EM_PROC_HAVE_PIPE2 1
#    if EM_PROC_HAVE_MACOS_BUILTIN_AVAILABLE
#      define EM_PROC_HAVE_PIPE2_RUNTIME DETAIL_EM_PROC_MACOS_BUILTIN_AVAILABLE(27)
#    endif
#  else
#    define EM_PROC_HAVE_PIPE2 0
#  endif
#endif

// `DETAIL_EM_PROC_DISPATCH_PIPE2(have_pipe2, no_pipe2)` expands to `have_pipe2` or `no_pipe2`. The condition can either be runtime or compile-time, depending on the platform.
#if EM_PROC_HAVE_PIPE2
#  ifdef EM_PROC_HAVE_PIPE2_RUNTIME
#    define DETAIL_EM_PROC_DISPATCH_PIPE2(have_pipe2, no_pipe2) (EM_PROC_HAVE_PIPE2_RUNTIME ? (have_pipe2) : (no_pipe2))
#  else
#    define DETAIL_EM_PROC_DISPATCH_PIPE2(have_pipe2, no_pipe2) have_pipe2
#  endif
#else
#  define DETAIL_EM_PROC_DISPATCH_PIPE2(have_pipe2, no_pipe2) no_pipe2
#endif


// Do we have `posix_spawn_file_actions_addclosefrom_np()`?
// At the time of writing, it exists on Linux but not on MacOS.

#ifndef EM_PROC_HAVE_POSIX_SPAWN_FILE_ACTIONS_ADDCLOSEFROM_NP
// In theory, this function can be disabled with a macro. The condition is shared with `posix_spawn_file_actions_addchdir_np()`.
// In practice, since we don't handle missing `posix_spawn_file_actions_addchdir_np()` at all, I'm not bothering with this condition here.
#  ifdef __linux__
#    define EM_PROC_HAVE_POSIX_SPAWN_FILE_ACTIONS_ADDCLOSEFROM_NP 1
#  else
#    define EM_PROC_HAVE_POSIX_SPAWN_FILE_ACTIONS_ADDCLOSEFROM_NP 0
#  endif
#endif


// Can we access `/proc/self/fd`?
// Incorrectly setting this to true is not an issue. If this is true and `/proc/self/fd` fails to open, we fall back to another approach.
#ifndef EM_PROC_HAVE_PROC_SELF_FD
#  ifdef __APPLE__
#    define EM_PROC_HAVE_PROC_SELF_FD 0
#  else
#    define EM_PROC_HAVE_PROC_SELF_FD 1
#  endif
#endif


// Do we have `sa_sigaction` field in `struct sigaction`.
// Seems to normally be true. But I see the field being `#ifdef`ed in the header, so in theory it could be missing. I don't feel like replicating the glibc condition that uses their internal macros.
#ifndef EM_PROC_HAVE_SA_SIGACTION
#  define EM_PROC_HAVE_SA_SIGACTION 1
#endif

#endif // POSIX


// We emulate `.resize_and_overwrite()` on vectors by directly poking their size member. For that we need to know its offset inside of the vector, which happens to be the same on the big 3 standard libraries (it's the middle pointer).
// When the vector has an allocator, different standard libraries diverge on where they put it (before or after the pointers). We don't use this macro with non-empty allocators.
// Since we only increment/decrement the value, in theory we can even work with vector ABI that stores size instead of a pointer (libc++ was planning to do that behind a macro).
// `EM_PROC_STD_VECTOR_SIZE_MEMBER_OFFSET` is this offset in multiples of pointer size, or `-1` to opt out of this trick.
#ifndef EM_PROC_STD_VECTOR_SIZE_MEMBER_OFFSET
#  if defined(_GLIBCXX_RELEASE) || defined(_LIBCPP_VERSION) || defined(_MSVC_STL_VERSION)
#    define EM_PROC_STD_VECTOR_SIZE_MEMBER_OFFSET 1
#  else
#    define EM_PROC_STD_VECTOR_SIZE_MEMBER_OFFSET -1 // Disable.
#  endif
#endif


#ifndef EM_PROC_INDETERMINATE
#  if __has_cpp_attribute(indeterminate)
#    define EM_PROC_INDETERMINATE [[indeterminate]]
#  else
#    define EM_PROC_INDETERMINATE
#  endif
#endif


#ifdef _WIN32
// Usage: `EM_PROC_NATIVE("blah")`.
// Makes a string literal wide on Windows, and returns it as is on other platforms.
#define EM_PROC_NATIVE(x) L"" x ""
#else
// Usage: `EM_PROC_NATIVE("blah")`.
// Makes a string literal wide on Windows, and returns it as is on other platforms.
#define EM_PROC_NATIVE(x) "" x ""
#endif

// Some user-facing OS macros if you prefer.
#ifdef _WIN32
#define EM_PROC_PLATFORM_WIN 1
#define EM_PROC_PLATFORM_POSIX 0
#else
#define EM_PROC_PLATFORM_WIN 0
#define EM_PROC_PLATFORM_POSIX 1
#endif

// Synthesizes operators for a enum of flags: `&`, `|`, and `~`. Also multiplication by a bool.
#define DETAIL_EM_PROC_FLAG_ENUM(name_) DETAIL_EM_PROC_FLAG_ENUM_CUSTOM(, name_)

// Same, but works at class scope.
#define DETAIL_EM_PROC_FLAG_ENUM_IN_CLASS(name_) DETAIL_EM_PROC_FLAG_ENUM_CUSTOM(friend, name_)

// Same, but lets you specify a custom decl-specifier-seq.
#define DETAIL_EM_PROC_FLAG_ENUM_CUSTOM(prefix_, name_) \
    [[nodiscard, maybe_unused]] prefix_ constexpr name_ operator&(name_ a, name_ b) {return name_(::std::underlying_type_t<name_>(a) & ::std::underlying_type_t<name_>(b));} \
    [[nodiscard, maybe_unused]] prefix_ constexpr name_ operator|(name_ a, name_ b) {return name_(::std::underlying_type_t<name_>(a) | ::std::underlying_type_t<name_>(b));} \
    [[nodiscard, maybe_unused]] prefix_ constexpr name_ operator~(name_ a) {return name_(~::std::underlying_type_t<name_>(a));} \
    [[maybe_unused]] prefix_ constexpr name_ &operator&=(name_ &a, name_ b) {return a = a & b;} \
    [[maybe_unused]] prefix_ constexpr name_ &operator|=(name_ &a, name_ b) {return a = a | b;} \
    [[nodiscard, maybe_unused]] prefix_ constexpr name_ operator*(name_ a, bool b) {return b ? a : name_{};} \
    [[nodiscard, maybe_unused]] prefix_ constexpr name_ operator*(bool a, name_ b) {return a ? b : name_{};} \
    [[maybe_unused]] prefix_ constexpr name_ &operator*=(name_ &a, bool b) {return a = a * b;} \
    [[nodiscard, maybe_unused]] prefix_ constexpr name_ operator<<(name_ a, int b) {return name_(::std::underlying_type_t<name_>(a) << b);} \
    [[nodiscard, maybe_unused]] prefix_ constexpr name_ operator>>(name_ a, int b) {return name_(::std::underlying_type_t<name_>(a) >> b);} \
    [[maybe_unused]] prefix_ constexpr name_ &operator<<=(name_ &a, int b) {return a = a << b;} \
    [[maybe_unused]] prefix_ constexpr name_ &operator>>=(name_ &a, int b) {return a = a >> b;} \


namespace em::Proc
{
    class BasicIoStream;
}

// Doing it here to avoid having to exit the namespace in the middle of the header.
// Don't want to set up some generic customization point either, just for my library.
template <>
struct std::hash<em::Proc::BasicIoStream>
{
    [[nodiscard]] std::size_t operator()(const em::Proc::BasicIoStream &stream) const;
};

namespace em::Proc
{
    // Some tag types:

    struct TagErrorMessage {explicit TagErrorMessage() = default;};
    // Construct an object in an invalid state, storing the provided error message.
    inline constexpr TagErrorMessage error_message{};

    struct TagTakeOwnership {explicit TagTakeOwnership() = default;};
    // Take ownership of some owning handle.
    inline constexpr TagTakeOwnership take_ownership{};

    struct TagNonOwning {explicit TagNonOwning() = default;};
    // Store a handle or pointer without taking ownership of it.
    inline constexpr TagNonOwning non_owning{};

    #ifdef _WIN32
    struct TagWindowsOnly {explicit TagWindowsOnly() = default;};
    // This is passed as the first argument to constructors to acknowledge that you understand that they're Windows-specific, and need to be wrapped in `#ifdef _WIN32`.
    // Normal functions use the `_Win` suffix (or `_Posix` for POSIX) because it looks nicer.
    inline constexpr TagWindowsOnly windows_only{};
    #endif


    #ifdef _WIN32
    using NativeChar = wchar_t;
    using Pid = DWORD; // Process ID type. This is always some integer type. For me, `DWORD` is `unsigned long` (which is 32-bit on Windows).
    #else
    using NativeChar = char;
    using Pid = pid_t; // Process ID type. This is always some integer type. For me, `pid_t` is `int`.
    #endif


    // Stores the global library settings. See `GlobalSettings()` below.
    struct Settings
    {
        // Stores a single flag of the settings.
        class Flag
        {
            // I don't know if this use of atomics makes sense. Should be good enough.

          public:
            Flag(bool value) : storage(value) {}

            Flag(const Flag &) = delete;
            Flag &operator=(const Flag &) = delete;

            // Returns true on success, false if the flag was already consumed.
            bool Set(bool value)
            {
                std::uint8_t cur = storage.load(std::memory_order_relaxed);

                while (true)
                {
                    if (cur & 2)
                        return false; // Already was consumed.

                    if (storage.compare_exchange_weak(cur, value, std::memory_order_relaxed))
                        return true;
                }
            }

            // Returns the current value of the flag.
            // If `out_already_consumed` is specified, updates it to indicate if the library already consumed the value of the flag. In that case it's too late to change it, and `Set()` will always fail.
            [[nodiscard]] bool Get(bool *out_already_consumed = nullptr) const
            {
                std::uint8_t cur = storage.load(std::memory_order_relaxed);
                if (out_already_consumed)
                    *out_already_consumed = bool(cur & 2);
                return bool(cur & 1);
            }

            // Returns the current value of the flag, same as `Get()`, but also prevents further changes to it.
            // Normally you shouldn't call this yourself, the library will do it for you.
            [[nodiscard]] bool Consume()
            {
                return bool(storage.fetch_or(2, std::memory_order_relaxed) & 1);
            }

          private:
            // Lowest bit is value, second bit is whether it was already read.
            std::atomic_uint8_t storage = 1;
        };

        #ifdef _WIN32
        // Set to false to not call `SetErrorMode(SEM_NOOPENFILEERRORBOX | SEM_FAILCRITICALERRORS)`.
        // Calling that prevents some implicit error messageboxes from being displayed (mainly when opening files?), and instead just reports the errors to the application.
        // SDL sets this temporarily for opening files, but since this is process-wide, I think I'd rather do it once.
        Flag disable_error_messageboxes_win = true;
        #else
        // If true, we set `SIGPIPE` handling to ignore, unless it's already set to something else.
        // This prevents a crash (receiving `SIGPIPE`) when writing to a pipe that's closed from the other end. Instead the write will report an error. This matches Windows behavior, where there is no `SIGPIPE`.
        // Note that if your own standard output streams happen to be attached to pipes (because whatever ran your process did that), writing to them will also not crash, and will instead report a stream error to you.
        Flag ignore_sigpipe_posix = true;
        // If true, check that `SIGCHLD` is not set to automatically destroy handles of finished subprocesses (the handles being their PIDs that you need to close with `waitpid()`).
        // It would do that if set to `SIG_IGN` or if flag `SA_NOCLDWAIT` is set for it.
        // This is a best effort check, since you could set `SIGCHLD` to close the handles manually using `waitpid()` or whatever.
        // We currently don't support operating with this `SIGCHLD` behavior (it closing the handles one way or another).
        //   Adding the ability to release the handle from `Process` wouldn't be enough I think, since if e.g. the constructor of `Process` throws after starting the process
        //   and before we had the chance to release the handle, it'll explode. We'd need a params flag to disable ownership, or infer it from the signal handler.
        Flag check_sigchld_posix = true;
        #endif

        // Disables the flags that would touch any process-wide settings.
        // Returns true on success, or false if some of the flags were already consumed.
        bool DisableChangingProcessWideSettings()
        {
            bool ok = true;

            #ifdef _WIN32
            if (!disable_error_messageboxes_win.Set(false))
                ok = false;
            #else
            if (!ignore_sigpipe_posix.Set(false))
                ok = false;
            if (!check_sigchld_posix.Set(false))
                ok = false;
            #endif

            return ok;
        }
    };

    namespace detail
    {
        struct SettingsStorage
        {
            Settings settings;
            std::atomic<Settings *> ptr = &settings;
        };

        [[nodiscard]] inline SettingsStorage &GlobalSettingsStorage()
        {
            static SettingsStorage ret;
            return ret;
        }
    }

    // Returns the global library settings that you can modify. You should set them before the first use of the library.
    //
    // By default, this library will change some process-wide platform-specific settings to sane values.
    // You can opt out of that by changing the respective flag to false, or `GlobalSettings().DisableChangingProcessWideSettings();` to set all flags to false.
    //
    // The library checks each flag exactly once, when it needs it. After that it can't be changed.
    //
    // If you use this library from multiple DLLs (possibly in a header included in multiple DLLs), each DLL will have its own copy of the settings (always true on Windows,
    //   true elsewhere if you passed `-fvisibility-inlines-hidden` in addition to `-fvisibility=hidden`, which is a good idea).
    // So the other DLL will try to apply the settings again for itself too, even if another DLL already did.
    // But the underlying settings are process-wide, not DLL-wide, so make sure you set the flags to the same values in every DLL to get sane behavior.
    // A false flag does nothing instead of undoing the process-wide changes, so if the settings are not consistent across DLLs, those process-wide settings should converge on the OR of the flags across DLLs.
    //
    // You can use `SetGlobalSettingsPtr()` to merge those settings across DLLs, for more sanity. See below.
    [[nodiscard]] inline Settings &GlobalSettings()
    {
        return *detail::GlobalSettingsStorage().ptr.load(std::memory_order_acquire);
    }

    // Makes `GlobalSettings()` point elsewhere. Good for merging settings structs across DLLs. If given null, restores the default location.
    // This should really only point to global variables (the default storage used by `GlobalSettings()` counts as one). If not, you're risking a data race,
    //   since another thread can still use the old struct for a while after you change the pointer.
    inline void SetGlobalSettingsPtr(Settings *ptr)
    {
        detail::SettingsStorage &storage = detail::GlobalSettingsStorage();
        storage.ptr.store(ptr ? ptr : &storage.settings, std::memory_order_release);
    }


    namespace detail
    {
        template <typename T>
        constexpr bool is_basic_string_view = false;
        template <typename T>
        constexpr bool is_basic_string_view<std::basic_string_view<T>> = true;

        // True if `T` is not a specialization of `basic_string_view` but is convertible to one with CTAD.
        template <typename T>
        concept ConvertibleToStringView = !is_basic_string_view<std::remove_cvref_t<T>> && requires(T &&t){std::basic_string_view(decltype(t)(t));};
    }

    #ifdef _WIN32
    // This is primarily for internal use, and exposed as a courtesy. You can also use `class NativeString` defined below.
    // Converts between `std::string` and `std::wstring` in both directions.
    // By default, replaces invalid characters in the input with placeholders.
    // If `success` is specified, instead returns an empty string if the input has invalid characters, and writes `false` to `success`. On success, writes `true`.
    template <typename Char>
    [[nodiscard]] std::basic_string<std::conditional_t<std::is_same_v<Char, char>, wchar_t, char>> ConvertString_Win(std::basic_string_view<Char> in, bool *success = nullptr)
    {
        using RetChar = std::conditional_t<std::is_same_v<Char, char>, wchar_t, char>;

        // Put this here for NVRO purposes.
        std::basic_string<RetChar> ret;

        if (in.empty())
        {
            // This is special-cased because `MultiByteToWideChar()` returns 0 to indicate failure.
            if (success)
                *success = true;
            return ret;
        }

        const DWORD flags = success ? MB_ERR_INVALID_CHARS : 0;

        auto Convert = [&](RetChar *out, int out_size) -> int
        {
            if constexpr (std::is_same_v<Char, wchar_t>)
                return WideCharToMultiByte(CP_UTF8, flags, in.data(), (int)in.size(), out, out_size, nullptr, nullptr);
            else
                return MultiByteToWideChar(CP_UTF8, flags, in.data(), (int)in.size(), out, out_size);
        };

        int expected_size = Convert(nullptr, 0);
        if (expected_size == 0)
        {
            // If `!success`, this shouldn't be possible. Then assert.
            assert(success && "`MultiByteToWideChar()` failed when calculating the buffer size.");

            if (success)
                *success = false;
            return ret;
        }

        ret.resize(std::size_t(expected_size)); // `expected_size` only includes space for null-terminator if the input size included it, so not in our case.

        int actual_size = Convert(ret.data(), expected_size);
        if (actual_size == 0)
        {
            // If `!success`, this shouldn't be possible. Then assert.
            assert(success && "`MultiByteToWideChar()` failed when encoding.");

            ret.clear(); // Avoid returning half-baked string.

            if (success)
                *success = false;
            return ret;
        }

        assert(actual_size == expected_size); // Can they ever not be equal?
        ret.resize(std::size_t(actual_size)); // If not, this will shrink the string.

        if (success)
            *success = true;
        return ret;
    }

    // A convenience overload to take things convertible to `std::basic_string_view` (as opposed to `std::basic_string_view` itself) without specifying the template argument.
    [[nodiscard]] auto ConvertString_Win(detail::ConvertibleToStringView auto &&in, bool *success = nullptr)
    {
        return ConvertString_Win(std::basic_string_view(decltype(in)(in)), success);
    }
    #endif

    // We use this instead of `std::string` in a few places.
    // On Windows this stores `std::wstring` rather than `std::string`, but it's still constructible from `std::string` on all platforms (on Windows this converts from UTF-8).
    // On Windows you can construct it from `std::wstring` directly if you have that. (Similarly narrow and wide `string_view`s, etc.)
    // This is currently only used to store environment variables, but you're also free to use it in your own code.
    struct NativeString
    {
        using UnderlyingType = std::basic_string<NativeChar>;

        // `std::wstring` on Windows, `std::string` on POSIX.
        UnderlyingType native;


        // Constructs an empty string.
        [[nodiscard]] NativeString() {}

        NativeString(std::nullptr_t) = delete;

        #ifdef _WIN32
        // Set the value as a UTF-8 string.
        // If `success` is not specified, then invalid characters in the input will be replaced with placeholders in the result.
        // If `success` is specfied, then invalid characters cause the result to be empty instead. Writes true to `success` on success and false on failure.
        // Not specifying `success` is completely fine.
        [[nodiscard]] NativeString(std::string_view value, bool *success = nullptr) : native(ConvertString_Win(value, success)) {}
        [[nodiscard]] NativeString(const std::string &value, bool *success = nullptr) : NativeString(std::string_view(value), success) {}
        [[nodiscard]] NativeString(const char *value, bool *success = nullptr) : NativeString(std::string_view(value), success) {}

        // This assigns to the underlying string directly.
        // Since this doesn't need to change the encoding, so there's no `success` parameter.
        [[nodiscard]] NativeString(std::wstring value) : native(std::move(value)) {}
        // Add more overloads to help with implicit conversions.
        [[nodiscard]] NativeString(std::wstring_view value) : native(value) {}
        [[nodiscard]] NativeString(const wchar_t *value) : native(value) {}
        #else
        // Set the string value.
        // On POSIX those never fail. If `success` is specified, writes `true` to it.
        // See the comments on the Windows version fow how it can fail there.
        [[nodiscard]] NativeString(std::string value, bool *success = nullptr)      : native(std::move(value)) {if (success) *success = true;}
        [[nodiscard]] NativeString(std::string_view value, bool *success = nullptr) : native(value)            {if (success) *success = true;}
        [[nodiscard]] NativeString(const char *value, bool *success = nullptr)      : native(value)            {if (success) *success = true;}
        #endif

        #ifdef _WIN32
        // Returns the value as a UTF-8 string.
        // If `success` is not specified, then invalid characters in the input will be replaced with placeholders in the result.
        // If `success` is specfied, then invalid characters cause the result to be empty instead. Writes true to `success` on success and false on failure.
        // Not specifying `success` is completely fine.
        [[nodiscard]] std::string get(bool *success = nullptr) const
        {
            return ConvertString_Win(native, success);
        }
        #else
        // Returns the stored string.
        // Never fails on POSIX, so if `success` is specified, always writes true to it. See the Windows comment for how this can fail on Windows.
        [[nodiscard]] const std::string &get(bool *success = nullptr) const &
        {
            if (success)
                *success = true;
            return native;
        }
        [[nodiscard]] std::string &&get(bool *success = nullptr) &&
        {
            if (success)
                *success = true;
            return std::move(native);
        }
        #endif

        // Compare with itself.
        // Fun fact: having custom `==`s below forces us to explicitly default this `==`. Defaulting the `<=>` alone is no longer enough because of those other `==`s.
        friend bool                 operator== (const NativeString &, const NativeString &) = default;
        friend std::strong_ordering operator<=>(const NativeString &, const NativeString &) = default;

        // Compare with the native string type, in all the different forms.
        friend bool                 operator== (const NativeString &a, const UnderlyingType &b) {return a.native == b;}
        friend std::strong_ordering operator<=>(const NativeString &a, const UnderlyingType &b) {return a.native <=> b;}

        friend bool                 operator== (const NativeString &a, std::basic_string_view<NativeChar> b) {return a.native == b;}
        friend std::strong_ordering operator<=>(const NativeString &a, std::basic_string_view<NativeChar> b) {return a.native <=> b;}

        friend bool                 operator== (const NativeString &a, const NativeChar *b) {return a.native == b;}
        friend std::strong_ordering operator<=>(const NativeString &a, const NativeChar *b) {return a.native <=> b;}
    };

    namespace detail
    {
        template <typename ...P>
        struct Overload : P... {using P::operator()...;};
        template <typename ...P>
        Overload(P...) -> Overload<P...>; // Keep this for older compilers, just in case.


        // Template arguments after `Deduce...` can't be specified by the user and must be deduced.
        template <typename>
        concept Deduce = false;


        template <typename T>
        struct ResetOnMove
        {
            T value{};

            constexpr ResetOnMove() {}

            ResetOnMove(const ResetOnMove &) = default;
            ResetOnMove &operator=(const ResetOnMove &) = default;

            ResetOnMove(ResetOnMove &&other) noexcept
                : value(std::move(other.value))
            {
                other.value = T{};
            }

            ResetOnMove &operator=(ResetOnMove &&other) noexcept
            {
                if (this == &other)
                    return *this; // Not required, but a nice thing to do.
                value = std::move(other.value);
                other.value = T{};
                return *this;
            }
        };


        // Returns the array size for `argv`-style arrays.
        // If `ptr` is null, returns zero.
        [[nodiscard]] inline std::size_t PtrArraySize(const auto *const *ptr)
        {
            std::size_t ret = 0;
            if (ptr) // Return zero if `ptr` is null.
            {
                while (ptr[ret])
                    ret++;
            }
            return ret;
        }

        // Stores either a non-owning `Char *` (which may or may not be const!) or an owning `std::basic_string<std::remove_const_t<Char>>`.
        // NOTE: The two variants with `String = const ??;` have the public typedefs `MaybeOwningString` and `MaybeOwningNativeString`.
        template <typename Char>
        requires
            std::is_same_v<std::remove_const_t<Char>, char>
            #ifdef _WIN32
            || std::is_same_v<std::remove_const_t<Char>, wchar_t>
            #endif
        class MaybeOwningMaybeMutString
        {
            using UnqualChar = std::remove_const_t<Char>;
            using String = std::basic_string<UnqualChar>;

            String string;
            Char *ptr_override = nullptr;

            static constexpr bool is_wide =
                #ifdef _WIN32
                std::is_same_v<UnqualChar, wchar_t>;
                #else
                false;
                #endif

          public:
            [[nodiscard]] constexpr MaybeOwningMaybeMutString() {}

            MaybeOwningMaybeMutString(std::nullptr_t) = delete;

            #ifdef _WIN32
            // From narrow strings.
            // On Windows, those can run into encoding errors. By default, they replace bad characters with placeholders.
            // But if `success` is specified, they instead return an empty string on failure, and set `success` to `false`. On success, they set it to `true`.
            [[nodiscard]] MaybeOwningMaybeMutString(const std::string &str, bool *success = nullptr) requires is_wide : string(ConvertString_Win(str, success)) {}
            [[nodiscard]] MaybeOwningMaybeMutString(std::string_view str, bool *success = nullptr) requires is_wide : string(ConvertString_Win(str, success)) {}
            [[nodiscard]] MaybeOwningMaybeMutString(const char *str, bool *success = nullptr) requires is_wide : string(ConvertString_Win(str, success)) {}
            #endif

            // From narrow strings.
            // On POSIX those never fail. See the Windows versions above for more details.
            [[nodiscard]] MaybeOwningMaybeMutString(std::string str, bool *success = nullptr) requires(!is_wide) : string(std::move(str)) {if (success) *success = true;}
            [[nodiscard]] MaybeOwningMaybeMutString(std::string_view str, bool *success = nullptr) requires(!is_wide) : string(str) {if (success) *success = true;}
            [[nodiscard]] MaybeOwningMaybeMutString(const char *str, bool *success = nullptr) requires(!is_wide) : string(str) {if (success) *success = true;}

            #ifdef _WIN32
            // From wide strings.
            // Those never fail, so no `bool *success`.
            [[nodiscard]] MaybeOwningMaybeMutString(String str) requires is_wide : string(std::move(str)) {}
            [[nodiscard]] MaybeOwningMaybeMutString(std::wstring_view str) requires is_wide : string(str) {}
            [[nodiscard]] MaybeOwningMaybeMutString(const wchar_t *str) requires is_wide : string(str) {}
            #endif

            // Non-owning narrow.
            [[nodiscard]] MaybeOwningMaybeMutString(TagNonOwning, const char *ptr) requires(!is_wide) : ptr_override(ptr) {}
            [[nodiscard]] MaybeOwningMaybeMutString(TagNonOwning, const char *ptr) requires is_wide : MaybeOwningMaybeMutString(ptr) {} // This just ignores `non_owning`.

            // Non-owning wide.
            [[nodiscard]] MaybeOwningMaybeMutString(TagNonOwning, const wchar_t *ptr) requires is_wide : ptr_override(ptr) {}

            // From `NativeString`. Why not.
            [[nodiscard]] MaybeOwningMaybeMutString(NativeString str) requires is_wide
                : string(std::move(str.native))
            {}

            // Convert back to `NativeString`.
            [[nodiscard]] operator NativeString() const
            {
                return NativeString(GetStringView());
            }


            [[nodiscard]] MaybeOwningMaybeMutString(const MaybeOwningMaybeMutString &other) = default;

            [[nodiscard]] MaybeOwningMaybeMutString(MaybeOwningMaybeMutString &&other) noexcept
                : string(std::move(other.string)), ptr_override(other.ptr_override)
            {
                other.string = {};
                other.ptr_override = nullptr;
            }

            MaybeOwningMaybeMutString &operator=(const MaybeOwningMaybeMutString &other) = default;

            MaybeOwningMaybeMutString &operator=(MaybeOwningMaybeMutString &&other) noexcept
            {
                if (&other == this) // A courtesy, not strictly necessary.
                    return *this;

                string = std::move(other.string);
                ptr_override = other.ptr_override;

                other.string = {};
                other.ptr_override = nullptr;
                return *this;
            }

            [[nodiscard]] Char *GetMutPointer() requires(!std::is_const_v<Char>)
            {
                return ptr_override ? ptr_override : string.data();
            }
            [[nodiscard]] Char *GetPointer() const requires std::is_const_v<Char>
            {
                return ptr_override ? ptr_override : string.c_str();
            }

            [[nodiscard]] std::basic_string_view<UnqualChar> GetStringView() const
            {
                // Not ternary to avoid having to cast the branches to `basic_string_view`.
                if (ptr_override)
                    return ptr_override;
                else
                    return string;
            }

            // This is usually not necessary, unless you're modifying the string directly.
            [[nodiscard]] String &GetOwnedString()
            {
                assert(!ptr_override);
                return string;
            }
        };

        template <typename T>
        constexpr bool is_MaybeOwningMaybeMutString = false;
        template <typename Char>
        constexpr bool is_MaybeOwningMaybeMutString<MaybeOwningMaybeMutString<Char>> = true;

        template <typename T>
        struct StringToCharTypeImpl {using type = typename T::value_type;};
        template <>
        struct StringToCharTypeImpl<NativeString> {using type = NativeChar;};
        template <typename T>
        struct StringToCharTypeImpl<MaybeOwningMaybeMutString<T>> {using type = std::remove_const_t<T>;};

        template <typename T> requires std::is_same_v<std::remove_cvref_t<T>, T>
        using StringToCharType = typename StringToCharTypeImpl<T>::type;


        #ifndef _WIN32
        // Stores an argv-like array of strings. Can be owning or non-owning.
        // Can't be null. Passing a null pointer makes it empty.
        template <typename String>
        class StringPtrArray
        {
            using Char = StringToCharType<String>;

            std::vector<String> storage;
            std::vector<const Char *> pointers;

            // If this is specified, it replaces `pointers.data()` as the final value.
            const Char *const *ptr_override = nullptr;

            [[nodiscard]] static const Char *StringToPtr(const String &str)
            {
                if constexpr (is_MaybeOwningMaybeMutString<String>)
                    return str.GetPointer(); // Not bothering with `GetMutablePointer`, the mutable variants shouldn't appear here.
                else
                    return str.c_str();
            }

          public:
            // Constructs an invalid instance. `GetPointer()` will return null on those.
            [[nodiscard]] constexpr StringPtrArray() {}

            [[nodiscard]] StringPtrArray(const StringPtrArray &other)
            {
                *this = other;
            }

            StringPtrArray &operator=(const StringPtrArray &other)
            {
                if (!other)
                {
                    // `*this = {};` would call the move assignment. I'd rather do it myself.
                    storage = {};
                    pointers = {};
                    ptr_override = nullptr;
                    return *this;
                }

                if (other.ptr_override)
                {
                    ptr_override = other.ptr_override;
                    storage = {};
                    pointers = {};
                    return *this;
                }

                // Zero the instance if something throws.
                struct ExceptionGuard
                {
                    StringPtrArray *self;
                    ~ExceptionGuard()
                    {
                        if (self)
                            *self = {};
                    }
                };
                ExceptionGuard exception_guard{this};

                storage = other.storage;

                std::size_t num_elems = storage.size();
                pointers.resize(num_elems + 1);
                for (std::size_t i = 0; i < num_elems; i++)
                    pointers[i] = StringToPtr(storage[i]);
                pointers[num_elems] = nullptr; // Since we're reusing the existing array, must explicitly reset this to null in case it wasn't before.

                ptr_override = nullptr;

                exception_guard.self = nullptr; // Disarm the guard.

                return *this;
            }

            [[nodiscard]] StringPtrArray(StringPtrArray &&other) noexcept
            {
                *this = std::move(other);
            }

            StringPtrArray &operator=(StringPtrArray &&other) noexcept
            {
                if (&other == this) // Not strictly required, just good manners.
                    return *this;

                if (!other)
                {
                    // `*this = {};` would infinitely recurse.
                    storage = {};
                    pointers = {};
                    ptr_override = nullptr;
                    return *this;
                }

                if (other.ptr_override)
                {
                    ptr_override = std::exchange(other.ptr_override, nullptr);
                    storage = {};
                    pointers = {};
                    return *this;
                }

                // Moved-from vectors are empty in practice.
                storage = std::move(other.storage);
                pointers = std::move(other.pointers);
                ptr_override = nullptr;
                return *this;
            }

            // Constructs an array of `num_elems` strings. Each string is produced by calling `make_elem(i)`,
            //   which must return `std::basic_string<Char>` (or `NativeString` if `UseNativeString == true`), or something convertible to it.
            // `make_elem` is always called in order, so it can ignore `i` if that's more convenient.
            [[nodiscard]] StringPtrArray(std::size_t num_elems, auto &&make_elem)
                : StringPtrArray([&]{
                    std::vector<String> new_storage;
                    new_storage.reserve(num_elems);
                    for (std::size_t i = 0; i < num_elems; i++)
                        new_storage.push_back(make_elem(std::size_t(i))); // Cast to make `i` an rvalue, just in case.
                    return new_storage;
                }())
            {}

            // Construct directly from the underlying vector.
            [[nodiscard]] StringPtrArray(std::vector<String> vec)
                : storage(std::move(vec))
            {
                std::size_t num_elems = storage.size();

                pointers.resize(num_elems + 1); // One extra null pointer at the end.
                for (std::size_t i = 0; i < num_elems; i++)
                    pointers[i] = StringToPtr(storage[i]);
            }

            [[nodiscard]] StringPtrArray(const Char *const *ptr)
                : StringPtrArray(PtrArraySize(ptr), [&](std::size_t i){return ptr[i];})
            {}
            [[nodiscard]] StringPtrArray(const Char *const *ptr, std::size_t size)
                : StringPtrArray(size, [&](std::size_t i){return ptr[i];})
            {}

            [[nodiscard]] StringPtrArray(TagNonOwning, const Char *const *ptr)
                : ptr_override(ptr)
            {}

            // Returns true if this is a valid instance.
            [[nodiscard]] explicit operator bool() const {return ptr_override || !pointers.empty();}

            [[nodiscard]] const Char *const *GetPointer() const
            {
                if (!*this)
                    return nullptr;

                return ptr_override ? ptr_override : pointers.data();
            }
        };
        #endif


        #ifdef _WIN32
        // The `error` parameter should come from `GetLastError()`.
        [[nodiscard]] inline std::string WinApiErrorToString(DWORD error)
        {
            // Try getting the message in English first, and then try in the default language.
            // Discussion https://stackoverflow.com/q/12715646/2752075 shows that firstly `0` doesn't mean English, and secondly that it's not guaranteed that English strings are available at all.
            for (DWORD lang : {(DWORD)MAKELANGID(LANG_ENGLISH, SUBLANG_ENGLISH_US), DWORD(0)})
            {
                struct Guard
                {
                    wchar_t *message = nullptr;
                    ~Guard()
                    {
                        if (message)
                            LocalFree(message);
                    }
                };
                Guard guard;

                auto status = FormatMessageW(
                    FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_ALLOCATE_BUFFER,
                    nullptr,
                    error,
                    lang,
                    // When `FORMAT_MESSAGE_ALLOCATE_BUFFER` is specfieid, this parameter changes meaning from `wchar_t *` to `wchar_t **`, so the manual says we need the cast.
                    reinterpret_cast<wchar_t *>(&guard.message),
                    // Output buffer size. When `FORMAT_MESSAGE_ALLOCATE_BUFFER` is specified, it instead means the minimum amount of memory to allocate in the result, so 0 is fine.
                    0,
                    nullptr
                );

                if (status > 0)
                {
                    std::wstring_view ret_wide(guard.message);

                    // SDL says it can end with `\r\n`.
                    if (ret_wide.ends_with(L"\r\n"))
                        ret_wide.remove_suffix(2);

                    std::string ret = ConvertString_Win(ret_wide); // Ignoring encoding errors here, having placeholder characters in the string is fine.
                    std::erase(ret, '\r'); // For a good measure.

                    return ret;
                }
            }

            // If the message wasn't available in any language:
            return std::to_string(error) + " (no error message is available)";
        }
        #endif
    }

    // Ugh. I might simplify all those to `NativeString` one day.

    // Similar to `NativeString`, but can also store non-owning pointers (use constructors with `em::Proc::non_owning` tag).
    // You're not really intended to create instances of this in user code (except to pass them to our API), prefer `class NativeString`.
    // You can think of this class as of a `NativeString` equivalent.
    using MaybeOwningNativeString = detail::MaybeOwningMaybeMutString<const NativeChar>;
    // This variant wants the pointer to be non-const, and is forced to copy if you give it a const pointer. You don't need to worry about this.
    using MaybeOwningMutNativeString = detail::MaybeOwningMaybeMutString<NativeChar>;

    // Similar to `std::string`, but can also store non-owning pointers (use constructors with `em::Proc::non_owning` tag).
    // You're not really intended to create instances of this in user code (except to pass them to our API).
    // Unlike `MaybeOwningNativeString`, this stores a narrow string and can't be constructed from a wide string directly.
    using MaybeOwningString = detail::MaybeOwningMaybeMutString<const char>;

    // Similar to `MaybeOwningNativeString`, but more aggressively tries to be non-owning when possible. It's supposed to be used as a function parameter, so it's also not default-constructible.
    // You're not really intended to create instances of this in user code, prefer `class NativeString`. You can think of this class as of a `NativeString` equivalent.
    struct NativeCStringViewParam : MaybeOwningNativeString
    {
        // Intentionally not default-constructible.

        NativeCStringViewParam(std::nullptr_t) = delete;

        [[nodiscard]] NativeCStringViewParam(std::string_view str) : MaybeOwningNativeString(str) {} // Isn't necessarily null-terminated, have to copy.
        [[nodiscard]] NativeCStringViewParam(const std::string &str) : MaybeOwningNativeString(non_owning, str.c_str()) {}
        [[nodiscard]] NativeCStringViewParam(const char *str) : MaybeOwningNativeString(non_owning, str) {}

        #ifdef _WIN32
        [[nodiscard]] NativeCStringViewParam(std::wstring_view str) : MaybeOwningNativeString(str) {} // Isn't necessarily null-terminated, have to copy.
        [[nodiscard]] NativeCStringViewParam(const std::wstring &str) : MaybeOwningNativeString(non_owning, str.c_str()) {}
        [[nodiscard]] NativeCStringViewParam(const wchar_t *str) : MaybeOwningNativeString(non_owning, str) {}
        #endif

        // This preserves owning-ness.
        // Note that the reverse operation is implicit because of the inheritance.
        [[nodiscard]] NativeCStringViewParam(MaybeOwningNativeString other) : MaybeOwningNativeString(std::move(other)) {}
    };

    // Our exception class.
    struct Exception : std::runtime_error
    {
        using std::runtime_error::runtime_error;
    };

    // A base class that stores an optional error string.
    // Primarily for internal use. A lot of our classes inherit from this.
    // NOTE: When inheriting from this, you probably want to inherit ctors: `using MaybeErrorMessage::MaybeErrorMessage;`.
    // NOTE: When inheriting from this, if you override the move constructors, don't forget to move the message too!
    class MaybeErrorMessage
    {
      protected:
        // You can assign to this directly if you prefer.
        std::string error_string;

      public:
        // Stores no error.
        [[nodiscard]] constexpr MaybeErrorMessage() {}

        // Stores an error message.
        [[nodiscard]] MaybeErrorMessage(TagErrorMessage, std::string error_string) : error_string(std::move(error_string)) {}

        // Copyable and movable. Moved-from instances are guaranteed to not retain errors.

        [[nodiscard]] MaybeErrorMessage(const MaybeErrorMessage &) = default;
        [[nodiscard]] MaybeErrorMessage(MaybeErrorMessage &&other) noexcept : error_string(std::move(other.error_string)) {other.error_string = {};}

        MaybeErrorMessage &operator=(const MaybeErrorMessage &) = default;
        MaybeErrorMessage &operator=(MaybeErrorMessage &&other) noexcept
        {
            if (&other != this) // I know this check isn't required, but it's more sane this way.
            {
                error_string = std::move(other.error_string);
                other.error_string = {};
            }
            return *this;
        }

        // Is this instance in an invalid state, storing an error message?
        [[nodiscard]] bool HasError() const noexcept {return !error_string.empty();}

        // Returns the error message, or empty if `HasError() == false`.
        [[nodiscard]] const std::string &ErrorMessage() const noexcept {return error_string;}

        #if EM_PROC_EXCEPTIONS
        // If `HasError() == true`, throws an exception. Otherwise does nothing.
        void ThrowError() const
        {
            if (HasError())
                throw Exception(ErrorMessage());
        }
        #endif
    };


    // A contiguous container of bytes, to which more bytes can be inserted.
    // Not asking for it being contiguous, we don't strictly need that. (We have optimized insertion methods for vectors and strings.)
    template <typename T>
    concept ByteContainer =
        std::ranges::random_access_range<T> &&
        std::ranges::sized_range<T> &&
        std::is_same_v<T, std::remove_cvref_t<T>> && // Cvref-unqualified.
        // The element type:
        (
            // Either a single byte integer, cv-unqualified.
            (
                std::is_integral_v<std::ranges::range_value_t<T>> &&
                sizeof(std::ranges::range_value_t<T>) == 1 &&
                std::is_same_v<std::ranges::range_value_t<T>, std::remove_cv_t<std::ranges::range_value_t<T>>> // Cv-unqualified.
            ) ||
            // Or `std::byte` (also cv-unqualified).
            std::is_same_v<T, std::byte>
        ) &&
        // Can insert elements:
        // For now I'm deliberately not checking the whole interface for modifying the container, don't mind possible hard errors too much.
        requires(T &t, std::ranges::range_value_t<T> *p){t.insert(t.end(), p, p);};

    namespace detail
    {
        // Does this type have `.resize_and_overwrite()`, like `std::string` does?
        template <typename T>
        concept CanResizeAndOverwrite = requires(T &t){t.resize_and_overwrite(std::size_t{}, [](std::ranges::range_value_t<T> *, std::size_t) -> std::size_t {return {};});};

        // Is `T` a `std::vector` with a relatively sane allocator? We use this when deciding if we can manipulate the vector, along with `EM_PROC_STD_VECTOR_SIZE_MEMBER_OFFSET`.
        // We only allow empty allocators (because the layout of non-empty ones depends on stdlib, I can't be bothered) that don't use fancy pointers (in theory I could manipulate the fancy ones too, but it's easier to not bother).
        template <typename T>
        constexpr bool is_std_vector_with_sane_allocator = false;
        template <typename T, typename A>
        requires
            std::is_empty_v<A> &&
            // Check that the pointers are not fancy.
            std::is_same_v<T *, typename std::allocator_traits<A>::pointer> &&
            std::is_same_v<const T *, typename std::allocator_traits<A>::const_pointer>
        constexpr bool is_std_vector_with_sane_allocator<std::vector<T, A>> = true;

        // How much we add to the capacity by default when growing a container.
        template <ByteContainer T>
        [[nodiscard]] constexpr std::size_t DefaultAddedCapacity(std::size_t current_capacity)
        {
            static constexpr std::size_t min_capacity = []{

                if constexpr (std::is_same_v<T, std::string>)
                {
                    constexpr std::size_t ret = T{}.capacity(); // This returns the SSO capacity on all 3 big standard libraries. Works even at compile-time.
                    static_assert(ret > 0);
                    return ret;
                }
                else
                {
                    return 64; // Arbitrary.
                }
            }();

            if (current_capacity < (min_capacity + 1) / 2)
                return min_capacity; // Not bothering to subtract `current_capacity`.

            // Arbitrary grow factor.
            // Note that this is added to the existing capacity, so no `* 2`.
            return current_capacity;
        }
    }

    static constexpr std::size_t default_stack_buffer_size = 2048;

    // Inserts some bytes to a container, as returned by a `read()`-like function. In-place if possible.
    // `container` must be a random-access container of bytes (so of integral types of size 1, or of `std::byte`).
    // `func` is `(char *ptr, std::size_t n) -> std::size_t`. It's called once, given a byte buffer of size `n` (see below for how `n` is computed).
    // `func` must return how many bytes it actually filled, between `0` and `n` inclusive.
    // Those bytes are appended to `container`.
    // `added_capacity_hint` and `StackBufferHint` are hints for the buffer size.
    // `added_capacity_hint` can be 0, then it's guessed automatically.
    // If `container` is contiguous and we're able to increase its capacity without initializing the elements, we grow it by `added_capacity_hint` (and the container itself may decide to grow more than requested),
    //   and then write bytes to it in-place.
    // For strings this is done via `.resize_and_overwrite()`, and for vectors we patch the internal representation (see `EM_PROC_STD_VECTOR_SIZE_MEMBER_OFFSET`).
    // And if we're not able to do this, we use a stack buffer of size `StackBufferHint` and copy the contents to the container.
    // This function is somewhat similar to `std::string::resize_and_overwrite()`, but also works for other containers that don't normally support that (e.g. vectors), and the interface is slightly different.
    template <std::size_t StackBufferHint = default_stack_buffer_size, detail::Deduce..., ByteContainer T>
    constexpr void AppendAndOverwrite(T &container, std::size_t added_capacity_hint, auto &&func)
    {
        // Computes `added_capacity_hint` if it's missing.
        auto ComputeAddedCapacityHint = [&]
        {
            if (added_capacity_hint == 0)
                added_capacity_hint = detail::DefaultAddedCapacity<T>(container.capacity());
        };

        if constexpr (detail::CanResizeAndOverwrite<T>)
        {
            ComputeAddedCapacityHint();

            std::size_t size = container.size();
            container.resize_and_overwrite(size + added_capacity_hint, [&](std::ranges::range_value_t<T> *ptr, std::size_t count)
            {
                // It's UB to throw from this callback, but doing the whole `std::exception_ptr` gymnastics would be dumb and slow.
                // Instead just pretend that the result is unspecified, not UB.

                assert(count == size + added_capacity_hint);

                // `ptr` originally points to the entire container, and the returned value must be the total size, not new one.
                // A C-style cast for constexpr-friendliness. Not that it matters.
                std::size_t bytes_written = decltype(func)(func)((char *)ptr + size, count - size);
                assert(bytes_written <= count);

                return bytes_written + size;
            });
        }
        #if EM_PROC_STD_VECTOR_SIZE_MEMBER_OFFSET >= 0
        else if constexpr (detail::is_std_vector_with_sane_allocator<T>)
        {
            ComputeAddedCapacityHint();

            std::size_t size = container.size();
            container.reserve(size + added_capacity_hint);
            std::size_t added_capacity = container.capacity() - size;
            std::size_t bytes_written = decltype(func)(func)(reinterpret_cast<char *>(container.data()) + size, added_capacity);
            assert(bytes_written <= added_capacity);

            std::ranges::range_value_t<T> *&size_ptr = *reinterpret_cast<std::ranges::range_value_t<T> **>(reinterpret_cast<char *>(&container) + EM_PROC_STD_VECTOR_SIZE_MEMBER_OFFSET * sizeof(void *));
            size_ptr += bytes_written;
        }
        #endif
        else
        {
            EM_PROC_INDETERMINATE char buffer[StackBufferHint];

            std::size_t bytes_written = decltype(func)(func)(buffer, StackBufferHint);
            assert(bytes_written <= StackBufferHint);

            // Could use `.append_range()`, but not sure if it's any better.
            container.insert(container.end(), buffer, buffer + bytes_written);
        }
    }


    // Explains the result of a read or write operation.
    enum class IoResult
    {
        // Read or write successful. You can try reading or writing more immediately.
        // This is the only result that increases `pos`, and it always increases it.
        ok,

        // If this comes from `AsyncManager`, it means that the operation was started asynchronously. Don't touch the buffer until it completes.
        // Otherwise it can come from a non-blocking stream. Then it means the buffer is full, and you should retry later.
        // On pipe read, this means the the other end hasn't produced new data yet. On pipe write, this means the pipe buffer is full and the other end
        //   needs to read from it.
        // When you get this from an async operation, you may or may not want to flush your buffer, to avoid the delay while waiting for the async
        //   operation. But if you do this, you have to remember the current offset in the buffer, and not use that part of the buffer the second time.
        not_ready,

        // You passed zero bytes, nothing to do. In other words, you passed `pos == data.size()`.
        end_of_buffer,

        // Nothing more to read or write.
        // For a pipe, this means the remote end is closed. For a file, this is EOF.
        // For files this can only happen on read, but for pipes it can happen on both reads and writes.
        end_of_stream,

        // Something broke, call `ErrorMessage()` on the stream for more details.
        error,
    };

    [[nodiscard]] inline const char *to_string(IoResult result)
    {
        switch (result)
        {
            case IoResult::ok:            return "ok";
            case IoResult::not_ready:     return "not_ready";
            case IoResult::end_of_buffer: return "end_of_buffer";
            case IoResult::end_of_stream: return "end_of_stream";
            case IoResult::error:         return "error";
        }
        assert(false && "Invalid enum.");
        return "??";
    }

    namespace detail
    {
        #ifdef _WIN32
        enum class ReadWriteAsyncKind
        {
            sync, // Certainly a sync operation.
            starting_async, // Starting an operation that can become async.
            finishing_async, // Processing an event from a finished async operation.
        };

        // A subset of `IoResult` that you can get from async events.
        enum class AsyncIoResult
        {
            ok,
            end_of_stream,
            error,
        };

        // Call this if a read/write operation returned failure, pass `GetLastError()`.
        // Returns the meaning of the `error` argument.
        // Or returns `IoResult::error` if something actually went wrong. Then use `detail::WinApiErrorToString(error)`.
        // For the purposes of `is_read`, operations on process streams count as read.
        template <ReadWriteAsyncKind Kind, typename EnumType = std::conditional_t<Kind == ReadWriteAsyncKind::finishing_async, AsyncIoResult, IoResult>>
        [[nodiscard]] EnumType ReadWriteErrorToResult(bool is_read, DWORD error)
        {
            if constexpr (Kind == ReadWriteAsyncKind::starting_async)
            {
                if (error == ERROR_IO_PENDING)
                    return EnumType::not_ready;
            }

            if (error == ERROR_NO_DATA)
            {
                if (is_read)
                {
                    if constexpr (Kind == ReadWriteAsyncKind::sync)
                    {
                        // No data yet, retry later.
                        return EnumType::not_ready;
                    }
                    else
                    {
                        // This shouldn't happen on async reads, those should instead give `ERROR_IO_PENDING`.
                        assert(false);
                        return EnumType::error; // Treat it as a error.
                    }
                }
                else
                {
                    // Specifically on write ends of pipes this means EOF. Why?!
                    // This better not happen randomly on blocking read pipes. It shouldn't.
                    return EnumType::end_of_stream;
                }
            }

            // EOF or pipe disconnected?
            if (
                // Mostly certain about this. But this should only happen on reads, since writes get `ERROR_NO_DATA`, which is handled above.
                error == ERROR_BROKEN_PIPE ||
                // Apparently this happens when the server side of the pipe (a concept from named pipes, idk which end is the server on anonymous pipes, Claude thinks it should be the read end)
                //   kicks the client from the pipe using `DisconnectNamedPipe()`, which keeps the server end alive and ready to accept more connections.
                // So for us this normally doesn't happen, but still nice to have it.
                // Also notably this discards the contents of the pipe buffer. Though a well-behaved server can use `FlushFileBuffers()` to wait until the buffer is empty and only then kick the client.
                // I'm not 100% sure if this should be `end_of_stream` or an error. I think `end_of_stream` is better.
                error == ERROR_PIPE_NOT_CONNECTED ||
                // This normally shouldn't happen, since EOFs seem to be reported by `ReadFile()` returning true (success) and setting `processed_size == 0`. Maybe can happen for async operations?
                error == ERROR_HANDLE_EOF
            )
            {
                return EnumType::end_of_stream;
            }

            return EnumType::error;
        }

        // Call this if a read/write operation returned success, but zero bytes.
        // Pass `starting_async_op = true` when starting a potentially async operation. Pass false when starting a sync operation,
        //   or when processing events from an IOCP.
        // If this returns `IoResult::error`, then we didn't expect zero bytes and you should store an error message in your stream.
        // For the purposes of `is_read`, operations on process streams count as read.
        template <ReadWriteAsyncKind Kind, typename EnumType = std::conditional_t<Kind == ReadWriteAsyncKind::finishing_async, AsyncIoResult, IoResult>>
        EnumType ReadWriteZeroBytesToResult(bool is_read)
        {
            if (is_read)
            {
                // For reads, this is EOF.
                // Yes, this is a bit weird, but this is how `ReadFile()` normally reports it, apparently.
                // The WinAPI docs claim that `ok == true && processed_size == 0` can also happen on a read end of a pipe when the other end calls `WriteFile()` with length 0,
                //   but LLM-assisted testing shows that it's only the case for message-mode pipes, not our regular byte-mode pipes (tried writing first and then reading, and tried blocking a read first, and then writing from another thread).
                return EnumType::end_of_stream;
            }
            else
            {
                if constexpr (Kind == ReadWriteAsyncKind::sync)
                {
                    // For writes, this supposedly indicates the pipe buffer being full.
                    return EnumType::not_ready;
                }
                else
                {
                    assert(false); // Huh.
                    return EnumType::error;
                }
            }
        }
        #endif
    }

    // Is an IO stream handle inheritable by child processes?
    enum class Inherit : bool
    {
        // Never inherited. Must not be used as an IO stream redirection, nor passed to `MiscParams::inherit_handles`.
        no = false,

        // Inherited if used as an IO stream redirection, or if allowed by `MiscParams::inherit_handles`.
        //
        // Note that our default for inheriting handles differs from the default of the underlying OS APIs.
        // Our `MiscParams::inherit_handles` is set to inherit nothing by default, while the underlying APIs (if you call them directly or with another library) default to inherit all handles that have this flag enabled.
        always = true,

        // Inherited if used as an IO stream redirection. Must not be passed to `MiscParams::inherit_handles`. Unspecified if this gets inherited with `all_handles` or not (see OS-specific value below).
        as_stdio_stream =
        #ifdef _WIN32
            true, // Must be inheritable on Windows.
        #else
            false, // On POSIX, we end up passing it to `posix_spawn_file_actions_adddup2()`, which doesn't care about inheritability.
        #endif
    };

    // A base class for files, pipes, etc.
    class BasicIoStream : public MaybeErrorMessage
    {
      public:
        #ifdef _WIN32
        using handle_t = HANDLE;
        // There's some weirdness with what counts as a valid handle. `INVALID_HANDLE_VALUE` is basically `(HANDLE)-1`, but `nullptr` also seems to be invalid.
        // We normalize the value in the constructors, to force it to be `invalid_handle` for both values.
        // The reason I prefer `nullptr` is because when setting standard stream for a new process, passing null acts as a null stream, but passing `INVALID_HANDLE_VALUE` is an error.
        // If we reverse this, this needs to be documented on `GetStd{in,out,err}Stream()`, and also do the adjustment to null when creating the process.
        // Also `INVALID_HANDLE_VALUE` isn't constexpr (since it casts `-1` to a pointer) and `nullptr` is, which doesn't actually do much, but feels nice.
        static constexpr handle_t invalid_handle = nullptr;
        inline const static handle_t secondary_invalid_handle = INVALID_HANDLE_VALUE; // Not constexpr, ugh.
        #else
        using handle_t = int;
        static constexpr handle_t invalid_handle = -1; // `0` is stdin.
        static constexpr handle_t secondary_invalid_handle = -1; // Same as `invalid_handle` on POSIX.
        #endif

      private:
        struct State
        {
            handle_t handle = invalid_handle;
            bool owns_handle = false;
        };
        State state;

      public:
        [[nodiscard]] constexpr BasicIoStream() {}

        using MaybeErrorMessage::MaybeErrorMessage;

        // Takes ownership of an existing handle. Mainly for internal use.
        [[nodiscard]] BasicIoStream(TagTakeOwnership, handle_t handle)
            : BasicIoStream(non_owning, handle)
        {
            if (*this) // Only set the ownership flag on non-null handles.
                state.owns_handle = true;
        }

        // Stores an existing handle without taking ownership. Rarely useful.
        [[nodiscard]] BasicIoStream(TagNonOwning, handle_t handle)
        {
            state.handle = handle;

            #if _WIN32
            // On Windows, null is also an invalid handle, in addition to `INVALID_HANDLE_VALUE` which is `(HANDLE)-1`.
            // I'd rather normalize the handles here, than expand `operator bool` to check both values.
            if (state.handle == secondary_invalid_handle)
                state.handle = invalid_handle;
            #endif
        }

        [[nodiscard]] BasicIoStream(BasicIoStream &&other) noexcept
            : MaybeErrorMessage(std::move(other)),
            state(std::move(other.state))
        {
            other.state = {};
        }

        BasicIoStream &operator=(BasicIoStream other) noexcept
        {
            std::swap(static_cast<MaybeErrorMessage &>(*this), static_cast<MaybeErrorMessage &>(other));
            std::swap(state, other.state);
            return *this;
        }

        // Not protected, because it's very useful to be able to do `= {...}` on `BasicIoStream &`, etc.
        ~BasicIoStream()
        {
            if (state.owns_handle)
                CloseLow(false);
        }

        [[nodiscard]] explicit operator bool() const
        {
            return state.handle != invalid_handle;
        }

        // If this instance is null, writes a error message noting this fact in `ErrorMessage()` and returns true.
        // If not null, returns false.
        // Mainly for internal use.
        [[nodiscard]] bool StoreErrorIfNull()
        {
            if (!*this)
            {
                if (!HasError()) // Don't clobber the existing error, if any.
                    error_string = "This IO stream instance is null.";
                return true;
            }
            return false;
        }

        [[nodiscard]] handle_t Handle() const {return state.handle;}
        [[nodiscard]] bool IsOwning() const {return state.owns_handle;}

        // Closes the handle. The destructor does this too (but only for owning handles).
        // Returns true on success, but either way this instance is made null. Stores an error message on failure.
        bool Close()
        {
            return CloseLow(true);
        }

        // Returns the current handle, and then releases ownership of it, if any, and resets this instance to null.
        // It's then your job to free it.
        [[nodiscard]] handle_t ReleaseHandle_Unsafe() &&
        {
            state.owns_handle = false;
            return std::exchange(state.handle, invalid_handle);
        }

        [[nodiscard]] friend bool operator==(const BasicIoStream &a, const BasicIoStream &b)
        {
            return a.state.handle == b.state.handle;
        }
        [[nodiscard]] friend std::strong_ordering operator<=>(const BasicIoStream &a, const BasicIoStream &b)
        {
            return a.state.handle <=> b.state.handle;
        }

        // Can this handle be inherited by a subprocess?
        // This is mainly for internal use. Prefer to set this directly when creating handles, all our functions should have parameters for that.
        //
        // Note that this can be racy if this was set to true and you change it to false, since while it was true, another thread could've created a subprocess that inherited this handle.
        // Returns true on success, false on failure.
        //
        // In the underlying OS APIs, on Windows this defaults to false, an on POSIX to true. But we override those defaults everywhere.
        bool SetInheritable(Inherit inheritable)
        {
            if (HasError())
                return false;
            if (StoreErrorIfNull())
                return false;

            #if _WIN32

            if (!SetHandleInformation(Handle(), HANDLE_FLAG_INHERIT, HANDLE_FLAG_INHERIT * bool(inheritable)))
            {
                error_string = std::string("`SetHandleInformation()` failed to change `HANDLE_FLAG_INHERIT`: ") + detail::WinApiErrorToString(GetLastError());
                return false;
            }

            return true;

            #else
            // Note `F_{GET,SET}FD`, as opposed to `F_{GET,SET}FL`, which is a different thing.

            // Read existing flags.
            int flags = fcntl(Handle(), F_GETFD);
            if (flags == -1)
            {
                error_string = std::string("`fcntl(F_GETFD)` failed: ") + std::strerror(errno) + '.';
                return false;
            }


            if (bool(inheritable))
                flags &= ~FD_CLOEXEC;
            else
                flags |= FD_CLOEXEC;

            // Write flags.
            if (fcntl(Handle(), F_SETFD, flags))
            {
                error_string = std::string("`fcntl(F_SETFD)` failed to change `FD_CLOEXEC`: ") + std::strerror(errno) + '.';
                return false;
            }

            return true;
            #endif
        }

      protected:
        bool CloseLow(bool store_error)
        {
            // Not checking `HasError()`, obviously.

            if (store_error ? StoreErrorIfNull() : !*this)
                return false;

            #ifdef _WIN32
            bool ok = CloseHandle(state.handle); // Unlike POSIX `close()`, this returns non-zero on success.
            if (!ok && store_error)
            {
                // Intentionally make the stream null on a failed close.
                *this = {error_message, "`CloseHandle()` failed: " + detail::WinApiErrorToString(GetLastError())};
                return false;
            }
            #else
            bool ok = close(state.handle) == 0;
            if (!ok && store_error)
            {
                // Intentionally make the stream null on a failed close.
                *this = {error_message, std::string("`close()` failed: ") + std::strerror(errno) + '.'};
                return false;
            }
            #endif
            state.handle = invalid_handle;
            state.owns_handle = false;
            return true;
        }

        // Perform a read or write.
        // On failure, resets the handle to null so you don't miss the error.
        // Don't call this on the async streams on POSIX.
        // On Windows, `async_data_win` must be non-null for async streams, and null for sync streams.
        template <bool Read, bool IsAsync>
        [[nodiscard]] IoResult ReadOrWriteUnbuffered(
            std::conditional_t<Read, std::span<char>, std::span<const char>> data,
            std::size_t &pos
            #ifdef _WIN32
            , OVERLAPPED *async_data_win = nullptr
            #endif
        )
        {
            // Refuse to operate when in an error state.
            if (HasError())
                return IoResult::error;

            // Refuse to operate when null.
            if (StoreErrorIfNull())
                return IoResult::error;

            // Note that `pos == data.size()` is a valid no-op, but `pos > data.size()` is an assert (and a no-op in release builds).
            assert(pos <= data.size());
            if (pos >= data.size())
                return IoResult::end_of_buffer;

            std::size_t remaining_size = data.size() - pos;

            #ifdef _WIN32

            if (remaining_size > 0xffff'ffff)
                remaining_size = 0xffff'ffff; // This has to fit in 32-bit DWORD.

            DWORD processed_size = 0;

            bool ok = [&]{
                if constexpr (Read)
                    return ReadFile(Handle(), data.data() + pos, DWORD(remaining_size), &processed_size, async_data_win);
                else
                    return WriteFile(Handle(), data.data() + pos, DWORD(remaining_size), &processed_size, async_data_win);
            }();

            if (!ok)
            {
                auto error = GetLastError();

                IoResult ret = detail::ReadWriteErrorToResult<IsAsync ? detail::ReadWriteAsyncKind::starting_async : detail::ReadWriteAsyncKind::sync>(Read, error);
                if (ret == IoResult::error)
                {
                    // Don't reset the stream to null at this error for now. Doesn't really matter, I guess.
                    error_string = std::string(Read ? "`ReadFile()` failed: " : "`WriteFile()` failed: ") + detail::WinApiErrorToString(error);
                    return IoResult::error;
                }

                return ret;
            }
            else if (processed_size == 0)
            {
                IoResult ret = detail::ReadWriteZeroBytesToResult<IsAsync ? detail::ReadWriteAsyncKind::starting_async : detail::ReadWriteAsyncKind::sync>(Read);
                if (ret == IoResult::error)
                {
                    error_string = Read ? "`ReadFile()` unexpectedly returned 0 bytes." : "`WriteFile()` unexpectedly returned 0 bytes.";
                    return IoResult::error;
                }

                return ret;
            }

            assert(std::size_t(processed_size) <= remaining_size);
            pos += std::size_t(processed_size);

            return IoResult::ok;

            #else

          retry:
            auto result = [&]{
                if constexpr (Read)
                    return read(Handle(), data.data() + pos, remaining_size);
                else
                    return write(Handle(), data.data() + pos, remaining_size);
            }();

            int errno_copy = 0;
            if (result < 0)
                errno_copy = errno;

            // `EINTR` indicates that we should retry.
            // Apparently it can sometimes happen on blocking operations, if they are interrupted by a caught signal,
            //   and the handler was installed without `SA_RESTART`.
            if (errno_copy == EINTR)
                goto retry; // >:3

            // Just in case, protect against `write()` returning zero. This should never happen.
            if constexpr (!Read)
            {
                if (result == 0)
                {
                    assert(false && "`write()` somehow returned zero."); // `write()` should never return zero, hmm. Only `read()` can return it, which indicates EOF.

                    // Fix up the results.
                    result = -1;
                    errno_copy = EAGAIN;
                }
            }

            // Error, or retry later, or writing to a broken pipe.
            if (result < 0)
            {
                // Need to retry later?
                if (
                    errno_copy == EAGAIN
                    #if EAGAIN != EWOULDBLOCK // It's unspecified if they're equal or not. `#if` just in case, to silence possible warnings.
                    || errno_copy == EWOULDBLOCK
                    #endif
                )
                {
                    return IoResult::not_ready;
                }

                // Is this a write to a broken pipe?
                if constexpr (!Read)
                {
                    if (errno_copy == EPIPE)
                        return IoResult::end_of_stream;
                }

                // Surely an error at this point.
                // Don't reset the stream to null at this error for now. Doesn't really matter, I guess.
                error_string = std::string(Read ? "`read()` failed: " : "`write()` failed: ") + std::strerror(errno_copy) + '.'; // Here and everywhere else adding `.` after `strerror` for consistency with WinAPI errors, which always end with `.`.
                return IoResult::error;
            }

            // EOF.
            // We already ensured earlier that this is only possible if `Read == true`.
            if (result == 0)
                return IoResult::end_of_stream;

            // Success.
            // `result` is always positive at this point.
            assert(std::size_t(result) <= remaining_size);
            pos += std::size_t(result);

            return IoResult::ok;

            #endif
        }

        friend class AsyncManager;
    };

    // A base class for non-async IO streams.
    class BasicSyncIoStream : public BasicIoStream
    {
        using BasicIoStream::BasicIoStream;

      public:
        // NOTE: Don't call this on streams (including ends of pipes) that you'll pass to child processes. You should only call this on streams that you'll use yourself.
        // Set whether this stream is blocking. I.e. when there is nothing more to read or write, should the read/write call block until it can continue, or return immediately.
        // Defaults to true.
        // Returns true on success, false on failure.
        bool SetBlocking(bool is_blocking)
        {
            if (HasError())
                return false;
            if (StoreErrorIfNull())
                return false;

            #ifdef _WIN32

            DWORD new_mode = is_blocking ? 0 : PIPE_NOWAIT;

            // We don't try to preserve the existing settings (by calling `GetNamedPipeHandleState()`) since that's convoluted,
            //   and it seems there are no useful settings to preserve anyway. Especially on the handles we created ourselves.
            // SDL also doesn't attempt that.

            // This says "named pipe", but actually works fine on our unnamed pipes too. SDL does this too.
            // The docs even claim that anonymous pipes are internally implemented as named pipes, so they say that stuff like this tends to work.
            if (!SetNamedPipeHandleState(Handle(), &new_mode, nullptr, nullptr))
            {
                error_string = std::string("`SetNamedPipeHandleState()` failed to change `PIPE_NOWAIT`: ") + detail::WinApiErrorToString(GetLastError());
                return false;
            }

            return true;

            #else

            // Note `F_{GET,SET}FL`, as opposed to `F_{GET,SET}FD`, which is a different thing.

            // Read existing flags.
            int flags = fcntl(Handle(), F_GETFL);
            if (flags == -1)
            {
                error_string = std::string("`fcntl(F_GETFL)` failed: ") + std::strerror(errno) + '.';
                return false;
            }

            if (is_blocking)
                flags &= ~O_NONBLOCK;
            else
                flags |= O_NONBLOCK;

            // Write flags.
            if (fcntl(Handle(), F_SETFL, flags))
            {
                error_string = std::string("`fcntl(F_SETFL)` failed to change `O_NONBLOCK`: ") + std::strerror(errno) + '.';
                return false;
            }

            return true;
            #endif
        }

        // Checks whether the stream is blocking. Should default to true.
        // This asks the underlying API, we don't cache the blocking-ness.
        // Returns null on error, then check `ErrorMessage()` for the error message.
        [[nodiscard]] std::optional<bool> GetBlocking()
        {
            if (HasError())
                return {};
            if (StoreErrorIfNull())
                return {};

            #ifdef _WIN32

            DWORD mode = 0;
            if (!GetNamedPipeHandleStateW(Handle(), &mode, nullptr, nullptr, nullptr, nullptr, 0))
            {
                // Don't reset the instance to null, unlike what `SetBlocking()` does. Unlike that one, this shouldn't cause any misuse.
                error_string = "`GetNamedPipeHandleStateW()` failed: " + detail::WinApiErrorToString(GetLastError());
                return {};
            }

            return !(mode & PIPE_NOWAIT);

            #else

            // Note `F_{GET,SET}FL`, as opposed to `F_{GET,SET}FD`, which is a different thing.

            // Read existing flags.
            int flags = fcntl(Handle(), F_GETFL);
            if (flags == -1)
            {
                error_string = std::string("`fcntl(F_GETFL)` failed: ") + std::strerror(errno) + '.';
                return {};
            }

            return !(flags & O_NONBLOCK);

            #endif
        }
    };

    // An input stream. Normally either the read end of a pipe, or a file opened for reading.
    class InputStream : public BasicSyncIoStream
    {
        using BasicSyncIoStream::BasicSyncIoStream;

      public:
        // Tries to read some data, without any buffering.
        // You should probably set `pos` to zero initially.
        // Tries to fill `data` starting from `pos` and until the end. Increases `pos` to indicate how many bytes we were able to get.
        // Returns `ok` if successfully read some bytes and incremented `pos`, or returns something else and leaves `pos` unmodified.
        // You can call this in a loop while it keeps returning `ok`.
        [[nodiscard]] IoResult ReadUnbuffered(std::span<char> data, std::size_t &pos)
        {
            return ReadOrWriteUnbuffered<true, false>(data, pos);
        }

        // This version appends the data to the byte container `data`, which is usually a `std::string` or a `std::vector<char/unsigned char/std::byte/etc>`.
        // It can't have the same name as `ReadUnbuffered()`, because they have similar parameter types.
        // `added_capacity_hint` is how much to grow the container capacity by, if we're able to read bytes into it in-place. If we can't read in-place,
        //   then we use a stack buffer of size `StackBufferHint` (both are same as in `AppendAndOverwrite()`).
        template <std::size_t StackBufferHint = default_stack_buffer_size, detail::Deduce...>
        [[nodiscard]] IoResult ReadUnbufferedAppend(ByteContainer auto &data, std::size_t added_capacity_hint = 0)
        {
            IoResult ret = IoResult::error;
            (AppendAndOverwrite<StackBufferHint>)(data, added_capacity_hint, [&](char *ptr, std::size_t n)
            {
                std::size_t bytes_read = 0;
                ret = ReadUnbuffered({ptr, n}, bytes_read);
                return bytes_read;
            });
            return ret;
        }
    };

    // An output stream. Normally either the write end of a pipe, or a file opened for writing.
    class OutputStream : public BasicSyncIoStream
    {
        using BasicSyncIoStream::BasicSyncIoStream;

      public:
        // Tries to write some data, without any buffering.
        // You should probably set `pos` to zero initially.
        // Tries to write the part of `data` starting from `pos` and until the end. Increases `pos` to indicate how many bytes we were able to send.
        // Returns `ok` if successfully wrote some bytes and incremented `pos`, or returns something else and leaves `pos` unmodified.
        // You can call this in a loop while it keeps returning `ok`.
        [[nodiscard]] IoResult WriteUnbuffered(std::span<char> data, std::size_t &pos)
        {
            return ReadOrWriteUnbuffered<false, false>(data, pos);
        }
    };

    // A base class for async IO streams.
    class BasicAsyncIoStream : public BasicIoStream
    {
        using BasicIoStream::BasicIoStream;

      public:
        #ifdef _WIN32
        // Mainly for internal use.
        // Sets `FILE_SKIP_COMPLETION_PORT_ON_SUCCESS` on the handle, which prevents unwanted IOCP events when
        //   the operation immediately completed synchronously, instead of becoming asynchronous.
        // Internally we need to call this on every async handle we create.
        // Returns true on success. Check `ErrorMessage()` on failure.
        bool EnsureCorrectAsyncSettings_Win()
        {
            if (HasError())
                return false;
            if (StoreErrorIfNull())
                return false;
            // This function accumulates the flags using `|=`. They can never be removed from the file.
            // Another flag that can be passed here is `FILE_SKIP_SET_EVENT_ON_HANDLE`. It's a performance optimization that (according to Claude)
            //   breaks waits on the file handle (as opposed to waits on the IOCP).
            // In our case, it apparently breaks the blocking `GetOverlappedResult()`, which we use when destroying `AsyncManager` or removing streams from it.
            // So we can't use that flag.
            if (!SetFileCompletionNotificationModes(Handle(), FILE_SKIP_COMPLETION_PORT_ON_SUCCESS))
            {
                error_string = "`SetFileCompletionNotificationModes(FILE_SKIP_COMPLETION_PORT_ON_SUCCESS)` failed: " + detail::WinApiErrorToString(GetLastError());
                return false;
            }

            return true;
        }
        #endif

      protected:
        struct State
        {
            #ifdef _WIN32
            // The offset into the handle. We increment it when reading/writing.
            // This is a bit sketchy, but hear me out. For pipes and for output files in append mode, this does nothing.
            // And for input files and non-append output files this is necessary.
            // This is a tiny bit wasteful, since most of our async streams are pipes, but very convenient.
            std::uint64_t file_pos = 0;
            #endif

            // If not zero, this acts as a hardcoded result the next time someone tries to interact with this file.
            // `0` means nothing is stored.
            // `-1` means EOF.
            // 1+ means ok with that many bytes processed.
            // There's no value to indicate error, because for that you just store the error in its usual place.
            std::uint64_t queued_result = 0;
        };
        detail::ResetOnMove<State> async_state_win;

        friend class AsyncManager;
    };

    // Async input stream.
    class AsyncInputStream : public BasicAsyncIoStream
    {
        using BasicAsyncIoStream::BasicAsyncIoStream;
    };

    // Async output stream.
    class AsyncOutputStream : public BasicAsyncIoStream
    {
        using BasicAsyncIoStream::BasicAsyncIoStream;
    };

    // A fake async stream that you can wait on get notified when a process terminates.
    class AsyncProcessStream : public BasicAsyncIoStream
    {
        using BasicAsyncIoStream::BasicAsyncIoStream;
    };

    namespace detail
    {
        #ifdef _WIN32
        [[nodiscard]] inline HANDLE CurrentProcessHandle()
        {
            // My understanding is that this can never fail.
            // It should always return `(HANDLE)-1`.
            static const HANDLE ret = GetCurrentProcess();
            return ret;
        }
        #endif

        inline bool CloneStreamLow(const BasicIoStream &from, BasicIoStream &to, Inherit inheritable)
        {
            // Clear the output first.
            to = {};

            if (from.HasError())
            {
                // Just copy the error message.
                to = {error_message, from.ErrorMessage()};
                return false; // This is an error.
            }

            if (!from)
                return true; // Not an error.

            #ifdef _WIN32

            BasicIoStream::handle_t new_handle = BasicIoStream::invalid_handle;
            if (!DuplicateHandle(CurrentProcessHandle(), from.Handle(), CurrentProcessHandle(), &new_handle, 0, bool(inheritable), DUPLICATE_SAME_ACCESS))
            {
                to = {error_message, std::string("`DuplicateHandle()` failed: ") + detail::WinApiErrorToString(GetLastError())};
                return false;
            }
            to = {take_ownership, new_handle};
            return true;

            #else

            // Here `fcntl(x, F_DUPFD_CLOEXEC, y)` is the equivalent of `dup3(x, ??, O_CLOEXEC)` that doesn't require you to manually specify the new handle.
            // And also `F_DUPFD_CLOEXEC` doesn't require MacOS 27+, unlike `dup3()`.

            // Note that `dup()`/`dup2()`/`dup3()` ignore the existing `O_CLOEXEC` flag on the original handle, if any.

            BasicIoStream::handle_t new_handle = bool(inheritable) ? dup(from.Handle()) : fcntl(from.Handle(), F_DUPFD_CLOEXEC, 0);
            if (new_handle < 0) // Both `dup()` and `fcntl()` should return -1 on failure.
            {
                to = {error_message, std::string(bool(inheritable) ? "`dup()` failed: " : "`fcntl(F_DUPFD_CLOEXEC)` failed: ") + std::strerror(errno) + '.'};
                return false;
            }
            to = {take_ownership, new_handle};
            return true;
            #endif
        }

        #ifndef _WIN32
        // Check if the signal handler is set to `handler`. Get `sa` from `sigaction()`.
        inline bool SignalHandlerIsEqualTo(const struct sigaction &sa, sighandler_t handler)
        {
            // In theory, `sa.sa_flags & SA_SIGINFO` dispatches between `sa_sigaction` and `sa_handler`.
            // Setting `sa_sigaction` to `SIG_DFL` is sketchy, but SDL checks for this, so we do too (they check both and ignore `sa.sa_flags & SA_SIGINFO`, but having the condition looks better to me).
            // But also notably on both Linux and Mac those two function pointers are in a union, so are the exact same pointer (so the flag check should get optimized out).
            // Also interestingly `sa_handler` and `sa_sigaction` are macros for me (on both Linux and Mac), apparently to avoid relying on anonymous unions (which are C11/C++-only).
            return
                #if EM_PROC_HAVE_SA_SIGACTION
                sa.sa_flags & SA_SIGINFO ? sa.sa_sigaction == (decltype(sa.sa_sigaction))(void *)(handler) :
                #endif
                sa.sa_handler == handler;
        }

        // If the SIGPIPE handler is set to default, instead set it to ignore.
        // Returns null on success, or an error message on failure.
        // This function will do this every time it's called. You probably want to call it only once, though repeated calls are not harmful.
        inline std::optional<std::string> IgnoreSigpipeIfDefaulted()
        {
            struct sigaction old_sa{}; // Ha, need `struct`.
            [[maybe_unused]] int status = sigaction(SIGPIPE, nullptr, &old_sa);
            if (status != 0)
                return std::string("`sigaction(SIGPIPE)` failed to get the current signal handler: ") + std::strerror(errno) + "`.";

            if (SignalHandlerIsEqualTo(old_sa, SIG_DFL))
            {
                if (signal(SIGPIPE, SIG_IGN) == SIG_ERR)
                    return std::string("`signal(SIGPIPE, SIG_IGN)` failed: ") + std::strerror(errno) + "`.";
            }

            return {};
        }

        // Calls `IgnoreSigpipeIfDefaulted()` once and caches the result. If `GlobalSettings().ignore_sigpipe_posix == false` on the first call, then does nothing and returns null on this and future calls.
        inline const std::optional<std::string> &MaybeIgnoreSigpipeOnceIfDefaulted()
        {
            static const std::optional<std::string> ret = []{
                std::optional<std::string> result;
                if (GlobalSettings().ignore_sigpipe_posix.Consume())
                    result = IgnoreSigpipeIfDefaulted();
                return result;
            }();
            return ret;
        }

        // Check if the current behavior of `SIGCHLD`. If we don't like it, we return an error message. If we unable to perform the check, we also return an error message.
        // If the check says `SIGCHLD` is fine, we return null.
        inline std::optional<std::string> CheckSigchld()
        {
            struct sigaction sa{}; // Ha, need `struct`.
            [[maybe_unused]] int status = sigaction(SIGCHLD, nullptr, &sa);
            if (status != 0)
                return std::string("`sigaction(SIGCHLD)` failed to get the current signal handler: ") + std::strerror(errno) + "`.";

            if (sa.sa_flags & SA_NOCLDWAIT)
                return "`SIGCHLD` has `SA_NOCLDWAIT` enabled, this is not supported.";

            if (SignalHandlerIsEqualTo(sa, SIG_IGN))
                return "`SIGCHLD` is set to `SIG_IGN`, this is not supported.";

            return {};
        }

        // Calls `CheckSigchld()` once and caches the result. If `GlobalSettings().check_sigchld_posix == false` on the first call, then does nothing and returns null on this and future calls.
        inline const std::optional<std::string> &MaybeCheckSigchldOnce()
        {
            static const std::optional<std::string> ret = []{
                std::optional<std::string> result;
                if (GlobalSettings().check_sigchld_posix.Consume())
                    result = CheckSigchld();
                return result;
            }();
            return ret;
        }
        #endif
    }

    template <typename T>
    concept SyncIoStreamType = std::same_as<T, InputStream> || std::same_as<T, OutputStream>;

    // Clones a stream, by cloning the underlying handle.
    // Primarily for internal use, provided here as a courtesy. You shouldn't need this.
    // Returns true on success. On failure writes an error message to `to`. Either way, the existing contents of `to` are destroyed.
    // If `from` is null, sets `to` to null as well. That's not an error.
    // One notable use of this is that on Windows, we use it to set the "inheritable" flag for the copy even if the source doesn't have it.
    // Note that we don't allow cloning async handles here (because on Windows, the IOCP attachment is a property of the underlying object,
    //   and not of a specific handle to it, and we don't want anyone to touch our streams while they're attached to an `AsyncManager`).
    template <SyncIoStreamType T>
    bool CloneStream(const T &from, T &to, Inherit inheritable)
    {
        return detail::CloneStreamLow(from, to, inheritable);
    }


    using MaybeAsyncInputStreamRef = std::variant<std::reference_wrapper<InputStream>, std::reference_wrapper<AsyncInputStream>>;
    using MaybeAsyncOutputStreamRef = std::variant<std::reference_wrapper<OutputStream>, std::reference_wrapper<AsyncOutputStream>>;

    // Creates a pipe, assigning the two ends to `write` and `read`, which should be initially empty. If they aren't empty, their existing values are discarded.
    // On success, returns true and makes both `write` and `read` non-null.
    // On failure, returns false, makes both `write` and `read` null, and stores the error message in both `write` and `read`.
    inline bool MakePipe(MaybeAsyncOutputStreamRef write, MaybeAsyncInputStreamRef read, Inherit write_inheritable, Inherit read_inheritable)
    {
        BasicIoStream &write_base = std::visit([](BasicIoStream &elem) -> auto & {return elem;}, write);
        BasicIoStream &read_base = std::visit([](BasicIoStream &elem) -> auto & {return elem;}, read);

        // Firstly, destroy existing handles, if any.
        read_base = {};
        write_base = {};

        #ifdef _WIN32
        const bool read_is_async = std::holds_alternative<std::reference_wrapper<AsyncInputStream>>(read);
        const bool write_is_async = std::holds_alternative<std::reference_wrapper<AsyncOutputStream>>(write);

        // Note that we only end up using this struct if `read_inheritable` or `write_inheritable` are true for the respective handles
        SECURITY_ATTRIBUTES inheritable_attrs{};
        inheritable_attrs.nLength = sizeof(inheritable_attrs);
        inheritable_attrs.bInheritHandle = true;

        if (read_is_async || write_is_async)
        {
            // At least one end is async, must use a named pipe.

            // First, collect some information to make a unique pipe name, see below.

            static const DWORD own_pid = []{
                DWORD ret = GetCurrentProcessId();
                // The docs don't say that this function can fail. I doubt it can, but asserting just in case.
                // Probably not worth a full error.
                assert(ret != 0);
                return ret;
            }();

            static std::atomic_size_t named_pipe_counter = 0;
            const std::size_t named_pipe_id = named_pipe_counter.fetch_add(1, std::memory_order_relaxed);

            // How many hex digits needed for a `std::size_t`?
            static constexpr int num_size_t_hex_digits = sizeof(std::size_t) * 2;

            // Decide on the named pipe name.
            // The name must start with `\\.\pipe\`.
            // Here we're adding to the name the following things: own pid, a static counter, and the address of the counter (to disambiguate
            //   different copies of this library in different DLLs, if they exist).
            wchar_t pipe_name[64]{};
            std::swprintf(pipe_name, sizeof pipe_name, L"\\\\.\\pipe\\ProcIoRedirect-%08" PRIx32 "-%0*zx-%0*zx", std::uint32_t(own_pid), num_size_t_hex_digits, std::size_t(&named_pipe_counter), num_size_t_hex_digits, named_pipe_id);

            // Now create both ends of the pipe.
            // There is a possibility that another process tries to hijack our pipe (by connecting to it after one end is created, and before
            //   we create the second end ourselves). We can't really prevent it, but can detect it after the fact and error.
            //
            // We must decide which end is the server (created with `CreateNamedPipeW()`) and which is the client (created with the regular `CreateFileW()`).
            // There's minimal difference. Claude is telling me that having the read end as the server is mildly more secure, because if another process
            //   tries to hijack the pipe by creating the other end, it takes them more permissions to create their write end than to create their read end.
            // But Claude also says that the difference disappears if I attach my own DACL (Discretionary Access Control List) to the pipe,
            //   but I can't be arsed to do that, and it's not a complete fix, since processes of the same user apparently can still hijack the pipe
            //   even with the DACL.
            // Anyway.

            // Buffer size.
            // LLM-assisted testing shows that the default for anonymous pipes is 4k on Windows (and 64k on Linux).
            // `CreateNamedPipeW()` below doesn't have a default, so we need to specify the size ourselves.
            // We don't allow customizing this yet.
            constexpr static DWORD pipe_buffer_size = 1024 * 4;

            // Create the read end of the pipe.
            BasicIoStream::handle_t handle = CreateNamedPipeW(
                pipe_name,
                // This is a read end.
                PIPE_ACCESS_INBOUND |
                // Error if someone has already created a pipe with this name.
                FILE_FLAG_FIRST_PIPE_INSTANCE |
                (read_is_async ? FILE_FLAG_OVERLAPPED : 0),
                // Don't allow remote computers to connect (duh!).
                PIPE_REJECT_REMOTE_CLIENTS,
                // `nMaxInstsances = 1`.
                // Don't allow anyone else to connect to create a pipe with the same name after us (compare to `FILE_FLAG_FIRST_PIPE_INSTANCE`,
                //   which checks that no one created one before us).
                // The docs for this function claim that this number must match when you call this function multiple times with the same name,
                //   so you could think that passing 1 here is enough and `FILE_FLAG_FIRST_PIPE_INSTANCE` could be removed, but it's not the case.
                // LLM-assisted testing shows that this parameter is ignored on subsequent calls.
                // So we need both 1 here and the flag.
                1,
                // `nOutBufferSize = 0`.
                // Since this is the read end, we don't need a buffer in this direction.
                0,
                // `nInBufferSize = N`.
                // This is the actual buffer size.
                pipe_buffer_size,
                // Default timeout value.
                // We don't use this, so passing 0 uses some default.
                0,
                // Attributes for inheritability.
                bool(read_inheritable) ? &inheritable_attrs : nullptr
            );
            if (handle == INVALID_HANDLE_VALUE)
            {
                read_base = {error_message, "`CreateNamedPipeW()` failed: " + detail::WinApiErrorToString(GetLastError())};
                write_base = {error_message, read_base.ErrorMessage()};
                return false;
            }
            read_base = {take_ownership, handle};

            // Now create the write end of the pipe.

            handle = CreateFileW(
                pipe_name,
                // This is a weaker permission than `GENERIC_WRITE`, which is a good thing, I guess.
                // `FILE_APPEND_DATA` doesn't work here. Unclear what it does exactly, but LLM-assisted testing shows that passing only
                //   that is not enough to be able to write to the pipe. So seems useless to me.
                FILE_WRITE_DATA,
                // `dwShareMode`.
                // Don't need anything here.
                0,
                bool(write_inheritable) ? &inheritable_attrs : nullptr,
                // I guess?
                OPEN_EXISTING,
                // Async?
                (bool(write_is_async) ? FILE_FLAG_OVERLAPPED : 0) |
                // Prevent the owner of the server end of the pipe (the one created with `CreateNamedPipeW()`) from impersonating the owner
                //   of the client end (this one, created with `CreateFileW()`) using `ImpersonateNamedPipeClient()`.
                // Claude is telling me that this is normally not an issue, since if both processes run under the same user with the default settings,
                //   they already have the same privileges and gain nothing by performing the impersonation.
                // But adding it just in case, because why not.
                // The `SECURITY_SQOS_PRESENT` flag is needed to be able to pass `SEQURITY_...` flags.
                // `SECURITY_ANONYMOUS` is the minimal amount of permissions we can give to the server, apparently.
                SECURITY_SQOS_PRESENT | SECURITY_ANONYMOUS,
                nullptr
            );
            if (handle == INVALID_HANDLE_VALUE)
            {
                // Since we're doing some fancy string manipulation below, call this first, just in case.
                auto error = GetLastError();
                // Here we naively un-widen `pipe_name`. It should only contain narrow characters anyway. Don't want to do the encoding conversion.
                write_base = {error_message, "`CreateFileW()` failed to connect to named pipe: " + detail::WinApiErrorToString(error) + " Pipe name was `" + std::string(pipe_name, pipe_name + std::wcslen(pipe_name)) + "`. This can mean that someone else has messed with our pipe before we could connect to it ourselves."};
                // Also duplicate the error into the read end, destroying the previously created named pipe.
                read_base = {error_message, write_base.ErrorMessage()};
                return false;
            }
            write_base = {take_ownership, handle};

            // At this point we're mostly sure that no one has connected to our pipe before us.
            // One remaining possibility (per Claude) is that someone interferred with name lookup of `CreateFileW()`,
            //   making it connect to some unrelated pipe.
            // This is unlikely, but let's try to guard against it anyway.
            //
            // We check the PID of whoever is connected to the pipe.
            // We can check from either way: Either `GetNamedPipeClientProcessId()` on the server handle, or `GetNamedPipeServerProcessId()`
            //   on the client handle.
            // Doing it on the server handle seems better (per Claude), because if the name lookup of `CreateFileW()` was messed up with,
            //   the client could be still connected to our own process, but to a wrong server, so the PID check wouldn't catch it.
            // The opposite is less likely, as that would need `CreateFileW()` in another thread to win a race and connect to this server (either
            //   deliberately connecting to this pipe name, or someone messing with its name lookup).
            //
            // For now, intentionally treating a failed `GetNamedPipeClientProcessId()` as a signal that someone has messed with our pipe,
            //   instead of a regular error. This is easier. One of the error codes is for "pipe not connected", so I guess I could
            //   handle that differently from other errors, but it's easier not to.

            ULONG client_pid = 0;
            if (bool ok = GetNamedPipeClientProcessId(read_base.Handle(), &client_pid); !ok || client_pid != own_pid)
            {
                DWORD error = 0;
                if (!ok)
                    error = GetLastError();

                read_base = {error_message,
                    ok
                    ? "`GetNamedPipeClientProcessId()` reports that another process has intercepted our named pipe. Offending PID: " + std::to_string(client_pid) + ", pipe name: `" + std::string(pipe_name, pipe_name + std::wcslen(pipe_name)) + "`."
                    : "`GetNamedPipeClientProcessId()` failed when trying to validate a named pipe: " + detail::WinApiErrorToString(error) + " Pipe name: `" + std::string(pipe_name, pipe_name + std::wcslen(pipe_name)) + "`. This can mean that someone else has messed with our pipe before we could connect to it ourselves."
                };
                write_base = {error_message, read_base.ErrorMessage()};
                return false;
            }

            // Lastly, set some async settings on the streams.
            if (auto opt = std::get_if<std::reference_wrapper<AsyncInputStream>>(&read))
            {
                if (!opt->get().EnsureCorrectAsyncSettings_Win())
                {
                    // On failure, this resets the stream to null. Store the same error in the other stream too.
                    write_base = {error_message, read_base.ErrorMessage()};
                    return false;
                }
            }
            if (auto opt = std::get_if<std::reference_wrapper<AsyncOutputStream>>(&write))
            {
                if (!opt->get().EnsureCorrectAsyncSettings_Win())
                {
                    // On failure, this resets the stream to null. Store the same error in the other stream too.
                    read_base = {error_message, read_base.ErrorMessage()};
                    return false;
                }
            }
        }
        else
        {
            // Neither end is async, so we can use an anonymous pipe.

            BasicIoStream::handle_t read_handle = BasicIoStream::invalid_handle;
            BasicIoStream::handle_t write_handle = BasicIoStream::invalid_handle;

            // Note that on failure, `CreatePipe()` isn't guaranteed to leave the output parameters unchanged. So even if we allowed obtaining a pointer to the underlying handle from `BasicIoStream`,
            //   we still wouldn't be able to pass that here directly, unless we also called `ReleaseHandle_Unsafe()` on failure.
            if (CreatePipe(&read_handle, &write_handle, bool(read_inheritable) && bool(write_inheritable) ? &inheritable_attrs : nullptr, 0)) // `0` is the buffer size. Passing zero leaves it defaulted.
            {
                // Success.
                read_base = {take_ownership, read_handle};
                write_base = {take_ownership, write_handle};
            }
            else
            {
                // Failure.
                read_base = {error_message, detail::WinApiErrorToString(GetLastError())};
                write_base = {error_message, read_base.ErrorMessage()};
                return false;
            }
        }

        #else
        // Ignore sigpipe if the settings allow it. We need to do it somewhere, and doing it on write sounds wasteful, so do it here.
        // Hopefully the user doesn't bring their own pipe, bypassing this function.
        if (const auto &error = detail::MaybeIgnoreSigpipeOnceIfDefaulted())
        {
            read_base = {error_message, *error};
            write_base = {error_message, *error};
            return false;
        }

        BasicIoStream::handle_t read_write_handles[2] = {BasicIoStream::invalid_handle, BasicIoStream::invalid_handle};

        bool pipe2_missing = false;

        if (
            DETAIL_EM_PROC_DISPATCH_PIPE2(
                // Note `O_CLOEXEC` rather than `FD_CLOEXEC`. The latter is for `fcntl()` only.
                // We can't pass `O_NONBLOCK` here, since we don't always need it, and when we do, it's only for one end of the pipe.
                //
                // We enable `O_CLOEXEC` if at least one half wants it. We then disable it for the other half if needed. This way there's no potential race for a subprocess in another thread to inherit this handle.
                pipe2(read_write_handles, O_CLOEXEC * (!bool(read_inheritable) || !bool(write_inheritable)))
            ,
                (pipe2_missing = true, pipe(read_write_handles))
            )
        )
        {
            // Failure.
            read_base = {error_message, std::string("`pipe()` failed: ") + std::strerror(errno) + '.'};
            write_base = {error_message, read_base.ErrorMessage()};
            return false;
        }
        else
        {
            // Pipe created successfully.
            read_base = {take_ownership, read_write_handles[0]};
            write_base = {take_ownership, read_write_handles[1]};
        }
        #endif

        // Adjust individual inheritability if needed.
        #ifndef _WIN32
        if (pipe2_missing)
        {
            // If there is no `pipe2()`, then both handles start inheritable, and we might need to disable that.

            if (!bool(read_inheritable))
            {
                read_base.SetInheritable(Inherit::no);
                if (read_base.HasError())
                {
                    // Copy the error message to the other handle.
                    write_base = {error_message, read_base.ErrorMessage()};
                    return false;
                }
            }

            if (!bool(write_inheritable))
            {
                write_base.SetInheritable(Inherit::no);
                if (write_base.HasError())
                {
                    // Copy the error message to the other handle.
                    read_base = {error_message, write_base.ErrorMessage()};
                    return false;
                }
            }
        }
        else
        #endif
        {
            // Braces to make clang-tidy happy about the indentation.

            // At this point, if only one of the two handles is inheritable, it means we initially made neither inheritable,
            //   and now need to make one of them inheritable.
            if (
                #ifdef _WIN32
                // Unless we're on Windows and at least one handle is async. Because then we're using named pipes,
                //   and can set the correct inheritability immediately when creating them above.
                !read_is_async && !write_is_async &&
                #endif
                bool(read_inheritable) != bool(write_inheritable)
            )
            {
                // One handle is inheritable and the other isn't, so we created both of them not inheritable by default, and now need to make one inheritable.

                if (bool(read_inheritable))
                {
                    read_base.SetInheritable(Inherit::always);
                    if (read_base.HasError())
                    {
                        // Copy the error message to the other handle.
                        write_base = {error_message, read_base.ErrorMessage()};
                        return false;
                    }
                }

                if (bool(write_inheritable))
                {
                    write_base.SetInheritable(Inherit::always);
                    if (write_base.HasError())
                    {
                        // Copy the error message to the other handle.
                        read_base = {error_message, write_base.ErrorMessage()};
                        return false;
                    }
                }
            }
        }

        return true;
    }


    // What to do if we're trying to open a file and it already exists?
    enum class ExistingFile
    {
        // Open the file but discard the old contents.
        overwrite,
        // Open the file and keep the contents. Write operations will append to the end.
        keep,
        // Refuse to open an existing the file.
        error,
    };

    // Additional settings for opening output files.
    enum class OutputFileFlags
    {
        #ifndef _WIN32
        // If specified, and `allow_creating == true`, the created file will have custom permissions, instead of our default 0644 (owner can read and write, group and others can only read).
        // In addition to this flag, you must also store the desired permissions in this enum, as the lowest 12 bits.
        // Note that `open()` automatically bitwise-subtracts something called `umask` from those bits, which is a per-process setting that defaults to 0022.
        //   So if you want to set those bits (write permissions for group and others), you will need to disable them in the umask first, using `umask()` function.
        custom_permissions_posix = 1 << 12,

        // The lowest 12 bits of this enum are reserved for POSIX permission flags, see `custom_permissions_posix` above.
        _custom_permissions_mask_posix = (1 << 12) - 12,
        #endif

        // Don't pass the append flag to the file.
        // For `ExistingFile::keep`, this will cause writes to the file to overwrite data starting from the beginning, as opposed to appending at the end.
        // For `ExistingFile::overwrite` this shouldn't make a difference, unless perhaps several things write to the same file? Didn't test.
        no_append = 1 << 13,
    };
    DETAIL_EM_PROC_FLAG_ENUM(OutputFileFlags)

    // This mirrors the parameter list of `OpenOutputFile()` for delayed calls, see below.
    struct OutputFileDesc
    {
        // The default values here matter, they should match what `OpenOutputFile()` defaults to.

        MaybeOwningNativeString filename;
        ExistingFile existing = ExistingFile::overwrite;
        bool allow_creating = true;
        OutputFileFlags flags = {};

        #ifndef _WIN32
        // Those don't need Windows variants, because Windows doesn't have the equivalent of `posix_spawn_file_actions_addopen()`,
        //   so we can always do everything in `OpenFile()`.

        // Mainly for internal use. Returns the flags for `open()` corresponding to this struct.
        // This carries information from all the fields, except `filename`.
        // There's no equivalent for input files. Those should just pass `O_RDONLY` as flags, and `0` as file permissions (since the permissions are unused if `O_CREAT` is not specified).
        // Also don't forget to conditionally add `O_CLOEXEC` to those flags (for input and output files).
        [[nodiscard]] int ToOpenFlags_Posix() const
        {
            return
                O_WRONLY |
                (O_APPEND * !bool(flags & OutputFileFlags::no_append)) |
                (O_CREAT * allow_creating) |
                (existing == ExistingFile::keep ? 0 : existing == ExistingFile::overwrite ? O_TRUNC : O_EXCL);
        }

        // Mainly for internal use. Returns the file permission bits for `open()` corresponding to this struct.
        // This only uses `flags` from this struct.
        // `mode_t` is `unsigned int`. That's what `posix_spawn_file_actions_addopen()` takes.
        [[nodiscard]] mode_t ToOpenPermissions_Posix() const
        {
            constexpr mode_t default_permissions = 0644; // Sync this default value with the comment on `OutputFileFlags::custom_permissions_posix`.
            return bool(flags & OutputFileFlags::custom_permissions_posix) ? mode_t(flags & OutputFileFlags::_custom_permissions_mask_posix) : default_permissions;
        }
        #endif
    };


    struct TagInherit {explicit TagInherit() = default;};
    // Inherit an IO stream from the parent process instead of attaching a custom one. This is the default behavior.
    inline constexpr TagInherit inherit{};

    struct TagMergeOutput {explicit TagMergeOutput() = default;};
    // Merge one output stream into the other. Usually you put this on `stderr` to merge it into `stdout`, and then attach a custom stream to `stdout`.
    inline constexpr TagMergeOutput merge_output{};

    struct TagDefault {explicit TagDefault() = default;};
    // Use the default stream redirection. Typically means `inherit`, but becomes null for detached proesses, see the comments on `stream_stdin`/`stream_stdout`/`stream_stderr` for more details.
    inline constexpr TagDefault use_default{};

    // What to do with the input stream of a process.
    // `InputStream` is intentionally listed first, to make `= {}` submit a null stream.
    using InputStreamAttachment = std::variant<InputStream, TagDefault, TagInherit, MaybeOwningNativeString>;

    // What to do with one of the output streams of a process.
    // `OutputStream` is intentionally listed first, to make `= {}` submit a null stream.
    // Listing `MaybeOwningNativeString` for convenience. It's equivalent to passing the filename to `OutputFileDesc`.
    using OutputStreamAttachment = std::variant<OutputStream, TagDefault, TagInherit, TagMergeOutput, MaybeOwningNativeString, OutputFileDesc>;


    // Convenience variants of `MakePipe()` for when one or both ends are IO redirects.
    // Returns true on success.
    inline bool MakePipe(MaybeAsyncOutputStreamRef write, InputStreamAttachment &read, Inherit write_inheritable = Inherit::no)
    {
        return MakePipe(write, read.emplace<InputStream>(), write_inheritable, Inherit::as_stdio_stream);
    }
    inline bool MakePipe(OutputStreamAttachment &write, MaybeAsyncInputStreamRef read, Inherit read_inheritable = Inherit::no)
    {
        return MakePipe(write.emplace<OutputStream>(), read, Inherit::as_stdio_stream, read_inheritable);
    }
    inline bool MakePipe(OutputStreamAttachment &write, InputStreamAttachment &read)
    {
        return MakePipe(write.emplace<OutputStream>(), read.emplace<InputStream>(), Inherit::as_stdio_stream, Inherit::as_stdio_stream);
    }


    using OpenFileRef = std::variant<
        std::reference_wrapper<InputStream>,
        std::reference_wrapper<OutputStream>,
        std::reference_wrapper<AsyncInputStream>,
        std::reference_wrapper<AsyncOutputStream>
    >;

    // This is a low-level function combining the effects of `OpenInputFile()` and `OpenOutputFile()`. Prefer one of those, and see them for more information.
    // Opens a file and assigns it to `target`. `target` should initially be empty. If it isn't, its existing value is discarded.
    // Returns true on success. Then makes `target` non-null.
    // On failure returns false, and makes `target` null, and stores the error message in `target`.
    // For input streams, it's also an error to pass `existing != keep`.
    // NOTE: `allow_creating` doesn't have a default value here, since input streams are required to pass false, while output streams will usually pass true.
    //   This is also why it's placed before other parameters with default arguments.
    inline bool OpenFile(OpenFileRef target, NativeCStringViewParam filename, Inherit inheritable, bool allow_creating, ExistingFile existing = ExistingFile::overwrite, OutputFileFlags flags = {})
    {
        BasicIoStream &target_base = std::visit([](auto &elem) -> BasicIoStream & {return elem;}, target);

        // In any case, reset the target first.
        // This also throws if it was `valueless_by_exception()`.
        target_base = {};

        // Validate `existing` enum.
        bool existing_mode_valid = existing == ExistingFile::overwrite || existing == ExistingFile::keep || existing == ExistingFile::error;
        assert(existing_mode_valid);
        if (!existing_mode_valid)
        {
            target_base = {error_message, "Invalid `ExistingFile` enum value."};
            return false;
        }

        bool is_output = false;
        BasicAsyncIoStream *target_async_base = nullptr;
        std::visit(detail::Overload{
            [&](std::reference_wrapper<InputStream      > &    ) {                 },
            [&](std::reference_wrapper<OutputStream     > &    ) {is_output = true;},
            [&](std::reference_wrapper<AsyncInputStream > &elem) {                  target_async_base = &elem.get();},
            [&](std::reference_wrapper<AsyncOutputStream> &elem) {is_output = true; target_async_base = &elem.get();},
        }, target);

        // Perform stream-type-specific validation on the parameters.
        if (is_output)
        {
            // This specific combination would never allow the file to be opened, so we error on it ourselves.
            if (!allow_creating && existing == ExistingFile::error)
            {
                target_base = {error_message, "Illegal mode combination for a file: `allow_creating == false && existing == error`."};
                return false;
            }
        }
        else
        {
            // Input streams only allow one specific set of parameters.
            if (allow_creating || existing != ExistingFile::keep || flags != OutputFileFlags{})
            {
                target_base = {error_message, "Input files require `allow_creating == false && existing == keep && flags == 0`."};
                return false;
            }
        }

        #ifdef _WIN32

        // Disable some weird error messageboxes. Here I'm copying what SDL does, except that I'm setting it only once and permanently, since it's a process-wide setting.
        [[maybe_unused]] static const std::nullptr_t disable_error_messageboxes_once = []{
            if (GlobalSettings().disable_error_messageboxes_win.Consume())
                SetErrorMode(
                    GetErrorMode() |
                    // This seems reasonable to me.
                    SEM_FAILCRITICALERRORS |
                    // This I'm not sure about. SDL uses it, but it should only affect `OpenFile()`, not `CreateFile()`.
                    SEM_NOOPENFILEERRORBOX
                );
            return nullptr;
        }();

        // Note that we only end up using this struct if `inheritable` is true.
        SECURITY_ATTRIBUTES inheritable_attrs{};
        inheritable_attrs.nLength = sizeof inheritable_attrs;
        inheritable_attrs.bInheritHandle = true;

        HANDLE handle = CreateFileW(
            filename.GetPointer(),
            // Access mode.
            // Those are a bit moot. For reads and non-append writes we could alternatively use `GENERIC_READ` and `GENERIC_WRITE`,
            //   but it's unclear to me what's the append equivalent of `GENERIC_WRITE`. Since apparently `GENERIC_WRITE` is a lone bit (as opposed to a mask including `FILE_WRITE_DATA`),
            //   I can't just modify one bit in it. I could go to the docs and find what `GENERIC_WRITE` resolves to and paste that here, but eh.
            //   I don't think we need those extra permissions for anything anyway (at least if Claude is to be trusted, and it's not like we're doing anything advanced with the files).
            is_output
                ? (bool(flags & OutputFileFlags::no_append) ? FILE_WRITE_DATA : FILE_APPEND_DATA)
                : FILE_READ_DATA,
            // What shared access to the same file to allow.
            is_output
                ? (bool(flags & OutputFileFlags::no_append) ? 0 : FILE_SHARE_WRITE) // If we're appending, I guess allow concurrent writes to also append?
                : FILE_SHARE_READ, // Others can also read. Should we also allow writes here? Probably not.
            bool(inheritable) ? &inheritable_attrs : nullptr,
            allow_creating
                ? (existing == ExistingFile::keep ? OPEN_ALWAYS : existing == ExistingFile::error ? CREATE_NEW : CREATE_ALWAYS)
                : (existing == ExistingFile::keep ? OPEN_EXISTING : TRUNCATE_EXISTING),
            FILE_ATTRIBUTE_NORMAL | (target_async_base ? FILE_FLAG_OVERLAPPED : 0),
            nullptr
        );

        if (handle == INVALID_HANDLE_VALUE)
        {
            // Failed to open.
            target_base = {error_message, std::string("`CreateFileW()` failed: ") + detail::WinApiErrorToString(GetLastError())};
            return false;
        }

        // Take ownership.
        target_base = {take_ownership, handle};

        // Set up some async settings. This can still fail.
        if (target_async_base)
            target_async_base->EnsureCorrectAsyncSettings_Win();

        return true;

        #else

        OutputFileDesc output_file_desc;
        if (std::holds_alternative<std::reference_wrapper<OutputStream>>(target))
            output_file_desc = {.filename = {}/*Not needed to get the flags.*/, .existing = existing, .allow_creating = allow_creating, .flags = flags};

        int handle = open(
            filename.GetPointer(),
            (
                is_output
                ? output_file_desc.ToOpenFlags_Posix()
                : O_RDONLY
            ) |
            (!bool(inheritable) * O_CLOEXEC),
            // This `...` parameter is unused if `O_CREAT` is not passed, but it's easier to pass unconditionally.
            // Calling it when `output_file_desc` is default-constructed (so for input streams) should be fine too.
            output_file_desc.ToOpenPermissions_Posix()
        );

        if (handle < 0)
        {
            // Failed to open.
            target_base = {error_message, std::string("`open()` failed: ") + std::strerror(errno) + '.'};
            return false;
        }

        // Success.
        target_base = {take_ownership, handle};
        return true;
        #endif
    }

    // Opens a file for reading. Returns a null instance with an error stored in it on failure, call `.ErrorMessage()` for details.
    // Note that this function isn't very useful for redirecting process input, since that API also accepts a path direclty, and that's more optimal. This function exists only for completeness.
    [[nodiscard]] inline InputStream OpenInputFile(NativeCStringViewParam filename, Inherit inheritable)
    {
        InputStream ret;
        OpenFile(ret, std::move(filename), inheritable, false, ExistingFile::keep);
        return ret;
    }
    [[nodiscard]] inline AsyncInputStream OpenAsyncInputFile(NativeCStringViewParam filename, Inherit inheritable)
    {
        AsyncInputStream ret;
        OpenFile(ret, std::move(filename), inheritable, false, ExistingFile::keep);
        return ret;
    }

    // Opens a file for writing. Returns a null instance with an error stored in it on failure, call `.ErrorMessage()` for details.
    // Note that this function isn't very useful for redirecting process output, since that API also accepts a path direclty, and that's more optimal. This function exists only for completeness.
    // `existing` controls what happens if such file already exists. `keep` means it's opened, `trucate` means its opened but the existing contents are destroyed, `error` means this function fails.
    // `allow_creating` controls what happens if no such file exists. `true` means it's created, `false` means this function fails.
    // It's an error to pass `!allow_creating && existing == error`.
    // NOTE: Here the parameter order is different than in `OpenFile()`, because this one makes more sense, and we're not constrained by having to provide decent API for input files too.
    [[nodiscard]] inline OutputStream OpenOutputFile(NativeCStringViewParam filename, Inherit inheritable, ExistingFile existing = ExistingFile::overwrite, bool allow_creating = true, OutputFileFlags flags = {})
    {
        OutputStream ret;
        OpenFile(ret, std::move(filename), inheritable, allow_creating, existing, flags);
        return ret;
    }
    [[nodiscard]] inline OutputStream OpenOutputFile(const OutputFileDesc &desc, Inherit inheritable)
    {
        OutputStream ret;
        OpenFile(ret, std::move(desc.filename), inheritable, desc.allow_creating, desc.existing, desc.flags);
        return ret;
    }
    [[nodiscard]] inline AsyncOutputStream OpenAsyncOutputFile(NativeCStringViewParam filename, Inherit inheritable, ExistingFile existing = ExistingFile::overwrite, bool allow_creating = true, OutputFileFlags flags = {})
    {
        AsyncOutputStream ret;
        OpenFile(ret, std::move(filename), inheritable, allow_creating, existing, flags);
        return ret;
    }
    [[nodiscard]] inline AsyncOutputStream OpenAsyncOutputFile(const OutputFileDesc &desc, Inherit inheritable)
    {
        AsyncOutputStream ret;
        OpenFile(ret, std::move(desc.filename), inheritable, desc.allow_creating, desc.existing, desc.flags);
        return ret;
    }


    namespace detail
    {
        #ifdef _WIN32
        enum class StdStreamKind : DWORD
        {
            in = STD_INPUT_HANDLE,
            out = STD_OUTPUT_HANDLE,
            err = STD_ERROR_HANDLE,
        };
        #else
        enum class StdStreamKind
        {
            in = STDIN_FILENO,
            out = STDOUT_FILENO,
            err = STDERR_FILENO,
        };
        #endif

        [[nodiscard]] inline BasicIoStream GetStdStream(StdStreamKind kind)
        {
            #ifdef _WIN32
            HANDLE handle = GetStdHandle(DWORD(kind));
            if (handle == INVALID_HANDLE_VALUE)
            {
                const char *kind_name = nullptr;
                switch (kind)
                {
                    case StdStreamKind(STD_INPUT_HANDLE):  kind_name = "STD_INPUT_HANDLE"; break;
                    case StdStreamKind(STD_OUTPUT_HANDLE): kind_name = "STD_OUTPUT_HANDLE"; break;
                    case StdStreamKind(STD_ERROR_HANDLE):  kind_name = "STD_ERROR_HANDLE"; break;
                }

                return {error_message, std::string("`GetStdHandle(") + kind_name + ")` failed: " + detail::WinApiErrorToString(GetLastError())};
            }

            return {non_owning, handle};
            #else
            return {non_owning, BasicIoStream::handle_t(kind)};
            #endif
        }
    }


    // Get handles to standard IO streams. Those are non-owning handles.
    // You can get an error if something goes wrong. You can get null if the stream is not open.
    // Must not use those as IO redirects for subprocesses (use `em::Proc::inherit` or `em::Proc::merge_output` instead), we assert on that.
    // Those are only there as a courtesy, in case you want to do IO on standard streams using our functions.
    // (Supporting using those are redirects on POSIX would be simple and cheap, they just return 0,1,2 there. But on Windows, we need the handles to be inheritable,
    //   and they may not be, so we'd need to check for that and then conditionally clone them, which sounds annoying and adds extra WinAPI calls.)

    [[nodiscard]] inline InputStream GetStdinStream()
    {
        InputStream ret;
        ret.BasicIoStream::operator=(detail::GetStdStream(detail::StdStreamKind::in));
        return ret;
    }
    [[nodiscard]] inline OutputStream GetStdoutStream()
    {
        OutputStream ret;
        ret.BasicIoStream::operator=(detail::GetStdStream(detail::StdStreamKind::out));
        return ret;
    }
    [[nodiscard]] inline OutputStream GetStderrStream()
    {
        OutputStream ret;
        ret.BasicIoStream::operator=(detail::GetStdStream(detail::StdStreamKind::err));
        return ret;
    }


    namespace detail
    {
        #ifdef _WIN32
        // Combines multiple command-line arguments into one string. Can operate either on wide or on narrow strings, doesn't matter.
        // `executable` is the optional override for the executable name, that's otherwise taken from the first argument. We may modify it, and may reset it to null if needed. (Currently only resetting.)
        // `executable` is not an `std::optional<std::basic_string_view<...>>` for convenience, since we always pass an owning optional string to it.
        // `executable` has to store a either a `detail::MaybeOwningMaybeMutString<...>` or `MaybeOwningNativeString` which is derived from it.
        // `num_args` is the number of arguments, including the program name. Passing 0 is legal and means you don't want to specify this.
        // `get_arg(i)` is called for `0 <= i < num_args`, and must return something convertible to `std::basic_string_view<Char>`, matching the character type of `executable`.
        // `get_arg` can be called multiple times for the same index, make sure that works and is fast.
        // If `batch_prepend_cmd == true`, we will prepend `cmd ... /c` to batch files, which is usually a good thing.
        // `batch_safety` is either 0 or 1 or 2:
        //   `0` allows unsafe characters in arguments without escaping them (`%` and `!`).
        //   `1` tries to escape them when possible (which can still break on some batch files).
        //   `2` bans unsafe characters.
        // The escaping algorithm is explained in: https://holyblackcat.github.io/blog/2026/09/05/escaping-createprocess-arguments.html
        //   That also explains those two knobs in more details.
        // `out_command` is the resulting combined string, or null if we think none is needed.
        // `out_error` is set to error on failure.
        // Returns true on success and false on failure. On success, `out_error` is left unchanged. On failure, `out_command` may be unmodified.
        // If this function fails, it writes the error message to `out_error`.
        template <typename Char>
        [[nodiscard]] bool AssembleCommandLine(
            std::optional<MaybeOwningMaybeMutString<const Char>> &executable,
            std::size_t num_args,
            bool batch_prepend_cmd,
            int batch_safety,
            std::optional<MaybeOwningMaybeMutString<Char>> &out_command,
            std::string &out_error,
            auto &&get_arg)
        {

            // This lambda returns the `i`th argument converted to `std::basic_string_view<...>`.
            auto GetArgView = [&](std::size_t i)
            {
                using LambdaReturnType = decltype(get_arg(i));

                if constexpr (is_MaybeOwningMaybeMutString<std::remove_cvref_t<LambdaReturnType>>)
                    return get_arg(i).GetStringView();
                else
                    return std::basic_string_view(get_arg(i));
            };

            // Now we can check the character type of the input arguments.
            static_assert(std::is_same_v<typename decltype(GetArgView(0))::value_type, Char>);


            // 1. Check for bad inputs:

            // 1.1. Check that at least one parameter is specified:
            if (!executable && num_args == 0)
            {
                out_error = "Must specify either an executable or a command.";
                return false;
            }

            auto GetExecutableView = [&]
            {
                return executable->GetStringView();
            };

            // 1.2. Check for null characters.
            if (executable && GetExecutableView().find('\0') != std::size_t(-1))
            {
                out_error = "Null character in the executable name.";
                return false;
            }
            for (std::size_t i = 0; i < num_args; i++)
            {
                if (GetArgView(i).find('\0') != std::size_t(-1))
                {
                    out_error = "Null character in the command.";
                    return false;
                }
            }

            // 2. Determine executable name.
            std::basic_string_view<Char> exe_name = executable ? GetExecutableView() : GetArgView(0);

            // 3. Check that the executable name doesn't end with garbage.
            if (exe_name.ends_with(' ') || exe_name.ends_with('.'))
            {
                out_error = "The program name can't end with a space or a dot.";
                return false;
            }


            // Checks if `object` equals to `target_lowercase`, case-insensitive.
            // `target_lowercase` must be in lowercase for this function to work correctly.
            // Using `initializer_list` for convenience, because we can't pass string literals here, because `Char` can vary. Braced lists of characters work fine though.
            auto EqualsCaseInsensitive = [](std::basic_string_view<Char> object, std::initializer_list<Char> target_lowercase) -> bool
            {
                if (object.size() != target_lowercase.size())
                    return false;

                for (std::size_t i = 0; i < object.size(); i++)
                {
                    Char obj_ch = object[i];
                    Char tgt_ch = target_lowercase.begin()[i];
                    if (!(
                        obj_ch == tgt_ch ||
                        (tgt_ch >= 'a' && tgt_ch <= 'z' && obj_ch == tgt_ch - 'a' + 'A')
                    ))
                    {
                        return false;
                    }
                }

                return true;
            };
            auto StartsWithCaseInsensitive = [&](std::basic_string_view<Char> object, std::initializer_list<Char> target_lowercase) -> bool
            {
                if (object.size() < target_lowercase.size())
                    return false;

                return EqualsCaseInsensitive(object.substr(0, target_lowercase.size()), target_lowercase);
            };
            auto EndsWithCaseInsensitive = [&](std::basic_string_view<Char> object, std::initializer_list<Char> target_lowercase) -> bool
            {
                if (object.size() < target_lowercase.size())
                    return false;

                return EqualsCaseInsensitive(object.substr(object.size() - target_lowercase.size()), target_lowercase);
            };

            // 4. Check for a direct CMD invocation.
            // Note `!executable`. We only want to check those if the name comes from `argv[0]`, since `executable` doesn't respect PATH and `cmd` and `cmd.exe` need that.
            bool is_cmd = !executable && (EqualsCaseInsensitive(exe_name, {'c','m','d'}) || EqualsCaseInsensitive(exe_name, {'c','m','d','.','e','x','e'}));

            // 5. Check for batch.
            bool is_batch = EndsWithCaseInsensitive(exe_name, {'.','b','a','t'}) || EndsWithCaseInsensitive(exe_name, {'.','c','m','d'});


            bool seen_d = false;
            std::optional<bool> flag_e;
            std::optional<bool> flag_v;
            bool seen_s = false;
            bool seen_c_or_k = false;

            // If the argument is bad, writes to `out_error` and returns true.
            auto ArgContainsBadChars = [&](std::basic_string_view<Char> arg) -> bool
            {
                // This function only checks CMD and batch arguments.
                if (!is_cmd && !is_batch)
                    return false;

                // In CMD, this only kicks in after `/c`-or-`/k`.
                if (is_cmd && !seen_c_or_k)
                    return false;

                Char bad_chars_array[4] = {'\n', '\r'};
                std::size_t bad_chars_array_pos = 2;

                // Populate `bad_chars_array`.
                if (batch_safety > 0)
                {
                    // If `/v` is unknown or true.
                    if (!flag_v || *flag_v)
                        bad_chars_array[bad_chars_array_pos++] = '!';

                    // If `batch_safety >= 2`, or if `/e` is unknown or false.
                    if (batch_safety >= 2 || (!flag_e || !*flag_e))
                        bad_chars_array[bad_chars_array_pos++] = '%';
                }

                const std::basic_string_view bad_chars(bad_chars_array, bad_chars_array_pos);

                if (auto pos = arg.find_first_of(bad_chars); pos != std::size_t(-1))
                {
                    // Note that this says "command" and not "argument", since this function applies to batch filenames too.
                    out_error = "Bad character in cmd/batch command: ";
                    char bad_char = char(arg[pos]); // The cast to `char` here is fine, because all possible bad characters are hardcoded above and are narrow.
                    if (bad_char == '\n')
                    {
                        out_error += "line break.";
                    }
                    else if (bad_char == '\r')
                    {
                        out_error += "carriage return.";
                    }
                    else
                    {
                        out_error += '`';
                        out_error += bad_char;
                        out_error += "`.";
                    }

                    return true;
                }

                return false;
            };

            // Don't read `exe_name` beyond this point, it might get invalidated.

            out_command = {};

            auto GetWritableOutCommand = [&]() -> auto &
            {
                assert(out_command);
                return out_command->GetOwnedString();
            };

            bool need_separator_before_next_arg = false;
            bool is_first_arg = true;
            bool need_final_closing_quote = false; // If this is true, we need a `"` at the end of the command.

            // This is in a lambda because we can update `executable` and `is_batch` below.
            auto ShouldQuoteEntireCommand = [&]{return executable && num_args != 0 && is_batch;};

            // Appends a single argument to the output. Assumes `out_command` isn't null, ensure that before calling this.
            // Returns true on failure, then you should exit this function too.
            auto WriteArgument = [&](std::basic_string_view<Char> arg) -> bool
            {
                auto &out = GetWritableOutCommand();

                while (true)
                {
                    // If this isn't empty at the end of the function, we replace `arg` with it, and do another iteration.
                    // We use this to split `/cfoo` into `/c foo`.
                    std::basic_string_view<Char> restart_with_arg;


                    // 8.3.1. Does this argument need CMD-specific handling?
                    bool arg_needs_cmd_handling = (is_cmd && seen_c_or_k) || is_batch;

                    // 8.3.2. CMD-specific validation, if needed.
                    // `ArgContainsBadChars()` embeds all the necessary conditions, so we can just call it.
                    if (ArgContainsBadChars(arg))
                        return true;

                    // 8.3.3. Track special arguments.
                    bool this_arg_is_c_or_k = false;
                    if (is_cmd && !is_first_arg && !seen_c_or_k)
                    {
                        if (arg.starts_with('/'))
                        {
                            // Note, using "starts with" for all arguments, and not checking `:` for arguments that take parameters. See the blog post for more details.

                            auto remainder = arg.substr(1);
                            if (StartsWithCaseInsensitive(remainder, {'c'}) || StartsWithCaseInsensitive(remainder, {'k'}))
                            {
                                seen_c_or_k = true;
                                this_arg_is_c_or_k = true;

                                // If the result happens to be empty, `restart_with_arg` is ignored, which is exactly what we want.
                                restart_with_arg = remainder.substr(1);

                                // Trim the part after `/c`-or-`/k`, which is what went into `restart_with_arg`.
                                arg = {arg.data(), 2};
                            }
                            else if (!seen_s && StartsWithCaseInsensitive(remainder, {'s'})) // This one is mandatory and is not guarded by `batch_prepend_cmd`.
                            {
                                seen_s = true;
                            }
                            // We care about this if we'd add our own `/d `if it's missing (`batch_prepend_cmd == true`).
                            else if (batch_prepend_cmd && !seen_d && StartsWithCaseInsensitive(remainder, {'d'}))
                            {
                                seen_d = true;
                            }
                            // We care about this if we'd add our own `/e `if it's missing (`batch_prepend_cmd == true`), or if we're doing `%` escaping (`batch_safety == 1`, at `2` it's not allowed, and at `0` it's not escaped).
                            else if ((batch_prepend_cmd || batch_safety == 1) && !flag_e && StartsWithCaseInsensitive(remainder, {'e'}))
                            {
                                // This weird check is exactly what CMD seems to be doing.
                                remainder.remove_prefix(1);
                                if (batch_safety <= 0)
                                    flag_e = true; // Don't care about the value, just need to engage the optional.
                                else
                                    flag_e = !StartsWithCaseInsensitive(remainder, {':','o','f','f'});
                            }
                            // We care about this if we'd add our own `/v `if it's missing (`batch_prepend_cmd == true`), or if we're checking for `!` with special meaning in the arguments (`batch_safety >= 1`).
                            else if ((batch_prepend_cmd || batch_safety >= 1) && !flag_v && StartsWithCaseInsensitive(remainder, {'v'}))
                            {
                                // This weird check is exactly what CMD seems to be doing.
                                remainder.remove_prefix(1);
                                if (batch_safety <= 0)
                                    flag_v = true; // Don't care about the value, just need to engage the optional.
                                else
                                    flag_v = !StartsWithCaseInsensitive(remainder, {':','o','f','f'});
                            }
                        }
                    }

                    // 8.3.4. If this is `/c` or `/k`, insert the extra arguments before it if the user didn't provide them.
                    if (this_arg_is_c_or_k)
                    {
                        if (batch_prepend_cmd) // Reuse this knob for this.
                        {
                            if (!seen_d)
                                out += std::basic_string_view(std::to_array<Char>({' ','/','d'}));

                            if (!flag_e)
                            {
                                out += std::basic_string_view(std::to_array<Char>({' ','/','e',':','o','n'}));
                                flag_e = true; // Note that `flag_e` is `std::optional<bool>`.
                            }

                            if (!flag_v)
                            {
                                out += std::basic_string_view(std::to_array<Char>({' ','/','v',':','o','f','f'}));
                                flag_v = false; // Note that `flag_v` is `std::optional<bool>`.
                            }
                        }

                        // This one is mandatory.
                        if (!seen_s)
                            out += std::basic_string_view(std::to_array<Char>({' ','/','s'}));
                    }

                    // 8.3.5. The separating space.
                    if (std::exchange(need_separator_before_next_arg, true))
                        out += ' ';

                    // 8.3.6. Should we quote this argument?
                    bool quote = false;
                    if (arg.empty() || (is_first_arg && (!executable || ShouldQuoteEntireCommand())))
                    {
                        quote = true;
                    }
                    else
                    {
                        static constexpr Char quotable_chars_array[] = {' ','\t','"', /*batch only:*/ '<','>','&','|','(',')','[',']','{','}','^','=',';','%','!','\'','+','`','~'};
                        // Need to pass `std::extent_v<...>`, or would have to add a null terminator.
                        const std::basic_string_view<Char> quotable_chars = arg_needs_cmd_handling ? std::basic_string_view<Char>(quotable_chars_array, std::extent_v<decltype(quotable_chars_array)>) : std::basic_string_view<Char>(quotable_chars_array, 3);

                        if (arg.find_first_of(quotable_chars) != std::size_t(-1))
                            quote = true;
                    }

                    // 8.3.7. Opening quote.
                    if (quote)
                        out += '"';

                    // 8.3.8. Write the escaped contents.
                    std::size_t arg_size = arg.size();
                    for (std::size_t i = 0; i < arg_size; i++)
                    {
                        Char ch = arg[i];

                        if (ch == '"')
                        {
                            if constexpr (std::is_same_v<Char, wchar_t>)
                                out += L"\"\"";
                            else
                                out +=  "\"\"";
                            continue;
                        }

                        // Escaping `%`.
                        if ((is_cmd && seen_c_or_k) || is_batch)
                        {
                            assert(ch != '%' || batch_safety <= 1); // Should've rejected it at 2.
                            // At `batch_safety == 0` we'll write `%` unescaped below.
                            // Using `>=` instead of `==` here just in case. `2` should be unreachable.
                            if (ch == '%' && batch_safety >= 1)
                            {
                                if constexpr (std::is_same_v<Char, wchar_t>)
                                    out += L"%%cd:~,%";
                                else
                                    out +=  "%%cd:~,%";

                                continue;
                            }
                        }

                        if (ch == '\\')
                        {
                            std::size_t num_backslashes = 1;
                            while (i + 1 < arg_size && arg[i+1] == '\\')
                            {
                                i++;
                                num_backslashes++;
                            }

                            // Is the next character is a quote? (Either natural or our own.)
                            // Then double the amount of backslashes.
                            if (i + 1 < arg_size ? arg[i+1] == '"' : quote)
                                num_backslashes *= 2;

                            for (std::size_t j = 0; j < num_backslashes; j++)
                                out += '\\';

                            continue;
                        }

                        out += ch;
                    }

                    // 8.3.9. Closing quote.
                    if (quote)
                        out += '"';

                    // 8.3.10. Insert the opening quote after `/c` or `/k` if needed.
                    if (this_arg_is_c_or_k)
                    {
                        need_separator_before_next_arg = false;
                        need_final_closing_quote = true;
                        out += ' ';
                        out += '"';
                    }

                    is_first_arg = false;


                    // Finally, do another iteration with a new argument if needed.
                    if (restart_with_arg.empty())
                        break;
                    arg = restart_with_arg;
                }

                return false;
            };

            // 6. Prepend CMD invocation to Batch files.
            if (batch_prepend_cmd && is_batch)
            {
                // Just handroll all of those for speed.
                seen_d = true;
                flag_e = true;
                flag_v = false;
                seen_s = true;
                seen_c_or_k = true;

                is_first_arg = false;
                need_final_closing_quote = true;

                assert(!out_command);
                if constexpr (std::is_same_v<Char, wchar_t>)
                    out_command = L"\"cmd\" /d /e:on /v:off /s /c \"";
                else
                    out_command =  "\"cmd\" /d /e:on /v:off /s /c \"";

                // If we have no user-provided arguments, write the executable as an argument.
                // I figured it's easier to use `WriteArgument()` here.
                if (num_args == 0)
                {
                    if (WriteArgument(GetExecutableView()))
                        return false;
                }

                // Either way, reset `executable`.
                executable = {};

                is_cmd = true;
                is_batch = false;
            }

            // 7. Batch/cmd name validation.
            // The `&& executable` may look redundant, but we could've appended some extra arguments on step 6 (which don't count against `num_args`) and reset `executable`,
            //   so it's possible that both `num_args == 0` and `!executable`.
            if (num_args == 0 && executable && ArgContainsBadChars(GetExecutableView()))
                return false;

            // 8. Assemble the command:

            // If by this point `out_command` is still null, make it non-null if necessary.
            if (num_args != 0 && !out_command)
                out_command.emplace();

            // 8.1. Quote the entire command if needed.
            if (ShouldQuoteEntireCommand())
            {
                GetWritableOutCommand() += '"';

                assert(!need_final_closing_quote);
                need_final_closing_quote = true;
            }

            // 8.2. Needs no code.

            // 8.3. Actually write the arguments.
            for (std::size_t i = 0; i < num_args; i++)
            {
                if (WriteArgument(GetArgView(i)))
                    return false;
            }

            // 8.4. Lastly, close the CMD quote if needed.
            if (need_final_closing_quote)
                GetWritableOutCommand() += '"';

            return true;
        }

        // Produces a windows-style environemtn string by concating `env[i]` into a `\0`-separated list, with `\0\0` at the end.
        // NOTE: Some places in this library bypass this function to generate the env string. This is unlike `AssembleCommandLine()`, which is used for all Windows command lines (that don't come as a single string).
        template <bool ExplicitSize, typename Char>
        [[nodiscard]] std::basic_string<Char> AssembleEnvironmentFromPtr(const Char *const *env, std::conditional_t<ExplicitSize, std::size_t, std::nullptr_t> size)
        {
            // Not calculating the resulting string size in advance because I don't want to `strlen()` every element.

            std::basic_string<Char> ret;

            if (!env)
                return ret;

            auto AddVariable = [&]
            {
                if (!**env)
                {
                    // If the string is empty, it would normally cause the rest of the strings to be ignored, since `\0\0` is the terminator.
                    // Instead we assert and skip it here.
                    assert(false && "Empty string in an environment array.");
                    env++;
                    return; // Skip.
                }

                ret += *env++;
                ret += '\0'; // Intentional even after the last element. We want `\0\0` at the end.
            };


            if constexpr (ExplicitSize)
            {
                for (std::size_t i = 0; i < size; i++)
                    AddVariable();
            }
            else
            {
                while (*env)
                    AddVariable();
            }

            return ret;
        }

        #endif


        #ifndef _WIN32

        // Environment:

        #ifndef __APPLE__
        extern "C" char **environ;
        #endif

        // This doesn't return `const char *const *` for convenience, but you probably shouldn't write to those pointers.
        [[nodiscard]] inline char **GetEnviron()
        {
            #ifdef __APPLE__
            // Use `*_NSGetEnviron()` instead of `environ`.
            // `environ` does kinda work on Macs, but `man environ` on Macs says that it doesn't work in shared libraries and in bundles (whatever those are), but this function works.
            // SDL uses this too.
            return *_NSGetEnviron();
            #else
            return environ;
            #endif
        }


        // The global `posix_spawnattr_t` instance.
        // We currently don't need to customize it per process.

        class PosixSpawnAttr : public MaybeErrorMessage
        {
            struct State
            {
                #ifndef _WIN32
                bool spawn_attr_alive = false;
                posix_spawnattr_t spawn_attr{};
                #endif
            };
            State state;

          public:
            constexpr PosixSpawnAttr() {}

            PosixSpawnAttr(std::nullptr_t)
                : PosixSpawnAttr() // Run destructor on failure.
            {
                // Construct spawn attributes.
                if (int spawn_res = posix_spawnattr_init(&state.spawn_attr))
                {
                    // No useful messages for us to emit here, so just write the number.
                    // The manual doesn't mention this setting `errno`, so we use the return value instead. At least for `posix_spawn`, glibc sets the errno anyway, even though the manual doesn't say so, but for this function I can't check, because it never fails in glibc.
                    error_string = "`posix_spawnattr_init()` failed: " + std::to_string(spawn_res);
                    return;
                }
                state.spawn_attr_alive = true;

                { // Configure the signal mask for `POSIX_SPAWN_SETSIGMASK` below, filled with all zeroes. See that for details.
                    sigset_t new_sigmask{};
                    if (sigemptyset(&new_sigmask))
                    {
                        error_string = std::string("`sigemptyset()` failed: ") + std::strerror(errno) + '.';
                        return;
                    }

                    // This seems to perform a deep copy, at least in glibc.
                    if (int error = posix_spawnattr_setsigmask(&state.spawn_attr, &new_sigmask))
                    {
                        error_string = std::string("`posix_spawnattr_setsigmask()` failed: ") + std::strerror(error) + '.';
                        return;
                    }
                }

                { // Configure the signal mask for `POSIX_SPAWN_SETSIGDEF` below, filled with all ones. See that for details.
                    sigset_t new_sigmask{};
                    if (sigfillset(&new_sigmask))
                    {
                        error_string = std::string("`sigfillset()` failed: ") + std::strerror(errno) + '.';
                        return;
                    }

                    // This seems to perform a deep copy, at least in glibc.
                    if (int error = posix_spawnattr_setsigdefault(&state.spawn_attr, &new_sigmask))
                    {
                        error_string = std::string("`posix_spawnattr_setsigdefault()` failed: ") + std::strerror(error) + '.';
                        return;
                    }
                }

                // Set flags.
                // `POSIX_SPAWN_SETSIGMASK` uses the mask we set with `posix_spawnattr_setsigmask()` above.
                //   We need this for two reasons. Firstly, general sanity. Secondly, for detached background processes we temporarily disable signals before forking, and this restores them.
                // `POSIX_SPAWN_SETSIGDEF` resets the signal handling modes to the default values, for signals specified in `posix_spawnattr_setsigdefault()` above.
                //   Note that custom handlers (as in function pointers specifically) seem to be replaced with default handlers automatically even without this.
                if (int error = posix_spawnattr_setflags(&state.spawn_attr, POSIX_SPAWN_SETSIGMASK | POSIX_SPAWN_SETSIGDEF))
                {
                    error_string = std::string("`posix_spawnattr_setflags()` failed: ") + std::strerror(error) + '.';
                    return;
                }
            }

            [[nodiscard]] PosixSpawnAttr(PosixSpawnAttr &&other) noexcept
                : MaybeErrorMessage(std::move(other)),
                state(std::move(other.state))
            {
                other.state = {};
            }

            PosixSpawnAttr &operator=(PosixSpawnAttr other) noexcept
            {
                std::swap(static_cast<MaybeErrorMessage &>(*this), static_cast<MaybeErrorMessage &>(other));
                std::swap(state, other.state);
                return *this;
            }

            ~PosixSpawnAttr()
            {
                if (state.spawn_attr_alive)
                    posix_spawnattr_destroy(&state.spawn_attr);
            }

            const posix_spawnattr_t &Underlying() const
            {
                assert(state.spawn_attr_alive && !HasError());
                return state.spawn_attr;
            }
        };

        // Returns the single global instance. Check it for errors before using!
        [[nodiscard]] inline const PosixSpawnAttr &CommonPosixSpawnAttr()
        {
            static PosixSpawnAttr ret = nullptr;
            return ret;
        }

        #endif
    }

    // A list of environment variables.
    using EnvMap = std::map<NativeString, NativeString, std::less<>>;

    // Takes a snapshot of the current environment variables.
    // It might be a good idea to only do this once and save the result somewhere.
    [[nodiscard]] inline EnvMap CurrentEnv()
    {
        EnvMap ret;

        #ifdef _WIN32
        struct Guard
        {
            wchar_t *ptr = GetEnvironmentStringsW();
            ~Guard()
            {
                // Not sure if the null check is needed. Just in case.
                if (ptr)
                    FreeEnvironmentStringsW(ptr);
            }
        };
        Guard guard;
        // SDL silently ignores the pointer being null, so we do too.
        if (guard.ptr)
        {
            // This stores null-terminated strings side by side, and is terminated with double null.
            wchar_t *cur = guard.ptr;
            for (std::wstring_view view(cur); !view.empty(); cur += view.size() + 1)
            {
                // SDL silently ignores the missing `=`, so we do too. It shouldn't be normally possible.
                if (auto pos = view.find(L'='); pos != std::string_view::npos)
                {
                    auto [iter, is_new] = ret.try_emplace(view.substr(0, pos));
                    if (is_new)
                        iter->second = view.substr(pos + 1);
                }
            }
        }

        #else
        const char *const *e = detail::GetEnviron();
        // SDL silently ignores `e` being null, so we do too.
        if (e)
        {
            while (*e)
            {
                std::string_view view = *e++;
                // SDL silently ignores the missing `=`, so we do too. It shouldn't be normally possible.
                // Even `putenv` is said to have a special case for the missing `=` on glibc, which causes it to unset that variable: https://linux.die.net/man/3/putenv
                if (auto pos = view.find('='); pos != std::string_view::npos)
                {
                    auto [iter, is_new] = ret.try_emplace(view.substr(0, pos));
                    if (is_new)
                        iter->second = view.substr(pos + 1);
                }
            }
        }
        #endif

        return ret;
    }

    // Explains why a process has exited.
    struct ExitReason
    {
        // Returns true if exited with code 0.
        [[nodiscard]] bool Success() const
        {
            return ExitedWithCode(0);
        }

        // Returns true if the program exited with the specified `code`, as opposed to another code, or to crashing, etc.
        // Asserts that this is not a detached process, since we don't know their exit codes.
        [[nodiscard]] bool ExitedWithCode(int code) const
        {
            assert(!std::holds_alternative<Detached>(var)); // Makes no sense to call this on a detached process, it will always return false.
            auto value = std::get_if<Code>(&var);
            return value && value->code == code;
        }

        #if EM_PROC_EXCEPTIONS
        // Throws if `Success() == false`.
        void ThrowError() const
        {
            if (!Success())
            {
                if (std::holds_alternative<Detached>(var)) // `Success()` already asserts that this is not the case. So this check here is only for release builds.
                    return;
                throw Exception("Subprocess failed: " + ToString());
            }
        }
        #endif

        // A debug string to represent this exit reason.
        [[nodiscard]] std::string ToString() const
        {
            return std::visit(detail::Overload{
                [](const Detached &) -> std::string {return "Detached background process.";},
                [](const Code &elem) -> std::string {return "Exited with code " + std::to_string(elem.code) + ".";},
                #ifndef _WIN32
                [](const Signal_Posix &elem) -> std::string {std::string ret = "Exited due to signal " + std::to_string(elem.signal) + "."; if (elem.core_dumped) ret += " Core dumped."; return ret;},
                [](const Other_Posix &elem)  -> std::string {return "Exited for an unknown reason: " + std::to_string(elem.status) + ".";},
                #endif
                [](const Error &)    -> std::string {return "Library error.";},
            }, var);
        }


        // Exited normally with code.
        struct Code
        {
            int code = 0;
            friend auto operator<=>(Code, Code) = default; // Don't strictly need those operators on the variant members, but just in case.
        };

        #ifndef _WIN32
        // Terminated by a signal.
        struct Signal_Posix
        {
            int signal = 0;

            // Do we have a core dump? If `EM_PROC_CAN_DETECT_CORE_DUMPS` is not defined, this will always be false.
            bool core_dumped = false;

            friend auto operator<=>(Signal_Posix, Signal_Posix) = default;
        };

        // Exited for another reason.
        struct Other_Posix
        {
            // This value is straight from `waitpid()`.
            int status = 0;
            friend auto operator<=>(Other_Posix, Other_Posix) = default;
        };
        #endif

        // Don't know if exited or not, this is a detached background process.
        struct Detached
        {
            friend auto operator<=>(Detached, Detached) = default;
        };

        // Something is wrong with our library. No error message here, check `Process::ErrorMessage()` for more details.
        struct Error
        {
            friend auto operator<=>(Error, Error) = default;
        };

        using Var = std::variant<
            // `Detached` is listed first because of the dumb default constructibility checks failing for nested classes with member initializers.
            Detached,
            Code,
            #ifndef _WIN32
            Signal_Posix,
            Other_Posix,
            #endif
            Error
        >;
        Var var;

        ExitReason() : var(Code{0}) {} // I guess this is a good default value?
        ExitReason(Var var) : var(std::move(var)) {}
    };

    // If you're going to assemble command in a vector, use this type and then move it into `Command`.
    using CommandVec = std::vector<MaybeOwningNativeString>;

    // A part of parameters of a process. Stores the command line of a process being created.
    class Command : public MaybeErrorMessage
    {
      public:
        [[nodiscard]] constexpr Command() {}

        using MaybeErrorMessage::MaybeErrorMessage;

        #ifdef _WIN32
        // How to handle special symbols in CMD and batch arguments.
        enum class CmdBatchSafety_Win
        {
            // Always error on `%`, because while it's possible to escape, certain batch files still allow it to be misused even when escaped. (E.g. those that run nested `cmd /c ...` instances.)
            // Only allow `!` if `/v:off` is specified, since otherwise `!` can have special behavior that can be unsafe. (`/v:on` would enable this unsafe behavior, and omitting it would take the default from the registry,
            //   which defaults to off, but we don't check the registry and just don't allow `!` in that case).
            // When `Extras::cmd_batch_override_registry == true`, we add our own `/v:off`, making sure `!` is allowed by default.
            safe,
            // For `!`, same behavior as `safe`.
            // For `%`, allow and escape it, but only if `/e:on` is specified, which is necessary for the escape to work. (`e:off` would break our escape mechanism. Omitting it would take the default from the registry,
            //   which defaults to on, but we don't check the registry and just don't allow `%` in that case).
            // If `/e:on` is not specified, will error on `%`.
            // When `Extras::cmd_batch_override_registry == true`, we add our own `/e:on`, making sure `%` is allowed by default.
            relaxed,
            // Allow both `%` and `!` unconditionally, and don't escape them.
            unsafe_as_is,

            // Note, the numbering of those doens't match what `detail::AssembleCommandLine()` accepts, but I really want `safe` to have the value 0, to be the default value.
        };
        #endif

        struct Extras
        {
            #ifdef _WIN32
            // When running `cmd ... /c`, add some flags at `...` to ignore certain registry overrides, ensuring sane consistent behavior even if the user has something weird in the registry.
            // Will also prepend `cmd ... /c` when running batch files to prepend the same flags.
            // Note that this is only respect on constructor overloads that take a list of arguments. Those that take a single long string ignore this.
            bool cmd_batch_override_registry_win = true;

            // Note that this is only respect on constructor overloads that take a list of arguments. Those that take a single long string ignore this.
            CmdBatchSafety_Win cmd_safety_win = CmdBatchSafety_Win::safe;
            #endif
        };

        // Set the command to execute, and its arguments.
        // If `executable` is specified, it replaces `argv[0]` as the program to execute. The original `argv[0]` is then only passed to the program's `main`.
        // On POSIX, this has no special effects, other than making the executable and `argv[0]` different.
        // On Windows, specifying `executable` ignores `PATH` and disables the implicit `.exe` extension, and instead either uses the exact path,
        //   or searches the current directory (`argv[0]` also searches in the current directory on Windows). Also if you pass `\foo\bar.exe`, it searches the current drive.
        // Also on Windows `executable` allows passing overly long executable names. (Those must be prefixed with `\\?\` and canonicalized to use `\` instead of `/`,
        //   don't use multiple adjacent `\`, don't use `.` or `..` directory names, etc. But they remain case-insensitive.)
        #ifdef _WIN32
        [[nodiscard]] Command(std::span<const MaybeOwningNativeString> argv, std::optional<MaybeOwningNativeString> executable = {}, Extras extras = DefaultExtras())
        {
            detail_InitCommand_Win(executable, extras, argv.size(), [&](std::size_t i) -> const auto & {return argv[i];});
        }
        [[nodiscard]] Command(std::initializer_list<MaybeOwningNativeString> argv, std::optional<MaybeOwningNativeString> executable = {}, Extras extras = DefaultExtras())
            : Command(std::span(argv), std::move(executable), std::move(extras))
        {}
        // A vector version for consistency with POSIX.
        [[nodiscard]] Command(const CommandVec &argv, std::optional<MaybeOwningNativeString> executable = {}, Extras extras = DefaultExtras())
            : Command(std::span(argv), std::move(executable), std::move(extras))
        {}
        #else
        [[nodiscard]] Command(CommandVec argv, std::optional<MaybeOwningNativeString> executable = {}, Extras extras = DefaultExtras())
        {
            (void)extras;
            resulting_command = std::move(argv);
            resulting_executable = std::move(executable);
        }
        // Since those are constructors, having the `std::initializer_list` version allows `.command = {"foo", "bar"}`, which is nice.
        // Otherwise this would be unnecessary. Unlike on Windows, where the other overload takes a span rather than a vector, and spans still don't have a constructor from `initializer_list`.
        [[nodiscard]] Command(std::initializer_list<MaybeOwningNativeString> argv, std::optional<MaybeOwningNativeString> executable = {}, Extras extras = DefaultExtras())
        {
            (void)extras;
            resulting_command = std::vector<MaybeOwningNativeString>(std::move(argv)); // If only the init_list could actually be moved...
            resulting_executable = std::move(executable);
        }
        // A span version for consistency with Windows.
        [[nodiscard]] Command(std::span<const MaybeOwningNativeString> argv, std::optional<MaybeOwningNativeString> executable = {}, Extras extras = DefaultExtras())
        {
            (void)extras;
            resulting_command = {argv.size(), [&](std::size_t i) -> const auto & {return argv[i];}};
            resulting_executable = std::move(executable);
        }
        #endif
        // From `argv`. Note that this version copies the strings. There's another overload below that doesn't copy them (on POSIX).
        // Note, the `executable` is narrow here to match `argv`. This is to simplify our implementation, since the command line is assembled narrow here,
        //   and we might need to copy `executable` into the command line. I guess we could overload this with a `NativeString` executable, and narrow that
        //   ourselves, but it's probably not worth it. You can do it yourself if you need.
        // `Command({})` happens to call this overload and not the vector one. This isn't a big deal.
        [[nodiscard]] Command(const char *const *argv, std::optional<MaybeOwningString> executable = {}, Extras extras = DefaultExtras())
        {
            #ifdef _WIN32
            detail_InitCommand_Win(executable, extras, detail::PtrArraySize(argv), [&](std::size_t i) {return argv[i];});
            #else
            (void)extras;
            resulting_command = argv;
            resulting_executable = std::move(executable);
            #endif
        }
        // From `argv`, with an explicit size instead of requiring the null terminator.
        [[nodiscard]] Command(const char *const *argv, std::size_t argc, std::optional<MaybeOwningString> executable = {}, Extras extras = DefaultExtras())
        {
            #ifdef _WIN32
            detail_InitCommand_Win(executable, extras, argc, [&](std::size_t i) {return argv[i];});
            #else
            (void)extras;
            resulting_command = {argv, argc};
            resulting_executable = std::move(executable);
            #endif
        }

        // This version doesn't copy `argv` on POSIX, make sure it doesn't dangle until the process starts.
        // Note, the `executable` is narrow here to match `argv`. This is to simplify our implementation, since the command line is assembled narrow here,
        //   and we might need to copy `executable` into the command line. I guess we could overload this with a `NativeString` executable, and narrow that
        //   ourselves, but it's probably not worth it. You can do it yourself if you need.
        [[nodiscard]] Command(TagNonOwning, const char *const *argv, std::optional<MaybeOwningString> executable = {}, Extras extras = DefaultExtras())
        {
            #ifdef _WIN32
            detail_InitCommand_Win(executable, extras, detail::PtrArraySize(argv), [&](std::size_t i) {return argv[i];});
            #else
            (void)extras;
            resulting_command = {non_owning, argv};
            resulting_executable = std::move(executable);
            #endif
        }

        #ifdef _WIN32
        // Windows special: Command as a single string. Like `argv`, `command_str` must start with the executable name, which can be overridden with `executable`.
        // On Windows, if `executable` is specified, then `command` can be null. It's unclear if this does anything different compared to just passing 0 arguments.
        // NOTE: This ignores `extras.cmd_batch_override_registry_win` and `extras.cmd_safety_win`, but we're still passing `extras` for consistency.
        [[nodiscard]] Command(TagWindowsOnly, std::optional<MaybeOwningMutNativeString> command, std::optional<MaybeOwningNativeString> executable = {}, Extras extras = DefaultExtras())
        {
            (void)extras;
            resulting_command = std::move(command);
            resulting_executable = std::move(executable);
        }

        // Windows special: Command as a wide `argv`.
        // On Windows, if `executable` is specified, then `argv` can be null. It's unclear if this does anything different compared to just passing 0 arguments.
        [[nodiscard]] Command(TagWindowsOnly, const wchar_t *const *argv, std::optional<MaybeOwningNativeString> executable, Extras extras = DefaultExtras())
        {
            detail_InitCommand_Win(executable, extras, detail::PtrArraySize(argv), [&](std::size_t i) {return argv[i];});
        }

        // Windows special: Command as a non-owning string.
        // Note that the command is clobbered when the process is started, so the pointer is non-const.
        // The updated string is not useful and should be discarded.
        // NOTE: This ignores `extras.cmd_batch_override_registry_win` and `extras.cmd_safety_win`, but we're still passing `extras` for consistency.
        [[nodiscard]] Command(TagWindowsOnly, TagNonOwning, wchar_t *command, std::optional<MaybeOwningNativeString> executable, Extras extras = DefaultExtras())
        {
            (void)extras;
            if (command) // `resulting_command` doesn't mind being assigned `nullptr`, but that's treated as an empty string, and we'd rather have it treated as an absence of a command.
                resulting_command = command;
            resulting_executable = std::move(executable);
        }
        #endif

        #ifdef _WIN32
        // Returns the command string generated from the constructor arguments. Mostly for internal use.
        // This is non-const because on Windows the command is clobbered when ran.
        [[nodiscard]] wchar_t *ResultingCommand_Win()
        {
            return resulting_command ? resulting_command->GetMutPointer() : nullptr;
        }
        #else
        // Returns the command arguments as passed to a constructor. Mostly for internal use.
        [[nodiscard]] const char *const *ResultingCommand_Posix() const
        {
            return resulting_command.GetPointer();
        }
        #endif

        // Returns the executable filename as passed to a constructor. Mostly for internal use.
        [[nodiscard]] const std::optional<MaybeOwningNativeString> &ResultingExecutable() const
        {
            return resulting_executable;
        }

      private:
        #ifdef _WIN32
        // This is optional if `exe_path` is specified.
        // We could drop the `optional` and instead treat the empty string as no command, but meh. Would have to do the same for the executable...
        // This uses non-const `wchar_t` because starting the process clobbers it.
        std::optional<detail::MaybeOwningMaybeMutString<wchar_t>> resulting_command;
        #else
        // The element type is `MaybeOwningNativeString` rather than `std::string` to allow moving in `std::vector<MaybeOwningNativeString>` as is.
        detail::StringPtrArray<MaybeOwningNativeString> resulting_command;
        #endif

        std::optional<MaybeOwningNativeString> resulting_executable;

        [[nodiscard]] static Extras DefaultExtras() {return {};} // Make Clang happy.

        #ifdef _WIN32
        // Here `String` is either `MaybeOwningNativeString` or `MaybeOwningString`.
        // `get_arg(i)` should return something string-like of matching character width.
        // This is a little wrapper for `detail::AssembleCommandLine()`. Maybe we could merge them, but it's currently easier not to.
        // This function is always called from constructors, so it doesn't reset the existing values of the fields.
        template <typename String>
        void detail_InitCommand_Win(std::optional<String> executable, Extras extras, std::size_t num_args, auto &&get_arg)
        {
            bool ok = false;

            auto MakeCommand = [&](auto &out_command)
            {
                ok = detail::AssembleCommandLine(
                    executable,
                    num_args,
                    extras.cmd_batch_override_registry_win,
                    extras.cmd_safety_win == CmdBatchSafety_Win::unsafe_as_is ? 0 : extras.cmd_safety_win == CmdBatchSafety_Win::relaxed ? 1 : 2,
                    out_command,
                    error_string,
                    decltype(get_arg)(get_arg)
                );
            };

            if constexpr (std::is_same_v<String, MaybeOwningNativeString>)
            {
                MakeCommand(resulting_command);
                if (ok)
                    resulting_executable = std::move(executable); // This correctly handles null optionals.
            }
            else
            {
                std::optional<detail::MaybeOwningMaybeMutString<detail::StringToCharType<String>>> out_command; // Have to use a temporary output variable of the specific type.
                MakeCommand(out_command);

                if (ok)
                {
                    if (out_command)
                        resulting_command = out_command->GetStringView();

                    if (executable)
                        resulting_executable = executable->GetStringView();
                }
            }

        }
        #endif
    };

    // A part of parameters of a process. Stores the environment variables.
    class Environment : public MaybeErrorMessage
    {
      public:
        // Only this constructor means keeping the environment variables of the parent process.
        [[nodiscard]] constexpr Environment() {}

        using MaybeErrorMessage::MaybeErrorMessage;

        // Set the environment variables. This overrides all variables. Use `CurrentEnv()` to get the variables of the current process, if you only want to modify some.
        // If this is not called, the default behavior is to use the variables of the current process, reading them right when starting the new process (not when constructing `Params`).
        [[nodiscard]] Environment(EnvMap env_vars)
        {
            // Validate.
            for (const auto &elem : env_vars)
            {
                // `=` in the key.
                // If we wanted to check both `=` and `\0` in one line, we could do `.find_first_of(std::basic_string_view(EM_PROC_NATIVE("="), 2))`, but I'd rather have separate nice errors.
                if (elem.first.native.find_first_of('=') != std::size_t(-1))
                {
                    // See above for why we don't report the variable name.
                    error_string = "Some environment variables had `=` in the names.";
                    return;
                }
                // `\0` in the key.
                if (elem.first.native.find_first_of('\0') != std::size_t(-1))
                {
                    // See above for why we don't report the variable name.
                    error_string = "Some environment variables had null characters in the names.";
                    return;
                }
                // `\0` in the value.
                if (elem.second.native.find_first_of('\0') != std::size_t(-1))
                {
                    // See above for why we don't report the variable name.
                    error_string = "Some environment variables had null characters in the values.";
                    return;
                }
            }

            #ifdef _WIN32

            std::size_t needed_size = 0;
            for (const auto &elem : env_vars)
                needed_size += elem.first.native.size() + elem.second.native.size() + 2; // +1 for `=` and +1 for the separating `\0`.

            std::wstring str;
            str.reserve(needed_size); // This way we get `\0\0` at the end, which is exactly what we want.
            for (const auto &elem : env_vars)
            {
                str += elem.first.native;
                str += '=';
                str += elem.second.native;
                str += '\0'; // Intentional even after the last element. We want `\0\0` after the last element.
            }

            resulting_env = std::move(str);

            #else
            resulting_env = {env_vars.size(), [iter = env_vars.begin()](std::size_t) mutable {return iter->first.native + '=' + iter->second.native;}};
            #endif
        }

        // This is only meaningful on Windows, but defined unconditionally for simplicity (so no `_Win` suffix).
        // It's a bit weird that this enum is specific to `class Environment`, but everything else uses `bool *out_success`, and here it doesn't fit because this class stores its own errors.
        enum class EncodingMode
        {
            relaxed, // Insert placeholder characters on encoding errors.
            error, // Fail on encoding errors.
        };

        // This version copies the strings. There's another non-owning one below.
        // Passing null here means no variables.
        [[nodiscard]] Environment(const char *const *env_vars, EncodingMode encoding = EncodingMode::relaxed)
        {
            SetFromMaybeSizedPtrArray<false>(env_vars, nullptr, encoding);
        }

        // This version copies the strings, and uses an explicit size (so the array doesn't need to be null-terminated).
        // Passing null here means no variables.
        [[nodiscard]] Environment(const char *const *env_vars, std::size_t num_env_vars, EncodingMode encoding = EncodingMode::relaxed)
        {
            SetFromMaybeSizedPtrArray<true>(env_vars, num_env_vars, encoding);
        }

        // This version doesn't copy the strings on POSIX, so make sure they don't dangle.
        // Passing null here means no variables.
        // There's no non-owning version that takes a size, the array is required to be null-terminated for this one.
        [[nodiscard]] Environment(TagNonOwning, const char *const *env_vars, EncodingMode encoding = EncodingMode::relaxed)
        #ifdef _WIN32
            : Environment(env_vars, encoding)
        {}
        #else
        {
            (void)encoding;

            // No validation here, use the pointer as is.
            resulting_env = {non_owning, env_vars};
        }
        #endif

        #ifdef _WIN32
        // Windows special: Environment from a single string, of the form `A=B \0 C=D \0 E=F \0\0`.
        [[nodiscard]] Environment(TagWindowsOnly, MaybeOwningNativeString env)
        {
            // Trust the string validity.
            resulting_env = std::move(env);
        }
        // Windows special: From pointer array. Copies the contents, never dangles.
        [[nodiscard]] Environment(TagWindowsOnly, const wchar_t *const *env_vars)
        {
            resulting_env = detail::AssembleEnvironmentFromPtr<false>(env_vars, nullptr);
        }
        // Windows special: From pointer array with an explicit size. Copies the contents, never dangles.
        [[nodiscard]] Environment(TagWindowsOnly, const wchar_t *const *env_vars, std::size_t num_env_vars)
        {
            resulting_env = detail::AssembleEnvironmentFromPtr<true>(env_vars, num_env_vars);
        }
        #endif


        #ifdef _WIN32
        // Returns the command string generated from the constructor arguments. Mostly for internal use.
        // This is non-const because on Windows the command is clobbered when ran.
        [[nodiscard]] const wchar_t *ResultingEnvironment_Win() const
        {
            return resulting_env ? resulting_env->GetPointer() : nullptr;
        }
        #else
        // Returns the command arguments as passed to a constructor. Mostly for internal use.
        [[nodiscard]] const char *const *ResultingEnvironment_Posix() const
        {
            return resulting_env ? resulting_env->GetPointer() : nullptr;
        }
        #endif

      private:
        template <bool ExplicitSize>
        void SetFromMaybeSizedPtrArray(const char *const *env_vars, std::conditional_t<ExplicitSize, std::size_t, std::nullptr_t> num_env_vars, EncodingMode encoding)
        {
            #ifdef _WIN32
            if (env_vars)
            {
                bool success = false;
                resulting_env = ConvertString_Win(detail::AssembleEnvironmentFromPtr<ExplicitSize>(env_vars, num_env_vars), encoding == EncodingMode::error ? &success : nullptr);
                if (encoding == EncodingMode::error && !success)
                    error_string = "Encoding error.";
            }
            #else
            (void)encoding;

            // Validate that all variables have `=` in them.
            auto CheckVariable = [&](const char *var)
            {
                if (std::string_view(var).find('=') == std::string_view::npos)
                {
                    error_string = "Missing `=` in environment variable.";
                    return;
                }
            };

            if constexpr (ExplicitSize)
            {
                if (env_vars)
                {
                    for (std::size_t i = 0; i < num_env_vars; i++)
                        CheckVariable(env_vars[i]);
                }

                resulting_env = {env_vars, num_env_vars};
            }
            else
            {
                if (env_vars)
                {
                    for (auto copy = env_vars; *copy; copy++)
                        CheckVariable(*copy);
                }

                resulting_env = env_vars;
            }

            #endif
        }

        #ifdef _WIN32
        std::optional<MaybeOwningNativeString> resulting_env;
        #else
        // Using `MaybeOwningNativeString` here instead of `std::string`, because why not.
        std::optional<detail::StringPtrArray<MaybeOwningNativeString>> resulting_env;
        #endif
    };

    struct TagAllHandles {explicit TagAllHandles() = default;};
    // Inherit all file handles as opposed to only some. The main benefit of this is that it's faster to not filter them.
    // Note that this is dangerous! If you inherit a pipe end that's also used by another subprocess as an IO stream redirection, and then keep it open,
    //   if that other subprocess closes it, the other end of the pipe will not receive EOF until you close it too, which is not a good thing.
    inline constexpr TagAllHandles all_handles{};

    // Used to store handles inherited by the subprocess. See `inherit_handles` below.
    // Wasn't sure if those should be `BasicIoStream::handle_t` or the whole `BasicIoStream`. I think storing whole streams is more convenient for ownership, even though it makes it less clear that on Windows those can be arbitrary handles.
    using InheritedHandlesSet = std::unordered_set<BasicIoStream>;
    using InheritedHandles = std::variant<InheritedHandlesSet, TagAllHandles>;

    #ifdef _WIN32
    // This only matters when starting a console program. Controls which console is used by it, if any.
    // In theory WinAPI says some of those modes aren't exclusive (`new_group` could be combined with `hidden` and `none`), but that seems to be useless. You can pass both bits manually if you want.
    // Also see `MiscParams::flags_win`, you can pass custom WinAPI flags using that.
    enum class Console_Win : DWORD
    {
        // Reuses the console from the current process. If it has none, then spawns a new one.
        // This is the default behavior.
        inherit_or_new = 0,

        // Always spawns a new console window.
        always_new = CREATE_NEW_CONSOLE,

        // Like `inherit_or_new`, but if the console gets inherited, puts the new process in a separate group.
        // This uniquely lets you send graceful shutdown signals to it, see explanation below.
        //
        // This prevents Ctrl+Break sent to the parent from propagating to the child. Ctrl+C still propagates, though (Ctrl+C is console-wide regardless of groups).
        // If you enable this, it's your responsibility to propagate Ctrl+Break from your process to the children, if you don't want them to linger behind.
        //
        // A fake `Ctrl+Break` event is used on Windows as a graceful shutdown signal for console programs.
        // Without this flag, we refuse to send Ctrl+Break, because it would also terminate the current process.
        // We don't provide a way to send Ctrl+C because, that is console-wide and would always terminate the current process.
        //
        // You're only able to send Ctrl+Break if you share the console with the process, so if you use another mode (like `always_new`), that prevents sending it.
        new_group = CREATE_NEW_PROCESS_GROUP,

        // Creates a stub invisible console.
        hidden = CREATE_NO_WINDOW,

        // Gives the child no console.
        // Unlike `hidden`, the child will receive errors if it tries to call console-related APIs.
        // So `hidden` seems to be a safer but slightly more expensive option.
        none = DETACHED_PROCESS,
    };
    #endif

    // A part of parameters of a process. Stores misc stuff that doesn't fit anywhere else, including IO redirects.
    // This is move-only because of the stored IO streams.
    class MiscParams : public MaybeErrorMessage
    {
      public:
        [[nodiscard]] constexpr MiscParams() {}

        using MaybeErrorMessage::MaybeErrorMessage;

        // This causes us to immediately release the process handle after starting it, so you can't get its exit code, and can't wait for it to terminate, and don't have to wait for it to terminate in the destructor.
        // Also does a few things to separate the child process from the parent.
        // On POSIX, those extra things are forced. On Windows, they can be
        // Also by default prevents the IO from the subprocess from reaching the terminal of the current process. See `stream_stdin`/`stream_stdout`/`stream_stderr` below for details.
        //
        // In theory, on POSIX we could still wait using the PID, using `kill(pid, 0)`. But that seems unreliable, because the PID could be reused by another process. And this is not very useful in the first place.
        //
        // This prevents the mandatory wait for the process in the destructor. (Without this, the destructor is forced to wait on POSIX, otherwise we'd leak resources, look up so-called "zombie processes".
        //   And on Windows it doesn't seem to be the case, but we replicate the POSIX behavior for consistency.)
        //
        // Also on POSIX this has a special effect of ensuring that this child won't get the terminal of the current process if the current process dies before the child, so it couldn't be Ctrl+C'ed in that case.
        //
        // What this does on POSIX is called "double forking" of "daemonizing" the new process, see this for more details: https://stackoverflow.com/q/881388/2752075
        bool detach = false;

        #ifdef _WIN32
        // What to do with the console window? Defeaults to `inherit_or_new` if `detach == false` or to `none` if `detach == true`.
        std::optional<Console_Win> console_win;
        // Extra WinAPI flags from https://learn.microsoft.com/en-us/windows/win32/procthread/process-creation-flags#flags
        // Those just get OR-ed with `console_win` and with some more flags.
        // `CREATE_DEFAULT_ERROR_MODE` here prevents `GlobalSettings().disable_error_messageboxes_win` from affecting the subprocess. It sounds like a good idea to not override it for them.
        DWORD flags_win = CREATE_DEFAULT_ERROR_MODE;
        #endif

        // If specified, replaced the working directory. Otherwise it's inherited from the parent process.
        std::optional<MaybeOwningNativeString> working_directory;


        // What to do with with the streams?
        // The default behavior is to inherit them from the parent process (`inherit`), but this can change, see below.
        // Pass `{}` to make it null (`/dev/null` or a Windows equivalent).
        // Pass a string to open a file with that path and attach it.
        //   For output (stdout/stderr) you can also pass `OutputFileDesc` which stores a file path with some extra settings
        // Pass `InputStream` (stdout/stderr) or `OutputStream` (stdin) to attach a custom stream.
        //   Usually you don't do this directly, and instead pass it as a parameter to `MakePipe()` to fill it for you.
        //   While you could pass the result of `OpenInputFile()`/`OpenOutputFile()` as a stream too, that's less optimal than passing the path here as a string.
        // Pass `merge_output` (stdout/stderr only) to merge it into the other output stream (e.g. `stream_stderr = merge_output` merges stderr into stdout).
        // If `detach == true`, then this defaults to `{}` instead of `inherit`, just for sanity.
        //   On Windows, we're actually checking `console_win` rather than `detach`, and do this if it's `hidden` or `none`.
        //   But since the default value of `console_win` is controlled by `detach`, if you don't override `console_win`, then `detach` ends up controlling this on Windows too.

        InputStreamAttachment stream_stdin = use_default;
        OutputStreamAttachment stream_stdout = use_default;
        OutputStreamAttachment stream_stderr = use_default;


        // Which handles should the subprocess inherit.
        // On Windows, those are arbitrary `HANDLE`s. On POSIX, those are file descriptors.
        // The default behavior is to inherit nothing. Insert handles into the set to inherit them, or pass `all_handles` to inherit all of them (which is faster than filtering the handles,
        //   but also dangerous, see the comment of `all_handles` for details).
        // The IO redirects (`*_stream`s above) must not be listed here, we inherit them implicitly.
        // This list can only include handles that are inheritable (`bInheritHandle == true` on Windows, no `O_CLOEXEC` on POSIX). Non-inheritable handles are never inherited,
        //   and inheritable handles are inherited only if allowed by this parameter.
        InheritedHandles inherit_handles;
    };

    // The combined process parameters.
    // Normally you want to use this, but you can also create the individual parameter classes separately, if you want to reuse some of them between several processes.
    // This is move-only because of `MiscParams`.
    struct Params : MiscParams
    {
        Command command;
        Environment env;
    };

    // A baked form of `MiscParams`. This is move-only.
    class BakedMiscParams : public MaybeErrorMessage
    {
      public:
        [[nodiscard]] constexpr BakedMiscParams() {}

        // Not movable, because we statically allocate some buffers on Windows (see `State` below for details).
        // If you ever decide to make it movable, don't forget to also move the `MaybeErrorMessage` base.
        BakedMiscParams(const BakedMiscParams &) = delete;
        BakedMiscParams &operator=(const BakedMiscParams &) = delete;

        ~BakedMiscParams()
        {
            #ifdef _WIN32
            if (auto attrs = ResultingProcessAttributeList_Win())
                DeleteProcThreadAttributeList(attrs);
            #else
            if (state.spawn_fa_alive)
                posix_spawn_file_actions_destroy(&state.spawn_fa);
            #endif
        }


        using MaybeErrorMessage::MaybeErrorMessage;

        [[nodiscard]] BakedMiscParams(MiscParams &&params)
            : BakedMiscParams() // Call destructor on throw.
        {
            state.detach = params.detach;

            // Process flags.
            #ifdef _WIN32
            if (!params.console_win)
                params.console_win = state.detach ? Console_Win::none : Console_Win::inherit_or_new;

            state.process_flags = DWORD(*params.console_win) | params.flags_win;

            // Check for bad flags.
            // Just this for now, nothing else seems blatantly broken.
            if (state.process_flags & EXTENDED_STARTUPINFO_PRESENT)
            {
                error_string = "Not allowed to pass `EXTENDED_STARTUPINFO_PRESENT` manually. It is set automatically if needed.";
                return;
            }
            #endif

            // Resolve the defaulted stream redirects.
            #ifdef _WIN32
            if (state.process_flags & (CREATE_NO_WINDOW | DETACHED_PROCESS))
            #else
            if (state.detach)
            #endif
            {
                if (std::holds_alternative<TagDefault>(params.stream_stdin )) params.stream_stdin  = {};
                if (std::holds_alternative<TagDefault>(params.stream_stdout)) params.stream_stdout = {};
                if (std::holds_alternative<TagDefault>(params.stream_stderr)) params.stream_stderr = {};
            }
            else
            {
                if (std::holds_alternative<TagDefault>(params.stream_stdin )) params.stream_stdin  = inherit;
                if (std::holds_alternative<TagDefault>(params.stream_stdout)) params.stream_stdout = inherit;
                if (std::holds_alternative<TagDefault>(params.stream_stderr)) params.stream_stderr = inherit;
            }


            #ifndef _WIN32
            // Construct spawn file actions.
            // Returns true on error, then this constructor should exit too.
            // Constructs the `posix_spawn_file_actions_t` on the first call. Repeated calls do nothing.
            auto ConstructFileActionsIfNeeded = [&]() -> bool
            {
                if (state.spawn_fa_alive)
                    return false; // Already constructed.

                if (int error = posix_spawn_file_actions_init(&state.spawn_fa))
                {
                    // No useful messages for us to emit here, so just write the number.
                    // The manual doesn't mention this setting `errno`, so we use the return value instead. At least for `posix_spawn`, glibc sets the errno anyway, even though the manual doesn't say so, but for this function I can't check, because it never fails in glibc.
                    error_string = "`posix_spawn_file_actions_init()` failed: " + std::to_string(error);
                    return true;
                }
                state.spawn_fa_alive = true;
                return false;
            };
            #endif

            { // IO handles.
                // Complain if both `stdout` and `stderr` are set to `merge_output`.
                if (std::holds_alternative<TagMergeOutput>(params.stream_stdout) && std::holds_alternative<TagMergeOutput>(params.stream_stderr))
                {
                    error_string = "Both `stdout` and `stderr` are set to `merge_output`. At most one output stream can be in this mode.";
                    return;
                }

                // Complain if any if the inherited handles are invalid.
                if (auto opt = std::get_if<InheritedHandlesSet>(&params.inherit_handles))
                {
                    for (const auto &elem : *opt)
                    {
                        if (elem.HasError())
                        {
                            error_string = "One of the inherited handles is invalid: " + elem.ErrorMessage();
                            return;
                        }

                        if (!elem)
                        {
                            // Apparently this is particualrly important to check.
                            // `https://github.com/rprichard/win32-console-docs/blob/master/README.md#proc_thread_attribute_handle_list` says that passing a `NULL` handle makes the whole list look empty, interesting.
                            // Not sure what passing `INVALID_HANDLE_VALUE` would do, the docs say it's not allowed. Doesn't really matter.
                            error_string = "One of the inherited handles is null.";
                            return;
                        }
                    }
                }

                // Complain if the user tries to pass `GetStdinStream()`/`GetStdoutStream()`/`GetStderrStream()` as a redirect.
                // Since this requires WinAPI calls to check on Windows, it's only done in debug builds.
                // Note `&& *opt` in the condition. If the user passes null and `Get__Stream()` also returns null, that's not an error.
                assert([&]{auto opt = std::get_if<InputStream>(&params.stream_stdin); return !(opt && *opt && *opt == GetStdinStream());}());
                // For output streams we check both ways. The redirects can't refer to the same streams, and to the other output streams.
                assert([&]{
                    auto opt_out = std::get_if<OutputStream>(&params.stream_stdout);
                    auto opt_err = std::get_if<OutputStream>(&params.stream_stderr);
                    auto std_out = GetStdoutStream();
                    auto std_err = GetStderrStream();
                    return
                        !(opt_out && *opt_out && (*opt_out == std_out || *opt_out == std_err)) &&
                        !(opt_err && *opt_err && (*opt_err == std_out || *opt_err == std_err));
                }());

                #ifdef _WIN32

                // Stdin.
                if (std::visit(detail::Overload{
                    [&](InputStream &&elem)
                    {
                        if (elem.HasError())
                        {
                            error_string = "Bad `stdin`: " + elem.ErrorMessage();
                            return true;
                        }

                        // If the user passed null, open a handle to `\\.\NUL` instead. This is what SDL does.
                        // We could open it once and store it, but that's mildly suspicious and probably isn't worth it.
                        if (!elem)
                        {
                            state.stream_stdin = OpenInputFile(R"(\\.\NUL)", Inherit::as_stdio_stream);
                            if (state.stream_stdin.HasError())
                            {
                                error_string = "Failed to open a `\\\\.\\NUL` handle for `stdin`: " + state.stream_stdin.ErrorMessage();
                                return true;
                            }
                        }

                        state.stream_stdin = std::move(elem);
                        return false;
                    },
                    [&](TagDefault)
                    {
                        assert(false); // This should be unreachable, we replaced those above.
                        error_string = "Internal error: Default stream redirect didn't get resolved.";
                        return true;
                    },
                    [&](TagInherit)
                    {
                        InputStream stream = GetStdinStream();
                        if (stream.HasError())
                        {
                            error_string = "Failed to inherit `stdin`: " + stream.ErrorMessage();
                            return true;
                        }

                        // This handle can still be null, in that case we just pass that as is.
                        state.stream_stdin = std::move(stream);
                        return false;
                    },
                    [&](MaybeOwningNativeString &&elem)
                    {
                        state.stream_stdin = OpenInputFile(std::move(elem), Inherit::as_stdio_stream);
                        if (state.stream_stdin.HasError())
                        {
                            error_string = "Failed to open `stdin` file: " + state.stream_stdin.ErrorMessage();
                            return true;
                        }

                        return false;
                    },
                }, std::move(params.stream_stdin)))
                {
                    return;
                }

                auto HandleOutputStream = [&](bool is_stderr) -> bool
                {
                    OutputStream &target_field = is_stderr ? state.stream_stderr : state.stream_stdout;
                    const char *const stream_name = is_stderr ? "stderr" : "stdout";

                    return std::visit(detail::Overload{
                        [&](OutputStream &&elem)
                        {
                            if (elem.HasError())
                            {
                                error_string = std::string("Bad `") + stream_name + "`: " + elem.ErrorMessage();
                                return true;
                            }

                            // If the user passed null, open a handle to `\\.\NUL` instead. This is what SDL does.
                            // We could open it once and store it, but that's mildly suspicious and probably isn't worth it.
                            if (!elem)
                            {
                                // No particular reason to pass `no_append`, just to hopefully do less work.
                                target_field = OpenOutputFile(R"(\\.\NUL)", Inherit::as_stdio_stream, ExistingFile::keep, false, OutputFileFlags::no_append);
                                if (target_field.HasError())
                                {
                                    error_string = std::string("Failed to open a `\\\\.\\NUL` handle for `") + stream_name + "`: " + target_field.ErrorMessage();
                                    return true;
                                }
                            }

                            target_field = std::move(elem);
                            return false;
                        },
                        [&](TagDefault)
                        {
                            assert(false); // This should be unreachable, we replaced those above.
                            error_string = "Internal error: Default stream redirect didn't get resolved.";
                            return true;
                        },
                        [&](TagInherit)
                        {
                            OutputStream stream = is_stderr ? GetStderrStream() : GetStdoutStream();
                            if (stream.HasError())
                            {
                                error_string = std::string("Failed to inherit `") + stream_name + "`: " + stream.ErrorMessage();
                                return true;
                            }

                            // This handle can still be null, in that case we just pass that as is.
                            target_field = std::move(stream);
                            return false;
                        },
                        [&](TagMergeOutput)
                        {
                            // We could just pass the same handle to both streams, but Claude has a good point that the started program might close one of the two handles and don't expect the other one to get closed at the same time. Didn't test this though, but SDL does the same.
                            CloneStream(is_stderr ? state.stream_stdout : state.stream_stderr, target_field, Inherit::as_stdio_stream);
                            if (target_field.HasError())
                            {
                                error_string = "Failed to merge the output streams: " + target_field.ErrorMessage();
                                return true;
                            }

                            return false;
                        },
                        [&]<typename T>(T &&name_or_desc) requires std::is_same_v<T, MaybeOwningNativeString> || std::is_same_v<T, OutputFileDesc>
                        {
                            target_field = OpenOutputFile(name_or_desc, Inherit::as_stdio_stream);
                            if (target_field.HasError())
                            {
                                error_string = std::string("Failed to open `") + (is_stderr ? "stderr" : "stdout") + "` file: " + target_field.ErrorMessage();
                                return true;
                            }

                            return false;
                        },
                    }, std::move(is_stderr ? params.stream_stderr : params.stream_stdout));
                };

                if (std::holds_alternative<TagMergeOutput>(params.stream_stdout))
                {
                    // This specific case requires reverse stream initialization order, since we'll be duplicating the `stderr` handle into `stdout`.

                    if (HandleOutputStream(true))
                        return;
                    if (HandleOutputStream(false))
                        return;
                }
                else
                {
                    if (HandleOutputStream(false))
                        return;
                    if (HandleOutputStream(true))
                        return;
                }

                // Handle inherited handles.
                if (std::visit(detail::Overload{
                    [&](InheritedHandlesSet &input_handle_set)
                    {
                        // Prepare the handle set:

                        state.inherited_handle_set = std::move(input_handle_set);

                        std::size_t num_handles = state.inherited_handle_set.size() + bool(state.stream_stdin) + bool(state.stream_stdout) + bool(state.stream_stderr);

                        // Do we actually have any handles to inherit?
                        if (num_handles == 0)
                            return false;

                        // Allocate the array.
                        HANDLE *handle_arr = nullptr;
                        if (num_handles <= num_preallocated_inherited_handles)
                        {
                            handle_arr = state.inherited_handles_storage_array;
                        }
                        else
                        {
                            state.inherited_handles_storage_ptr = std::make_unique<HANDLE[]>(num_handles);
                            handle_arr = state.inherited_handles_storage_ptr.get();
                        }

                        // Fill the array.
                        std::size_t handle_arr_pos = 0;

                        if (state.stream_stdin)
                            handle_arr[handle_arr_pos++] = state.stream_stdin.Handle();
                        if (state.stream_stdout)
                            handle_arr[handle_arr_pos++] = state.stream_stdout.Handle();
                        if (state.stream_stderr)
                            handle_arr[handle_arr_pos++] = state.stream_stderr.Handle();

                        for (const auto &elem : state.inherited_handle_set)
                            handle_arr[handle_arr_pos++] = elem.Handle(); // We already checked `HasError()` for those earlier, and also tested them for being null.

                        assert(handle_arr_pos == num_handles);


                        // Make the attribute list:

                        // How many bytes do we need to allocate for the attribute list.
                        // This depends on the max number of attributes we're planning to store inside, which in our case is one (the list of inherited handles).
                        static const std::size_t attribute_list_byte_size = []{
                            std::size_t ret = 0;
                            // The docs say this always returns an error when querying the size, by design. So I'm not checking the return value.
                            InitializeProcThreadAttributeList(nullptr, attrs_capacity, 0, &ret);
                            assert(ret > 0);

                            // If the value is more than we expected, log it.
                            // Using `assert()` here to conditionally disable the logging. Not using `#ifndef NDEBUG` to make it easier to switch to a different assertion macro later if needed.
                            assert([&]{
                                if (ret > expected_attribute_list_byte_size)
                                {
                                    // Log this using our own IO, because why not. Ignore errors.
                                    if (OutputStream err = GetStderrStream())
                                    {
                                        std::string message =
                                            "`InitializeProcThreadAttributeList()` returned a larger value than expected on your machine (" + std::to_string(ret) + " vs " + std::to_string(expected_attribute_list_byte_size) + "). "
                                            "Please report this to `https://github.com/HolyBlackCat/process`, including the numbers. "
                                            "This is not a problem. Disable assertions to hide this message, or increase `expected_attribute_list_byte_size` in the library.\n";
                                        std::size_t pos = 0;
                                        while (err.WriteUnbuffered(message, pos) == IoResult::ok) {}
                                    }
                                }
                                return true;
                            }());

                            return ret;
                        }();
                        if (attribute_list_byte_size == 0)
                        {
                            error_string = "`InitializeProcThreadAttributeList()` failed when determining the needed capacity.";
                            return true;
                        }

                        // We can't call `ResultingProcessAttributeList_Win()` to initialize this, since `state.attribute_list_alive` is still false.
                        LPPROC_THREAD_ATTRIBUTE_LIST attr_list = nullptr;

                        // If on this system `attribute_list_byte_size` is higher than expected, heap-allocate the thing, and also assert.
                        if (attribute_list_byte_size > expected_attribute_list_byte_size)
                        {
                            state.attribute_list_storage_ptr = std::make_unique<unsigned char[]>(attribute_list_byte_size);
                            attr_list = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(state.attribute_list_storage_ptr.get());
                        }
                        else
                        {
                            // Use the embedded storage.
                            attr_list = reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(state.attribute_list_storage_array);
                        }

                        // I don't think this value is actually going to get modified, but it's easier to make a mutable copy than to do `const_cast` and then having to worry about it.
                        std::size_t attribute_list_byte_size_copy = attribute_list_byte_size;
                        if (!InitializeProcThreadAttributeList(attr_list, attrs_capacity, 0, &attribute_list_byte_size_copy))
                        {
                            error_string = "`InitializeProcThreadAttributeList()` failed: " + detail::WinApiErrorToString(GetLastError());
                            return true;
                        }
                        state.attribute_list_alive = true;


                        // Pass the array to the attribute list. That only stores a pointer to it, so we could fill it even after passing, doesn't matter.

                        if (!UpdateProcThreadAttribute(attr_list, 0, PROC_THREAD_ATTRIBUTE_HANDLE_LIST, handle_arr, num_handles * sizeof(HANDLE), nullptr, nullptr))
                        {
                            error_string = "`UpdateProcThreadAttribute()` failed when storing the inherited handle list: " + detail::WinApiErrorToString(GetLastError());
                            return true;
                        }

                        return false;
                    },
                    [&](TagAllHandles)
                    {
                        return false;
                    },
                }, params.inherit_handles))
                {
                    return;
                }

                #else

                // Returns true on error, then this constructor should exit too.
                // `target_handle` is the desired handle in the new process, one of `STD{IN,OUT,ERR}_FILENO`.
                // `source_handle` is the existing handle in the current process.
                auto AddDup2 = [&](int target_handle, int source_handle) -> bool
                {
                    if (ConstructFileActionsIfNeeded())
                        return true;

                    if (int error = posix_spawn_file_actions_adddup2(&state.spawn_fa, source_handle, target_handle))
                    {
                        // Not adding the stream name to the error message. This shouldn't normally fail, so it's not particularly important.
                        error_string = std::string("`posix_spawn_file_actions_adddup2()` failed: ") + std::strerror(error) + '.';
                        return true;
                    }

                    return false;
                };
                // Returns true on error, then this constructor should exit too.
                // `target_handle` is the desired handle in the new process, one of `STD{IN,OUT,ERR}_FILENO`.
                auto AddOpen = [&](int target_handle, const char *filename, int flags, mode_t new_file_permissions) -> bool
                {
                    if (ConstructFileActionsIfNeeded())
                        return true;

                    if (int error = posix_spawn_file_actions_addopen(&state.spawn_fa, target_handle, filename, flags, new_file_permissions))
                    {
                        // Not adding the stream name to the error message. This shouldn't normally fail, so it's not particularly important.
                        error_string = std::string("`posix_spawn_file_actions_adddup2()` failed: ") + std::strerror(error) + '.';
                        return true;
                    }

                    return false;
                };
                // Returns true on error, then this constructor should exit too.
                // `target_handle` is the handle we're closing.
                auto AddClose = [&](int target_handle) -> bool
                {
                    if (ConstructFileActionsIfNeeded())
                        return true;

                    if (int error = posix_spawn_file_actions_addclose(&state.spawn_fa, target_handle))
                    {
                        // Not adding the handle to the error message. This shouldn't normally fail, so it's not particularly important.
                        error_string = std::string("`posix_spawn_file_actions_addclose()` failed: ") + std::strerror(error) + '.';
                        return true;
                    }

                    return false;
                };

                // Stdin.
                if (std::visit(detail::Overload{
                    [&](InputStream &&elem)
                    {
                        // The order matters here. A null stream with a error inside should trigger the error message, instead of silently opening `/dev/null`.
                        if (elem.HasError())
                        {
                            error_string = "Bad `stdin`: " + elem.ErrorMessage();
                            return true;
                        }

                        if (!elem)
                            return AddOpen(STDIN_FILENO, "/dev/null", O_RDONLY, 0);

                        state.stream_stdin = std::move(elem);
                        return AddDup2(STDIN_FILENO, state.stream_stdin.Handle());
                    },
                    [&](TagDefault)
                    {
                        assert(false); // This should be unreachable, we replaced those above.
                        error_string = "Internal error: Default stream redirect didn't get resolved.";
                        return true;
                    },
                    [&](TagInherit)
                    {
                        return false;
                    },
                    [&](MaybeOwningNativeString &&elem)
                    {
                        return AddOpen(STDIN_FILENO, elem.GetPointer(), O_RDONLY, 0);
                    },
                }, std::move(params.stream_stdin)))
                {
                    return;
                }

                // Stdout and stderr.
                auto HandleOutputStream = [&](bool is_stderr) -> bool
                {
                    const int target_handle = is_stderr ? STDERR_FILENO : STDOUT_FILENO;

                    return std::visit(detail::Overload{
                        [&](OutputStream &&elem)
                        {
                            // The order matters here. A null stream with a error inside should trigger the error message, instead of silently opening `/dev/null`.
                            if (elem.HasError())
                            {
                                error_string = (is_stderr ? "Bad `stderr`: " : "Bad `stdout`: ") + elem.ErrorMessage();
                                return true;
                            }

                            if (!elem && !elem.HasError())
                                return AddOpen(target_handle, "/dev/null", O_WRONLY, 0);

                            auto &target_field = (is_stderr ? state.stream_stderr : state.stream_stdout);
                            target_field = std::move(elem);

                            return AddDup2(target_handle, target_field.Handle());
                        },
                        [&](TagDefault)
                        {
                            assert(false); // This should be unreachable, we replaced those above.
                            error_string = "Internal error: Default stream redirect didn't get resolved.";
                            return true;
                        },
                        [&](TagInherit)
                        {
                            return false;
                        },
                        [&](TagMergeOutput)
                        {
                            return AddDup2(target_handle, is_stderr ? STDOUT_FILENO : STDERR_FILENO);
                        },
                        [&](MaybeOwningNativeString &&elem)
                        {
                            OutputFileDesc desc;
                            return AddOpen(target_handle, elem.GetPointer(), desc.ToOpenFlags_Posix(), desc.ToOpenPermissions_Posix());
                        },
                        [&](OutputFileDesc &&desc)
                        {
                            return AddOpen(target_handle, desc.filename.GetPointer(), desc.ToOpenFlags_Posix(), desc.ToOpenPermissions_Posix());
                        },
                    }, std::move(is_stderr ? params.stream_stderr : params.stream_stdout));
                };

                if (std::holds_alternative<TagMergeOutput>(params.stream_stdout))
                {
                    // This specific case requires reverse stream initialization order. Otherwise `stdout` gets redirect to the old value of `stderr`, not the new one.

                    if (HandleOutputStream(true))
                        return;
                    if (HandleOutputStream(false))
                        return;
                }
                else
                {
                    if (HandleOutputStream(false))
                        return;
                    if (HandleOutputStream(true))
                        return;
                }


                // Handle inherited handles.
                // Do this after the standard streams, otherwise we could close a handle that we want to `dup2()` into one.
                if (std::visit(detail::Overload{
                    [&](InheritedHandlesSet &input_handle_set)
                    {
                        state.inherited_handle_set = std::move(input_handle_set);

                        // How should we close the unwanted handles? Hmm.

                        // Option 1: `posix_spawn_file_actions_addclosefrom_np()`.
                        // We can only use this if we inherit nothing (not counting IO redirects).
                        // Interestingly, in the current version of glibc it seems to use a plain loop instead of `/proc/self/fd`. Oh well.
                        #if EM_PROC_HAVE_POSIX_SPAWN_FILE_ACTIONS_ADDCLOSEFROM_NP
                        if (state.inherited_handle_set.empty())
                        {
                            ConstructFileActionsIfNeeded();
                            if (int error = posix_spawn_file_actions_addclosefrom_np(&state.spawn_fa, 3)) // 0,1,2 are the standard streams, and this closes anything greater or equal to the second argument.
                            {
                                error_string = std::string("`posix_spawn_file_actions_addclosefrom_np()` failed: ") + std::strerror(error) + '.';
                                return true;
                            }

                            return false; // This is enough, don't need to fall back to other approaches.
                        }
                        #endif

                        // Like `AddClose()`, but doesn't close handles listed in `state.inherited_handle_set`, or handles of the standard IO streams.
                        // Also does nothing if the handle has `O_CLOEXEC` already enabled (so will be closed automatically).
                        // If `maybe_invalid_fd == true`, then silently ignore the error if `target_handle` is a non-existent handle. We need this when looping over all possible handles.
                        auto AddCloseIfNeeded = [&](int target_handle, bool maybe_invalid_fd) -> bool
                        {
                            if (target_handle < 3) // 0,1,2 are standard streams.
                                return false; // Skip.

                            if (state.inherited_handle_set.contains({non_owning, target_handle}))
                                return false; // Included in the set, skip.

                            int flags = fcntl(target_handle, F_GETFD);
                            if (flags == -1)
                            {
                                int errno_copy = errno;
                                if (!(maybe_invalid_fd && errno_copy == EBADF)) // Interestingly, the correct error code is `EBADF`. `EBADFD` is something else.
                                {
                                    error_string = std::string("`fcntl(F_GETFD)` failed: ") + std::strerror(errno_copy) + '.';
                                    return true;
                                }
                            }

                            if (flags & FD_CLOEXEC)
                                return false; // Don't need to close this one.

                            return AddClose(target_handle);
                        };

                        // Option 2: `/proc/self/fd`.
                        #if EM_PROC_HAVE_PROC_SELF_FD
                        {
                            struct DirGuard
                            {
                                BakedMiscParams &self;
                                DIR *dir = nullptr;

                                DirGuard(BakedMiscParams &self)
                                    : self(self)
                                {
                                    dir = opendir("/proc/self/fd");

                                    // Just ignore any errors here. Fall back to another approach.

                                    // But assert if the error is something unusual.
                                    assert(dir || errno == ENOENT);
                                }

                                void Close(bool graceful)
                                {
                                    if (dir)
                                    {
                                        if (closedir(dir) < 0 && graceful)
                                            self.error_string = std::string("`closedir()` failed: ") + std::strerror(errno) + '.';

                                        // Must reset this to null, since we're doing this twice.
                                        dir = nullptr;
                                    }
                                }

                                ~DirGuard()
                                {
                                    Close(false);
                                }
                            };
                            DirGuard dir{*this};
                            // Don't need to check `HasError()` after creating `dir`, it doesn't write any errors.

                            if (dir.dir)
                            {
                                while (true)
                                {
                                    errno = 0; // Must explicitly zero `errno` to distinguish errors from running out of files.

                                    dirent *entry = readdir(dir.dir);
                                    if (!entry)
                                    {
                                        int errno_copy = errno;
                                        if (errno_copy == 0)
                                            break; // No more files in the directory.

                                        // Failed to access the next entry...
                                        error_string = std::string("`readdir(\"/proc/self/fd\")` failed: ") + std::strerror(errno_copy) + '.';
                                        return true;
                                    }

                                    if (entry->d_type == DT_DIR)
                                        continue; // Probably `.` or `..`, ignore.

                                    // Parse the number.
                                    int fd = 0;
                                    for (const char *cur = entry->d_name; *cur; cur++)
                                    {
                                        char ch = *cur;
                                        if (ch < '0' || ch > '9')
                                        {
                                            // Non-digit in name, hmm.
                                            error_string = std::string("Strage filename `") + entry->d_name + "` found in `/proc/self/fd`.";
                                            return true;
                                        }

                                        fd = fd * 10 + (ch - '0');
                                    }

                                    // Add an action to close this FD.
                                    if (AddCloseIfNeeded(fd, false))
                                        return true; // Failed to add the action.
                                }

                                // Gracefully close the directory:
                                dir.Close(true);
                                if (HasError())
                                    return true; // Failed to close directory.

                                return false; // This is enough, don't need to fall back to other approaches.
                            }
                        }
                        #endif

                        { // Option 3: Loop over the descriptors.
                            long max_num_fds = sysconf(_SC_OPEN_MAX); // I wonder why this returns `long`.
                            if (max_num_fds < 0)
                            {
                                error_string = std::string("`sysconf(_SC_OPEN_MAX)` failed: ") + std::strerror(errno) + '.';
                                return true;
                            }

                            // 0,1,2 are the standard streams. Custom ones start from 3.
                            for (int fd = 3; fd < int(max_num_fds); fd++)
                            {
                                if (AddCloseIfNeeded(fd, true))
                                    return true;
                            }
                        }

                        return false;
                    },
                    [&](TagAllHandles)
                    {
                        return false;
                    },
                }, params.inherit_handles))
                {
                    return;
                }
                #endif
            }

            // Working directory.
            #ifdef _WIN32
            state.working_directory = std::move(params.working_directory);
            #else
            // `_np` suffix means "non-portable" and marks experimental functions.
            // Modern glibc has a version of it without the suffix, and so does MacOS. MacOS marks the `_np` version as deprecated.
            // Android NDK doesn't have a non-`_np` version though (at v29, which is what I'm looking at).
            // So I'm using the `_np` version just in case.
            if (params.working_directory)
            {
                ConstructFileActionsIfNeeded();
                if (int error = posix_spawn_file_actions_addchdir_np(&state.spawn_fa, params.working_directory->GetPointer()))
                {
                    error_string = "`posix_spawn_file_actions_addchdir()` failed: " + std::to_string(error);
                }
            }
            #endif


            // Lastly, reset the consumed input params, just in case.
            params = {};
        }


        [[nodiscard]] bool ShouldDetach() const
        {
            return state.detach;
        }

        #ifdef _WIN32
        [[nodiscard]] DWORD ResultingProcessFlags_Win() const
        {
            return state.process_flags;
        }

        [[nodiscard]] const std::optional<MaybeOwningNativeString> &ResultingWorkingDir_Win() const
        {
            return state.working_directory;
        }

        // The attribute list for the process, or null if none.
        [[nodiscard]] LPPROC_THREAD_ATTRIBUTE_LIST ResultingProcessAttributeList_Win()
        {
            if (state.attribute_list_alive)
                return reinterpret_cast<LPPROC_THREAD_ATTRIBUTE_LIST>(state.attribute_list_storage_ptr ? state.attribute_list_storage_ptr.get() : state.attribute_list_storage_array);
            else
                return nullptr;
        }

        [[nodiscard]] BasicIoStream::handle_t ResultingStdinHandle_Win() const
        {
            // Those streams being `NULL` may sometimes cause the child to allocate its own console (if Claude is to be trusted).
            // It shouldn't happen often, though, as when the user requests a null stream, we pass an opened handle to `\\.\NUL` instead. An actual `NULL` would only happen if we try to inherit the parent stream and it's null.
            return state.stream_stdin.Handle();
        }
        [[nodiscard]] BasicIoStream::handle_t ResultingStdoutHandle_Win() const
        {
            return state.stream_stdout.Handle();
        }
        [[nodiscard]] BasicIoStream::handle_t ResultingStderrHandle_Win() const
        {
            return state.stream_stderr.Handle();
        }
        #else
        [[nodiscard]] const posix_spawn_file_actions_t *ResultingFileActions_Posix() const
        {
            // `spawn_fa_alive == false` is not an error here. It can mean that we didn't need any custom file actions.
            return state.spawn_fa_alive ? &state.spawn_fa : nullptr;
        }
        #endif

      private:
        #ifdef _WIN32
        // How many attributes should the attribute list support. Currently only one, the list of handles.
        static constexpr DWORD attrs_capacity = 1;

        // The size that I observed `InitializeProcThreadAttributeList()` to report, for the current `attrs_capacity`.
        // We use this to avoid heap allocations. If this happens to be wrong, we assert and fall back to a heap allocation.
        static constexpr std::size_t expected_attribute_list_byte_size = 48;

        // How many handles we'll typically inherit, so we can allocate a heap buffer for those. Typically those are `stdin`/`stdout`/`stderr`.
        // Unlike `expected_attribute_list_byte_size`, which is expected to always be correct, it's fine for this one to be too small depending on the provided params.
        static constexpr std::size_t num_preallocated_inherited_handles = 3;
        #endif

        struct State
        {
            bool detach = false;

            #ifdef _WIN32
            std::optional<MaybeOwningNativeString> working_directory;

            // Those two are storage for `AttributeList()`. Use that, don't read them directly.
            unsigned char attribute_list_storage_array[expected_attribute_list_byte_size]{};
            std::unique_ptr<unsigned char[]> attribute_list_storage_ptr;
            bool attribute_list_alive = false;

            // Those two are for the list of inherited handles, stored inside of `AttributeList()`.
            // The first one right there is why `BakedMiscParams` is not movable. A pointer to this is baked into `AttributeList()` (unless we need a larger array, in which case it gets heap-allocated in `inherited_handles_storage_ptr`).
            HANDLE inherited_handles_storage_array[num_preallocated_inherited_handles]{};
            std::unique_ptr<HANDLE[]> inherited_handles_storage_ptr;

            // Flags to be passed to `CreateProcessW()`.
            DWORD process_flags = 0;

            #else
            bool spawn_fa_alive = false;
            posix_spawn_file_actions_t spawn_fa{};
            #endif

            // Those keep IO redirect handles alive until the process starts.
            // On POSIX, the handle values are baked into `spawn_fa`, so we don't need to read them from here.
            // On Windows, we read them from here (and they are also included in the list of inherited handles in the attribute list).
            InputStream stream_stdin;
            OutputStream stream_stdout;
            OutputStream stream_stderr;

            // This is used to keep extra inherited handles alive.
            InheritedHandlesSet inherited_handle_set;
        };
        State state;
    };

    // How to terminate a process?
    // Typical values are `soft`, `hard`, and `escalate`, but see below for more details.
    // `soft` and `hard` are instantaneous, while `escalate` may sleep for some time between trying different methods (escalates from `soft` to `hard`).
    // On POSIX, you can pass your own signal number by casting it to this type.
    // On Windows, this is a bitmask of different termination approaches to try, and the first one that works is used.
    // On Windows, soft termination is complicated and requires trying different approaches, even without `escalate`. But without `escalate`,
    //   we stop at the first approach that didn't outright fail, without checking if the process actually respected it or not.
    enum class Terminate : std::uint64_t
    {
        #ifdef _WIN32
        // Close all windows of the process by sending the `WM_CLOSE` event to them.
        bit_close_windows_win = std::uint64_t(1) << 32,

        // Stop the event loop of the process by sending `WM_QUIT` to it (on the main thread, it better not use a different thread).
        // Many apps silently ignore this event.
        // You can suggest the exit code for the app, use the lowest 32 bits for it. Not all apps respect the provided code.
        // This is still a graceful shutdown, the app can do whatever cleanup it needs.
        // This is stronger than `bit_close_windows_win`, e.g. it probably shouldn't display the "do you want to save the file" modal windows, but I guess this depends on the app?
        // Since many apps silently ignore this event, it isn't a part of `soft`. It's a part of `escalate` though, since it can check if it worked or not.
        bit_quit_event_loop_win = std::uint64_t(1) << 33,

        // Send the Ctrl+Break event.
        // This crashes the app by default, but it can provide a custom handler, so this is still relatively graceful.
        // This only works under specific circumstances. Both the current process and the subprocess must be attached to the same console,
        //   and the subprocess must be created with `MiscParams::console_win = new_group`.
        bit_ctrl_break_win = std::uint64_t(1) << 34,

        // Force terminates the app, like `SIGKILL`.
        // You can specify the exit code for the app, use the lowest 32 bits for it.
        bit_terminate_win = std::uint64_t(1) << 35,

        // The exit code for `bit_terminate_win` and `bit_quit_event_loop_win`.
        // Those are the lowest 32 bits.
        mask_exit_code_win = (std::uint64_t(1) << 32) - 1,

        // The default exit code that we use for some of the termination modes.
        default_exit_code_win = 0xffffffff,

        // If specified, then we don't stop on the first termination mode that looked like it succeeded.
        // Instead we check for some time if the process has actually terminated, and if not, fall back to the next mode.
        bit_escalate = std::uint64_t(1) << 36,

        hard = bit_terminate_win | default_exit_code_win,

        soft =
            bit_close_windows_win |
            bit_ctrl_break_win |
            hard, // Not 100% sure about falling back to a hard termination, but it's probably better than not sending anything.
            // `bit_quit_event_loop_win` is excluded from this, since many apps don't allow it.

        escalate =
            soft | hard | bit_escalate |
            // We can include this here. It's an unreliable method, but with the `bit_escalate` checks it's ok.
            bit_quit_event_loop_win | default_exit_code_win,

        #else

        // If any bit in this mask is set, we send this signal.
        mask_signal_posix = (std::uint64_t(1) << 32) - 1,

        // This is an alternative to storing `SIGKILL`.
        // Only makes sense to specify both this and another signal if `bit_escalate` is also specified. Otherwise we'll just send that other signal and stop.
        bit_sigkill_posix = std::uint64_t(1) << 32,

        // If specified, we send the custom signal first (`mask_signal_posix`), then check if the process has terminated after some time, and if it doesn't, send SIGKILL if `bit_sigkill_posix` if specified.
        bit_escalate = std::uint64_t(1) << 33,

        soft = SIGINT,
        hard = bit_sigkill_posix,
        escalate = soft | hard | bit_escalate,
        #endif
    };
    DETAIL_EM_PROC_FLAG_ENUM(Terminate)

    // A single subprocess.
    // For this class specifically, `HasError() == true` should normally imply that it doesn't own a process instance.
    class Process : public MaybeErrorMessage
    {
      public:
        [[nodiscard]] constexpr Process() {}

        using MaybeErrorMessage::MaybeErrorMessage;

        // The high-level constructor taking the parameters struct. The params aren't copyable.
        // If `out_proc_stream` is specified, it receives a token that you can give to `AsyncManager` to get notified when the process exits. If
        //   the process fails to start, `*out_proc_stream` receives an error string instead. Either way, the existing contents are lost.
        // But even if the process starts successfully, `*out_proc_stream` can still fail to get created and can hold an error.
        [[nodiscard]] Process(Params &&params, AsyncProcessStream *out_proc_stream = nullptr)
            : Process(std::move(params.command), params.env, std::move(static_cast<MiscParams &>(params)), out_proc_stream)
        {}

        // The low-level constructors from separate parameter classes.
        // This has two variants: taking `const Command &` and `Command &&`. On Windows, the command is consumed by starting the process,
        //   so there if you don't move it, it has to be copied. (Copying the whole `Command` is not entirely optimal,
        //   since the executable name is not consumed but we copy it anyway, but I don't see a good solution to this. Who cares anyway.)
        // Each of those has a version that can output `AsyncProcessStream`, and one that can't. The ones that can have to take
        //   unbaked `MiscParams`, since on some platforms `AsyncProcessStream` is implemented as a dummy pipe that we have to insert into
        //   `MiscParams::inherit_handles` before it's baked.

        [[nodiscard]] Process(const Command  &command, const Environment &env, const BakedMiscParams &misc) {Init(Command(command), env, misc);}
        [[nodiscard]] Process(      Command &&command, const Environment &env, const BakedMiscParams &misc) {Init(std::move(command), env, misc);}

        #ifdef _WIN32
        [[nodiscard]] Process(const Command &command, const Environment &env, MiscParams &&misc, AsyncProcessStream *out_proc_stream = nullptr)
            : Process(Command(command), env, std::move(misc), out_proc_stream)
        {}

        [[nodiscard]] Process(Command &&command, const Environment &env, MiscParams &&misc, AsyncProcessStream *out_proc_stream = nullptr)
        #else
        // This overload on POSIX is kinda unnecessary (and the one without the stream parameter above too).
        // Adding it just in case, for consistency with Windows.
        [[nodiscard]] Process(Command &&command, const Environment &env, MiscParams &&misc, AsyncProcessStream *out_proc_stream = nullptr)
            : Process(command, env, std::move(misc), out_proc_stream)
        {}

        [[nodiscard]] Process(const Command &command, const Environment &env, MiscParams &&misc, AsyncProcessStream *out_proc_stream = nullptr)
        #endif
        {
            // Create the dummy pipe if needed.

            // This is outside of the `if` in case `misc.inherit_handles == all_handles`.
            // Then we don't move the contents into `inherit_handles`, and this has to stay alive until the process starts.
            OutputStream child_pipe;
            if (out_proc_stream)
            {
                *out_proc_stream = {};

                AsyncInputStream our_pipe;
                if (!MakePipe(child_pipe, our_pipe, Inherit::always, Inherit::no))
                {
                    error_string = "Failed to create a helper pipe to track the process state: " + child_pipe.ErrorMessage();
                    return;
                }

                out_proc_stream->BasicAsyncIoStream::operator=(std::move(our_pipe));

                // If we're inheriting individual handles (as opposed to all), inherit the dummy pipe.
                // If not, it'll get inherited as a part of all handles. That's why `child_pipe` is outside of scope of this `if`.
                if (auto opt = std::get_if<InheritedHandlesSet>(&misc.inherit_handles))
                    opt->insert(std::move(child_pipe));
            }

            // Start the process.
            // Moving the `command` here is a no-op on POSIX, where it's a `const Command &` here.
            Init(std::move(command), env, std::move(misc));

            // If the process failed to start, also store the resulting error in the dummy pipe.
            if (out_proc_stream && HasError())
                *out_proc_stream = {error_message, "Process failed to start: " + ErrorMessage()};
        }

        // This is move-only.
        [[nodiscard]] Process(Process &&other) noexcept
            : MaybeErrorMessage(std::move(other)),
            state(std::move(other.state))
        {
            other.state = {};
        }

        Process &operator=(Process other) noexcept
        {
            std::swap(static_cast<MaybeErrorMessage &>(*this), static_cast<MaybeErrorMessage &>(other));
            std::swap(state, other.state);
            return *this;
        }

        // The default behavior is to wait for the process (if `IsDetached() == false`).
        // We have to wait to clean up the process, otherwise it remains as a "zombie", because we never consumed its exit status.
        ~Process()
        {
            // Not checking `HasError()`, it shouldn't stop us from calling `waitpid()` to clean up the process.

            // We can either check `operator bool` or `OwnsProcess()` here (the latter being more strict). At least one of them is needed,
            //   because `CheckOrWait()` asserts on that. But it does nothing if `bool(*this) == true && !OwnsProcess()` anyway, so it doesn't matter which one we check.

            if (OwnsProcess())
            {
                Terminate(Terminate::escalate);
                CheckOrWait(true);
            }
        }

        // Returns true if this instance represents a successfully started process.
        [[nodiscard]] explicit operator bool() const {return state.pid != 0;}

        // If this instance is null, writes a error message nothing this fact in `ErrorMessage()` and returns true.
        // If not null, returns false.
        // Mainly for internal use.
        [[nodiscard]] bool StoreErrorIfNull()
        {
            if (!*this)
            {
                // Don't clobber the existing error, if any.
                if (!HasError())
                    error_string = "This process object is null.";

                // Set the exit reason to "error" too, also without clobbering.
                if (!state.exit_reason)
                    state.exit_reason = Proc::ExitReason(Proc::ExitReason::Error{});

                return true;
            }
            return false;
        }

        // This is zero for null processes.
        [[nodiscard]] Proc::Pid Pid() const {return state.pid;}

        #ifdef _WIN32
        // This is zero for null processes.
        [[nodiscard]] DWORD MainThreadId_Win() const {return state.main_thread_id;}
        // All flags passed to `CreateProcessW()` when creating this subprocess.
        [[nodiscard]] DWORD ProcessFlags_Win() const {return state.create_process_flags;}
        #endif

        // Returns true if this instance owns a process handle. This is a subset of `operator bool`.
        // This is only true for non-background processes, which we didn't observe to exit yet. This means the destructor will have to do something to clean up the process handle/pid that we own.
        [[nodiscard]] bool OwnsProcess() const
        {
            #ifdef _WIN32
            return state.process_handle != INVALID_HANDLE_VALUE;
            #else
            return state.owns_pid;
            #endif
        }

        // Returns true if this is a detached process. See `MiscParams::detach` for more details.
        [[nodiscard]] bool IsDetached() const
        {
            return state.exit_reason && std::holds_alternative<Proc::ExitReason::Detached>(state.exit_reason->var);
        }

        // Update the process state, call `ExitReason()` to get the new state.
        // If this errors, the process is destroyed, the exit reason is set to `Error`, and `HasError()` becomes true,
        //   and you can call `ErrorMessage()` for an error message.
        void UpdateState()
        {
            CheckOrWait(false);
        }

        // Wait until the process exits.
        // Returns `ExitReason().value()` for convenience.
        // On failure, does the same thing as `UpdateState()`.
        // Note! This can deadlock if you have pipes open to this process, because you need to be manually poking those pipes.
        const Proc::ExitReason &WaitUntilExit()
        {
            CheckOrWait(true);
            assert(ExitReason());
            return ExitReason().value();
        }

        // Returns the exit reason of the process, or false if it's not known to be exited yet.
        // This is only updated by `UpdateState()` or `WaitUntilExit()`.
        [[nodiscard]] const std::optional<Proc::ExitReason> &ExitReason() const
        {
            return state.exit_reason;
        }

        // Tries to terminate the process. May or may not succeed.
        // Doesn't set the error state on the process on failure, instead returns the error message (see below).
        // The common arguments are `soft`, `hard`, and `escalate`. See `em::Proc::Terminate` enum for more details.
        // `soft` and `hard` don't block. `escalate` may block between trying different termination methods until it finds one that works.
        // Returns null if we think the request was sent successfully.
        //   On `soft`, it doesn't guarantee that the process will terminate.
        //   On `hard` and `escalate`, it should terminate soon.
        // Either way, it's your job to call `UpdateState()` or `WaitUntilExit()` after, if you want to check `ExitReason()`.
        // Returns empty string if the request failed gracefully (e.g. on Windows when trying to close windows of a program that has none).
        // Returns a non-empty string on error. Some errors are lost, since I'd rather try more different termination methods than stop to report it.
        // Doesn't update `ExitReason()`/etc, you must call `UpdateState()` or `WaitUntilExit()` yourself (use the latter only after `hard` termination requests or risk deadlocking).
        //   If `Terminate::bit_terminate` is specified, it may sometimes call `UpdateState(), but you can't rely on it.
        std::optional<std::string> Terminate(Proc::Terminate mode)
        {
            // First the various termination method lambdas, so they can't touch `ret` by accident.
            #ifdef _WIN32

            // Post `WM_CLOSE` to all windows owned by this process.
            auto CloseWindows = [&]() -> std::optional<std::string>
            {
                struct VisitState
                {
                    DWORD expected_pid = 0;
                    bool found_matching_windows = false;
                };
                auto VisitWindow = [](HWND window, LPARAM userdata) -> BOOL
                {
                    // Claude also suggests checking `IsWindowVisible(window) && GetWindow(window, GW_OWNER)`, but I'm not sure how necessary that is.
                    VisitState &state = *reinterpret_cast<VisitState *>(userdata);
                    DWORD window_pid = 0;
                    if (GetWindowThreadProcessId(window, &window_pid) && window_pid == state.expected_pid)
                    {
                        if (PostMessageW(window, WM_CLOSE, 0, 0))
                        {
                            // Don't break from the loop (by returning `FALSE`), we want to visit all windows.
                            state.found_matching_windows = true;
                        }
                    }

                    return TRUE; // WinAPI stops the loop on false.
                };
                VisitState visit_state{.expected_pid = Pid()};
                if (!EnumWindows(VisitWindow, reinterpret_cast<LPARAM>(&visit_state)))
                    return "`EnumWindows()` failed: " + detail::WinApiErrorToString(GetLastError());
                if (!visit_state.found_matching_windows)
                    return ""; // Soft error.

                return {};
            };

            auto QuitEventLoop = [&]() -> std::optional<std::string>
            {
                if (!PostThreadMessageW(MainThreadId_Win(), WM_QUIT, /*exit code:*/WPARAM(mode), 0))
                {
                    auto error = GetLastError();
                    if (
                        // This thread doesn't have a message loop.
                        error == ERROR_INVALID_THREAD_ID ||
                        // Appparently this means that the event queue is full? Hmm.
                        error == ERROR_NOT_ENOUGH_QUOTA ||
                        // Claude suggested this. Makes sense to me for this to be a soft error.
                        error == ERROR_ACCESS_DENIED
                    )
                    {
                        return "";
                    }

                    // Otherwise a hard error.
                    return "`PostThreadMessageW()` failed: " + detail::WinApiErrorToString(error);
                }

                return {};
            };

            auto SendCtrlBreak = [&]() -> std::optional<std::string>
            {
                // In many cases `GenerateConsoleCtrlEvent()` returns true despite failing to terminate the process (e.g. when the child and the parent are not attached to the same console).
                // And when `console_win == inherit_or_new`, it'll even terminate your own (parent) process instead of the child, lmao.
                // So before calling it, we have to do some safety checks.

                // I'm not bothering to check `GetConsoleWindow()`, since that's the one thing that `GenerateConsoleCtrlEvent()` itself seems to check.
                // Even if it didn't, it should be covered by checking that the child PID is attached to the same console,
                //   that we do below (which is racy, but if it's not, we just waste the termination attempt, nothing bad happens).

                // Check that the process was created with the right flags.
                if (auto f = ProcessFlags_Win();
                    // Must have `new_group`.
                    !(f & DWORD(Console_Win::new_group)) ||
                    // Must not have any other flags.
                    // Out of those, `always_new` is specifically documented to cause `new_group` to be ignored, and others probably have similar effect.
                    // We must be attached to the same console for it to work, and all those flags prevent that.
                    f & (DWORD(Console_Win::always_new) | DWORD(Console_Win::hidden) | DWORD(Console_Win::none))
                )
                {
                    return ""; // Soft error.
                }

                { // Also check that we're on the same console.
                    // Need to list the PIDs on the same console.
                    // First, try a stack array and hope it's large enough. Otherwise fall back to allocating the array on the heap.

                    // How large should the stack array be.
                    static constexpr std::size_t num_preallocated_pids = 64;

                    EM_PROC_INDETERMINATE DWORD stack_storage[num_preallocated_pids];
                    DWORD *storage_ptr = stack_storage;
                    std::size_t cur_capacity = num_preallocated_pids;
                    std::size_t cur_size = 0;

                    std::vector<DWORD> heap_storage;

                    // Get the PIDs.
                    while (true)
                    {
                        cur_size = GetConsoleProcessList(storage_ptr, DWORD(cur_capacity));
                        if (cur_size == 0)
                            return "`GetConsoleProcessList()` failed: " + detail::WinApiErrorToString(GetLastError());
                        if (cur_size <= cur_capacity)
                            break; // Finally our storage is large enough.

                        // Need more capacity.

                        heap_storage.resize(0); // Don't want to be copying the contents.
                        heap_storage.resize(cur_size + 64); // Allocate a bit more, just in case.
                        cur_capacity = heap_storage.capacity();
                        heap_storage.resize(cur_capacity); // Shrug.
                        storage_ptr = heap_storage.data();
                    }

                    // Check the PIDs.
                    bool found = false;
                    for (std::size_t i = 0; i < cur_size; i++)
                    {
                        if (storage_ptr[i] == state.pid)
                        {
                            found = true;
                            break;
                        }
                    }

                    if (!found)
                        return ""; // The child isn't on this console.
                }

                // Finally, send the event.
                if (!GenerateConsoleCtrlEvent(CTRL_BREAK_EVENT, Pid()))
                {
                    auto error = GetLastError();
                    if (error == ERROR_INVALID_HANDLE)
                        return ""; // I think this happens if the the current (parent) process doesn't have a console.
                    return "`GenerateConsoleCtrlEvent(CTRL_BREAK_EVENT)` failed: " + detail::WinApiErrorToString(error);
                }
                return {};
            };

            auto TerminateProc = [&]() -> std::optional<std::string>
            {
                if (!TerminateProcess(state.process_handle, /*exit code:*/DWORD(mode)))
                    return "`TerminateProcess()` failed: " + detail::WinApiErrorToString(GetLastError());
                return {};
            };

            #else

            auto SendCustomSignal = [&]() -> std::optional<std::string>
            {
                // `& mask` here is currently a no-op. Just looks cleaner.
                if (kill(Pid(), int(mode & Terminate::mask_signal_posix)) < 0)
                    return std::string("`kill()` failed: ") + std::strerror(errno) + '.';

                return {};
            };

            auto SendSigkill = [&]() -> std::optional<std::string>
            {
                if (kill(Pid(), SIGKILL) < 0)
                    return std::string("`kill(SIGKILL)` failed: ") + std::strerror(errno) + '.';

                return {};
            };

            #endif


            // The default return value if no termination mode is specified is an empty string.
            std::optional<std::string> ret = "";

            if (!*this)
                return ret; // Soft error.

            if (IsDetached())
            {
                ret = "Can't terminate a detached process.";
                return ret;
            }

            if (!OwnsProcess())
                return ret; // Probably already known to be exited. Soft error.

            assert(!HasError()); // Would be weird for an errored process to be non-null.

            bool need_escalation_check = false;

            // If any bits in `mode` match `mask`, runs `step_lambda` (which is `() -> std::optional<std::string>`).
            // Has special treatment for `bit_escalate`.
            auto TryMethod = [&](Proc::Terminate mask, auto &&step_lambda)
            {
                // Should we run this step?
                if (!bool(mode & mask))
                    return;

                // If another step already ran (and we're in escalation mode), see if it actually worked.
                if (need_escalation_check)
                {
                    need_escalation_check = false;

                    assert(!ret);

                    int wait_ms = 2; // First wait duration. There's a factor to increase it below.
                    int total_wait_ms = 0;
                    static constexpr int max_wait_ms = 1000; // Max combined wait duration.

                    // Sleep for increasing power of two durations, until the combined time hits 1 second.
                    // Check if the process has terminated between each sleep.
                    // The first check is after a sleep. Probably won't terminate immediately anyway.
                    while (true)
                    {
                        bool duration_passed = false;

                        // Note `>=` here, this is to correctly set `duration_passed = true`.
                        if (int remaining_ms = max_wait_ms - total_wait_ms; wait_ms >= remaining_ms)
                        {
                            duration_passed = true;
                            wait_ms = remaining_ms;
                        }

                        std::this_thread::sleep_for(std::chrono::milliseconds(wait_ms));

                        // Did the process terminate by now?
                        UpdateState();
                        if (HasError())
                        {
                            // It's unlikely that this is from before `UpdateState()`, since errored processes normally should be null, so would be rejected earlier.
                            ret = ErrorMessage();
                            return;
                        }

                        if (ExitReason())
                            return; // Terminated successfully.

                        if (duration_passed)
                        {
                            // Not terminated yet, need to run this termination method.
                            ret = "";
                            break;
                        }

                        total_wait_ms += wait_ms;
                        wait_ms *= 2; // Factor to increase duration.
                    }
                }

                // If not known to be terminated, execute this termination method.
                if (ret)
                {
                    ret = step_lambda();

                    // In escalation mode, if the termination method reports success, we need to confirm it (unless this is the last method, then the flag will be ignored).
                    if (bool(mode & Terminate::bit_escalate) && !ret)
                        need_escalation_check = true;
                }
            };

            // Try the different methods.
            #ifdef _WIN32
            TryMethod(Proc::Terminate::bit_close_windows_win, CloseWindows);
            TryMethod(Proc::Terminate::bit_quit_event_loop_win, QuitEventLoop);
            TryMethod(Proc::Terminate::bit_ctrl_break_win, SendCtrlBreak);
            TryMethod(Proc::Terminate::bit_terminate_win, TerminateProc);
            #else
            TryMethod(Proc::Terminate::mask_signal_posix, SendCustomSignal);
            TryMethod(Proc::Terminate::bit_sigkill_posix, SendSigkill);
            #endif

            return ret;
        }

      private:
        // Creates the process.
        // The only thing the constructor adds to this is optionally creating the async stream to track the process.
        // It's isolated to the constructor because it makes it easier to duplicate the error message into that stream on failure.
        void Init(
            #ifdef _WIN32
            Command &&command,
            #else
            const Command &command,
            #endif
            const Environment &env,
            const BakedMiscParams &misc
        )
        {
            // Mark as background process before doing anything else, so that this information is not lost on error.
            if (misc.ShouldDetach())
                state.exit_reason = Proc::ExitReason(Proc::ExitReason::Detached{});

            // Then check for errors in parameters.
            if (command.HasError())
            {
                error_string = "Bad command: " + command.ErrorMessage();
                return;
            }
            if (env.HasError())
            {
                error_string = "Bad environment: " + env.ErrorMessage();
                return;
            }
            if (misc.HasError())
            {
                error_string = "Bad parameters: " + misc.ErrorMessage();
                return;
            }


            #ifdef _WIN32
            wchar_t *command_ptr = command.ResultingCommand_Win();

            const wchar_t *executable_ptr = nullptr;
            if (const auto &opt = command.ResultingExecutable())
                executable_ptr = opt->GetPointer();

            if (!command_ptr && !executable_ptr)
            {
                // WinAPI needs at least one.
                error_string = "No command and no executable path specified for process.";
                return;
            }

            const wchar_t *working_dir_ptr = nullptr;
            if (const auto &opt = misc.ResultingWorkingDir_Win())
                working_dir_ptr = opt->GetPointer();

            STARTUPINFOEXW startup_info{};

            // The attribute list is a mutable pointer, but I don't think starting the process can actually modify it, so here I `const_cast`.
            // Since `BakedMiscParams` can use a small buffer optimization for it, this function itself can't be `const`.
            if (auto attrs = const_cast<BakedMiscParams &>(misc).ResultingProcessAttributeList_Win())
            {
                startup_info.StartupInfo.cb = sizeof(startup_info);
                startup_info.lpAttributeList = attrs;
            }
            else
            {
                // I'm not sure if I'm allowed to pass a null `lpAttributeList` or not. It's easier to just set `cb` to the size of the non-`EX` part, the `STARTUPINFOW`. That will prevent the attribute list pointer from being passed.
                startup_info.StartupInfo.cb = sizeof(startup_info.StartupInfo);
            }

            // IO streams.
            // Here we could avoid passing `STARTF_USESTDHANDLES`, which would enable some defaults, but I might as well do that myself when determining the handles when baking the parameters.
            // I don't think there's any benefit to special-casing not passing those here when all the streams match the default values.
            startup_info.StartupInfo.dwFlags |= STARTF_USESTDHANDLES;
            startup_info.StartupInfo.hStdInput = misc.ResultingStdinHandle_Win();
            startup_info.StartupInfo.hStdOutput = misc.ResultingStdoutHandle_Win();
            startup_info.StartupInfo.hStdError = misc.ResultingStderrHandle_Win();

            struct ProcInfoGuard
            {
                PROCESS_INFORMATION value{};

                ~ProcInfoGuard()
                {
                    // Not sure if the validity checks are needed. The manual doesn't say anything about allowing invalid handles, so probably needed.
                    // Both null and `INVALID_HANDLE_VALUE` are invalid values.
                    if (value.hProcess && value.hProcess != INVALID_HANDLE_VALUE)
                        CloseHandle(value.hProcess);
                    if (value.hThread && value.hThread != INVALID_HANDLE_VALUE)
                        CloseHandle(value.hThread);
                }
            };
            ProcInfoGuard proc_info;

            // Here if `env_ptr` is not specified, WinAPI copies the environment of this process, which is exactly what we want.
            bool ok = CreateProcessW(
                executable_ptr,
                command_ptr,
                nullptr, // Process attributes.
                nullptr, // Thread attributes.
                true, // Inherit handles.
                state.create_process_flags = (
                    CREATE_UNICODE_ENVIRONMENT |
                    // Why is this not inferred from the value of `cb` I have no idea.
                    (EXTENDED_STARTUPINFO_PRESENT * (startup_info.StartupInfo.cb == sizeof(startup_info))) |
                    // Custom user flags, including the console mode.
                    misc.ResultingProcessFlags_Win()
                ),
                // It's mildly sus that `env_ptr` needs a `const_cast`. The function parameter is of type `void *`. Unlike for the command line, the documentation (at https://learn.microsoft.com/en-us/windows/win32/api/processthreadsapi/nf-processthreadsapi-createprocessw)
                //   doesn't say that the environment is clobbered, so I think the `const_cast` is fine.
                const_cast<wchar_t *>(env.ResultingEnvironment_Win()),
                working_dir_ptr,
                &startup_info.StartupInfo,
                &proc_info.value
            );
            if (!ok)
            {
                error_string = "Failed to start process: " + detail::WinApiErrorToString(GetLastError()); // This specific error message doesn't mention the function name, since it happens often and is considered user-facing.
                return;
            }

            // Get the pid.
            state.pid = proc_info.value.dwProcessId;
            // Main thread id too.
            state.main_thread_id = proc_info.value.dwThreadId;

            // Lastly, for non-background processes, preserve the handle.
            if (!misc.ShouldDetach())
                state.process_handle = std::exchange(proc_info.value.hProcess, INVALID_HANDLE_VALUE);

            #else
            // Check `SIGCHLD` if not disabled in the settings. Need to do it somewhere, why not here.
            if (const auto &error = detail::MaybeCheckSigchldOnce())
            {
                error_string = *error;
                return;
            }

            // Note the `const_cast` here. It's needed because the POSIX API takes `char *const *` instead of `const char *const *`, because the C pointer conversion rules are more strict than the C++ ones,
            //   and they figured it would be more convenient. They don't actually modify those strings.
            // Similarly for `env_ptr` below.
            char **command_ptr = const_cast<char **>(command.ResultingCommand_Posix());
            if (!command_ptr)
            {
                // We check it here, because we sometimes use `command_ptr[0]` below and `command_ptr` better not be null.
                error_string = "Null `argv` specified for process.";
                return;
            }
            if (!command_ptr[0])
            {
                // We check it here, because we sometimes use `command_ptr[0]` below and the array better not be empty.
                error_string = "Empty `argv` specified for process.";
                return;
            }

            const detail::PosixSpawnAttr &spawn_attr_holder = detail::CommonPosixSpawnAttr();
            if (spawn_attr_holder.HasError())
            {
                error_string = "Bad `posix_spawnattr_t`: " + spawn_attr_holder.ErrorMessage();
                return;
            }
            // Calling it here rather than after `vfork()`, just in case.
            const posix_spawnattr_t *spawn_attr = &spawn_attr_holder.Underlying();

            // This can be null.
            const posix_spawn_file_actions_t *spawn_fa_opt = misc.ResultingFileActions_Posix();


            // See `command_ptr` above for why we `const_cast` here and why it's safe.
            char *const *env_ptr = const_cast<char *const *>(env.ResultingEnvironment_Posix());
            if (!env_ptr)
                env_ptr = detail::GetEnviron(); // User didn't override the environment, get the current one.

            const char *executable_ptr = nullptr;
            if (const auto &opt = command.ResultingExecutable())
                executable_ptr = opt->GetPointer();
            if (!executable_ptr)
                executable_ptr = command_ptr[0]; // Unlike on Windows, the executable name can't be null, or the child process segfaults on start.

            if (misc.ShouldDetach())
            {
                // This is similar to what SDL does. Except they don't block signals.

                // First, temporarily disable signals so their handlers don't run in the forked process. Would be especially weird with `vfork()`.
                struct SignalGuard
                {
                    bool error = false;
                    Process *self;

                    sigset_t old_sigmask{};
                    sigset_t new_sigmask{};

                    SignalGuard(Process &new_self)
                        : self(&new_self)
                    {
                        // Set the new mask to all ones.
                        if (sigfillset(&new_sigmask))
                        {
                            self->error_string = std::string("`sigfillset()` failed: ") + std::strerror(errno) + '.';
                            error = true;
                            return;
                        }

                        // Disable all signals. (Enabled bits in the mask mean disabled signals.)

                        // In theory, this is a thread-safe version of `sigprocmask()`. In practice on glibc they seem to do the exact same thing, so we could use either one.
                        // `pthread_sigmask()` looks more correct to me, but if it causes portability issues, we could replace it with `sigprocmask()`.
                        // It seems this works fine even without `-pthread`, on glibc at least.
                        // NOTE: Their API is slightly different. `pthread_sigmask()` returns the error code on failure, while `sigprocmask()` returns -1 on failure and writes to `errno`.
                        if (int sigmask_status = pthread_sigmask(SIG_SETMASK, &new_sigmask, &old_sigmask); sigmask_status < 0)
                        {
                            self->error_string = std::string("`pthread_sigmask()` failed to disable signals before forking: ") + std::strerror(sigmask_status) + '.';
                            error = true;
                            return;
                        }
                    }

                    SignalGuard(const SignalGuard &) = delete;
                    SignalGuard &operator=(const SignalGuard &) = delete;

                    void Finish() noexcept
                    {
                        if (!self)
                            return;

                        if (int sigmask_status = pthread_sigmask(SIG_SETMASK, &old_sigmask, nullptr); sigmask_status < 0)
                        {
                            self->error_string = std::string("`pthread_sigmask()` failed to restore signals after forking: ") + std::strerror(sigmask_status) + '.';
                            error = true;
                            return;
                        }

                        self = nullptr;
                    }

                    ~SignalGuard()
                    {
                        Finish();
                    }
                };
                SignalGuard signal_guard(*this);
                if (signal_guard.error)
                    return;

                #ifdef __APPLE__ // SDL says:  Apple has vfork marked as deprecated and (as of macOS 10.12) is almost identical to calling fork() anyhow.
                const pid_t pid = fork();
                const char *fork_error_prefix = "`fork()` failed: ";
                #else
                // `vfork` makes us share memory with the parent (unless implemented as `fork`), which means we must be extra careful to not touch anything. See manual: https://linux.die.net/man/3/vfork
                const pid_t pid = vfork();
                const char *fork_error_prefix = "`vfork()` failed: ";
                #endif
                switch (pid)
                {
                  case -1:
                    // Forking failed.
                    error_string = std::string(fork_error_prefix) + std::strerror(errno) + '.';
                    return;

                  case 0:
                    // Forking successful, we're in the new process.

                    // SDL says this detaches us from the original terminal. This creates a new "session" and makes this process its owner: https://linux.die.net/man/2/setsid
                    setsid();

                    // If we `vfork()`ed, it's theoretically unsafe to touch any memory of the parent process, and we touch `state.pid` here.
                    // But the worst that can happen (if `vfork` is implemented as `fork`) is that `state.pid` doesn't propagate to the parent and remains zero there.

                    // Note the use of `_exit()` as opposed to `std::exit()`.
                    // `vfork` manual says we must use this specific function.

                    // It's technically undefined `posix_spawnp()` in `vfork()` (it's not in the list of allowed functions), but SDL does it anyway, and it seems to be fine in practice.

                    // See the other call to `posix_spawnp()` below for more helpful comments.
                    _exit(posix_spawnp(&state.pid, executable_ptr, spawn_fa_opt, spawn_attr, command_ptr, env_ptr));

                  default:
                    // Firstly, allow signals again.
                    // Don't check `signal_guard.error` here though! I don't want to leak the process handle because of it.
                    signal_guard.Finish();

                    // Check the exit code of the direct child process. Also must call it to clean it up, otherwise it remains as a zombie.
                    // Note `pid` here, not `state.pid`.
                    // `waitpid` can wait for some other things than process termination, but it seems all of that is opt-in via the flags parameter, and by default it only waits for termination.
                    int status = -1;
                    if (waitpid(pid, &status, 0) < 0)
                    {
                        error_string = std::string("`waitpid()` failed: ") + std::strerror(errno) + '.';
                        return;
                    }

                    // Analyze the exit status of the child.
                    if (WIFEXITED(status)) // Did the process exit normally? Regardless of the exit code.
                    {
                        if (int exit_code = WEXITSTATUS(status))
                        {
                            // We use the exit code to propagate the error code from `posix_spawnp` above.
                            error_string = std::string("Failed to start process: ") + std::strerror(exit_code) + '.'; // This specific error message doesn't mention the function name, since it happens often and is considered user-facing.
                            return;
                        }
                    }
                    else
                    {
                        error_string = "Forked process exited abnormally. Status integer: " + std::to_string(status);
                        return;
                    }

                    // Lastly, check `signal_guard` for errors.
                    // Do this after cleaning up the child process handle.
                    if (signal_guard.error)
                        return;

                    break;
                }
            }
            else
            {
                // Not a background process, just call `posix_spawnp()` normally.

                // The manual doesn't mention `posix_spawnp` setting `errno`. It still does at least in glibc, but it's more correct to use the return value.

                // Note the `const_cast` here and on `env_ptr` above. It's needed because the POSIX API takes `char *const *` instead of `const char *const *`, because the C pointer conversion rules are more strict than the C++ ones,
                //   and they figured it would be more convenient. They don't actually modify those strings.

                // Note that here the second parameter can't be null. If we don't have a custom executable name, we have to pass `argv[0]` ourselves, or the child will segfault.

                if (int error = posix_spawnp(&state.pid, executable_ptr, spawn_fa_opt, spawn_attr, command_ptr, env_ptr))
                {
                    error_string = std::string("Failed to start process: ") + std::strerror(error) + '.'; // This specific error message doesn't mention the function name, since it happens often and is considered user-facing.
                    return;
                }

                state.owns_pid = true;
            }

            assert(state.pid);
            #endif
        }

        void CheckOrWait(bool wait)
        {
            // Intentionally don't check `HasError()`. If something random has failed, we should still be able to `waitpid()` the process to clean it up.

            // Complain about null instances.
            if (StoreErrorIfNull())
                return;

            // Complain about detached processes. `OwnsProcess()` would catch those too, but I want a nicer error.
            if (IsDetached())
            {
                error_string = "Can't check state of a detached process.";
                return;
            }

            // Do nothing if we don't own a PID. This rejects repeated waits (and would also reject detached processes, if we didn't check for them above).
            if (!OwnsProcess())
                return;

            #ifdef _WIN32
            auto wait_result = WaitForSingleObject(state.process_handle, wait ? INFINITE : 0);
            // If wait errored...
            if (wait_result == WAIT_FAILED)
            {
                // Mark the process as exited, I guess.
                // So that nothing gets blocked on the user side, waiting for it to exit.
                state.exit_reason = Proc::ExitReason(Proc::ExitReason::Error{});
                return;
            }
            // If wait says the process is still running...
            if (wait_result != WAIT_OBJECT_0)
            {
                assert(!wait); // Should only be possible in a non-blocking call.
                return;
            }

            // At this point we know the process has exited.

            // First, get the exit code.
            DWORD exit_code = DWORD(-1);
            // Don't check this for errors immediately, close the handle first.
            bool exit_code_ok = GetExitCodeProcess(state.process_handle, &exit_code) != 0;
            DWORD exit_code_error = exit_code_ok ? 0 : GetLastError();

            // Release the process handle, for consistency with POSIX. The destructor also relies on this function doing it.
            CloseHandle(state.process_handle);
            state.process_handle = INVALID_HANDLE_VALUE;

            // Now check that `exit_code` was obtained successfully.
            if (!exit_code_ok)
            {
                error_string = "`GetExitCodeProcess()` failed: " + detail::WinApiErrorToString(exit_code_error);
                state.exit_reason = Proc::ExitReason(ExitReason::Error{}); // The process is considered exited.
                return;
            }

            // Set the exit reason.
            static_assert(sizeof(int) == sizeof(DWORD)); // I don't feel like making `ExitReason::Code` store `DWORD` on Windows. And the negative values for things like `0xC0000005` are more recongizable to me.
            state.exit_reason = Proc::ExitReason(ExitReason::Code{int(exit_code)});

            #else
            int status = 0;
            int wait_result = waitpid(state.pid, &status, wait ? 0 : WNOHANG);
            // If wait errored...
            // It returns `-1` on error.
            if (wait_result < 0)
            {
                error_string = std::string("`waitpid()` failed: ") + std::strerror(errno) + '.';
                // Mark the process as exited, I guess.
                // So that nothing gets blocked on the user side, waiting for it to exit.
                state.exit_reason = Proc::ExitReason(Proc::ExitReason::Error{});
                return;
            }
            // If wait says the process is still running...
            if (wait_result == 0)
            {
                assert(!wait); // Should only be possible in a non-blocking call.
                return;
            }

            // At this point we know the process has exited.

            // We can no longer wait on this PID. We preserve it for posterity though.
            state.owns_pid = false;

            // But why did it exit?
            if (WIFEXITED(status))
            {
                state.exit_reason = Proc::ExitReason(Proc::ExitReason::Code{WEXITSTATUS(status)});
                return;
            }
            if (WIFSIGNALED(status))
            {
                state.exit_reason = Proc::ExitReason(Proc::ExitReason::Signal_Posix{
                    WTERMSIG(status)
                    #if EM_PROC_CAN_DETECT_CORE_DUMPS
                    // I know that trailing commas are ignored. Want to do it this way.
                    , bool(WCOREDUMP(status))
                    #endif
                });
                return;
            }

            // Some unknown reason.
            state.exit_reason = Proc::ExitReason(Proc::ExitReason::Other_Posix{status});
            #endif
        }

        struct State
        {
            Proc::Pid pid = 0;

            #ifdef _WIN32
            // There's some weirdness with what counts as a valid handle. `INVALID_HANDLE_VALUE` is basically `(HANDLE)-1`, but `nullptr` also seems to be invalid. Using `INVALID_HANDLE_VALUE` seems better to me.
            HANDLE process_handle = INVALID_HANDLE_VALUE;
            // Needed for `PostThreadMessageW()`.
            DWORD main_thread_id = 0;
            // All flags passed to `CreateProcessW()`.
            DWORD create_process_flags = 0;
            #else
            // Do we need to `waitpid()` on the PID to clean it up?
            bool owns_pid = false;
            #endif

            std::optional<Proc::ExitReason> exit_reason;
        };
        State state;
    };


    namespace detail
    {
        // On Windows the size of this is capped to `std::uintptr_t`, because that's the "completion key" type used by IOCP.
        // Though that's not a strict requirement, as we could smuggle more data through IOCP by putting it next to the `OVERLAPPED` structs,
        //   and then doing some pointer math.
        using asynckey_type = std::uint32_t;

        using asynckey_generation_type = std::uint16_t;

        // How many bits in `raw_value` to skip to get to the generation counter.
        // The subtracted value here must be synced with the number of bytes in `BasicAsyncKey::GenerationCounterType`.
        inline constexpr asynckey_type asynckey_generation_counter_offset = (sizeof(asynckey_type) - sizeof(asynckey_generation_type)) * 8;
        // The mask of the generation counter. This fills some
        inline constexpr asynckey_type asynckey_generation_counter_mask = -(asynckey_type(1) << asynckey_generation_counter_offset);

        // If this bit is set, we think an async operation on this stream is in progress.
        // This can get stale and remain true after the operation finishes, until we check for it.
        // This should never appear in keys returned to the user.
        inline constexpr asynckey_type asynckey_active_async_op_bit = asynckey_type(1) << (asynckey_generation_counter_offset - 1);

        // The two bits used to represent the stream kind (input, output, process).
        // If those bits are unset, the slot is free.
        inline constexpr asynckey_type asynckey_stream_kind_mask     = asynckey_type(0b11) << (asynckey_generation_counter_offset - 3);
        inline constexpr asynckey_type asynckey_stream_kind_input    = asynckey_type(0b01) << (asynckey_generation_counter_offset - 3);
        inline constexpr asynckey_type asynckey_stream_kind_output   = asynckey_type(0b10) << (asynckey_generation_counter_offset - 3);
        inline constexpr asynckey_type asynckey_stream_kind_process  = asynckey_type(0b11) << (asynckey_generation_counter_offset - 3);

        // The mask for bits that represent the index (this excludes the generation counter and the free slot bit).
        inline constexpr asynckey_type asynckey_index_mask = (asynckey_type(1) << (asynckey_generation_counter_offset - 3)) - 1;

        // Check that all the masks/bits for `asynckey` above are sane (not overlapping). This is a best effort check.
        static_assert(
            (
                asynckey_generation_counter_mask ^
                asynckey_active_async_op_bit ^
                asynckey_stream_kind_mask ^
                asynckey_index_mask
            )
            == asynckey_type(-1)
        );

        // When need to perform async reads on the dummy pipes that are used to track process termination.
        // This variable is the target buffer for those reads.
        inline char dummy_pipe_read_target;
    }

    // When you add an IO stream to `AsyncManager`, you get this key in return, that can then be used to manipulate the stream inside of `AsyncManager`.
    // This is a base class for such keys. See `AsyncInputKey`, `AsyncOutputKey` below.
    struct BasicAsyncKey
    {
        // The underlying value of the key has this type. `.Index()` also returns this type.
        // Must not change the definition of this typedef. Change the target detail typedef instead.
        using UnderlyingType = detail::asynckey_type;
        // `GenerationCounter()` returns this type.
        // Must not change the definition of this typedef. Change the target detail typedef instead.
        using GenerationCounterType = detail::asynckey_generation_type;

        [[nodiscard]] constexpr BasicAsyncKey() {}

        // Returns false if this is a default-constructed instance.
        [[nodiscard]] explicit operator bool() const
        {
            return raw_value != detail::asynckey_type(-1);
        }

        [[nodiscard]] friend bool operator==(BasicAsyncKey, BasicAsyncKey) = default;

        // An index value. Those are always less than `AsyncManager::Capacity()`, so you can use them to index into your own arrays.
        [[nodiscard]] UnderlyingType Index() const
        {
            assert(*this);
            return raw_value & detail::asynckey_index_mask;
        }

        // Does this key point to an input stream?
        [[nodiscard]] bool IsInput() const {return (raw_value & detail::asynckey_stream_kind_mask) == detail::asynckey_stream_kind_input;}
        // Does this key point to an output stream?
        [[nodiscard]] bool IsOutput() const {return (raw_value & detail::asynckey_stream_kind_mask) == detail::asynckey_stream_kind_output;}
        // Does this key point to a process stream?
        [[nodiscard]] bool IsProcess() const {return (raw_value & detail::asynckey_stream_kind_mask) == detail::asynckey_stream_kind_process;}

        // Mainly for internal use. The generation counter corresponding to this index.
        // Incrementing this makes the keys unique when we reuse indices.
        [[nodiscard]] GenerationCounterType GenerationCounter() const
        {
            assert(*this);
            return GenerationCounterType(raw_value >> detail::asynckey_generation_counter_offset);
        }

        // Accessing this directly isn't useful. We do it for internal purposes.
        UnderlyingType raw_value = UnderlyingType(-1);
    };

    // Represents an `AsyncInputStream` stored in a `AsyncManager`.
    struct AsyncInputKey : BasicAsyncKey {}; // No constructors to inherit.
    // Represents an `AsyncOutputStream` stored in a `AsyncManager`.
    struct AsyncOutputKey : BasicAsyncKey {}; // No constructors to inherit.
    // Represents a child process, for which `AsyncManager` will receive an event when it exits.
    struct AsyncProcessKey : BasicAsyncKey {}; // No constructors to inherit.

    // Describes a single stream stored in an `AsyncManager`.
    struct AsyncSlot
    {
        // Both fields should be null or not null at the same time.

        BasicAsyncKey key;
        const BasicAsyncIoStream *stream = nullptr;

        [[nodiscard]] explicit operator bool() const
        {
            assert(bool(key) == bool(stream));
            return bool(stream);
        }

        // Downcasts the stored key to an input key. Returns falsey if this object doesn't refer to an input stream.
        [[nodiscard]] AsyncInputKey GetInputKey() const
        {
            if (!key.IsInput())
                return {};
            AsyncInputKey ret;
            ret.raw_value = key.raw_value;
            return ret;
        }
        // Downcasts the stored key to an output key. Returns falsey if this object doesn't refer to an output stream.
        [[nodiscard]] AsyncOutputKey GetOutputKey() const
        {
            if (!key.IsOutput())
                return {};
            AsyncOutputKey ret;
            ret.raw_value = key.raw_value;
            return ret;
        }
        // Downcasts the stored key to a process key. Returns falsey if this object doesn't refer to a process stream.
        [[nodiscard]] AsyncProcessKey GetProcessKey() const
        {
            if (!key.IsProcess())
                return {};
            AsyncProcessKey ret;
            ret.raw_value = key.raw_value;
            return ret;
        }

        // Downcasts the stored stream to an input stream. Returns null if this object doesn't refer to an input stream.
        [[nodiscard]] const AsyncInputStream *GetInputStream() const
        {
            if (!key.IsInput())
                return nullptr;
            return static_cast<const AsyncInputStream *>(stream);
        }
        // Downcasts the stored stream to an output stream. Returns null if this object doesn't refer to an output stream.
        [[nodiscard]] const AsyncOutputStream *GetOutputStream() const
        {
            if (!key.IsOutput())
                return nullptr;
            return static_cast<const AsyncOutputStream *>(stream);
        }
        // Downcasts the stored stream to a process stream. Returns null if this object doesn't refer to a process stream.
        [[nodiscard]] const AsyncProcessStream *GetProcessStream() const
        {
            if (!key.IsProcess())
                return nullptr;
            return static_cast<const AsyncProcessStream *>(stream);
        }
    };

    // The immediate result of trying to perform IO on a stream in an `AsyncManager`.
    // Here, `result` is the only truly useful piece of information. The `AsyncSlot` base is there just in case,
    //   so you don't have to call `manager.Get(key)` yourself.
    struct AsyncResult : AsyncSlot
    {
        // Intentionally not `AsyncIoResult`. That's in `AsyncEvent`.
        IoResult result = IoResult::error;
    };

    // Used by `AsyncProcessStreamResult` below.
    enum class AsyncProcessResult
    {
        // The process is still running. You'll receive an event when it exits.
        not_ready,
        // The process has already exited. There will be no further event.
        exited,
        // Something is wrong. Check `HasError()` on the stream and on `AsyncManager`.
        error,
    };

    [[nodiscard]] inline const char *to_string(AsyncProcessResult result)
    {
        switch (result)
        {
            case AsyncProcessResult::not_ready: return "not_ready";
            case AsyncProcessResult::exited:    return "exited";
            case AsyncProcessResult::error:     return "error";
        }
        assert(false && "Invalid enum.");
        return "??";
    }

    // The immediate result of inserting a `AsyncProcessStream` into `AsyncManager`.
    struct AsyncProcessStreamResult : AsyncSlot
    {
        AsyncProcessResult result = AsyncProcessResult::error;
    };

    // Stores IO streams and performs async IO operations on them. Single-threaded.
    class AsyncManager : public MaybeErrorMessage
    {
      public:
        AsyncManager() {}

        using MaybeErrorMessage::MaybeErrorMessage;

        [[nodiscard]] AsyncManager(AsyncManager &&other) noexcept
            : MaybeErrorMessage(std::move(other)),
            state(std::move(other.state))
        {
            other.state = {};
        }

        AsyncManager &operator=(AsyncManager other) noexcept
        {
            std::swap(static_cast<MaybeErrorMessage &>(*this), static_cast<MaybeErrorMessage &>(other));
            std::swap(state, other.state);
            return *this;
        }

        ~AsyncManager()
        {
            #ifdef _WIN32
            if (state.iocp_handle)
            {
                // Send cancellation events to streams that have async operations in progress.
                // Also detect streams that have already finished their async operations, but we haven't consumed their events yet, so we can skip them.
                for (Slot &slot : state.slots)
                {
                    if (!(slot.key_and_data.raw_value & detail::asynckey_active_async_op_bit))
                        continue; // Certainly no async operation in progress, skip.

                    if (!slot.IsAsyncOperationTrulyInProgress_Win())
                    {
                        // The operation has already finished, skip.
                        // Normally this bit is supposed to stay until the event is consumed, but here I'm removing it for the next loop, see below.
                        slot.key_and_data.raw_value &= ~detail::asynckey_active_async_op_bit;
                        continue;
                    }

                    slot.SendCancellation_Win();
                }

                // Block until the streams finish their async operations.
                for (Slot &slot : state.slots)
                {
                    if (!(slot.key_and_data.raw_value & detail::asynckey_active_async_op_bit))
                        continue; // No async operation in progress, skip. Note that we can update this bit in the loop above.

                    slot.BlockUntilFinished_Win();
                }

                // Nuke the slots with their streams.
                // This could probably be done after destroying the IOCP, but this feels better.
                state.slots = std::vector<Slot>{};

                // Finally, close the IOCP handle.
                [[maybe_unused]] bool ok = CloseHandle(state.iocp_handle);
                assert(ok);
            }
            #endif
        }

        // Inserts (moves) a new stream into the manager. You get back a key describing the stream.
        // On failure returns a falsy instance and brings the manager into an error state. In that case,
        //   consult `manager.ErrorMessage()` for the error message, and then stop using the manager.
        // You can use `key.Index()` to index into your own array of metadata for the streams,
        //   the size of which should be at at least `manager.Capacity()`.
        // Note! Do not try to clone those streams and insert copies. The effects are unspecified. (E.g. on Windows,
        //   if one copy is attached to an IOCP, the operations on the other copy are reported to that IOCP, because what's attached is
        //   the underlying object and not one of the handles to it.)
        // This is the version for input streams.
        [[nodiscard]] AsyncInputKey Add(AsyncInputStream &&stream)
        {
            AsyncInputKey ret;
            ret.BasicAsyncKey::operator=(AddLow(detail::asynckey_stream_kind_input, std::move(stream)).key);
            return ret;
        }
        // This is the version for output streams.
        [[nodiscard]] AsyncOutputKey Add(AsyncOutputStream &&stream)
        {
            AsyncOutputKey ret;
            ret.BasicAsyncKey::operator=(AddLow(detail::asynckey_stream_kind_output, std::move(stream)).key);
            return ret;
        }

        // Inserts a process stream. Unlike the versions for IO streams, this immediately begins the async operation,
        //   i.e. starts waiting for the process to exit. This also means you have more error conditions to check, see below.
        // If the result is falsey (this implies `ret.result == error`), the stream failed to insert because the manager has errored,
        //   consult `manager.ErrorMessage()` and stop using this manager.
        // If the result is truthy, the stream was inserted successfully. Then consult `ret.result`:
        //   `ret.result == error` means the stream has errored when trying to wait for the process, consult `ret.stream->ErrorMessage()`.
        //   `ret.result == exited` means the process has already exited. You'll get no further event on it. This doesn't update `proc.ExitReason()`
        //     in the process, you must call `proc.WaitUntilExit()` or `proc.UpdateState()` yourself.
        //   `ret.result == not_ready` means the process is still running, you'll get an event when it exits. This is the happy path.
        // So if the result is truthy, you'll have to call `manager.Remove(ret.key)` sooner or later. If `ret.result != not_ready`,
        //   you should call `manager.Remove(ret.key)` immediately. (In theory we could automate this, but this would be inconsistent with the other
        //   async streams, and would also make it impossible to inspect the stream before automatically destroying it, beyond us automatically
        //   extracting the error message from it. For similar reasons we don't auto-remove those streams when receiving an event from them.)
        [[nodiscard]] AsyncProcessStreamResult AddProcessStream(AsyncProcessStream &&stream)
        {
            AddLowResult add_result = AddLow(detail::asynckey_stream_kind_process, static_cast<BasicAsyncIoStream &&>(stream));
            AsyncProcessStreamResult ret;
            if (!add_result.key)
            {
                assert(HasError()); // Surely an error in the manager?
                return ret;
            }

            ret.AsyncSlot::operator=(add_result.slot->ToPublicSlotDesc(add_result.key));

            std::size_t pos = 0;
            AsyncResult read_result = ReadOrWriteUnbuffered<true>(add_result.key, {&detail::dummy_pipe_read_target, 1}, pos);
            switch (read_result.result)
            {
              case IoResult::ok:
                {
                    assert(false); // Did the subprocess touch our pipe?

                    // In this error message, it's not entirely accurate to call this a "pipe" if we happen to use `pidfd_open()`,
                    //   but not sure how to word this better.
                    add_result.slot->stream.MaybeErrorMessage::operator=({error_message, "The subprocess is somehow sending data to the dummy pipe used to track its termination. It's not supposed to do that. Spotted when inserting the pipe into the async manager."});
                    ret.result = AsyncProcessResult::error;
                }
                break;
              case IoResult::end_of_buffer:
                {
                    assert(false); // What?

                    add_result.slot->stream.MaybeErrorMessage::operator=({error_message, "Unexpected `end_of_buffer` from the dummy pipe."});
                    ret.result = AsyncProcessResult::error;
                }
                break;
              case IoResult::not_ready:
                ret.result = AsyncProcessResult::not_ready;
                break;
              case IoResult::end_of_stream:
                ret.result = AsyncProcessResult::exited;
                break;
              case IoResult::error:
                ret.result = AsyncProcessResult::error;
                break;
            }

            return ret;
        }

        // Removes the stream from the manager. This destroys the stream.
        // May block to gracefully stop the active async operation on the stream.
        // Returns false if the key is invalid, then does nothing. Other than that, never fails.
        bool Remove(BasicAsyncKey key)
        {
            // We don't check the manager for errors here.
            // Not entirely sure about this. Doesn't seem necessary, and lets us simplify the call interface (false always means an invalid key now).

            Slot *slot = GetSlotByKey(key);
            if (!slot)
                return false;

            const bool async_op_in_progress = bool(slot->key_and_data.raw_value & detail::asynckey_active_async_op_bit);

            // Stop the active async operation.
            // Only necessasry on Windows.
            #ifdef _WIN32

            if (slot->IsAsyncOperationTrulyInProgress_Win())
            {
                slot->SendCancellation_Win();
                slot->BlockUntilFinished_Win();
            }

            // Check that the cancellation above didn't touch the `asynckey_active_async_op_bit` bit.
            assert(async_op_in_progress == bool(slot->key_and_data.raw_value & detail::asynckey_active_async_op_bit));
            #endif

            // Reset the async bit if necessary, and then decrement the counter.
            // We have to do this after the cancellation on Windows, because the `if` check above does nothing if the bit is unset.
            if (async_op_in_progress)
            {
                slot->key_and_data.raw_value &= ~detail::asynckey_active_async_op_bit;

                assert(state.num_active_async_ops > 0);
                state.num_active_async_ops--;
            }

            // Increment generation counter. I decided to do it on removal only, and not on insertion. This nicely makes 0 the initial generation.
            slot->key_and_data.raw_value += detail::asynckey_type(1) << detail::asynckey_generation_counter_offset;

            // Mark as free, by removing the stream kind.
            slot->key_and_data.raw_value &= ~detail::asynckey_stream_kind_mask;

            // Add to the free list.
            #ifdef _WIN32
            // On Windows, the index bits in non-empty slots are always zero.
            assert(!(slot->key_and_data.raw_value & detail::asynckey_index_mask));
            #else
            // Zero the index bits.
            slot->key_and_data.raw_value &= ~detail::asynckey_index_mask;
            #endif
            // `free_slot_index` should only contain the index.
            assert(!(state.free_slot_index & ~detail::asynckey_index_mask));
            slot->key_and_data.raw_value |= state.free_slot_index;

            state.free_slot_index = key.raw_value & detail::asynckey_index_mask;

            // Decrement filled slot counter.
            state.num_filled_slots--;

            return true;
        }

        // Tries to read some data, without any buffering.
        // You should probably set `pos` to zero initially.
        // Tries to fill `data` starting from `pos` and until the end. Increases `pos` to indicate how many bytes we were able to get.
        // Returns `ok` if successfully read some bytes and incremented `pos`, or returns something else and leaves `pos` unmodified.
        // You can call this in a loop while it keeps returning `ok`.
        // If this returns `not_ready`, it means the operation became asynchronous (and `pos` was not updated). Then you must keep the data that
        //   `data` points to alive until `GetSingleEvent()`/`GetEvents()` reports the operation as completed. But you don't have to keep `pos`
        //   at the same address.
        // If `ret.result == error`, then either the key is invalid (then `ret` is also falsey), or the stream errored.
        // You can get the stream using `manager.GetStream(key)`, and then call `stream.HasError()` and `stream.ErrorMessage()` on it.
        // You can remove the offending stream using `manager.Remove(key)` and continue using this manager.
        [[nodiscard]] AsyncResult ReadUnbuffered(AsyncInputKey key, std::span<char> data, std::size_t &pos)
        {
            return ReadOrWriteUnbuffered<true>(key, data, pos);
        }
        // Same but for writes.
        [[nodiscard]] AsyncResult WriteUnbuffered(AsyncOutputKey key, std::span<const char> data, std::size_t &pos)
        {
            return ReadOrWriteUnbuffered<false>(key, data, pos);
        }

        // Returns a stored stream with additional information.
        // The result will be falsey if the key is invalid.
        [[nodiscard]] AsyncSlot Get(BasicAsyncKey key) const
        {
            if (const Slot *opt = GetSlotByKey(key))
                return opt->ToPublicSlotDesc(key);
            else
                return {};
        }

        // The current capacity for the number of attached streams. This grows automatically.
        // Never shrinks.
        // The `AsyncKey::Index()` values are always less than this.
        [[nodiscard]] std::size_t Capacity() const
        {
            // Sic, we use the size. This gives the user a more correct smaller number,
            //   so if they allocate a custom array, they don't allocate more entries than necessary.
            return state.slots.size();
        }
        // How many streams are currently in this `AsyncManager`. Between 0 and `Capacity()`, inclusive.
        [[nodiscard]] std::size_t Size() const
        {
            return state.num_filled_slots;
        }
        // How many streams are currently waiting for an async event. Between 0 and `Size()`, inclusive.
        [[nodiscard]] std::size_t NumActiveAsyncOps() const
        {
            #ifdef _WIN32
            return state.num_active_async_ops;
            #else
            assert(state.poll_array.size() == state.poll_to_slot_indices.size());
            return state.poll_array.size();
            #endif
        }

        // Tries to get a single async event.
        // `wait_ms` is how long to wait, possibly `0` to check immediately and don't wait. Pass a negative number (normally `-1`) to wait infinitely.
        // If the return value is falsey, then either there is no event (not possible for negative `wait_ms`),
        //   or the manager doesn't have any active async operations (`NumActiveAsyncOps() == 0`), or the manager has errored (call `manager.HasError()` to check,
        //   and if that returns true, call `manager.ErrorMessage()` for details).
        // If the return value is truthy, you got an event, meaning this stream is now ready for more IO.
        // Call `ReadUnbuffered()` or `WriteUnbuffered()` on it again.
        // NOTE: For the first call after this, you must pass the exact same parameters you passed when the call went async. (In particular, the buffer size
        //   and the `pos` value must be exactly the same. The buffer contents, and addresses of both the buffer and of `pos` can be different.
        //   The ban on moving the buffer in memory that starts when the operation goes async ends when this event arrives, even before you peform your next IO.)
        // It's not really necessary to check the stream for errors after this call, since you'll just get that error from your next IO.
        //   Except for process streams, see below.
        //
        // If you got this event on a process stream, it means the process either completed or the stream errored.
        // For process streams there is no operation that you could retry.
        // Instead, just check `ret.stream->HasError()` to know which one it is, then `manager.Remove(ret.key);`.
        // Note that receiving this event doesn't update `proc.ExitReason()` in the process, you must call `proc.WaitUntilExit()`
        //   or `proc.UpdateState()` yourself.
        [[nodiscard]] AsyncSlot GetSingleEvent(int wait_ms)
        {
            AsyncSlot ret;

            if (HasError())
                return ret;

            if (NumActiveAsyncOps() == 0)
                return ret; // The instance isn't null, but all streams were removed from it. Nothing to do, and this also isn't an error.

            #ifdef _WIN32

            if (!state.iocp_handle)
                return ret; // This is a null instance (no streams are attached yet), nothing to do. This is not an error.

          retry:
            DWORD num_bytes_transferred = 0;
            ULONG_PTR completion_key = 0;
            OVERLAPPED *ovl = nullptr;

            bool ok = GetQueuedCompletionStatus(state.iocp_handle, &num_bytes_transferred, &completion_key, &ovl, wait_ms < 0 ? INFINITE : DWORD(wait_ms));
            DWORD error = 0;
            if (!ok)
                error = GetLastError();

            // Either no events, or an IOCP error.
            if (!ok && !ovl)
            {
                if (error != WAIT_TIMEOUT)
                    error_string = "`GetQueuedCompletionStatus()` failed: " + detail::WinApiErrorToString(error);
                return ret;
            }

            // Complain if `completion_key` (which is `std::uintptr_t`) doesn't fit into our 32-bit type.
            if (ULONG_PTR(detail::asynckey_type(completion_key)) != completion_key)
            {
                error_string = "`GetQueuedCompletionStatus()` returned a completion key that we consider out-of-range: " + std::to_string(completion_key) + ".";
                return ret;
            }

            // We have an event!

            ret.key.raw_value = detail::asynckey_type(completion_key);

            // Assert that the reported key doesn't have any weird bits set.
            assert(!(ret.key.raw_value & detail::asynckey_active_async_op_bit));

            Slot *slot = GetSlotByKey(ret.key);
            if (!slot)
            {
                // Stale completion token?
                // Not asserting on this nor treating this an an error.
                // I think this can happen if you remove a stream while an async operation runs on it.

                goto retry; // >:3
            }
            // A bit wonky but eh.
            ret = slot->ToPublicSlotDesc(ret.key);

            // Update the active async operation counter.
            assert(state.num_active_async_ops > 0);
            state.num_active_async_ops--;
            // ...and the bit in the slot.
            assert(slot->key_and_data.raw_value & detail::asynckey_active_async_op_bit);
            slot->key_and_data.raw_value &= ~detail::asynckey_active_async_op_bit;

            // Using `!= output` to count the process streams as "read".
            const bool is_read_or_proc = (ret.key.raw_value & detail::asynckey_stream_kind_mask) != detail::asynckey_stream_kind_output;
            const bool is_proc = (ret.key.raw_value & detail::asynckey_stream_kind_mask) == detail::asynckey_stream_kind_process;

            detail::AsyncIoResult io_result = detail::AsyncIoResult::error;

            // IO error.
            if (!ok)
            {
                assert(num_bytes_transferred == 0);
                io_result = detail::ReadWriteErrorToResult<detail::ReadWriteAsyncKind::finishing_async>(is_read_or_proc, error);
                assert(io_result != detail::AsyncIoResult::ok);
                if (io_result == detail::AsyncIoResult::error)
                    slot->stream.error_string = "Async operation finished with an error: " + detail::WinApiErrorToString(error);
            }
            // No bytes transferred.
            else if (num_bytes_transferred == 0)
            {
                io_result = detail::ReadWriteZeroBytesToResult<detail::ReadWriteAsyncKind::finishing_async>(is_read_or_proc);
                assert(io_result != detail::AsyncIoResult::ok);
                if (io_result == detail::AsyncIoResult::error)
                    slot->stream.error_string = "Async operation unexpectedly returned 0 bytes.";
            }
            else
            {
                // Async operation reported success.

                // If this is a proc stream at this point, something went wrong (someone sent data into the dummy pipe).
                if (is_proc)
                {
                    slot->stream.error_string = "The subprocess is somehow sending data to the dummy pipe used to track its termination. It's not supposed to do that. Spotted when receiving an async event.";
                    io_result = detail::AsyncIoResult::error;
                }
                else
                {
                    io_result = detail::AsyncIoResult::ok;
                    slot->stream.async_state_win.value.queued_result = num_bytes_transferred;

                    // Also update the position in the stream.
                    slot->stream.async_state_win.value.file_pos += num_bytes_transferred;
                }
            }

            // Queue EOF in the stream if needed. All other possible results are already handled above.
            if (io_result == detail::AsyncIoResult::end_of_stream)
                slot->stream.async_state_win.value.queued_result = std::size_t(-1);

            #else

            assert(state.poll_index < state.poll_array.size());
            if (state.poll_index == 0)
            {
                // This means we need a new poll. Otherwise we just return a queued result.

              retry:
                // For me the comment on `poll()` says to pass specifically `-1` for an infinite wait. Maybe any negative numbers,
                //   but forcing -1 myself just in case.
                int poll_result = poll(state.poll_array.data(), state.poll_array.size(), wait_ms < 0 ? -1 : wait_ms);

                if (poll_result < 0)
                {
                    int errno_copy = errno;

                    // `EINTR` indicates that we need to retry.
                    // In theory, we could recalculate `wait_ms`, but I can't be arsed.
                    if (errno_copy == EINTR)
                        goto retry

                    #error report error
                }



            }

            const pollfd &ret_pollfd = state.poll_array[state.poll_index++];
            if (state.poll_index == state.poll_array.size())
                state.poll_index = 0; // We have consumed the entire array.

            #endif

            return ret;
        }

        // A range that calls `GetSingleEvent()` for you. See `GetEvents()` below.
        class EventRange
        {
          public:
            class Iterator
            {
              public:
                using value_type = AsyncSlot;
                using difference_type = std::ptrdiff_t;

                // Have to specify this manually, since the default deduction makes this a forward iterator, which isn't the right category.
                using iterator_category = std::input_iterator_tag;

                constexpr Iterator() {}

                [[nodiscard]] const value_type &operator*() const
                {
                    return result;
                }

                Iterator &operator++()
                {
                    // When not in blocking mode, events after the first one always use 0 duration.
                    result = manager->GetSingleEvent(blocking ? -1 : 0);
                    return *this;
                }

                Iterator operator++(int)
                {
                    Iterator ret;
                    ++*this;
                    return ret;
                }

                [[nodiscard]] friend bool operator==(const Iterator &a, const Iterator &b)
                {
                    return bool(a.result) == bool(b.result);
                }

              private:
                Iterator(AsyncManager &manager, int wait_ms)
                    : manager(&manager),
                    blocking(wait_ms < 0),
                    result(manager.GetSingleEvent(wait_ms))
                {}

                AsyncManager *manager = nullptr;
                bool blocking = false;
                value_type result;

                friend EventRange;
            };

            [[nodiscard]] Iterator begin() const {return Iterator(*manager, wait_ms);}
            [[nodiscard]] Iterator end() const {return {};}

          private:
            EventRange(AsyncManager &manager, int wait_ms) : manager(&manager), wait_ms(wait_ms) {}

            AsyncManager *manager = nullptr;
            int wait_ms = 0;

            friend AsyncManager;
        };

        // Returns a range that calls `GetSingleEvent()` repeatedly.
        // If `wait_ms` is non-negative (meaning not blocking infinitely), then the calls to `GetSingleEvent()` after the first one receive duration 0.
        // The range finishes either when there are no more events, or when the manager errored (check `manager.HasError()`).
        [[nodiscard]] EventRange GetEvents(int wait_ms)
        {
            return EventRange(*this, wait_ms);
        }

      private:
        // Returns falsey if the key is invalid. IO errors are not falsey.
        template <bool Read>
        [[nodiscard]] AsyncResult ReadOrWriteUnbuffered(
            BasicAsyncKey key,
            std::conditional_t<Read, std::span<char>, std::span<const char>> data,
            std::size_t &pos
        )
        {
            AsyncResult ret;

            Slot *slot = GetSlotByKey(key);
            if (!slot)
                return ret;

            ret.AsyncSlot::operator=(slot->ToPublicSlotDesc(key));

            // Error if already have an active async op.
            if (slot->key_and_data.raw_value & detail::asynckey_active_async_op_bit)
            {
                ret.result = IoResult::error;
                slot->stream.error_string = "Trying to perform IO while an async IO operation is already in progress on the same stream.";
                return ret;
            }

            Slot::Stable &stable = *slot->stable;

            // If we have a queued result, use that instead of performing any real IO.
            if (slot->stream.async_state_win.value.queued_result != 0)
            {
                if (slot->stream.async_state_win.value.queued_result == std::size_t(-1))
                {
                    ret.result = IoResult::end_of_stream;
                }
                else
                {
                    ret.result = IoResult::ok;
                    pos += slot->stream.async_state_win.value.queued_result;
                    assert(pos <= data.size());
                }

                // Clean the queued result.
                slot->stream.async_state_win.value.queued_result = 0;
                return ret;
            }

            // Set up the "overlapped" struct (IO operation params).
            stable.ovl = {}; // Seems to work without this, but probably a good idea.

            // Set the operation offset. See the comment on `file_pos_win` for more details.
            stable.ovl.Offset = DWORD(slot->stream.async_state_win.value.file_pos);
            stable.ovl.OffsetHigh = DWORD(slot->stream.async_state_win.value.file_pos >> 32);

            std::size_t old_pos = pos;
            ret.result = slot->stream.ReadOrWriteUnbuffered<Read, true>(data, pos, &slot->stable->ovl);

            // Update the file position. We also need to do this when receiving an async event.
            assert((ret.result == IoResult::ok) == (pos != old_pos));
            slot->stream.async_state_win.value.file_pos += pos - old_pos;

            // If the operation went async, update the state accordingly.
            if (ret.result == IoResult::not_ready)
            {
                assert(!(slot->key_and_data.raw_value & detail::asynckey_active_async_op_bit));
                slot->key_and_data.raw_value |= detail::asynckey_active_async_op_bit;

                #ifdef _WIN32
                state.num_active_async_ops++;
                #else
                struct Guard
                {
                    AsyncManager *self = nullptr;

                    ~Guard()
                    {
                        if (self)
                            self->poll_array.pop_back();
                    }
                };
                Guard guard{this}; // Ugh, exception safety.

                state.poll_array.push_back({.fd = slot->stream.Handle(), .events = Read ? POLLIN : POLLOUT, .revents = 0});
                state.poll_to_slot_indices.push_back(key.Index());

                guard.self = nullptr;
                #endif
            }

            return ret;
        }

        struct Slot
        {
            #ifdef _WIN32
            struct Stable
            {
                OVERLAPPED ovl{};
            };

            std::unique_ptr<Stable> stable;
            #endif

            // When the slot is filled, this stores:
            // * Generation counter.
            // * Async bit, if an async operation is active.
            // * Non-zero stream type.
            // * The index is unused and zeroed on Windows. On POSIX, it's all ones by default, or a dense index into `poll_array` if an async
            //   operation is active.
            // When the slot is free, this stores:
            // * Generation counter.
            // * Async bit is zero.
            // * Stream type is zero (this is how we confirm that the slot is free).
            // * The index is used as a free list, with all ones in the final slot.
            BasicAsyncKey key_and_data;
            BasicAsyncIoStream stream;

            [[nodiscard]] bool SlotIsFree() const
            {
                return !(key_and_data.raw_value & detail::asynckey_stream_kind_mask);
            }

            // Make a user-facing description of this slot.
            // We can't use `key_and_data` and have to pass the key as a parameter, because the `key_and_data` stored here isn't the actual
            //   user-facing key, and stores a bunch of extra stuff.
            [[nodiscard]] AsyncSlot ToPublicSlotDesc(BasicAsyncKey resulting_key) const
            {
                // The slot must not be free.
                assert(!SlotIsFree());

                return AsyncSlot{
                    .key = resulting_key,
                    .stream = &stream,
                };
            }

            #ifdef _WIN32
            // Returns true if async operation currently runs on this slot. Unlike `IsAsyncOperationInProgress()`,
            //   this should update in real time.
            [[nodiscard]] bool IsAsyncOperationTrulyInProgress_Win() const
            {
                if (!(key_and_data.raw_value & detail::asynckey_active_async_op_bit))
                    return false;

                // This is basically what `HasOverlappedIoCompleted()` macro expands to, but using `std::atomic_ref` acquire load,
                //   instead of a data-racy regular load.
                // And this is also inverted compared to the macro, of course.
                return DWORD(std::atomic_ref<decltype(stable->ovl.Internal)>(stable->ovl.Internal).load(std::memory_order_acquire)) == STATUS_PENDING;
            }

            // Send cancellation request to this stream. Does nothing if no operation is in progress.
            // You can check `IsAsyncOperationTrulyInProgress_Win()` before calling this as an optimization.
            // Not doing it inside this function, because you can share this check between this function and `BlockUntilFinished_Win()`.
            // This intentionally doesn't touch `asynckey_active_async_op_bit`.
            void SendCancellation_Win()
            {
                if (!(key_and_data.raw_value & detail::asynckey_active_async_op_bit))
                    return; // No operation in progress.

                // Not checking `IsAsyncOperationTrulyInProgress_Win()`. See the comment on this function.

                [[maybe_unused]] bool ok = CancelIoEx(stream.Handle(), &stable->ovl);
                assert(ok);
            }

            // Blocks until the async operation on this stream (if any) finishes.
            // You may want to call `SendCancellation_Win()` before this, and wrap both in a `IsAsyncOperationTrulyInProgress_Win()` check.
            // This intentionally doesn't touch `asynckey_active_async_op_bit`.
            void BlockUntilFinished_Win()
            {
                // The output parameter is apparently not optional, so need a dummy variable.
                DWORD num_bytes_transferred = 0;

                // Apparently `GetOverlappedResult()` doesn't distinguish between own errors and the underlying IO errors.
                // So if it returns false, we need to check with `IsAsyncOperationTrulyInProgress_Win()`
                //   that the underlying operation has actually completed.
                bool ok = GetOverlappedResult(stream.Handle(), &stable->ovl, &num_bytes_transferred, /*blocking wait:*/true);

                if (!ok && IsAsyncOperationTrulyInProgress_Win())
                {
                    assert(false); // Why did `GetOverlappedResult()` not stop the async operation?

                    // I think we can't just do nothing, since the `OVERLAPPED` can be still modified from another thread.
                    // Wait for it to get unstuck.
                    // In theory, only the latest (successful) `IsAsyncOperationTrulyInProgress_Win()` needs to be an acquire load,
                    //   but there's little point in juggling the memory orders here.
                    do
                        std::this_thread::sleep_for(std::chrono::milliseconds(1));
                    while (IsAsyncOperationTrulyInProgress_Win());
                }
            }
            #endif
        };

        // Returns null if the key is invalid.
        // An unoccupied slot counts as an invalid key.
        [[nodiscard]] Slot *GetSlotByKey(BasicAsyncKey key)
        {
            std::size_t i = key.Index();
            if (i >= state.slots.size())
                return nullptr; // Index out of range.

            Slot &slot = state.slots[i];

            // Those bits must be equal in the key and in the slot.
            // Since this includes `asynckey_stream_kind_mask`, it also makes sure that the slot is not free, and has the correct stream type. We
            //   intentionally don't assert on this, since it causes problems when removing streams with active async ops from a manager.
            static constexpr detail::asynckey_type compared_bits = detail::asynckey_generation_counter_mask | detail::asynckey_stream_kind_mask;

            if ((slot.key_and_data.raw_value & compared_bits) != (key.raw_value & compared_bits))
                return nullptr; // Generation counter mismatch, or stream kind mismatch.

            return &slot;
        }
        [[nodiscard]] const Slot *GetSlotByKey(BasicAsyncKey key) const
        {
            return const_cast<AsyncManager &>(*this).GetSlotByKey(key);
        }

        struct AddLowResult
        {
            // Both fields are intended to be null or not null at the same timie.

            BasicAsyncKey key;
            Slot *slot = nullptr;
        };

        // This is a generic version for any async streams. You normally don't want this one, mainly for internal use.
        // Returns a falsey instsance on failure.
        [[nodiscard]] AddLowResult AddLow(detail::asynckey_type stream_kind_bits, BasicAsyncIoStream &&stream)
        {
            AddLowResult ret;

            // `stream_kind_bits` must only contain the bits in the stream kind mask, and those bits can't be all zeroes.
            assert(stream_kind_bits != 0 && !(stream_kind_bits & ~detail::asynckey_stream_kind_mask));

            // Do nothing if the manager itself is in an error state.
            // This is a nice thing to do, since we can add errors to the manager below (when inserting an errored stream).
            if (HasError())
                return ret;

            // Check inserted stream for errors.
            if (stream.HasError())
            {
                // For this class we don't overwrite `*this` on failure. Destroying the old instance involves a bunch of WinAPI calls,
                //   feels wrong to force that on error.
                error_string = "Bad stream inserted: " + stream.ErrorMessage();
                return ret;
            }

            // Check inserted stream for being null.
            if (!stream)
            {
                error_string = "Null stream inserted.";
                return ret;
            }

            // Find a free slot or create a new one. Also determine the key.
            if (state.free_slot_index != detail::asynckey_index_mask)
            {
                // We have a free slot.

                ret.slot = &state.slots[state.free_slot_index];

                // Assemble the resulting key.
                ret.key.raw_value = state.free_slot_index;
                ret.key.raw_value |= ret.slot->key_and_data.raw_value & detail::asynckey_generation_counter_mask;

                // Update the free list.
                state.free_slot_index = ret.slot->key_and_data.raw_value & detail::asynckey_index_mask;
                #ifdef _WIN32
                // Zero the index in the slot. We only need to preserve the generation counter.
                // On POSIX we instead write all ones here (which is handled below),
                //   and replace that with a dense index when an async operation is active on the slot.
                ret.slot->key_and_data.raw_value &= ~detail::asynckey_index_mask;
                #endif

                // We expect some bits to be unset in free slots.
                assert(ret.slot->SlotIsFree());
                assert(!(ret.slot->key_and_data.raw_value & detail::asynckey_active_async_op_bit));
            }
            else
            {
                // We have no free slots, need a new one.

                // The bits outside of the index are left zeroed: free slot bit is false, and the generation is zero.
                ret.key.raw_value = detail::asynckey_type(state.slots.size());
                if (ret.key.raw_value & ~detail::asynckey_index_mask)
                {
                    // How did you get an index so large?
                    assert(false);
                    error_string = "Too many streams inserted into an async manager.";
                    ret = {};
                    return ret;
                }

                ret.slot = &state.slots.emplace_back();

                // Store the generation counter, which is zero. Not storing any index.
                // Below we also add other stuff there.
                ret.slot->key_and_data.raw_value = 0;

                // This can't really be lazy. We'll need it to exist on the first read/write operation, even if it ends up not being delayed.
                // So no point in being lazy with this.
                ret.slot->stable = std::make_unique<Slot::Stable>();
            }

            // Write the slot kind. This also marks the slot as non-free
            ret.slot->key_and_data.raw_value |= stream_kind_bits;
            ret.key.raw_value |= stream_kind_bits;

            #ifndef _WIN32
            // On POSIX, write all ones into the index. This is replaced with dense index when an async operation is active.
            ret.slot->key_and_data.raw_value |= detail::asynckey_index_mask;
            #endif

            // Save the stream.
            ret.slot->stream = std::move(stream);

            // Create the IOCP on the first stream insertion.
            // We could do something clever here and merge the branches, but it's easier not to.
            if (!state.iocp_handle)
            {
                // Apparently the number of threads controls how many threads can poll the IOCP for completed tasks.
                // It's not entirely clear from the docs, but apparently the first poll attaches the thread to the IOCP,
                //   so other threads then can't poll it, even if the original thread is not actively doing it right now.
                state.iocp_handle = CreateIoCompletionPort(ret.slot->stream.Handle(), nullptr, ret.key.raw_value, /*max num threads:*/1);

                // Returns null on failure, not `INVALID_HANDLE_VALUE`.
                if (!state.iocp_handle)
                {
                    assert(false);
                    error_string = "`CreateIoCompletionPort()` failed to create IOCP: " + detail::WinApiErrorToString(GetLastError());
                    ret = {};
                    return ret;
                }
            }
            else
            {
                // `NumberOfConcurrentThreads` (I'm passing `0` here) should be ignored here, since we passed a non-null `ExistingCompletionPort`.
                HANDLE result = CreateIoCompletionPort(ret.slot->stream.Handle(), state.iocp_handle, ret.key.raw_value, 0);

                if (!result)
                {
                    assert(false);
                    error_string = "`CreateIoCompletionPort()` failed to add handle to an existing IOCP: " + detail::WinApiErrorToString(GetLastError());
                    ret = {};
                    return ret;
                }

                assert(result == state.iocp_handle);
            }

            // Check that neither the returned key nor `slot->key` have any weird bits set.
            assert(!((ret.slot->key_and_data.raw_value | ret.key.raw_value) & detail::asynckey_active_async_op_bit));

            // Increment filled slot counter.
            state.num_filled_slots++;

            return ret;
        }

        struct State
        {
            std::vector<Slot> slots;

            // The index of one of free slots in `slots`, or `detail::asynckey_index_mask` (all ones in the index bits) if
            //   all slots are filled (then we'll grow `slots` to add more free slots).
            // When this is not `detail::asynckey_index_mask`, there's a free list of slots involved (using the index bits in slots,
            //   with the last one in the chain having those bits set to all ones, i.e. this `detail::asynckey_index_mask`).
            // The type here matches the type of `BasicAsyncKey::raw_value`.
            detail::asynckey_type free_slot_index = detail::asynckey_index_mask;

            // Aka `Size()`. This is how many slots are filled. Between 0 and `slots.size()` inclusive.
            std::size_t num_filled_slots = 0;


            #ifdef _WIN32
            // It doesn't matter if we use `nullptr` or `INVALID_HANDLE_VALUE` here, but this must be consistent with a few other places in this class.
            HANDLE iocp_handle = nullptr;

            // Aka `NumActiveAsyncOps()`. This is how many async operations are active. Between 0 and `num_filled_slots` inclusive.
            // On POSIX we use `poll_array.size()` instead.
            std::size_t num_active_async_ops = 0;
            #else
            std::vector<pollfd> poll_array;

            // Maps indices in `poll_array` to indices in `slots`.
            // This should have the same size as `poll_array`.
            std::vector<detail::asynckey_type> poll_to_slot_indices;

            // This iterates through `poll_array` when `GetSingleEvent()` is called.
            // Note that erasing
            std::size_t poll_index = 0;
            #endif
        };
        State state;
    };
}


// Implement `std::hash` functions declared earlier:

inline std::size_t std::hash<em::Proc::BasicIoStream>::operator()(const em::Proc::BasicIoStream &stream) const
{
    return std::hash<em::Proc::BasicIoStream::handle_t>{}(stream.Handle());
}
