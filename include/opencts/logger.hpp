#pragma once

#include <atomic>
#include <chrono>
#include <iostream>
#include <mutex>
#include <string>
#include <string_view>

namespace opencts {

enum class LogLevel { Error = 0, Warn = 1, Info = 2, Debug = 3 };

class Logger {
 public:
  static void set_level(LogLevel level);
  static LogLevel level();

  static void debug(std::string_view message);
  static void info(std::string_view message);
  static void warn(std::string_view message);
  static void error(std::string_view message);

 private:
  static void log(LogLevel level, std::string_view prefix, std::string_view message);
};

}  // namespace opencts
