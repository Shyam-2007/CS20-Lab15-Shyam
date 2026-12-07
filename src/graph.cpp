#include "project/graph.h"

#include <algorithm>
#include <queue>
#include <stack>
#include <unordered_set>



Graph::Graph() = default;

bool Graph::empty() const noexcept {
    return adjacency_.empty();
}

std::size_t Graph::vertexCount() const noexcept {
    return adjacency_.size();
}

std::size_t Graph::edgeCount() const noexcept {
    std::size_t count = 0;
    for (const auto& [vertex, neighbors] : adjacency_) {
        count += neighbors.size();
    }
    return count;
}

// Returns false if the vertex is already there
bool Graph::addVertex(const Vertex& vertex) {
    if (containsVertex(vertex)) {
        return false;
    }
    adjacency_[vertex];  // creates an empty neighbor list
    return true;
}

// Adds missing endpoints automatically
bool Graph::addEdge(const Vertex& from, const Vertex& to, int weight) {
    addVertex(from);
    addVertex(to);
    if (containsEdge(from, to)) {
        return false;
    }
    adjacency_[from].push_back(to);
    weights_[{from, to}] = weight;
    return true;
}

// Removes the vertex, its outgoing edges, and every edge pointing into it.
bool Graph::removeVertex(const Vertex& vertex) {
    auto it = adjacency_.find(vertex);
    if (it == adjacency_.end()) {
        return false;
    }

    // Outgoing edges
    for (const auto& to : it->second) {
        weights_.erase({vertex, to});
    }
    adjacency_.erase(it);

    // Incoming edges
    for (auto& [from, nbrs] : adjacency_) {
        auto newEnd = std::remove(nbrs.begin(), nbrs.end(), vertex);
        if (newEnd != nbrs.end()) {
            nbrs.erase(newEnd, nbrs.end());
            weights_.erase({from, vertex});
        }
    }
    return true;
}

// Returns false if the edge doesn't exist.
bool Graph::removeEdge(const Vertex& from, const Vertex& to) {
    if (!containsEdge(from, to)) {
        return false;
    }
    auto& nbrs = adjacency_[from];
    nbrs.erase(std::find(nbrs.begin(), nbrs.end(), to));
    weights_.erase({from, to});
    return true;
}

bool Graph::containsVertex(const Vertex& vertex) const {
    return adjacency_.find(vertex) != adjacency_.end();
}

bool Graph::containsEdge(const Vertex& from, const Vertex& to) const {
    // weights_ holds exactly one entry per edge, so this is an O(1) check
    return weights_.find({from, to}) != weights_.end();
}

// Throws std::out_of_range if the vertex doesn't exist.
std::vector<Graph::Vertex> Graph::neighbors(const Vertex& vertex) const {
    auto it = adjacency_.find(vertex);
    if (it == adjacency_.end()) {
        throw std::out_of_range("neighbors: vertex not found: " + vertex);
    }
    return it->second;
}

// Throws std::out_of_range if the edge doesn't exist.
int Graph::weight(const Vertex& from, const Vertex& to) const {
    auto it = weights_.find({from, to});
    if (it == weights_.end()) {
        throw std::out_of_range("weight: edge not found: " + from + " -> " + to);
    }
    return it->second;
}

std::vector<Graph::Vertex> Graph::vertices() const {
    std::vector<Vertex> result;
    for (const auto& [vertex, _] : adjacency_) {
        result.push_back(vertex);
    }
    std::sort(result.begin(), result.end());
    return result;
}

std::vector<std::pair<Graph::Vertex, Graph::Vertex>> Graph::edges() const {
    std::vector<std::pair<Vertex, Vertex>> result;
    for (const auto& [from, neighbors] : adjacency_) {
        for (const auto& to : neighbors) {
            result.emplace_back(from, to);
        }
    }
    std::sort(result.begin(), result.end());
    return result;
}

// Level-by-level traversal with a queue. A vertex is marked visited when it is
// enqueued, so it can never be added twice. Neighbors are visited in the order
// their edges were added. Returns an empty vector if start doesn't exist.
std::vector<Graph::Vertex> Graph::bfs(const Vertex& start) const {
    std::vector<Vertex> order;
    if (!containsVertex(start)) {
        return order;
    }

    std::unordered_set<Vertex> visited{start};
    std::queue<Vertex> q;
    q.push(start);

    while (!q.empty()) {
        Vertex v = q.front();
        q.pop();
        order.push_back(v);

        for (const auto& w : adjacency_.at(v)) {
            if (visited.insert(w).second) {  // true only if w was new
                q.push(w);
            }
        }
    }
    return order;
}

// Depth-first traversal with an explicit stack. Neighbors are pushed in reverse
// so they come off the stack in their original order. That gives the same
// visit order as the textbook recursive DFS. A vertex is marked visited when it
// is popped, not when it is pushed, which is also what keeps the order the same
// as the recursive version. Returns an empty vector if start doesn't exist.
std::vector<Graph::Vertex> Graph::dfs(const Vertex& start) const {
    std::vector<Vertex> order;
    if (!containsVertex(start)) {
        return order;
    }

    std::unordered_set<Vertex> visited;
    std::stack<Vertex> st;
    st.push(start);

    while (!st.empty()) {
        Vertex v = st.top();
        st.pop();
        if (!visited.insert(v).second) {
            continue;  // already visited through another path
        }
        order.push_back(v);

        const auto& nbrs = adjacency_.at(v);
        for (auto it = nbrs.rbegin(); it != nbrs.rend(); ++it) {
            if (visited.find(*it) == visited.end()) {
                st.push(*it);
            }
        }
    }
    return order;
}

// True if `to` is reachable from `from` by following directed edges.
// A vertex always has a path to itself.
bool Graph::hasPath(const Vertex& from, const Vertex& to) const {
    if (!containsVertex(from) || !containsVertex(to)) {
        return false;
    }
    if (from == to) {
        return true;
    }
    for (const auto& v : bfs(from)) {
        if (v == to) {
            return true;
        }
    }
    return false;
}

// Path with the fewest edges, found by BFS. A parent map records the edge that
// discovered each vertex, and the path is rebuilt backward from `to`. Returns
// {from} when from == to, and an empty vector if either vertex is missing or
// `to` can't be reached.
std::vector<Graph::Vertex> Graph::shortestPath(const Vertex& from, const Vertex& to) const {
    std::vector<Vertex> path;
    if (!containsVertex(from) || !containsVertex(to)) {
        return path;
    }
    if (from == to) {
        return {from};
    }

    std::unordered_map<Vertex, Vertex> parent;
    std::unordered_set<Vertex> visited{from};
    std::queue<Vertex> q;
    q.push(from);

    bool found = false;
    while (!q.empty() && !found) {
        Vertex v = q.front();
        q.pop();
        for (const auto& w : adjacency_.at(v)) {
            if (visited.insert(w).second) {
                parent[w] = v;
                if (w == to) {
                    found = true;
                    break;
                }
                q.push(w);
            }
        }
    }

    if (!found) {
        return path;
    }

    for (Vertex cur = to; cur != from; cur = parent.at(cur)) {
        path.push_back(cur);
    }
    path.push_back(from);
    std::reverse(path.begin(), path.end());
    return path;
}
