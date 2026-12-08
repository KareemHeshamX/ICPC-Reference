#define i64 uint64_t
const i64 MOD = (1ULL << 61) - 1;
inline i64 mul(i64 a, i64 b) {
    __uint128_t p = (__uint128_t) a * b;
    i64 ret = (i64) (p >> 61) + (i64) (p & MOD);
    return ret >= MOD ? ret - MOD : ret;
}
inline i64 add(i64 a, i64 b) { return a + b >= MOD ? a + b - MOD : a + b; }
inline i64 sub(i64 a, i64 b) { return a >= b ? a - b : a - b + MOD; }
inline i64 power_mod(i64 base, i64 exp) {
    i64 res = 1;
    while (exp > 0) {
        if (exp % 2 == 1) res = mul(res, base);
        base = mul(base, base);
        exp /= 2;
    }
    return res;
}
// Path hash with point updates. Nodes are 1..n, root has depth 1.
//   build  O(n log n) | update(x, c) O(log n) | get_path_hash(u, v) O(log n)
// get_path_hash(u, v) = hash of the string val[u], ..., val[v] (u -> v).
// Values must be in [1, MOD) (letters are fine). 0 is a bad value.
struct TreePathHasher {
    inline static vector<i64> pw = {1}, invPw = {1};
    inline static i64 BASE = 0;
    int n, LOG, timer = 0;
    vector<vector<int> > up;
    vector<int> depth, tin, tout;
    vector<i64> val;              // current value of every node
    // Both are Fenwick trees over the Euler tour: range add on a subtree, point query.
    //   hUp(u)   = sum_{w on root..u} val[w] * B^depth[w]
    //   hDown(u) = B^depth[u] * sum_{w on root..u} val[w] * B^-depth[w]
    vector<i64> bitUp, bitDown;
    static void init_base(int max_n) {
        if (BASE == 0) {
            mt19937_64 rng(chrono::steady_clock::now().time_since_epoch().count());
            uniform_int_distribution<i64> dist(257, MOD - 2);
            BASE = dist(rng);
        }
        while (pw.size() <= max_n + 5) pw.push_back(mul(pw.back(), BASE));
        i64 invB = power_mod(BASE, MOD - 2);
        while (invPw.size() <= max_n + 5) invPw.push_back(mul(invPw.back(), invB));
    }
    void bit_add(vector<i64> &t, int i, i64 v) {
        for (; i <= n; i += i & -i) t[i] = add(t[i], v);
    }
    i64 bit_get(const vector<i64> &t, int i) const {
        i64 r = 0;
        for (; i > 0; i -= i & -i) r = add(r, t[i]);
        return r;
    }
    void range_add(vector<i64> &t, int l, int r, i64 v) {
        bit_add(t, l, v);
        bit_add(t, r + 1, sub(0, v));
    }
    // add delta to the value of node x: only x's subtree sees it
    void apply(int x, i64 delta) {
        range_add(bitUp, tin[x], tout[x], mul(delta, pw[depth[x]]));
        range_add(bitDown, tin[x], tout[x], mul(delta, invPw[depth[x]]));
    }
    i64 hUp(int u) const { return bit_get(bitUp, tin[u]); }                       // tin[0] = 0 -> 0
    i64 hDown(int u) const { return mul(bit_get(bitDown, tin[u]), pw[depth[u]]); } // node 0 -> 0
    TreePathHasher(int _n, const vector<vector<int> > &adj
                   , const vector<char> &chars, int root = 1) {
        n = _n;
        init_base(n);
        LOG = ceil(log2(n + 1)) + 1;
        up.assign(n + 1, vector<int>(LOG, 0));
        depth.assign(n + 1, 0);
        tin.assign(n + 1, 0);
        tout.assign(n + 1, 0);
        val.assign(n + 1, 0);
        bitUp.assign(n + 2, 0);
        bitDown.assign(n + 2, 0);
        auto dfs = [&](auto &self, int u, int p, int d) -> void {
            depth[u] = d;
            up[u][0] = p;
            tin[u] = ++timer;
            for (int i = 1; i < LOG; i++)
                up[u][i] = up[up[u][i - 1]][i - 1];
            for (int v: adj[u]) {
                if (v != p) self(self, v, u, d + 1);
            }
            tout[u] = timer;
        };
        dfs(dfs, root, 0, 1);
        for (int u = 1; u <= n; u++) {
            val[u] = (unsigned char) chars[u];
            apply(u, val[u]);
        }
    }
    // set the value of node x to c (1 <= c < MOD)
    void update(int x, i64 c) {
        apply(x, sub(c, val[x]));
        val[x] = c;
    }
    int get_lca(int u, int v) {
        if (depth[u] < depth[v]) swap(u, v);
        int diff = depth[u] - depth[v];
        for (int i = 0; i < LOG; i++)
            if ((diff >> i) & 1) u = up[u][i];
        if (u == v) return u;
        for (int i = LOG - 1; i >= 0; i--) {
            if (up[u][i] != up[v][i]) {
                u = up[u][i];
                v = up[v][i];
            }
        }
        return up[u][0];
    }
    i64 get_path_hash(int u, int v) {
        int lc = get_lca(u, v);
        int lc_p = up[lc][0];
        i64 H1 = sub(hUp(u), hUp(lc_p));
        H1 = mul(H1, invPw[depth[lc]]);
        int L2 = depth[v] - depth[lc];
        i64 H2 = 0;
        if (L2 > 0) H2 = sub(hDown(v), mul(hDown(lc), pw[L2]));
        return add(mul(H1, pw[L2]), H2);
    }
};