#include <cstdlib>
#include <editline/readline.h>
#include <libbdg/process.hpp>
#include <sched.h>
#include <sys/ptrace.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <iostream>
#include <memory>
#include <ranges>
#include <sstream>
#include <string>
#include <string_view>
#include <vector>

#include "libbdg/error.hpp"

namespace {

std::unique_ptr<bdg::process> attach(int argc, const char **argv) {
  if (argc == 3 && argv[1] == std::string_view("-p")) {
    pid_t pid = std::atoi(argv[2]);
    return bdg::process::attach(pid);
  }

  else {
    const char *program_path = argv[1];
    return bdg::process::launch(program_path);
  }
}

std::vector<std::string> split(std::string_view str, char delimiter) {
  std::vector<std::string> out{};
  std::stringstream ss{std::string{str}};
  std::string item;
  while (std::getline(ss, item, delimiter))
    out.push_back(item);
  return out;
}

bool is_prefix(std::string_view str, std::string_view of) {
  return std::ranges::equal(str, of | std::views::take(str.size()));
}

void handle_command(std::unique_ptr<bdg::process> &process,
                    std::string_view line) {
  auto args = split(line, ' ');
  auto command = args[0];

  if (is_prefix(command, "continue")) {
    process->resume();
    auto reason = process->wait_on_signal();
    bdg::process::print_stop_reason(*process, reason);
  } else {
    std::cerr << "Unknown command\n";
  }
}

void main_loop(std::unique_ptr<bdg::process> &process) {
  char *line = nullptr;
  while ((line = readline("bdg> ")) != nullptr) {
    std::string line_str;

    if (line == std::string_view("")) {
      free(line);
      if (history_length > 0)
        line_str = history_list()[history_length - 1]->line;
    } else {
      line_str = line;
      add_history(line);
      free(line);
    }
    if (!line_str.empty()) {
      try {
        handle_command(process, line_str);
      } catch (const bdg::error &err) {
        std::cout << err.what() << "\n";
      }
    }
  }
}
} // namespace

int main(int argc, const char **argv) {

  if (argc == 1) {
    std::cerr << "No arguments given\n";
    return -1;
  }

  try {
    auto process = attach(argc, argv);
    main_loop(process);
  } catch (const bdg::error &err) {
    std::cout << err.what() << "\n";
  }
}
