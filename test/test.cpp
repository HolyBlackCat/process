#include <em/process.hpp>
#include <iostream>

int main(int, char **argv)
{
    em::Proc::AsyncInputStream out, err;

    em::Proc::Params params;
    params.command = argv + 1;
    em::Proc::MakePipe(params.stream_stdout, out);
    em::Proc::MakePipe(params.stream_stderr, err);

    em::Proc::Process proc = std::move(params);
    proc.ThrowError();

    em::Proc::AsyncManager m;
    em::Proc::AsyncInputKey out_key = m.Add(std::move(out));
    em::Proc::AsyncInputKey err_key = m.Add(std::move(err));
    m.ThrowError();

    std::string stream_names[2];
    stream_names[out_key.GetIndex()] = "stdout";
    stream_names[err_key.GetIndex()] = "stderr";

    char stream_buffers[2][5];
    std::size_t stream_positions[2]{};

    auto FlushStream = [&](em::Proc::AsyncInputKey key)
    {
        std::size_t &pos = stream_positions[key.GetIndex()];

        if (pos == 0)
            return;

        std::cout << stream_names[key.GetIndex()] << " message: `" << std::string_view(stream_buffers[key.GetIndex()], pos) << "`\n";
        pos = 0;
    };

    auto HandleStream = [&](em::Proc::AsyncInputKey key)
    {
        std::size_t &pos = stream_positions[key.GetIndex()];

        while (true)
        {
            em::Proc::IoResult result = m.ReadUnbuffered(key, stream_buffers[key.GetIndex()], pos);
            switch (result)
            {
              case em::Proc::IoResult::ok:
                break;
              case em::Proc::IoResult::not_ready:
                std::cout << stream_names[key.GetIndex()] << " became async\n";
                return; // Became async.
              case em::Proc::IoResult::end_of_buffer:
                FlushStream(key);
                break;
              case em::Proc::IoResult::end_of_stream:
                FlushStream(key);
                std::cout << stream_names[key.GetIndex()] << " sync EOF\n";
                m.Remove(key);
                return;
              case em::Proc::IoResult::error:
                std::cout << stream_names[key.GetIndex()] << " sync error: " << m.GetStream(key)->ErrorMessage() << '\n';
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
            {
                std::cout << stream_names[e.key.GetIndex()] << " became sync\n";

                stream_positions[e.key.GetIndex()] += e.num_bytes;

                em::Proc::AsyncInputKey key;
                key.BasicAsyncKey::operator=(e.key);
                HandleStream(key);
            }
            break;
          case em::Proc::AsyncIoResult::end_of_stream:
            {
                em::Proc::AsyncInputKey key;
                key.BasicAsyncKey::operator=(e.key);
                FlushStream(key);

                std::cout << stream_names[e.key.GetIndex()] << " async EOF\n";
                m.Remove(e.key);
            }
            break;
          case em::Proc::AsyncIoResult::error:
            std::cout << stream_names[e.key.GetIndex()] << " async error: " << e.stream->ErrorMessage() << '\n';
            m.Remove(e.key);
            break;
        }
    }
    m.ThrowError();
}
