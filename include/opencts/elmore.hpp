#pragma once

#include <vector>

#include "opencts/rctree.hpp"

namespace opencts {

class ElmoreSolver {
 public:
  explicit ElmoreSolver(const RCTree& tree) : tree_(tree) {}
  [[nodiscard]] std::vector<double> solve() const;

 private:
  const RCTree& tree_;
};

}  // namespace opencts
