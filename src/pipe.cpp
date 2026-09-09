#include <cstring>
#include <fcntl.h>
#include <libbdg/error.hpp>
#include <libbdg/pipe.hpp>
#include <unistd.h>

#include <utility>

bdg::pipe::pipe(bool close_on_exec) {
	if (pipe2(fds, close_on_exec ? O_CLOEXEC : 0) < 0) {
		error::send_errno("Pipe creation failed");
	}
}

bdg::pipe::~pipe() {
	close_read();
	close_write();
}

int bdg::pipe::release_read() {
	return std::exchange(fds[read_fd], -1);
}

int bdg::pipe::release_write() {
	return std::exchange(fds[write_fd], -1);
}

void bdg::pipe::close_write() {
	if (fds[write_fd] != -1) {
		close(fds[write_fd]);
		fds[write_fd] = -1;
	}
}

void bdg::pipe::close_read() {
	if (fds[read_fd] != -1) {
		close(fds[read_fd]);
		fds[read_fd] = -1;
	}
}

std::vector<std::byte> bdg::pipe::read() {
	char buf[1024];
	int chars_read;

	if ((chars_read = ::read(fds[read_fd], buf, sizeof(buf))) < 0) {
		error::send_errno("Couldnt read from pipe");
	}

	auto bytes = reinterpret_cast<std::byte*>(buf);
	return std::vector<std::byte>(bytes, bytes + chars_read);
}

void bdg::pipe::write(std::byte* from, std::size_t bytes) {
	if (::write(fds[write_fd], from, bytes) < 0)
		error::send_errno("Couldnt write to pipe");
}
