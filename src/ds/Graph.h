#ifndef DATAFORGE_GRAPH_H
#define DATAFORGE_GRAPH_H

// =============================================================================
// Lab 12 (Part B): Weighted Undirected Graph (BFS & DFS Cluster Discovery)
// Role in DataForge: Discovers correlated stock/feature clusters and connected
//                    components (e.g., co-moving stocks or correlated air
//                    quality stations) using adjacency lists + BFS/DFS.
// Time Complexity: BFS/DFS O(V + E)
// Zero-STL Compliance: Built on DynamicArray<T>, CircularQueue<T>, ArrayStack<T>
// =============================================================================

#include <string>
#include <cstddef>
#include "DynamicArray.h"
#include "CircularQueue.h"
#include "Stack.h"

namespace dataforge {

struct GraphEdge {
    int target;
    double weight;

    GraphEdge() : target(-1), weight(0.0) {}
    GraphEdge(int t, double w) : target(t), weight(w) {}
};

struct GraphVertex {
    std::string label;
    std::string group;
    DynamicArray<GraphEdge> neighbors;

    GraphVertex() : label(""), group("") {}
    GraphVertex(const std::string& lbl, const std::string& grp)
        : label(lbl), group(grp) {}
};

class CorrelationGraph {
private:
    DynamicArray<GraphVertex> vertices_;

public:
    CorrelationGraph() = default;

    int addVertex(const std::string& label, const std::string& group = "") {
        for (size_t i = 0; i < vertices_.size(); ++i) {
            if (vertices_[i].label == label) {
                return static_cast<int>(i);
            }
        }
        vertices_.pushBack(GraphVertex(label, group));
        return static_cast<int>(vertices_.size() - 1);
    }

    void addUndirectedEdge(int u, int v, double weight) {
        if (u < 0 || v < 0 ||
            static_cast<size_t>(u) >= vertices_.size() ||
            static_cast<size_t>(v) >= vertices_.size() || u == v) {
            return;
        }
        // Avoid duplicate edges
        for (size_t i = 0; i < vertices_[u].neighbors.size(); ++i) {
            if (vertices_[u].neighbors[i].target == v) return;
        }
        vertices_[u].neighbors.pushBack(GraphEdge(v, weight));
        vertices_[v].neighbors.pushBack(GraphEdge(u, weight));
    }

    size_t vertexCount() const { return vertices_.size(); }

    size_t edgeCount() const {
        size_t totalDegree = 0;
        for (size_t i = 0; i < vertices_.size(); ++i) {
            totalDegree += vertices_[i].neighbors.size();
        }
        return totalDegree / 2;
    }

    const GraphVertex& vertex(size_t idx) const { return vertices_[idx]; }

    // Breadth-First Search from startVertex - O(V + E)
    DynamicArray<int> bfs(int startVertex) const {
        DynamicArray<int> order;
        if (startVertex < 0 || static_cast<size_t>(startVertex) >= vertices_.size()) {
            return order;
        }

        DynamicArray<bool> visited;
        visited.resize(vertices_.size(), false);

        CircularQueue<int> q(vertices_.size() + 1);
        visited[startVertex] = true;
        q.enqueue(startVertex);

        int curr = 0;
        while (q.dequeue(curr)) {
            order.pushBack(curr);
            const DynamicArray<GraphEdge>& nbrs = vertices_[curr].neighbors;
            for (size_t i = 0; i < nbrs.size(); ++i) {
                int nxt = nbrs[i].target;
                if (!visited[nxt]) {
                    visited[nxt] = true;
                    q.enqueue(nxt);
                }
            }
        }
        return order;
    }

    // Depth-First Search from startVertex (iterative using ArrayStack) - O(V + E)
    DynamicArray<int> dfs(int startVertex) const {
        DynamicArray<int> order;
        if (startVertex < 0 || static_cast<size_t>(startVertex) >= vertices_.size()) {
            return order;
        }

        DynamicArray<bool> visited;
        visited.resize(vertices_.size(), false);

        ArrayStack<int> st;
        st.push(startVertex);

        while (!st.empty()) {
            int curr = st.pop();
            if (visited[curr]) continue;
            visited[curr] = true;
            order.pushBack(curr);

            const DynamicArray<GraphEdge>& nbrs = vertices_[curr].neighbors;
            for (size_t i = nbrs.size(); i > 0; --i) {
                int nxt = nbrs[i - 1].target;
                if (!visited[nxt]) {
                    st.push(nxt);
                }
            }
        }
        return order;
    }

    // Discover all connected correlation clusters using BFS - O(V + E)
    DynamicArray<DynamicArray<int>> findConnectedClusters() const {
        DynamicArray<DynamicArray<int>> clusters;
        DynamicArray<bool> visited;
        visited.resize(vertices_.size(), false);

        for (size_t v = 0; v < vertices_.size(); ++v) {
            if (!visited[v]) {
                DynamicArray<int> comp = bfs(static_cast<int>(v));
                for (size_t i = 0; i < comp.size(); ++i) {
                    visited[comp[i]] = true;
                }
                clusters.pushBack(comp);
            }
        }
        return clusters;
    }

    void clear() {
        vertices_.clear();
    }
};

} // namespace dataforge

#endif // DATAFORGE_GRAPH_H

