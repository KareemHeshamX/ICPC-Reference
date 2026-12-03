#include <bits/stdc++.h>
using namespace std;

// Iterative (bottom-up) lazy segment tree, all ranges are inclusive [l, r].
//   T      : node value            L : lazy tag
//   merge  : T(T, T)               combines two children
//   apply  : T(T, L, len)          applies a tag to a node covering `len` leaves
//   compose: L(new, old)           tag equivalent to "old first, then new"
//   neutral / lazy_neutral         identity of merge / identity tag
template <class T, class L,
          class F = function<T(const T&, const T&)>,
          class A = function<T(const T&, const L&, int)>,
          class C = function<L(const L&, const L&)>>
struct lazy_segment_tree {
    int n, h;
    vector<T> tree;
    vector<L> lazy;
    T neutral;
    L lazy_neutral;
    F merge;
    A apply;
    C compose;

    lazy_segment_tree() {}
    lazy_segment_tree(int _n, F _merge, A _apply, C _compose, T _neutral, L _lazy_neutral)
        : neutral(_neutral), lazy_neutral(_lazy_neutral), merge(_merge), apply(_apply), compose(_compose) {
        n = 1, h = 0;
        while (n < _n) n *= 2, h++;
        tree.assign(2 * n, neutral);
        lazy.assign(2 * n, lazy_neutral);
    }

    int len(int k) { return n >> (31 - __builtin_clz(k)); }  // leaves under node k

    void apply_node(int k, const L& f) {
        tree[k] = apply(tree[k], f, len(k));
        if (k < n) lazy[k] = compose(f, lazy[k]);
    }
    void push(int k) {
        apply_node(2 * k, lazy[k]);
        apply_node(2 * k + 1, lazy[k]);
        lazy[k] = lazy_neutral;
    }
    void pull(int k) { tree[k] = merge(tree[2 * k], tree[2 * k + 1]); }

    void build(const vector<T>& a) {
        tree.assign(2 * n, neutral);
        lazy.assign(2 * n, lazy_neutral);
        for (int i = 0; i < (int)a.size(); i++) tree[n + i] = a[i];
        for (int k = n - 1; k >= 1; k--) pull(k);
    }

    // point assignment
    void update(int k, T x) {
        k += n;
        for (int i = h; i >= 1; i--) push(k >> i);
        tree[k] = x;
        for (int i = 1; i <= h; i++) pull(k >> i);
    }

    // range update: apply tag f on [l, r]
    void update(int l, int r, L f) {
        l += n, r += n + 1;
        for (int i = h; i >= 1; i--) {
            if (((l >> i) << i) != l) push(l >> i);
            if (((r >> i) << i) != r) push((r - 1) >> i);
        }
        for (int a = l, b = r; a < b; a >>= 1, b >>= 1) {
            if (a & 1) apply_node(a++, f);
            if (b & 1) apply_node(--b, f);
        }
        for (int i = 1; i <= h; i++) {
            if (((l >> i) << i) != l) pull(l >> i);
            if (((r >> i) << i) != r) pull((r - 1) >> i);
        }
    }

    T query(int l, int r) {
        l += n, r += n + 1;
        for (int i = h; i >= 1; i--) {
            if (((l >> i) << i) != l) push(l >> i);
            if (((r >> i) << i) != r) push((r - 1) >> i);
        }
        T ansl = neutral, ansr = neutral;
        for (; l < r; l >>= 1, r >>= 1) {
            if (l & 1) ansl = merge(ansl, tree[l++]);
            if (r & 1) ansr = merge(tree[--r], ansr);
        }
        return merge(ansl, ansr);
    }
};

// ---------------------------------------------------------------------------
// Sum tree supporting: set range, add range, flip range
//
// Every operation is an affine map  v -> a*v + b  :
//     set x   : (a, b) = (0, x)
//     add x   : (a, b) = (1, x)
//     flip    : (a, b) = (-1, 1)      i.e. v -> 1 - v   (0/1 toggle)
// For a node with sum s over len leaves:  s -> a*s + b*len
// Flip on a 0/1 array makes the sum = number of ones.
// (If you want v -> -v instead, use (-1, 0).)
// ---------------------------------------------------------------------------
using ll = long long;
struct Tag {
    ll a, b;
};

struct range_sum_tree : lazy_segment_tree<ll, Tag> {
    using base = lazy_segment_tree<ll, Tag>;
    range_sum_tree() {}
    range_sum_tree(int _n)
        : base(
              _n,
              [](const ll& x, const ll& y) { return x + y; },
              [](const ll& s, const Tag& f, int len) { return f.a * s + f.b * len; },
              [](const Tag& nw, const Tag& old) { return Tag{nw.a * old.a, nw.a * old.b + nw.b}; },
              0, Tag{1, 0}) {}

    void set_range(int l, int r, ll x) { update(l, r, Tag{0, x}); }
    void add_range(int l, int r, ll x) { update(l, r, Tag{1, x}); }
    void flip_range(int l, int r) { update(l, r, Tag{-1, 1}); }
    ll sum(int l, int r) { return query(l, r); }
};

template <class U> struct bit_node { U o, a, x; };
template <class U> struct bit_tag { U A, B; };

template <class U> struct bit_merge {
    bit_node<U> operator()(const bit_node<U>& l, const bit_node<U>& r) const {
        return {l.o | r.o, l.a & r.a, l.x ^ r.x};
    }
};
template <class U> struct bit_apply {
    bit_node<U> operator()(const bit_node<U>& s, const bit_tag<U>& f, int len) const {
        U o1 = s.o & f.A, a1 = s.a & f.A;           // bits with A = 0 become 0
        U odd = (len & 1) ? ~U(0) : U(0);
        return {(o1 & ~f.B) | (~a1 & f.B),          // bits with B = 1 flip: o <-> ~a
                (a1 & ~f.B) | (~o1 & f.B),
                (s.x & f.A) ^ (f.B & odd)};         // flipping len elements flips parity iff len is odd
    }
};
template <class U> struct bit_compose {
    bit_tag<U> operator()(const bit_tag<U>& nw, const bit_tag<U>& old) const {
        return {old.A & nw.A, (old.B & nw.A) ^ nw.B};
    }
};

template <class U = unsigned>
struct range_bitwise_tree
    : lazy_segment_tree<bit_node<U>, bit_tag<U>, bit_merge<U>, bit_apply<U>, bit_compose<U>> {
    using N = bit_node<U>;
    using G = bit_tag<U>;
    using base = lazy_segment_tree<N, G, bit_merge<U>, bit_apply<U>, bit_compose<U>>;

    range_bitwise_tree() {}
    range_bitwise_tree(int n)
        : base(n, bit_merge<U>(), bit_apply<U>(), bit_compose<U>(), N{0, ~U(0), 0}, G{~U(0), 0}) {}

    void build(const vector<U>& a) {
        vector<N> b(a.size());
        for (int i = 0; i < (int)a.size(); i++) b[i] = N{a[i], a[i], a[i]};
        base::build(b);
    }

    // updates on [l, r] (0-indexed, inclusive)
    void and_range(int l, int r, U x) { this->update(l, r, G{x, 0}); }
    void or_range(int l, int r, U x) { this->update(l, r, G{~x, x}); }
    void xor_range(int l, int r, U x) { this->update(l, r, G{~U(0), x}); }
    void set_range(int l, int r, U x) { this->update(l, r, G{0, x}); }
    void set_point(int k, U x) { this->update(k, N{x, x, x}); }

    // queries on [l, r]
    U query_or(int l, int r) { return this->query(l, r).o; }
    U query_and(int l, int r) { return this->query(l, r).a; }
    U query_xor(int l, int r) { return this->query(l, r).x; }
    U get(int k) { return this->query(k, k).o; }
};