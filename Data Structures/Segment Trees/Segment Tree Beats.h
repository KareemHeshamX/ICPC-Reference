Segment tree beats
 · CPP
/*
 * =====================================================================
 *   SEGMENT TREE BEATS  --  beginner-friendly template
 * =====================================================================
 *
 *  WHAT IS IT?
 *  A segment tree that supports these range operations on an array:
 *      chmin(l, r, x)   a[i] = min(a[i], x)   for i in [l, r]
 *      chmax(l, r, x)   a[i] = max(a[i], x)   for i in [l, r]
 *      add(l, r, v)     a[i] += v             for i in [l, r]
 *      assign(l, r, x)  a[i] = x              for i in [l, r]
 *  and these range queries:
 *      sum(l, r), getMax(l, r), getMin(l, r), get(i)
 *
 *  WHY CAN'T A NORMAL LAZY TAG DO chmin?
 *  After "a[i] = min(a[i], x)" the new sum depends on HOW MANY elements
 *  were bigger than x, and a plain node does not know that.
 *
 *  THE IDEA (for chmin; chmax is the mirror image)
 *  Every node stores:
 *      mx1  = the maximum value in the segment
 *      mx2  = the STRICT second maximum (biggest value that is < mx1)
 *      mxc  = how many elements are equal to mx1
 *  To apply chmin(x) on a node:
 *      1) x >= mx1        -> nothing changes, return.
 *      2) mx2 < x < mx1   -> ONLY the elements equal to mx1 change (they
 *                            all become x).  sum -= (mx1 - x) * mxc.
 *                            This is O(1), no recursion needed.
 *      3) x <= mx2        -> we cannot decide here, go down to children.
 *                            (After this, mx1 and mx2 become equal, so
 *                            the node has one distinct value less.
 *                            That is why the total work stays small.)
 *
 *  COMPLEXITY
 *      Level 1 (chmin only, sum/max queries): O((n + q) log n) amortized
 *      Level 2 (chmin + chmax + add)         : O((n + q) log^2 n) amortized
 *
 *  INDEXING
 *      0-indexed, inclusive ranges [l, r].   Values are long long.
 * =====================================================================
 */
struct SegTreeBeats {
    struct Node {
        ll  sum;
        ll  mx1, mx2; int mxc;   // max / strict 2nd max / count of max
        ll  mn1, mn2; int mnc;   // min / strict 2nd min / count of min
        ll  lazyAdd;             // pending "add" for the children
    };
    int n;
    vector<Node> t;

    SegTreeBeats(const vector<ll>& a) : n((int)a.size()), t(4 * max(1, (int)a.size())) {
        build(1, 0, n - 1, a);
    }

    // ================= PUBLIC API (0-indexed, inclusive) ===============
    void add   (int l, int r, ll v) { doAdd  (1, 0, n - 1, l, r, v); }  // a[i] += v
    void chmin (int l, int r, ll x) { doChmin(1, 0, n - 1, l, r, x); }  // a[i] = min(a[i], x)
    void chmax (int l, int r, ll x) { doChmax(1, 0, n - 1, l, r, x); }  // a[i] = max(a[i], x)
    void assign(int l, int r, ll x) { chmin(l, r, x); chmax(l, r, x); } // a[i] = x
    ll   sum   (int l, int r)       { return qSum(1, 0, n - 1, l, r); }
    ll   getMax(int l, int r)       { return qMax(1, 0, n - 1, l, r); }
    ll   getMin(int l, int r)       { return qMin(1, 0, n - 1, l, r); }
    ll   get   (int i)              { return qSum(1, 0, n - 1, i, i); }
    vector<ll> toVector() {          // handy for debugging
        vector<ll> res(n);
        collect(1, 0, n - 1, res);
        return res;
    }

    // ================= INTERNALS =======================================

    // Recompute node o from its two children.
    void pull(int o) {
        Node &L = t[2 * o], &R = t[2 * o + 1], &P = t[o];
        P.sum = L.sum + R.sum;
        // ---- maximum side ----
        if (L.mx1 > R.mx1)      { P.mx1 = L.mx1; P.mxc = L.mxc; P.mx2 = max(L.mx2, R.mx1); }
        else if (L.mx1 < R.mx1) { P.mx1 = R.mx1; P.mxc = R.mxc; P.mx2 = max(L.mx1, R.mx2); }
        else                    { P.mx1 = L.mx1; P.mxc = L.mxc + R.mxc; P.mx2 = max(L.mx2, R.mx2); }
        // ---- minimum side (mirror image) ----
        if (L.mn1 < R.mn1)      { P.mn1 = L.mn1; P.mnc = L.mnc; P.mn2 = min(L.mn2, R.mn1); }
        else if (L.mn1 > R.mn1) { P.mn1 = R.mn1; P.mnc = R.mnc; P.mn2 = min(L.mn1, R.mn2); }
        else                    { P.mn1 = L.mn1; P.mnc = L.mnc + R.mnc; P.mn2 = min(L.mn2, R.mn2); }
        P.lazyAdd = 0;
    }

    // Tag 1: add v to every element of node o (len = size of its segment).
    void applyAdd(int o, int len, ll v) {
        Node &x = t[o];
        x.sum += v * len;
        x.mx1 += v; if (x.mx2 != -INF) x.mx2 += v;   // keep the sentinel intact
        x.mn1 += v; if (x.mn2 !=  INF) x.mn2 += v;
        x.lazyAdd += v;
    }

    // Tag 2: chmin(v) on the whole node. ONLY valid when v > mx2.
    void applyMin(int o, ll v) {
        Node &x = t[o];
        if (v >= x.mx1) return;                       // no effect
        x.sum -= (x.mx1 - v) * x.mxc;                 // only max elements shrink
        // The minimum side may be affected too:
        if (x.mn1 == x.mx1)      x.mn1 = v;           // all values equal -> min changes
        else if (x.mn2 == x.mx1) x.mn2 = v;           // exactly 2 distinct values -> 2nd min changes
        x.mx1 = v;
    }

    // Tag 3: chmax(v) on the whole node. ONLY valid when v < mn2.
    void applyMax(int o, ll v) {
        Node &x = t[o];
        if (v <= x.mn1) return;                       // no effect
        x.sum += (v - x.mn1) * x.mnc;                 // only min elements grow
        if (x.mx1 == x.mn1)      x.mx1 = v;           // all values equal
        else if (x.mx2 == x.mn1) x.mx2 = v;           // exactly 2 distinct values
        x.mn1 = v;
    }

    // Push pending work from node o (segment [l, r]) to its children.
    // ORDER MATTERS: first the plain add, then the max/min caps.
    // (The node's own mx1 / mn1 act as the chmin / chmax tags.)
    void push(int o, int l, int r) {
        int m = (l + r) / 2, L = 2 * o, R = 2 * o + 1;
        if (t[o].lazyAdd != 0) {
            applyAdd(L, m - l + 1, t[o].lazyAdd);
            applyAdd(R, r - m,     t[o].lazyAdd);
            t[o].lazyAdd = 0;
        }
        applyMin(L, t[o].mx1); applyMin(R, t[o].mx1);
        applyMax(L, t[o].mn1); applyMax(R, t[o].mn1);
    }

    void build(int o, int l, int r, const vector<ll>& a) {
        if (l == r) {
            t[o] = {a[l], a[l], -INF, 1, a[l], INF, 1, 0};
            return;
        }
        int m = (l + r) / 2;
        build(2 * o, l, m, a);
        build(2 * o + 1, m + 1, r, a);
        pull(o);
    }

    // ---------------- updates ----------------
    void doAdd(int o, int l, int r, int ql, int qr, ll v) {
        if (qr < l || r < ql) return;
        if (ql <= l && r <= qr) { applyAdd(o, r - l + 1, v); return; }
        push(o, l, r);
        int m = (l + r) / 2;
        doAdd(2 * o, l, m, ql, qr, v);
        doAdd(2 * o + 1, m + 1, r, ql, qr, v);
        pull(o);
    }

    void doChmin(int o, int l, int r, int ql, int qr, ll x) {
        if (qr < l || r < ql || t[o].mx1 <= x) return;           // case 1
        if (ql <= l && r <= qr && t[o].mx2 < x) {                // case 2
            applyMin(o, x);
            return;
        }
        push(o, l, r);                                           // case 3
        int m = (l + r) / 2;
        doChmin(2 * o, l, m, ql, qr, x);
        doChmin(2 * o + 1, m + 1, r, ql, qr, x);
        pull(o);
    }

    void doChmax(int o, int l, int r, int ql, int qr, ll x) {
        if (qr < l || r < ql || t[o].mn1 >= x) return;           // case 1
        if (ql <= l && r <= qr && t[o].mn2 > x) {                // case 2
            applyMax(o, x);
            return;
        }
        push(o, l, r);                                           // case 3
        int m = (l + r) / 2;
        doChmax(2 * o, l, m, ql, qr, x);
        doChmax(2 * o + 1, m + 1, r, ql, qr, x);
        pull(o);
    }

    // ---------------- queries ----------------
    ll qSum(int o, int l, int r, int ql, int qr) {
        if (qr < l || r < ql) return 0;
        if (ql <= l && r <= qr) return t[o].sum;
        push(o, l, r);
        int m = (l + r) / 2;
        return qSum(2 * o, l, m, ql, qr) + qSum(2 * o + 1, m + 1, r, ql, qr);
    }
    ll qMax(int o, int l, int r, int ql, int qr) {
        if (qr < l || r < ql) return -INF;
        if (ql <= l && r <= qr) return t[o].mx1;
        push(o, l, r);
        int m = (l + r) / 2;
        return max(qMax(2 * o, l, m, ql, qr), qMax(2 * o + 1, m + 1, r, ql, qr));
    }
    ll qMin(int o, int l, int r, int ql, int qr) {
        if (qr < l || r < ql) return INF;
        if (ql <= l && r <= qr) return t[o].mn1;
        push(o, l, r);
        int m = (l + r) / 2;
        return min(qMin(2 * o, l, m, ql, qr), qMin(2 * o + 1, m + 1, r, ql, qr));
    }
    void collect(int o, int l, int r, vector<ll>& res) {
        if (l == r) { res[l] = t[o].sum; return; }
        push(o, l, r);
        int m = (l + r) / 2;
        collect(2 * o, l, m, res);
        collect(2 * o + 1, m + 1, r, res);
    }
};