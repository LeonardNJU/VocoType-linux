#include <poll.h>
#include <unistd.h>

#include <cerrno>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <string>

#include <nlohmann/json.hpp>

namespace {

int parse_idle_timeout_ms(int argc, char **argv) {
  for (int index = 1; index + 1 < argc; ++index) {
    if (std::string(argv[index]) == "--idle-timeout-ms") {
      return std::stoi(argv[index + 1]);
    }
  }
  return 0;
}

void write_pid_file(const char *env_name) {
  const char *path = std::getenv(env_name);
  if (path == nullptr || *path == '\0') {
    return;
  }
  std::ofstream output(path, std::ios::trunc);
  output << ::getpid() << '\n';
}

bool read_line_with_timeout(std::string &buffer, std::string &line,
                            int idle_timeout_ms) {
  const auto deadline =
      idle_timeout_ms > 0
          ? std::chrono::steady_clock::now() +
                std::chrono::milliseconds(idle_timeout_ms)
          : std::chrono::steady_clock::time_point::max();
  while (true) {
    const std::size_t newline = buffer.find('\n');
    if (newline != std::string::npos) {
      line = buffer.substr(0, newline);
      if (!line.empty() && line.back() == '\r') {
        line.pop_back();
      }
      buffer.erase(0, newline + 1U);
      return true;
    }
    int poll_timeout = -1;
    if (idle_timeout_ms > 0) {
      const auto remaining =
          std::chrono::duration_cast<std::chrono::milliseconds>(
              deadline - std::chrono::steady_clock::now());
      if (remaining.count() <= 0) {
        return false;
      }
      poll_timeout = static_cast<int>(remaining.count());
    }
    pollfd descriptor{STDIN_FILENO, POLLIN | POLLHUP, 0};
    const int result = ::poll(&descriptor, 1, poll_timeout);
    if (result == 0) {
      return false;
    }
    if (result < 0) {
      if (errno == EINTR) {
        continue;
      }
      return false;
    }
    if ((descriptor.revents & (POLLERR | POLLNVAL)) != 0) {
      return false;
    }
    char chunk[4096];
    const ssize_t count = ::read(STDIN_FILENO, chunk, sizeof(chunk));
    if (count == 0) {
      return false;
    }
    if (count < 0) {
      if (errno == EINTR) {
        continue;
      }
      return false;
    }
    buffer.append(chunk, static_cast<std::size_t>(count));
  }
}

} // namespace

int main(int argc, char **argv) {
  using Json = nlohmann::json;
  const int idle_timeout_ms = parse_idle_timeout_ms(argc, argv);
  write_pid_file("VOCOTYPE_FAKE_OFFLINE_PID_FILE");
  std::cout << Json({{"type", "ready"},
                     {"success", true},
                     {"contextual_hotword", true},
                     {"vad", true},
                     {"punctuation", true}})
                   .dump()
            << '\n'
            << std::flush;

  std::string buffer;
  std::string line;
  while (read_line_with_timeout(buffer, line, idle_timeout_ms)) {
    Json response;
    try {
      const Json request = Json::parse(line);
      const std::string type = request.value("type", "");
      if (type == "prepare") {
        response = {{"success", true},
                    {"prepared", true},
                    {"hotwords", request.value("hotwords", "")}};
      } else if (type == "transcribe") {
        response = {{"success", true},
                    {"text", "原生最终转写"},
                    {"raw_text", "原生最终转写"},
                    {"hotwords", request.value("hotwords", "")},
                    {"latency_ms", 12.5},
                    {"snippet_time", 1.0},
                    {"result_count", 1}};
      } else if (type == "stop") {
        std::cout << Json({{"success", true}}).dump() << '\n' << std::flush;
        return 0;
      } else if (type == "ping") {
        response = {{"success", true}};
      } else {
        response = {{"success", false}, {"error", "unknown_request"}};
      }
    } catch (const std::exception &error) {
      response = {{"success", false}, {"error", error.what()}};
    }
    std::cout << response.dump() << '\n' << std::flush;
  }
  return 0;
}
