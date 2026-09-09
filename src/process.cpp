#include <cstring>
#include <libbdg/error.hpp>
#include <libbdg/pipe.hpp>
#include <libbdg/process.hpp>
#include <sys/ptrace.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include <iostream>

void exit_with_perror(bdg::pipe& channel, std::string const& prefix) {
	auto msg = prefix + ": " + std::strerror(errno);
	channel.write(reinterpret_cast<std::byte*>(msg.data()), msg.size());
	exit(-1);
}

std::unique_ptr<bdg::process> bdg::process::launch(std::filesystem::path path) {

	pipe channel(/*close_on_exec=*/true);
	pid_t pid;
	if ((pid = fork()) < 0) {
		error::send_errno("Fork failed");
	}

	if (pid == 0) {
		channel.close_read();
		if (ptrace(PTRACE_TRACEME, 0, nullptr, nullptr) < 0) {
			exit_with_perror(channel, "Tracing failed");
		}
		if (execlp(path.c_str(), path.c_str(), nullptr) < 0) {
			exit_with_perror(channel, "Exec failed");
		}
	}

	channel.close_write();
	auto data = channel.read();
	channel.close_read();

	if (data.size() > 0) {
		waitpid(pid, nullptr, 0);
		auto chars = reinterpret_cast<char*>(data.data());
		error::send(std::string(chars, chars + data.size()));
	}

	std::unique_ptr<process> proc(new process(pid, true));
	proc->wait_on_signal();

	return proc;
}

std::unique_ptr<bdg::process> bdg::process::attach(pid_t pid) {
	if (pid == 0) {
		error::send("Invalid PID");
	}

	if (ptrace(PTRACE_ATTACH, pid, nullptr, nullptr) < 0) {
		error::send_errno("Could not attach");
	}

	std::unique_ptr<process> proc(new process(pid, false));
	proc->wait_on_signal();
	return proc;
}

bdg::process::~process() {
	if (pid_ != 0) {
		int status;
		if (state_ == process_state::RUNNING) {
			kill(pid_, SIGSTOP);
			waitpid(pid_, &status, 0);
		}
		ptrace(PTRACE_DETACH, pid_, nullptr, nullptr);
		kill(pid_, SIGCONT);

		if (terminate_on_end) {
			kill(pid_, SIGKILL);
			waitpid(pid_, &status, 0);
		}
	}
}

void bdg::process::resume() {
	if (ptrace(PTRACE_CONT, pid_, nullptr, nullptr) < 0) {
		error::send_errno("Could not resume");
	}
	state_ = process_state::RUNNING;
}

bdg::stop_reason::stop_reason(int wait_status) {
	if (WIFEXITED(wait_status)) {
		reason = process_state::EXITED;
		info = WEXITSTATUS(wait_status);
	} else if (WIFSIGNALED(wait_status)) {
		reason = process_state::TERMINATED;
		info = WTERMSIG(wait_status);
	} else if (WIFSTOPPED(wait_status)) {
		reason = process_state::STOPPED;
		info = WSTOPSIG(wait_status);
	}
}

bdg::stop_reason bdg::process::wait_on_signal() {
	int wait_status;
	int options = 0;

	if (waitpid(pid_, &wait_status, options) < 0) {
		error::send_errno("waitpid failed");
	}
	stop_reason reason(wait_status);
	state_ = reason.reason;
	return reason;
}

void bdg::process::print_stop_reason(const bdg::process& process, bdg::stop_reason reason) {
	std::cout << "Process -> " << process.pid() << ' ';
	switch (reason.reason) {
	case process_state::EXITED:
		std::cout << "Exited with status: " << static_cast<int>(reason.info);
		break;
	case process_state::TERMINATED:
		std::cout << "Terminated with signal: " << sigabbrev_np(reason.info);
		break;
	case process_state::STOPPED:
		std::cout << "Stopped with signal: " << sigabbrev_np(reason.info);
		break;
	}
	std::cout << std::endl;
}
