#ifndef GRAPH_H
#define GRAPH_H

#include <iostream>
#include <vector>
#include <stdexcept>
#include <iterator>
#include <algorithm>
#include <utility>
#include <cstddef>
#include <type_traits>
#include <memory>

template <typename T>
class OrthogonalGraph {
public:
    using value_type = T;
    using size_type = std::size_t;
    using difference_type = std::ptrdiff_t;
    using reference = T&;
    using const_reference = const T&;
    using pointer = T*;
    using const_pointer = const T*;
    using edge_type = std::pair<T, T>;

private:
    struct EdgeNode;

    struct VertexNode {
        T data;
        size_type id;
        EdgeNode* first_edge;

        VertexNode(const T& val, size_type identifier)
            : data(val), id(identifier), first_edge(nullptr) {}
    };

    struct EdgeNode {
        VertexNode* v1;
        VertexNode* v2;
        EdgeNode* next_v1;
        EdgeNode* next_v2;

        EdgeNode(VertexNode* vertex1, VertexNode* vertex2)
            : v1(vertex1), v2(vertex2), next_v1(nullptr), next_v2(nullptr) {}

        VertexNode* getOther(const VertexNode* v) const noexcept {
            if (v == v1) return v2;
            if (v == v2) return v1;
            return nullptr;
        }

        EdgeNode* nextFor(const VertexNode* v) const noexcept {
            if (v == v1) return next_v1;
            if (v == v2) return next_v2;
            return nullptr;
        }

        EdgeNode*& nextPtrFor(VertexNode* v) noexcept {
            return (v == v1) ? next_v1 : next_v2;
        }
    };

    std::vector<VertexNode*> vertices_;
    std::vector<EdgeNode*> edges_;
    size_type next_vertex_id_ = 0;

    VertexNode* findVertexNode(const T& val) const {
        for (VertexNode* v : vertices_) {
            if (v->data == val) return v;
        }
        return nullptr;
    }

    EdgeNode* findEdgeNode(const T& val1, const T& val2) const {
        VertexNode* v1 = findVertexNode(val1);
        VertexNode* v2 = findVertexNode(val2);
        if (!v1 || !v2) return nullptr;

        EdgeNode* curr = v1->first_edge;
        while (curr) {
            if (curr->getOther(v1) == v2 || (v1 == v2 && curr->v1 == v1 && curr->v2 == v1)) {
                return curr;
            }
            curr = curr->nextFor(v1);
        }
        return nullptr;
    }

    void unlinkEdgeFromVertex(VertexNode* v, EdgeNode* target) {
        if (!v || !target) return;
        EdgeNode** pp = &(v->first_edge);
        while (*pp) {
            if (*pp == target) {
                *pp = (*pp)->nextFor(v);
                return;
            }
            pp = &((*pp)->nextPtrFor(v));
        }
    }

    void removeEdgeNodeInternal(EdgeNode* target) {
        if (!target) return;
        unlinkEdgeFromVertex(target->v1, target);
        if (target->v2 != target->v1) {
            unlinkEdgeFromVertex(target->v2, target);
        }
        auto it = std::find(edges_.begin(), edges_.end(), target);
        if (it != edges_.end()) {
            edges_.erase(it);
        }
        delete target;
    }

    std::vector<EdgeNode*> collectIncidentEdges(const VertexNode* v) const {
        std::vector<EdgeNode*> result;
        EdgeNode* curr = v->first_edge;
        while (curr) {
            result.push_back(curr);
            curr = curr->nextFor(v);
        }
        return result;
    }

    std::vector<VertexNode*> collectAdjacentVertices(const VertexNode* v) const {
        std::vector<VertexNode*> result;
        EdgeNode* curr = v->first_edge;
        while (curr) {
            VertexNode* other = curr->getOther(v);
            if (other) {
                result.push_back(other);
            }
            curr = curr->nextFor(v);
        }
        return result;
    }

    void copyFrom(const OrthogonalGraph& other) {
        for (const VertexNode* v : other.vertices_) {
            addVertex(v->data);
        }
        for (const EdgeNode* e : other.edges_) {
            addEdge(e->v1->data, e->v2->data);
        }
    }

public:
    template <bool IsConst>
    class BaseVertexIterator {
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = std::conditional_t<IsConst, const T*, T*>;
        using reference = std::conditional_t<IsConst, const T&, T&>;

    private:
        friend class OrthogonalGraph;
        using ContainerPtr = std::conditional_t<IsConst, const OrthogonalGraph*, OrthogonalGraph*>;
        ContainerPtr graph_ = nullptr;
        std::size_t index_ = 0;

        BaseVertexIterator(ContainerPtr g, std::size_t idx) : graph_(g), index_(idx) {}

    public:
        BaseVertexIterator() = default;

        reference operator*() const {
            if (!graph_ || index_ >= graph_->vertices_.size()) {
                throw std::out_of_range("VertexIterator out of range");
            }
            return graph_->vertices_[index_]->data;
        }

        pointer operator->() const {
            return &(**this);
        }

        BaseVertexIterator& operator++() {
            if (!graph_ || index_ >= graph_->vertices_.size()) {
                throw std::out_of_range("VertexIterator increment out of range");
            }
            ++index_;
            return *this;
        }

        BaseVertexIterator operator++(int) {
            BaseVertexIterator tmp = *this;
            ++(*this);
            return tmp;
        }

        BaseVertexIterator& operator--() {
            if (!graph_ || index_ == 0) {
                throw std::out_of_range("VertexIterator decrement out of range");
            }
            --index_;
            return *this;
        }

        BaseVertexIterator operator--(int) {
            BaseVertexIterator tmp = *this;
            --(*this);
            return tmp;
        }

        bool operator==(const BaseVertexIterator& other) const noexcept {
            return graph_ == other.graph_ && index_ == other.index_;
        }

        bool operator!=(const BaseVertexIterator& other) const noexcept {
            return !(*this == other);
        }
    };

    using iterator = BaseVertexIterator<false>;
    using const_iterator = BaseVertexIterator<true>;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;

    template <bool IsConst>
    class BaseEdgeIterator {
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = std::pair<T, T>;
        using difference_type = std::ptrdiff_t;
        using pointer = const value_type*;
        using reference = const value_type&;

    private:
        friend class OrthogonalGraph;
        using ContainerPtr = std::conditional_t<IsConst, const OrthogonalGraph*, OrthogonalGraph*>;
        ContainerPtr graph_ = nullptr;
        std::size_t index_ = 0;
        mutable value_type current_edge_{};

        void syncCurrent() const {
            if (graph_ && index_ < graph_->edges_.size()) {
                const EdgeNode* e = graph_->edges_[index_];
                current_edge_ = std::make_pair(e->v1->data, e->v2->data);
            }
        }

        BaseEdgeIterator(ContainerPtr g, std::size_t idx) : graph_(g), index_(idx) {
            syncCurrent();
        }

    public:
        BaseEdgeIterator() = default;

        reference operator*() const {
            if (!graph_ || index_ >= graph_->edges_.size()) {
                throw std::out_of_range("EdgeIterator out of range");
            }
            syncCurrent();
            return current_edge_;
        }

        pointer operator->() const {
            return &(**this);
        }

        BaseEdgeIterator& operator++() {
            if (!graph_ || index_ >= graph_->edges_.size()) {
                throw std::out_of_range("EdgeIterator increment out of range");
            }
            ++index_;
            syncCurrent();
            return *this;
        }

        BaseEdgeIterator operator++(int) {
            BaseEdgeIterator tmp = *this;
            ++(*this);
            return tmp;
        }

        BaseEdgeIterator& operator--() {
            if (!graph_ || index_ == 0) {
                throw std::out_of_range("EdgeIterator decrement out of range");
            }
            --index_;
            syncCurrent();
            return *this;
        }

        BaseEdgeIterator operator--(int) {
            BaseEdgeIterator tmp = *this;
            --(*this);
            return tmp;
        }

        bool operator==(const BaseEdgeIterator& other) const noexcept {
            return graph_ == other.graph_ && index_ == other.index_;
        }

        bool operator!=(const BaseEdgeIterator& other) const noexcept {
            return !(*this == other);
        }
    };

    using edge_iterator = BaseEdgeIterator<false>;
    using const_edge_iterator = BaseEdgeIterator<true>;
    using reverse_edge_iterator = std::reverse_iterator<edge_iterator>;
    using const_reverse_edge_iterator = std::reverse_iterator<const_edge_iterator>;

    template <bool IsConst>
    class BaseIncidentEdgeIterator {
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = std::pair<T, T>;
        using difference_type = std::ptrdiff_t;
        using pointer = const value_type*;
        using reference = const value_type&;

    private:
        std::vector<EdgeNode*> incident_;
        std::size_t index_ = 0;
        mutable value_type current_edge_{};

        void syncCurrent() const {
            if (index_ < incident_.size()) {
                const EdgeNode* e = incident_[index_];
                current_edge_ = std::make_pair(e->v1->data, e->v2->data);
            }
        }

    public:
        BaseIncidentEdgeIterator() = default;
        BaseIncidentEdgeIterator(std::vector<EdgeNode*> inc, std::size_t idx)
            : incident_(std::move(inc)), index_(idx) {
            syncCurrent();
        }

        reference operator*() const {
            if (index_ >= incident_.size()) {
                throw std::out_of_range("IncidentEdgeIterator out of range");
            }
            syncCurrent();
            return current_edge_;
        }

        pointer operator->() const {
            return &(**this);
        }

        BaseIncidentEdgeIterator& operator++() {
            if (index_ >= incident_.size()) {
                throw std::out_of_range("IncidentEdgeIterator increment out of range");
            }
            ++index_;
            syncCurrent();
            return *this;
        }

        BaseIncidentEdgeIterator operator++(int) {
            BaseIncidentEdgeIterator tmp = *this;
            ++(*this);
            return tmp;
        }

        BaseIncidentEdgeIterator& operator--() {
            if (index_ == 0) {
                throw std::out_of_range("IncidentEdgeIterator decrement out of range");
            }
            --index_;
            syncCurrent();
            return *this;
        }

        BaseIncidentEdgeIterator operator--(int) {
            BaseIncidentEdgeIterator tmp = *this;
            --(*this);
            return tmp;
        }

        bool operator==(const BaseIncidentEdgeIterator& other) const noexcept {
            return index_ == other.index_ && incident_ == other.incident_;
        }

        bool operator!=(const BaseIncidentEdgeIterator& other) const noexcept {
            return !(*this == other);
        }
    };

    using incident_edge_iterator = BaseIncidentEdgeIterator<false>;
    using const_incident_edge_iterator = BaseIncidentEdgeIterator<true>;
    using reverse_incident_edge_iterator = std::reverse_iterator<incident_edge_iterator>;
    using const_reverse_incident_edge_iterator = std::reverse_iterator<const_incident_edge_iterator>;

    template <bool IsConst>
    class BaseAdjacentVertexIterator {
    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using pointer = std::conditional_t<IsConst, const T*, T*>;
        using reference = std::conditional_t<IsConst, const T&, T&>;

    private:
        std::vector<VertexNode*> adjacent_;
        std::size_t index_ = 0;

    public:
        BaseAdjacentVertexIterator() = default;
        BaseAdjacentVertexIterator(std::vector<VertexNode*> adj, std::size_t idx)
            : adjacent_(std::move(adj)), index_(idx) {}

        reference operator*() const {
            if (index_ >= adjacent_.size()) {
                throw std::out_of_range("AdjacentVertexIterator out of range");
            }
            return adjacent_[index_]->data;
        }

        pointer operator->() const {
            return &(**this);
        }

        BaseAdjacentVertexIterator& operator++() {
            if (index_ >= adjacent_.size()) {
                throw std::out_of_range("AdjacentVertexIterator increment out of range");
            }
            ++index_;
            return *this;
        }

        BaseAdjacentVertexIterator operator++(int) {
            BaseAdjacentVertexIterator tmp = *this;
            ++(*this);
            return tmp;
        }

        BaseAdjacentVertexIterator& operator--() {
            if (index_ == 0) {
                throw std::out_of_range("AdjacentVertexIterator decrement out of range");
            }
            --index_;
            return *this;
        }

        BaseAdjacentVertexIterator operator--(int) {
            BaseAdjacentVertexIterator tmp = *this;
            --(*this);
            return tmp;
        }

        bool operator==(const BaseAdjacentVertexIterator& other) const noexcept {
            return index_ == other.index_ && adjacent_ == other.adjacent_;
        }

        bool operator!=(const BaseAdjacentVertexIterator& other) const noexcept {
            return !(*this == other);
        }
    };

    using adjacent_vertex_iterator = BaseAdjacentVertexIterator<false>;
    using const_adjacent_vertex_iterator = BaseAdjacentVertexIterator<true>;
    using reverse_adjacent_vertex_iterator = std::reverse_iterator<adjacent_vertex_iterator>;
    using const_reverse_adjacent_vertex_iterator = std::reverse_iterator<const_adjacent_vertex_iterator>;

    OrthogonalGraph() = default;

    OrthogonalGraph(const OrthogonalGraph& other) {
        copyFrom(other);
    }

    OrthogonalGraph(OrthogonalGraph&& other) noexcept
        : vertices_(std::move(other.vertices_)),
          edges_(std::move(other.edges_)),
          next_vertex_id_(other.next_vertex_id_) {
        other.next_vertex_id_ = 0;
    }

    ~OrthogonalGraph() {
        clear();
    }

    OrthogonalGraph& operator=(const OrthogonalGraph& other) {
        if (this != &other) {
            clear();
            copyFrom(other);
        }
        return *this;
    }

    OrthogonalGraph& operator=(OrthogonalGraph&& other) noexcept {
        if (this != &other) {
            clear();
            vertices_ = std::move(other.vertices_);
            edges_ = std::move(other.edges_);
            next_vertex_id_ = other.next_vertex_id_;
            other.next_vertex_id_ = 0;
        }
        return *this;
    }

    bool empty() const noexcept {
        return vertices_.empty();
    }

    void clear() noexcept {
        for (EdgeNode* e : edges_) delete e;
        for (VertexNode* v : vertices_) delete v;
        edges_.clear();
        vertices_.clear();
        next_vertex_id_ = 0;
    }

    size_type getVertexCount() const noexcept { return vertices_.size(); }
    size_type getEdgeCount() const noexcept { return edges_.size(); }

    bool hasVertex(const T& val) const {
        return findVertexNode(val) != nullptr;
    }

    bool hasEdge(const T& val1, const T& val2) const {
        return findEdgeNode(val1, val2) != nullptr;
    }

    size_type getVertexDegree(const T& val) const {
        VertexNode* v = findVertexNode(val);
        if (!v) {
            throw std::out_of_range("Vertex not found in getVertexDegree");
        }
        size_type deg = 0;
        EdgeNode* curr = v->first_edge;
        while (curr) {
            ++deg;
            curr = curr->nextFor(v);
        }
        return deg;
    }

    size_type getEdgeDegree(const T& val1, const T& val2) const {
        EdgeNode* target = findEdgeNode(val1, val2);
        if (!target) {
            throw std::out_of_range("Edge not found in getEdgeDegree");
        }

        size_type deg = 0;
        for (EdgeNode* e : edges_) {
            if (e == target) continue;
            bool shares_v1 = (e->v1 == target->v1 || e->v2 == target->v1);
            bool shares_v2 = (e->v1 == target->v2 || e->v2 == target->v2);
            if (shares_v1 || shares_v2) {
                ++deg;
            }
        }
        return deg;
    }

    void addVertex(const T& val) {
        if (hasVertex(val)) return;
        VertexNode* new_v = new VertexNode(val, next_vertex_id_++);
        vertices_.push_back(new_v);
    }

    void addEdge(const T& val1, const T& val2) {
        VertexNode* v1 = findVertexNode(val1);
        VertexNode* v2 = findVertexNode(val2);
        if (!v1 || !v2) {
            throw std::out_of_range("Vertex not found when adding edge");
        }
        if (hasEdge(val1, val2)) return;

        EdgeNode* new_e = new EdgeNode(v1, v2);
        new_e->next_v1 = v1->first_edge;
        v1->first_edge = new_e;

        if (v2 != v1) {
            new_e->next_v2 = v2->first_edge;
            v2->first_edge = new_e;
        }

        edges_.push_back(new_e);
    }

    void removeVertex(const T& val) {
        VertexNode* v = findVertexNode(val);
        if (!v) {
            throw std::out_of_range("Vertex not found when removing vertex");
        }

        std::vector<EdgeNode*> inc = collectIncidentEdges(v);
        for (EdgeNode* e : inc) {
            removeEdgeNodeInternal(e);
        }

        auto it = std::find(vertices_.begin(), vertices_.end(), v);
        if (it != vertices_.end()) {
            vertices_.erase(it);
        }
        delete v;
    }

    void removeEdge(const T& val1, const T& val2) {
        EdgeNode* e = findEdgeNode(val1, val2);
        if (!e) {
            throw std::out_of_range("Edge not found when removing edge");
        }
        removeEdgeNodeInternal(e);
    }

    template <bool IsConst>
    void removeVertex(BaseVertexIterator<IsConst> it) {
        if (it.graph_ != this || it.index_ >= vertices_.size()) {
            throw std::out_of_range("Invalid vertex iterator in removeVertex");
        }
        removeVertex(vertices_[it.index_]->data);
    }

    template <bool IsConst>
    void removeEdge(BaseEdgeIterator<IsConst> it) {
        if (it.graph_ != this || it.index_ >= edges_.size()) {
            throw std::out_of_range("Invalid edge iterator in removeEdge");
        }
        EdgeNode* target = edges_[it.index_];
        removeEdgeNodeInternal(target);
    }

    iterator begin() noexcept { return iterator(this, 0); }
    iterator end() noexcept { return iterator(this, vertices_.size()); }
    const_iterator begin() const noexcept { return const_iterator(this, 0); }
    const_iterator end() const noexcept { return const_iterator(this, vertices_.size()); }
    const_iterator cbegin() const noexcept { return const_iterator(this, 0); }
    const_iterator cend() const noexcept { return const_iterator(this, vertices_.size()); }

    reverse_iterator rbegin() noexcept { return reverse_iterator(end()); }
    reverse_iterator rend() noexcept { return reverse_iterator(begin()); }
    const_reverse_iterator rbegin() const noexcept { return const_reverse_iterator(end()); }
    const_reverse_iterator rend() const noexcept { return const_reverse_iterator(begin()); }
    const_reverse_iterator crbegin() const noexcept { return const_reverse_iterator(cend()); }
    const_reverse_iterator crend() const noexcept { return const_reverse_iterator(cbegin()); }

    edge_iterator edge_begin() noexcept { return edge_iterator(this, 0); }
    edge_iterator edge_end() noexcept { return edge_iterator(this, edges_.size()); }
    const_edge_iterator edge_begin() const noexcept { return const_edge_iterator(this, 0); }
    const_edge_iterator edge_end() const noexcept { return const_edge_iterator(this, edges_.size()); }
    const_edge_iterator cedge_begin() const noexcept { return const_edge_iterator(this, 0); }
    const_edge_iterator cedge_end() const noexcept { return const_edge_iterator(this, edges_.size()); }

    reverse_edge_iterator redge_begin() noexcept { return reverse_edge_iterator(edge_end()); }
    reverse_edge_iterator redge_end() noexcept { return reverse_edge_iterator(edge_begin()); }
    const_reverse_edge_iterator redge_begin() const noexcept { return const_reverse_edge_iterator(edge_end()); }
    const_reverse_edge_iterator redge_end() const noexcept { return const_reverse_edge_iterator(edge_begin()); }
    const_reverse_edge_iterator credge_begin() const noexcept { return const_reverse_edge_iterator(cedge_end()); }
    const_reverse_edge_iterator credge_end() const noexcept { return const_reverse_edge_iterator(cedge_begin()); }

    incident_edge_iterator incident_begin(const T& val) {
        VertexNode* v = findVertexNode(val);
        if (!v) throw std::out_of_range("Vertex not found in incident_begin");
        return incident_edge_iterator(collectIncidentEdges(v), 0);
    }

    incident_edge_iterator incident_end(const T& val) {
        VertexNode* v = findVertexNode(val);
        if (!v) throw std::out_of_range("Vertex not found in incident_end");
        auto list = collectIncidentEdges(v);
        std::size_t sz = list.size();
        return incident_edge_iterator(std::move(list), sz);
    }

    const_incident_edge_iterator cincident_begin(const T& val) const {
        VertexNode* v = findVertexNode(val);
        if (!v) throw std::out_of_range("Vertex not found in cincident_begin");
        return const_incident_edge_iterator(collectIncidentEdges(v), 0);
    }

    const_incident_edge_iterator cincident_end(const T& val) const {
        VertexNode* v = findVertexNode(val);
        if (!v) throw std::out_of_range("Vertex not found in cincident_end");
        auto list = collectIncidentEdges(v);
        std::size_t sz = list.size();
        return const_incident_edge_iterator(std::move(list), sz);
    }

    reverse_incident_edge_iterator rincident_begin(const T& val) {
        return reverse_incident_edge_iterator(incident_end(val));
    }

    reverse_incident_edge_iterator rincident_end(const T& val) {
        return reverse_incident_edge_iterator(incident_begin(val));
    }

    const_reverse_incident_edge_iterator crincident_begin(const T& val) const {
        return const_reverse_incident_edge_iterator(cincident_end(val));
    }

    const_reverse_incident_edge_iterator crincident_end(const T& val) const {
        return const_reverse_incident_edge_iterator(cincident_begin(val));
    }

    adjacent_vertex_iterator adj_begin(const T& val) {
        VertexNode* v = findVertexNode(val);
        if (!v) throw std::out_of_range("Vertex not found in adj_begin");
        return adjacent_vertex_iterator(collectAdjacentVertices(v), 0);
    }

    adjacent_vertex_iterator adj_end(const T& val) {
        VertexNode* v = findVertexNode(val);
        if (!v) throw std::out_of_range("Vertex not found in adj_end");
        auto list = collectAdjacentVertices(v);
        std::size_t sz = list.size();
        return adjacent_vertex_iterator(std::move(list), sz);
    }

    const_adjacent_vertex_iterator cadj_begin(const T& val) const {
        VertexNode* v = findVertexNode(val);
        if (!v) throw std::out_of_range("Vertex not found in cadj_begin");
        return const_adjacent_vertex_iterator(collectAdjacentVertices(v), 0);
    }

    const_adjacent_vertex_iterator cadj_end(const T& val) const {
        VertexNode* v = findVertexNode(val);
        if (!v) throw std::out_of_range("Vertex not found in cadj_end");
        auto list = collectAdjacentVertices(v);
        std::size_t sz = list.size();
        return const_adjacent_vertex_iterator(std::move(list), sz);
    }

    reverse_adjacent_vertex_iterator radj_begin(const T& val) {
        return reverse_adjacent_vertex_iterator(adj_end(val));
    }

    reverse_adjacent_vertex_iterator radj_end(const T& val) {
        return reverse_adjacent_vertex_iterator(adj_begin(val));
    }

    const_reverse_adjacent_vertex_iterator cradj_begin(const T& val) const {
        return const_reverse_adjacent_vertex_iterator(cadj_end(val));
    }

    const_reverse_adjacent_vertex_iterator cradj_end(const T& val) const {
        return const_reverse_adjacent_vertex_iterator(cadj_begin(val));
    }

    bool operator==(const OrthogonalGraph& other) const {
        if (vertices_.size() != other.vertices_.size() || edges_.size() != other.edges_.size()) {
            return false;
        }
        for (const VertexNode* v : vertices_) {
            if (!other.hasVertex(v->data)) return false;
        }
        for (const EdgeNode* e : edges_) {
            if (!other.hasEdge(e->v1->data, e->v2->data)) return false;
        }
        return true;
    }

    bool operator!=(const OrthogonalGraph& other) const {
        return !(*this == other);
    }

    bool operator<(const OrthogonalGraph& other) const {
        if (vertices_.size() != other.vertices_.size()) {
            return vertices_.size() < other.vertices_.size();
        }
        return edges_.size() < other.edges_.size();
    }

    bool operator>(const OrthogonalGraph& other) const {
        return other < *this;
    }

    bool operator<=(const OrthogonalGraph& other) const {
        return !(*this > other);
    }

    bool operator>=(const OrthogonalGraph& other) const {
        return !(*this < other);
    }

    friend std::ostream& operator<<(std::ostream& os, const OrthogonalGraph& g) {
        os << "OrthogonalGraph [Vertices: " << g.getVertexCount()
           << ", Edges: " << g.getEdgeCount() << "]\n";
        os << "Vertices: ";
        std::for_each(g.cbegin(), g.cend(), [&os](const T& v) {
            os << v << " ";
        });
        os << "\nEdges: ";
        std::for_each(g.cedge_begin(), g.cedge_end(), [&os](const std::pair<T, T>& e) {
            os << "(" << e.first << " -- " << e.second << ") ";
        });
        os << "\n";
        return os;
    }
};

#endif
