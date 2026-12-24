// unweighted graph
const int INF = 1e5;
int n;
vector<vector<int>>adj;

int get_shortest_cycle(int start) {
    vector<int> dist(n + 1, INF), parent(n + 1, -1);
    queue<int> q;
    dist[start] = 0;
    q.push(start);
    int mn_cycle = INF;
    while (!q.empty()) {
        int u = q.front(); q.pop();
        for (int v : adj[u]) {
            if (dist[v] == INF) {
                dist[v] = dist[u] + 1;
                parent[v] = u;
                q.push(v);
            } else if (parent[u] != v) {
                mn_cycle = min(mn_cycle, dist[u] + dist[v] + 1);
            }
        }
    }
    return mn_cycle;
}

// weighted graph
const ll INF = 1e18;
int n;
vector<vector<pair<int, ll>>> adj;

ll get_shortest_cycle(int start) {
    vector<ll> dist(n + 1, INF);
    vector<int> parent(n + 1, -1);
    // Min-heap priority queue stores pairs of {current_distance, node}
    priority_queue<pair<ll, int>, vector<pair<ll, int>>, greater<pair<ll, int>>> pq;
    dist[start] = 0;
    pq.push({0, start});
    ll mn_cycle = INF;
    while (!pq.empty()) {
        auto [d, u] = pq.top();
        pq.pop();
        if (d > dist[u]) continue;
        for (auto edge : adj[u]) {
            int v = edge.first;
            ll w = edge.second;
            if (dist[v] > dist[u] + w) {
                // Node v is unvisited, or we found a shorter path to it
                dist[v] = dist[u] + w;
                parent[v] = u;
                pq.push({dist[v], v});
            } else if (parent[u] != v) {
                // Node v is visited, and it's NOT the parent we just came from.
                // We found a cross-edge forming a cycle!
                // Cycle length = distance to u + distance to v + weight of the connecting edge
                mn_cycle = min(mn_cycle, dist[u] + dist[v] + w);
            }
        }
    }
    return mn_cycle;
}

// Shortest cycle: directed or undirected, weights >= 0, vertices 1..n
template <typename T = long long>
struct ShortestCycle {
    struct Edge { int to; T w; int id; };
    static constexpr T INF = numeric_limits<T>::max() / 4;

    int n, m = 0;
    bool directed, unit = true;          // unit: all weights are 1 -> BFS
    vector<vector<Edge>> adj;

    ShortestCycle(int n, bool directed = false) : n(n), directed(directed), adj(n + 1) {}

    void add_edge(int u, int v, T w = 1) {
        adj[u].push_back({v, w, m});
        if (!directed) adj[v].push_back({u, w, m});
        unit &= (w == 1);
        m++;
    }

    // {length, vertices in order}, or {INF, {}} if there is no cycle
    pair<T, vector<int>> solve() {
        pair<T, vector<int>> best{INF, {}};
        for (int s = 1; s <= n; s++) search(s, best);
        return best;
    }

private:
    vector<T> dist;
    vector<int> par, pe;                 // parent vertex, parent edge id

    vector<int> path(int x) const {      // x -> ... -> start
        vector<int> p;
        for (; x != -1; x = par[x]) p.push_back(x);
        return p;
    }

    void search(int s, pair<T, vector<int>> &best) {
        dist.assign(n + 1, INF);
        par.assign(n + 1, -1);
        pe.assign(n + 1, -1);
        dist[s] = 0;

        T mn = best.first, bw = 0;
        int a = -1, b = -1;              // edge a-b closes the cycle

        auto relax = [&](int u, const Edge &e) {
            int v = e.to;
            if (dist[u] + e.w < dist[v]) {
                dist[v] = dist[u] + e.w;
                par[v] = u;
                pe[v] = e.id;
                return true;
            }
            if (directed ? v == s : e.id != pe[u]) {
                T len = dist[u] + e.w + (directed ? T(0) : dist[v]);
                if (len < mn) mn = len, a = u, b = v, bw = e.w;
            }
            return false;
        };

        if (unit) {
            queue<int> q;
            q.push(s);
            while (!q.empty()) {
                int u = q.front(); q.pop();
                for (auto &e : adj[u])
                    if (relax(u, e)) q.push(e.to);
            }
        } else {
            priority_queue<pair<T, int>, vector<pair<T, int>>, greater<>> pq;
            pq.push({T(0), s});
            while (!pq.empty()) {
                auto [d, u] = pq.top(); pq.pop();
                if (d > dist[u]) continue;
                for (auto &e : adj[u])
                    if (relax(u, e)) pq.push({dist[e.to], e.to});
            }
        }

        if (a == -1) return;

        vector<int> cyc = path(a);
        if (directed) {
            reverse(cyc.begin(), cyc.end());           // s -> a, then a -> s
            best = {dist[a] + bw, cyc};
            return;
        }
        vector<int> pb = path(b);
        while (cyc.size() > 1 && pb.size() > 1 && cyc[cyc.size() - 2] == pb[pb.size() - 2]) {
            cyc.pop_back();
            pb.pop_back();
        }
        T len = dist[a] + dist[b] + bw - 2 * dist[cyc.back()];   // cyc.back() = LCA
        pb.pop_back();
        cyc.insert(cyc.end(), pb.rbegin(), pb.rend());
        best = {len, cyc};
    }
};