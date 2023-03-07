#include "opencts/logger.hpp"

#include <chrono>
#include <ctime>
#include <iomanip>
#include <sstream>

namespace opencts {

namespace {

std::atomic<LogLevel>& level_storage() {
  static std::atomic<LogLevel> level{LogLevel::Info};
  return level;
}

std::mutex& log_mutex() {
  static std::mutex mutex;
  return mutex;
}

std::string timestamp() {
  const auto now = std::chrono::system_clock::now();
  const auto time = std::chrono::system_clock::to_time_t(now);
  std::tm tm_snapshot{};
#if defined(_WIN32)
  localtime_s(&tm_snapshot, &time);
#else
  localtime_r(&time, &tm_snapshot);
#endif
  std::ostringstream oss;
  oss << std::put_time(&tm_snapshot, "%Y-%m-%d %H:%M:%S");
  return oss.str();
}

}  // namespace

void Logger::set_level(LogLevel level) { level_storage().store(level); }

LogLevel Logger::level() { return level_storage().load(); }

void Logger::debug(std::string_view message) { log(LogLevel::Debug, "DEBUG", message); }

void Logger::info(std::string_view message) { log(LogLevel::Info, " INFO", message); }

void Logger::warn(std::string_view message) { log(LogLevel::Warn, " WARN", message); }

void Logger::error(std::string_view message) { log(LogLevel::Error, "ERROR", message); }

void Logger::log(LogLevel message_level, std::string_view prefix, std::string_view message) {
  if (static_cast<int>(message_level) > static_cast<int>(level_storage().load())) {
    return;
  }
  std::lock_guard<std::mutex> lock(log_mutex());
  auto& stream = (message_level == LogLevel::Error) ? std::cerr : std::cout;
  stream << timestamp() << " [" << prefix << "] " << message << '\n';
}

}  // namespace opencts
