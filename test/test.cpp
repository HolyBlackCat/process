#include <em/process.hpp>
#include <iostream>

int main(int, char **argv)
{
    em::Proc::AsyncInputStream out, err;

    em::Proc::Params params;
    params.command = argv + 1;
    em::Proc::MakePipe(params.stream_stdout, out);
    em::Proc::MakePipe(params.stream_stderr, err);

    em::Proc::AsyncProcessStream proc_stream;
    em::Proc::Process proc(std::move(params), &proc_stream);
    proc.ThrowError();

    em::Proc::AsyncManager m;
    em::Proc::AsyncInputKey out_key = m.Add(std::move(out));
    em::Proc::AsyncInputKey err_key = m.Add(std::move(err));
    em::Proc::AsyncProcessStreamResult proc_res = m.AddProcessStream(std::move(proc_stream));
    if (proc_res)
        proc_res.stream->ThrowError();
    m.ThrowError();

    std::string stream_names[3];
    stream_names[out_key.Index()] = "stdout";
    stream_names[err_key.Index()] = "stderr";
    stream_names[proc_res.key.Index()] = "proc";

    char stream_buffers[2][5];
    std::size_t stream_positions[2]{};

    auto FlushStream = [&](em::Proc::AsyncInputKey key)
    {
        std::size_t &pos = stream_positions[key.Index()];

        if (pos == 0)
            return;

        std::cout << stream_names[key.Index()] << " message: `" << std::string_view(stream_buffers[key.Index()], pos) << "`\n";
        pos = 0;
    };

    auto HandleStream = [&](em::Proc::AsyncInputKey key)
    {
        std::size_t &pos = stream_positions[key.Index()];

        while (true)
        {
            em::Proc::AsyncResult result = m.ReadUnbuffered(key, stream_buffers[key.Index()], pos);
            switch (result.result)
            {
              case em::Proc::IoResult::ok:
                break;
              case em::Proc::IoResult::not_ready:
                std::cout << stream_names[key.Index()] << " became async\n";
                return; // Became async.
              case em::Proc::IoResult::end_of_buffer:
                FlushStream(key);
                break;
              case em::Proc::IoResult::end_of_stream:
                FlushStream(key);
                std::cout << stream_names[key.Index()] << " sync EOF\n";
                m.Remove(key);
                return;
              case em::Proc::IoResult::error:
                std::cout << stream_names[key.Index()] << " sync error: " << result.stream->ErrorMessage() << '\n';
                m.Remove(key);
                return;
            }
        }
    };

    HandleStream(out_key);
    HandleStream(err_key);

    for (auto e : m.GetEvents(-1))
    {
        switch (e.result)
        {
          case em::Proc::AsyncIoResult::ok:
            std::cout << stream_names[e.key.Index()] << " became sync\n";
            stream_positions[e.key.Index()] += e.num_bytes;
            HandleStream(e.GetInputKey());
            break;
          case em::Proc::AsyncIoResult::end_of_stream:
            if (auto inp = e.GetInputKey())
                FlushStream(inp);
            std::cout << stream_names[e.key.Index()] << " async EOF\n";
            m.Remove(e.key);
            break;
          case em::Proc::AsyncIoResult::error:
            std::cout << stream_names[e.key.Index()] << " async error: " << e.stream->ErrorMessage() << '\n';
            m.Remove(e.key);
            break;
        }
    }
    m.ThrowError();
}
