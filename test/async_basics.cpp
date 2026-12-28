#include <em/process.hpp>

#include <iterator>
#include <stdexcept>
#include <string>

// Check iterator category for `AsyncManager::EventRange::Iterator`. Must be exactly `input_iterator`.

// C++20 ranges:
static_assert(std::input_iterator<em::Proc::AsyncManager::EventRange::Iterator>);
static_assert(!std::forward_iterator<em::Proc::AsyncManager::EventRange::Iterator>);

// Pre-C++20:
static_assert(std::is_same_v<std::iterator_traits<em::Proc::AsyncManager::EventRange::Iterator>::iterator_category, std::input_iterator_tag>);


void Check(bool cond, int line = __builtin_LINE())
{
    if (!cond)
        throw std::runtime_error(__FILE__ ":" + std::to_string(line) + ": Test assertion failed.");
}

void CheckEq(const auto &a, decltype(a) b, int line = __builtin_LINE())
{
    if (a != b)
        throw std::runtime_error(__FILE__ ":" + std::to_string(line) + ": Not equal: `" + std::to_string(a) + "` != `" + std::to_string(b) + "`.");
}

em::Proc::AsyncOutputStream MakeDummyStream()
{
    return em::Proc::OpenAsyncOutputFile(
        #ifdef _WIN32
        R"(\\.\NUL)",
        #else
        "/dev/null",
        #endif
        em::Proc::Inherit::no,
        em::Proc::ExistingFile::overwrite,
        false,
        em::Proc::OutputFileFlags::no_append
    );
}

int main()
{
    em::Proc::AsyncManager m;
    Check(!m.HasError());
    CheckEq(m.Capacity(), 0);
    CheckEq(m.Size(), 0);

    em::Proc::BasicAsyncKey k1 = m.Add(MakeDummyStream());
    Check(!m.HasError());
    CheckEq(m.Capacity(), 1);
    CheckEq(m.Size(), 1);
    CheckEq(k1.raw_value, 0 | em::Proc::detail::asynckey_stream_kind_output);

    em::Proc::BasicAsyncKey k2 = m.Add(MakeDummyStream());
    Check(!m.HasError());
    CheckEq(m.Capacity(), 2);
    CheckEq(m.Size(), 2);
    CheckEq(k2.raw_value, 1 | em::Proc::detail::asynckey_stream_kind_output);

    em::Proc::BasicAsyncKey k3 = m.Add(MakeDummyStream());
    Check(!m.HasError());
    CheckEq(m.Capacity(), 3);
    CheckEq(m.Size(), 3);
    CheckEq(k3.raw_value, 2 | em::Proc::detail::asynckey_stream_kind_output);

    Check(m.Remove(k2));
    Check(!m.HasError());
    CheckEq(m.Capacity(), 3);
    CheckEq(m.Size(), 2);

    Check(m.Remove(k1));
    Check(!m.HasError());
    CheckEq(m.Capacity(), 3);
    CheckEq(m.Size(), 1);

    k1 = m.Add(MakeDummyStream());
    Check(!m.HasError());
    CheckEq(m.Capacity(), 3);
    CheckEq(m.Size(), 2);
    CheckEq(k1.raw_value, std::uintptr_t(1) << em::Proc::detail::asynckey_generation_counter_offset | 0 | em::Proc::detail::asynckey_stream_kind_output);

    k2 = m.Add(MakeDummyStream());
    Check(!m.HasError());
    CheckEq(m.Capacity(), 3);
    CheckEq(m.Size(), 3);
    CheckEq(k2.raw_value, std::uintptr_t(1) << em::Proc::detail::asynckey_generation_counter_offset | 1 | em::Proc::detail::asynckey_stream_kind_output);

    em::Proc::BasicAsyncKey k4 = m.Add(MakeDummyStream());
    Check(!m.HasError());
    CheckEq(m.Capacity(), 4);
    CheckEq(m.Size(), 4);
    CheckEq(k4.raw_value, 3 | em::Proc::detail::asynckey_stream_kind_output);
}
