// Usage:  async_output [stderr_closure_delay_ms] -- argv...
// Starts program `argv...` with async pipes attached to `stdout` and `stderr`, and also with a process stream attached to it,
//   and logs everything that happens to those pipes.
// If `stderr_closure_delay_ms` is specified, then sleeps this much after the initial IO, then closes the `stderr` pipe (not closing it
//   if this parameter is not specified).

#include <em/process.hpp>

#include <iostream>
#include <stdexcept>
#include <utility>

int main(int, char **argv)
{
    argv++;

    auto ConsumeArg = [&]() -> std::string_view
    {
        if (!*argv)
            throw std::runtime_error("Not enough arguments.");
        return std::string_view(*argv++);
    };

    std::string_view arg = ConsumeArg();

    if (arg != "--")
        throw std::runtime_error("Expected `--`.");

    em::Proc::AsyncOutputStream in;

    em::Proc::Params params;
    params.command = argv;
    em::Proc::MakePipe(in, params.stream_stdin);

    em::Proc::AsyncProcessStream proc_stream;
    em::Proc::Process proc(std::move(params), &proc_stream);
    proc.ThrowError();

    em::Proc::AsyncManager m;
    em::Proc::AsyncOutputKey key_in = m.Add(std::move(in));
    m.ThrowError();

    std::string str;
    for (std::size_t i = 0; i < 15000; i++)
    {
        if (i > 0)
            str += ' ';
        str += std::to_string(i);
    }

    std::size_t pos = 0;

    bool first_write = true;

    auto HandleStream = [&]()
    {
        while (true)
        {
            em::Proc::AsyncResult result = m.WriteUnbuffered(key_in, str, pos);

            switch (result.result)
            {
              case em::Proc::IoResult::ok:
                if (std::exchange(first_write, false) && result.result == em::Proc::IoResult::ok)
                {
                    // Huh. On Windows (on Wine at least) this seems to send all bytes at once, even though they shouldn't fit into a pipe buffer.
                    // That's even if the target process reads one byte first, and then the rest (which should block direct transfer to that process
                    //   without a buffer).
                    // Very mysterious.
                    std::cout << "First write processed " << pos << "/" << str.size() << " bytes\n";
                }
                break;
              case em::Proc::IoResult::not_ready:
                std::cout << "became async (" << m.NumActiveAsyncOps() << " total)\n";
                return; // Became async.
              case em::Proc::IoResult::end_of_buffer:
                m.Remove(key_in);
                std::cout << "closing the stream from our side\n";
                return;
              case em::Proc::IoResult::end_of_stream:
                throw std::runtime_error("Pipe detached by the subprocess, didn't expect that.");
              case em::Proc::IoResult::error:
                std::cout << "error: " << result.stream->ErrorMessage() << '\n';
                m.Remove(key_in);
                return;
            }
        }
    };

    HandleStream();

    for (auto e : m.GetEvents(-1))
    {
        if (e.key != key_in)
            throw std::runtime_error("Got wrong key from the event.");
        std::cout << "became sync (" << m.NumActiveAsyncOps() << " total)\n";
        HandleStream();
    }
    m.ThrowError();

    std::cout << "Remaining async ops: " << m.NumActiveAsyncOps() << '\n';
}
