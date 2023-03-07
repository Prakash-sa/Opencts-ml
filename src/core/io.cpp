#include "opencts/io.hpp"

#include <algorithm>
#include <cctype>
#include <fstream>
#include <iomanip>
#include <iterator>
#include <sstream>
#include <stdexcept>
#include <string>
#include <unordered_map>

namespace opencts {

namespace {

std::string strip_comments(const std::string& line) {
  const auto pos = line.find('#');
  if (pos == std::string::npos) {
    return line;
  }
  return line.substr(0, pos);
}

template <typename Map>
void ensure_contains(const Map& map, int key, const std::string& label) {
  if (!map.count(key)) {
    throw std::runtime_error(label + " references undefined node id " + std::to_string(key));
  }
}

}  // namespace

ClockTreeSpec parse_clock_tree_spec(const std::filesystem::path& path) {
  std::ifstream input(path);
  if (!input.is_open()) {
    throw std::runtime_error("Unable to open clock tree description: " + path.string());
  }

  std::unordered_map<int, double> caps;
  caps.reserve(32);
  std::vector<RawEdge> edges;
  edges.reserve(64);
  int root_id = -1;

  std::string line;
  std::size_t line_no = 0;
  while (std::getline(input, line)) {
    ++line_no;
    std::string trimmed = strip_comments(line);
    std::istringstream iss(trimmed);
    std::string keyword;
    if (!(iss >> keyword)) {
      continue;
    }
    if (keyword == "root") {
      if (!(iss >> root_id)) {
        throw std::runtime_error("Malformed root declaration at line " + std::to_string(line_no));
      }
    } else if (keyword == "node" || keyword == "cap") {
      int node_id;
      double cap_value;
      if (!(iss >> node_id >> cap_value)) {
        throw std::runtime_error("Malformed node declaration at line " + std::to_string(line_no));
      }
      caps[node_id] = cap_value;
    } else if (keyword == "edge") {
      RawEdge edge{};
      if (!(iss >> edge.u_id >> edge.v_id >> edge.resistance >> edge.capacitance)) {
        throw std::runtime_error("Malformed edge declaration at line " + std::to_string(line_no));
      }
      if (edge.u_id == edge.v_id) {
        throw std::runtime_error("Degenerate edge at line " + std::to_string(line_no));
      }
      edges.push_back(edge);
      caps.emplace(edge.u_id, 0.0);
      caps.emplace(edge.v_id, 0.0);
    } else {
      throw std::runtime_error("Unknown keyword '" + keyword + "' at line " + std::to_string(line_no));
    }
  }

  if (caps.empty()) {
    throw std::runtime_error("No nodes defined in input file: " + path.string());
  }
  if (root_id == -1) {
    throw std::runtime_error("Root node not specified in input file: " + path.string());
  }
  if (!caps.count(root_id)) {
    throw std::runtime_error("Root node id " + std::to_string(root_id) + " lacks a capacitance entry");
  }

  std::vector<int> node_ids;
  node_ids.reserve(caps.size());
  for (const auto& entry : caps) {
    node_ids.push_back(entry.first);
  }
  std::sort(node_ids.begin(), node_ids.end());

  std::vector<double> node_cap;
  node_cap.reserve(node_ids.size());
  for (int id : node_ids) {
    node_cap.push_back(caps.at(id));
  }

  ClockTreeSpec spec;
  spec.root_id = root_id;
  spec.node_ids = std::move(node_ids);
  spec.node_capacitance = std::move(node_cap);
  spec.edges = std::move(edges);

  return spec;
}

RCTree build_tree_from_spec(const ClockTreeSpec& spec) {
  if (spec.node_ids.empty()) {
    throw std::runtime_error("ClockTreeSpec is empty");
  }
  if (spec.node_ids.size() != spec.node_capacitance.size()) {
    throw std::runtime_error("ClockTreeSpec has mismatched node metadata");
  }

  std::unordered_map<int, int> index_of;
  index_of.reserve(spec.node_ids.size());
  for (std::size_t idx = 0; idx < spec.node_ids.size(); ++idx) {
    index_of.emplace(spec.node_ids[idx], static_cast<int>(idx));
  }

  if (!index_of.count(spec.root_id)) {
    throw std::runtime_error("Root id " + std::to_string(spec.root_id) + " missing from node list");
  }

  RCTree tree;
  tree.node_ids = spec.node_ids;
  tree.node_capacitance = spec.node_capacitance;
  tree.root_index = static_cast<std::size_t>(index_of.at(spec.root_id));
  tree.adjacency.assign(tree.size(), {});
  tree.edges.reserve(spec.edges.size());

  for (const auto& raw : spec.edges) {
    ensure_contains(index_of, raw.u_id, "Edge");
    ensure_contains(index_of, raw.v_id, "Edge");
    const int u = index_of.at(raw.u_id);
    const int v = index_of.at(raw.v_id);
    RCEdge edge{u, v, raw.resistance, raw.capacitance};
    tree.edges.push_back(edge);
    const int edge_index = static_cast<int>(tree.edges.size() - 1);
    tree.adjacency[u].push_back(edge_index);
    tree.adjacency[v].push_back(edge_index);
  }

  if (tree.edges.empty()) {
    throw std::runtime_error("Clock tree does not define any interconnect edges");
  }

  return tree;
}

RCTree load_clock_tree(const std::filesystem::path& path, std::optional<int> root_override) {
  ClockTreeSpec spec = parse_clock_tree_spec(path);
  if (root_override.has_value()) {
    if (std::find(spec.node_ids.begin(), spec.node_ids.end(), *root_override) == spec.node_ids.end()) {
      throw std::runtime_error("Override root id " + std::to_string(*root_override) + " not present in input");
    }
    spec.root_id = *root_override;
  }
  return build_tree_from_spec(spec);
}

void write_delay_report(const std::filesystem::path& path, const RCTree& tree,
                        const std::vector<double>& delays) {
  if (tree.size() != delays.size()) {
    throw std::runtime_error("Tree size does not match delay vector while writing report");
  }
  std::ofstream output(path);
  if (!output.is_open()) {
    throw std::runtime_error("Unable to open report path for writing: " + path.string());
  }
  output << "node_id,delay\n";
  output << std::fixed << std::setprecision(6);
  for (std::size_t idx = 0; idx < delays.size(); ++idx) {
    output << tree.id_from_index(idx) << ',' << delays[idx] << '\n';
  }
}

}  // namespace opencts
