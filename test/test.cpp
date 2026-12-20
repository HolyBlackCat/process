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
    if (!out_key)
    {
        std::cout << "Failed to insert stdout into the manager: " << m.ErrorMessage() << '\n';
        return 1;
    }
    em::Proc::AsyncInputKey err_key = m.Add(std::move(err));
    if (!err_key)
    {
        std::cout << "Failed to insert stderr into the manager: " << m.ErrorMessage() << '\n';
        return 1;
    }

    std::string stream_names[2];
    stream_names[out_key.GetIndex()] = "stdout";
    stream_names[err_key.GetIndex()] = "stderr";

    char stream_buffers[2][5];
    auto HandleStream = [&](em::Proc::AsyncInputKey key)
    {
        std::size_t pos = 0;

        auto Flush = [&]
        {
            if (pos == 0)
                return;

            std::cout << stream_names[key.GetIndex()] << " sync message: `" << std::string_view(stream_buffers[key.GetIndex()], pos) << "`\n";
            pos = 0;
        };

        while (true)
        {
            em::Proc::IoResult result = m.ReadUnbuffered(key, stream_buffers[key.GetIndex()], pos);
            switch (result)
            {
              case em::Proc::IoResult::ok:
                break;
              case em::Proc::IoResult::not_ready:
                Flush();
                std::cout << stream_names[key.GetIndex()] << " became async\n";
                return; // Became async.
              case em::Proc::IoResult::end_of_buffer:
                Flush();
                break;
              case em::Proc::IoResult::end_of_stream:
                Flush();
                std::cout << stream_names[key.GetIndex()] << " sync EOF\n";
                m.Remove(key);
                return;
              case em::Proc::IoResult::error:
                Flush();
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
          case em::Proc::IoResult::ok:
            {
                std::cout << stream_names[e.key.GetIndex()] << " async message: `" << std::string_view(stream_buffers[e.key.GetIndex()], e.num_bytes) << "`\n";

                em::Proc::AsyncInputKey key;
                key.BasicAsyncKey::operator=(e.key);
                HandleStream(key);
            }
            break;
          case em::Proc::IoResult::not_ready:
          case em::Proc::IoResult::end_of_buffer:
            assert(false);
            break;
          case em::Proc::IoResult::end_of_stream:
            if (e.num_bytes > 0)
                std::cout << stream_names[e.key.GetIndex()] << " async EOF message: `" << std::string_view(stream_buffers[e.key.GetIndex()], e.num_bytes) << "`\n";
            std::cout << stream_names[e.key.GetIndex()] << " async EOF\n";
            m.Remove(e.key);
            break;
          case em::Proc::IoResult::error: break;
            std::cout << stream_names[e.key.GetIndex()] << " async error: " << e.stream->ErrorMessage() << '\n';
            m.Remove(e.key);
            break;
        }
    }
    if (m.HasError())
        std::cout << "Manager error: " << m.ErrorMessage() << '\n';
}
