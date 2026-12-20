#include <bits/stdc++.h>
using namespace std;
using ll = long long;

/*
 * Block-Cut Tree (a.k.a. "round-square tree")  --  O(n + m) build, fully iterative.
 *
 * Tree nodes:  0 .. n-1       original vertices
 *              n .. n+B-1     blocks (biconnected components); block k is node n+k
 * Tree edges:  block <-> every original vertex that belongs to that block.
 *
 * Facts you can rely on
 *  - vertex v is a cut vertex            <=>  t[v].size() >= 2
 *  - isolated vertex                     <=>  single-node tree, no block
 *  - a bridge is a block of size 2
 *  - u, v share a block                  <=>  tree dist(u, v) == 2
 *  - original vertices strictly inside the tree path u..v are exactly the
 *    vertices whose removal disconnects u from v
 *  - B <= n - 1, so the tree has < 2n nodes
 *
 * Robust to: multi-edges, self-loops, disconnected graphs, isolated vertices.
 * (No parent-skipping is needed: the test low[v] >= tin[p] is unaffected by
 *  a duplicate edge back to the parent.)
 *
 * Usage:
 *   BlockCutTree T(n);
 *   T.add_edge(u, v);            // 0-indexed, any number of times
 *   T.build();                   // build(false) skips the LCA tables
 */
struct BlockCutTree {
    int n, B = 0, LOG = 1;
    vector<vector<int>> g;      // original graph
    vector<vector<int>> t;      // block-cut tree, size n + B
    vector<int> comp;           // connected-component id of each original vertex
    vector<int> csz;            // csz[c] = number of original vertices in component c
    vector<int> dep, cv;        // tree depth; #original vertices on root..x path
    vector<vector<int>> up;     // binary lifting (roots point to themselves)

    explicit BlockCutTree(int n) : n(n), g(n) {}

    void add_edge(int u, int v) {
        if (u == v) return;     // self-loops never matter
        g[u].push_back(v);
        g[v].push_back(u);
    }

    void build(bool withLca = true) {
        t.assign(n, {});
        comp.assign(n, -1);
        csz.clear();
        B = 0;
        vector<int> tin(n, 0), low(n, 0), it(n, 0), stk, cs;
        int timer = 0;
        for (int r = 0; r < n; r++) {
            if (tin[r]) continue;
            int c = (int)csz.size(), cnt = 1;
            tin[r] = low[r] = ++timer;
            comp[r] = c;
            stk.push_back(r);   // vertex stack (for popping blocks)
            cs.push_back(r);    // call stack
            while (!cs.empty()) {
                int u = cs.back();
                if (it[u] < (int)g[u].size()) {
                    int v = g[u][it[u]++];
                    if (tin[v]) {
                        low[u] = min(low[u], tin[v]);
                    } else {
                        tin[v] = low[v] = ++timer;
                        comp[v] = c;
                        cnt++;
                        stk.push_back(v);
                        cs.push_back(v);
                    }
                } else {
                    cs.pop_back();
                    if (cs.empty()) break;
                    int p = cs.back();
                    low[p] = min(low[p], low[u]);
                    if (low[u] >= tin[p]) {         // p closes a block with u's subtree
                        int id = n + B++;
                        t.emplace_back();
                        t[id].push_back(p);
                        t[p].push_back(id);
                        int w;
                        do {
                            w = stk.back();
                            stk.pop_back();
                            t[id].push_back(w);
                            t[w].push_back(id);
                        } while (w != u);
                    }
                }
            }
            stk.pop_back();                          // remove the root
            csz.push_back(cnt);
        }
        if (withLca) prepare();
    }

    // Root every tree of the forest, fill dep / cv / binary lifting.
    void prepare() {
        int N = n + B;
        while ((1 << LOG) < N) LOG++;
        up.assign(LOG, vector<int>(N, 0));
        dep.assign(N, 0);
        cv.assign(N, 0);
        vector<char> seen(N, 0);
        vector<int> q;
        q.reserve(N);
        for (int r = 0; r < n; r++) {                // every tree contains an original vertex
            if (seen[r]) continue;
            seen[r] = 1;
            up[0][r] = r;
            dep[r] = 0;
            cv[r] = 1;
            q.clear();
            q.push_back(r);
            for (size_t h = 0; h < q.size(); h++) {
                int x = q[h];
                for (int y : t[x]) {
                    if (seen[y]) continue;
                    seen[y] = 1;
                    up[0][y] = x;
                    dep[y] = dep[x] + 1;
                    cv[y] = cv[x] + (y < n);
                    q.push_back(y);
                }
            }
        }
        for (int j = 1; j < LOG; j++)
            for (int x = 0; x < N; x++) up[j][x] = up[j - 1][up[j - 1][x]];
    }

    // ---------- queries (need build(true)) ----------

    // LCA in the block-cut tree. Only valid when both nodes are in the same component.
    int lca(int a, int b) const {
        if (dep[a] < dep[b]) swap(a, b);
        for (int d = dep[a] - dep[b], j = 0; d; d >>= 1, j++)
            if (d & 1) a = up[j][a];
        if (a == b) return a;
        for (int j = LOG - 1; j >= 0; j--)
            if (up[j][a] != up[j][b]) a = up[j][a], b = up[j][b];
        return up[0][a];
    }

    int dist(int a, int b) const { return dep[a] + dep[b] - 2 * dep[lca(a, b)]; }

    bool connected(int u, int v) const { return comp[u] == comp[v]; }

    bool is_cut(int v) const { return t[v].size() >= 2; }

    // u != v, connected, and some block contains both
    bool same_block(int u, int v) const {
        return u != v && connected(u, v) && dist(u, v) == 2;
    }

    // number of vertices w (w != u, w != v) whose removal disconnects u from v.
    // -1 if u and v are not connected, 0 if u == v.
    int separators(int u, int v) const {
        if (!connected(u, v)) return -1;
        if (u == v) return 0;
        int l = lca(u, v);
        return cv[u] + cv[v] - 2 * cv[l] + (l < n) - 2;
    }

    // does removing w (w != u, w != v) disconnect u from v?
    bool separates(int w, int u, int v) const {
        if (w == u || w == v) return false;
        if (!connected(u, v) || !connected(u, w)) return false;
        return dist(u, w) + dist(w, v) == dist(u, v);
    }

    int block_size(int b) const { return (int)t[n + b].size(); }   // b in [0, B)
};

#ifndef BCT_TEST
// Example: Tomb Tunnels  =  sum C(comp,2) - sum C(block,2)
int main() {
    int n, m;
    scanf("%d %d", &n, &m);
    BlockCutTree T(n);
    for (int i = 0; i < m; i++) {
        int u, v;
        scanf("%d %d", &u, &v);
        T.add_edge(u - 1, v - 1);
    }
    T.build(false);
    ll ans = 0;
    for (int s : T.csz) ans += (ll)s * (s - 1) / 2;
    for (int b = 0; b < T.B; b++) {
        ll s = T.block_size(b);
        ans -= s * (s - 1) / 2;
    }
    printf("%lld\n", ans);
}
#endif