#include "skills/dep_graph.h"

#include <algorithm>
#include <unordered_set>
#include <utility>

bool DepGraph::add_node(const std::string& name) {
    return requires_.try_emplace(name).second;
}

bool DepGraph::add_edge(const std::string& from, const std::string& to) {
    const auto source = requires_.find(from);
    if (source == requires_.end()) return false;

    auto& edges = source->second;
    if (std::find(edges.begin(), edges.end(), to) != edges.end()) return false;

    // Resolve the reverse list before adding an edge to the source list.
    auto& reverse_edges = required_by_[to];
    edges.push_back(to);
    try {
        reverse_edges.push_back(source->first);
    } catch (...) {
        edges.pop_back();
        throw;
    }
    return true;
}

bool DepGraph::has_node(const std::string& name) const {
    return requires_.find(name) != requires_.end();
}

std::size_t DepGraph::node_count() const noexcept { return requires_.size(); }

const std::vector<std::string>& DepGraph::requirements(const std::string& name) const {
    static const std::vector<std::string> empty;
    const auto node = requires_.find(name);
    return node == requires_.end() ? empty : node->second;
}

bool DepGraph::order_from(const std::string& root, std::vector<std::string>* out,
                          std::string* error) const {
    if (!has_node(root)) {
        if (error) *error = "unknown: " + root;
        return false;
    }

    // A missing mark means white. Gray nodes are still on the current path.
    enum class Color { Gray, Black };
    std::unordered_map<std::string, Color> colors;
    std::vector<std::string> path;
    std::vector<std::string> order;
    const auto visit = [&](const auto& self, const std::string& node) -> bool {
        colors.emplace(node, Color::Gray);
        path.push_back(node);
        for (const std::string& dependency : requirements(node)) {
            if (!has_node(dependency)) {
                if (error) *error = "missing: " + dependency + " (required by " + node + ")";
                return false;
            }
            const auto mark = colors.find(dependency);
            if (mark == colors.end()) {
                if (!self(self, dependency)) return false;
            } else if (mark->second == Color::Gray) {
                if (error) {
                    *error = "cycle: ";
                    for (auto member = std::find(path.begin(), path.end(), dependency);
                         member != path.end(); ++member) {
                        *error += *member + " -> ";
                    }
                    *error += dependency;
                }
                return false;
            }
        }
        path.pop_back();
        colors.at(node) = Color::Black;
        order.push_back(node);
        return true;
    };

    if (!visit(visit, root)) return false;
    if (out) *out = std::move(order);
    return true;
}

std::vector<std::string> DepGraph::dependents(const std::string& name) const {
    std::unordered_set<std::string> seen{name};
    std::vector<std::string> level{name};
    std::vector<std::string> result;

    while (!level.empty()) {
        std::vector<std::string> next;
        for (const std::string& node : level) {
            const auto incoming = required_by_.find(node);
            if (incoming == required_by_.end()) continue;
            for (const std::string& dependent : incoming->second) {
                if (seen.insert(dependent).second) next.push_back(dependent);
            }
        }
        std::sort(next.begin(), next.end());
        result.insert(result.end(), next.begin(), next.end());
        level = std::move(next);
    }
    return result;
}
