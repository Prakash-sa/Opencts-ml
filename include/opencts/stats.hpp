#pragma once

#include <cstddef>
#include <vector>

namespace opencts {

struct DelayStats {
  double min = 0.0;
  double max = 0.0;
  double mean = 0.0;
  double stddev = 0.0;
};

DelayStats compute_delay_stats(const std::vector<double>& delays, std::size_t workers);

}  // namespace opencts
