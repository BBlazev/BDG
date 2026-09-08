#ifndef BDG_PIPE_HPP
#define BDG_PIPE_HPP

#include <vector>
#include <cstddef>

namespace bdg
{
    class pipe{
    public:
        explicit pipe(bool close_on_exec);
        ~pipe();

        pipe(const pipe&) = delete;
        pipe(pipe&&) = delete;
        pipe& operator=(const pipe&) = delete;
        pipe& operator=(pipe&&) = delete;

        int get_read(){return fds[read_fd];}
        int get_write(){return fds[write_fd];}
        int release_read();
        int release_write();
        void close_read();
        void close_write();

        std::vector<std::byte> read();
        void write(std::byte* from, std::size_t bytes);

    private:
        static constexpr unsigned int read_fd = 0;
        static constexpr unsigned int write_fd = 1;
        int fds[2];
    };
} // namespace bdg



#endif
