// Usage:  async_output [stderr_closure_delay_ms] -- argv...
// Starts program `argv...` with async pipes attached to `stdout` and `stderr`, and also with a process stream attached to it,
//   and logs everything that happens to those pipes.
// If `stderr_closure_delay_ms` is specified, then sleeps this much after the initial IO, then closes the `stderr` pipe (not closing it
//   if this parameter is not specified).

#include <em/process.hpp>

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <thread>

int main(int, char **argv)
{
    argv++;

    auto ConsumeArg = [&]() -> std::string_view
    {
        if (!*argv)
            throw std::runtime_error("Not enough arguments.");
        return std::string_view(*argv++);
    };

    int stderr_close_delay = -1;

    std::string_view arg = ConsumeArg();
    if (arg != "--")
    {
        if (arg.empty() || arg.size() > 4 || !std::all_of(arg.begin(), arg.end(), [](char ch){return ch >= '0' && ch <= '9';}))
            throw std::runtime_error("The argument must be a number of milliseconds, 1 to 4 digits.");
        stderr_close_delay = std::atoi(arg.data());

        arg = ConsumeArg();
    }

    if (arg != "--")
        throw std::runtime_error("Expected `--`, possibly after the `stderr` closure delay.");

    em::Proc::AsyncInputStream out, err;

    em::Proc::Params params;
    params.command = argv;
    em::Proc::MakePipe(params.stream_stdout, out);
    em::Proc::MakePipe(params.stream_stderr, err);

    em::Proc::AsyncProcessStream proc_stream;
    em::Proc::Process proc(std::move(params), &proc_stream);
    proc.ThrowError();

    em::Proc::AsyncManager m;
    em::Proc::AsyncInputKey out_key = m.Add(std::move(out));
    em::Proc::AsyncInputKey err_key = m.Add(std::move(err));
    std::cout << "Initial async ops: " << m.NumActiveAsyncOps() << '\n';
    em::Proc::AsyncProcessStreamResult proc_res = m.AddProcessStream(std::move(proc_stream));
    std::cout << "After inserting process: " << m.NumActiveAsyncOps() << '\n';
    if (proc_res)
        proc_res.stream->ThrowError();
    m.ThrowError();

    std::string stream_names[2];
    stream_names[out_key.Index()] = "stdout";
    stream_names[err_key.Index()] = "stderr";

    struct InputStreamEntry
    {
        char buffer[5];
        std::size_t pos = 0;
        std::size_t start_pos = 0;
    };

    InputStreamEntry input_streams[2];

    auto FlushStream = [&](em::Proc::AsyncInputKey key, bool is_partial = false)
    {
        InputStreamEntry &entry = input_streams[key.Index()];

        if (entry.pos == entry.start_pos)
            return;

        std::cout << stream_names[key.Index()] << " message: `" << std::string_view(entry.buffer + entry.start_pos, entry.pos - entry.start_pos) << "`\n";

        if (is_partial && entry.pos < std::size(entry.buffer))
        {
            entry.start_pos = entry.pos;
        }
        else
        {
            entry.pos = 0;
            entry.start_pos = 0;
        }
    };

    auto HandleStream = [&](em::Proc::AsyncInputKey key)
    {
        InputStreamEntry &entry = input_streams[key.Index()];
        while (true)
        {
            em::Proc::AsyncResult result = m.ReadUnbuffered(key, entry.buffer, entry.pos);
            switch (result.result)
            {
              case em::Proc::IoResult::ok:
                break;
              case em::Proc::IoResult::not_ready:
                FlushStream(key, true);
                std::cout << stream_names[key.Index()] << " became async (" << m.NumActiveAsyncOps() << " total)\n";
                return; // Became async.
              case em::Proc::IoResult::end_of_buffer:
                FlushStream(key);
                break;
              case em::Proc::IoResult::end_of_stream:
                FlushStream(key);
                std::cout << stream_names[key.Index()] << " EOF\n";
                m.Remove(key);
                return;
              case em::Proc::IoResult::error:
                std::cout << stream_names[key.Index()] << " error: " << result.stream->ErrorMessage() << '\n';
                m.Remove(key);
                return;
            }
        }
    };

    HandleStream(out_key);
    HandleStream(err_key);

    if (stderr_close_delay >= 0)
    {
        if (stderr_close_delay > 0)
            std::this_thread::sleep_for(std::chrono::milliseconds(stderr_close_delay));

        m.Remove(err_key);

        std::cout << "After removing element: " << m.NumActiveAsyncOps() << '\n';
    }

    for (auto e : m.GetEvents(-1))
    {
        if (auto inp = e.GetInputKey())
        {
            std::cout << stream_names[e.key.Index()] << " became sync (" << m.NumActiveAsyncOps() << " total)\n";
            HandleStream(inp);
        }
        else if (e.key.IsProcess())
        {
            e.stream->ThrowError();
            m.Remove(e.key);

            std::cout << "proc EOF\n";
        }
    }
    m.ThrowError();

    std::cout << "Remaining async ops: " << m.NumActiveAsyncOps() << '\n';
}
