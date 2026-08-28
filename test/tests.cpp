#include <catch2/catch_test_macros.hpp>
#include <cerrno>
#include <libbdg/error.hpp>
#include <libbdg/process.hpp>
#include <sys/types.h>
#include <sys/wait.h>

#include <signal.h>

using namespace bdg;

namespace {
bool process_exists(pid_t pid) {
	auto ret = kill(pid, 0);
	return ret != -1 and errno != ESRCH;
}
} // namespace

TEST_CASE("process::launch success", "[process]") {
	auto proc = process::launch("/bin/cat");
	REQUIRE(process_exists(proc->pid()));

	kill(proc->pid(), SIGKILL);
	waitpid(proc->pid(), nullptr, 0);
}

TEST_CASE("process::launch no such program", "[process]") {
	REQUIRE_THROWS_AS(process::launch("WRONG_PID"), error);
}
