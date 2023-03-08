#include "opencts/stats.hpp"

#include <algorithm>
#include <cmath>
#include <future>
#include <limits>
#include <stdexcept>
#include <vector>

#include "util/thread_pool.hpp"

namespace opencts {

namespace {

struct PartialStats {
  double min = std::numeric_limits<double>::infinity();
  double max = -std::numeric_limits<double>::infinity();
  double sum = 0.0;
  double sumsq = 0.0;
};

PartialStats accumulate_range(const std::vector<double>& data, std::size_t begin, std::size_t end) {
  PartialStats partial;
  for (std::size_t i = begin; i < end; ++i) {
    const double value = data[i];
    partial.min = std::min(partial.min, value);
    partial.max = std::max(partial.max, value);
    partial.sum += value;
    partial.sumsq += value * value;
  }
  return partial;
}

}  // namespace

DelayStats compute_delay_stats(const std::vector<double>& delays, std::size_t workers) {
  if (delays.empty()) {
    throw std::runtime_error("Cannot compute statistics for an empty delay vector");
  }

  const std::size_t n = delays.size();
  if (workers == 0) {
    workers = 1;
  }
  const std::size_t chunk_count = std::min(workers, n);

  std::vector<PartialStats> partials;
  partials.reserve(chunk_count);

  if (chunk_count == 1) {
    partials.push_back(accumulate_range(delays, 0, n));
  } else {
    ThreadPool pool(chunk_count);
    std::vector<std::future<PartialStats>> futures;
    futures.reserve(chunk_count);
    const std::size_t chunk_size = (n + chunk_count - 1) / chunk_count;
    for (std::size_t chunk = 0; chunk < chunk_count; ++chunk) {
      const std::size_t begin = chunk * chunk_size;
      const std::size_t end = std::min(begin + chunk_size, n);
      if (begin >= end) {
        continue;
      }
      futures.emplace_back(pool.enqueue([&, begin, end] { return accumulate_range(delays, begin, end); }));
    }
    for (auto& future : futures) {
      partials.push_back(future.get());
    }
  }

  PartialStats collapsed;
  collapsed.min = partials.front().min;
  collapsed.max = partials.front().max;
  for (const auto& part : partials) {
    collapsed.min = std::min(collapsed.min, part.min);
    collapsed.max = std::max(collapsed.max, part.max);
    collapsed.sum += part.sum;
    collapsed.sumsq += part.sumsq;
  }

  const double mean = collapsed.sum / static_cast<double>(n);
  const double variance = std::max(0.0, collapsed.sumsq / static_cast<double>(n) - mean * mean);

  DelayStats stats;
  stats.min = collapsed.min;
  stats.max = collapsed.max;
  stats.mean = mean;
  stats.stddev = std::sqrt(variance);
  return stats;
}

}  // namespace opencts
