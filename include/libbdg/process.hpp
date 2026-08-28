#ifndef BDG_PROCESS_HPP
#define BDG_PROCESS_HPP

#include <filesystem>
#include <memory>
#include <sys/types.h>

enum class process_state { STOPPED, RUNNING, EXITED, TERMINATED };

namespace bdg {

struct stop_reason {
  stop_reason(int wait_status);

  process_state reason;
  std::uint8_t info;
};

class process {
public:
  process() = delete;
  process(const process &) = delete;
  process &operator=(const process &) = delete;

  ~process();

  process_state state() const { return state_; }

  static std::unique_ptr<process> launch(std::filesystem::path path);
  static std::unique_ptr<process> attach(pid_t pid);

  void resume();
  stop_reason wait_on_signal();
  pid_t pid() const { return pid_; }

  static void print_stop_reason(const bdg::process &process,
                                bdg::stop_reason reason);

private:
  process(pid_t pid, bool terminate_on_end)
      : pid_(pid), terminate_on_end(terminate_on_end) {}
  pid_t pid_ = 0;
  bool terminate_on_end = true;
  process_state state_ = process_state::STOPPED;
};
} // namespace bdg

#endif
