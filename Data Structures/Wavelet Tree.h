struct WaveletTree {
    int lo, hi;
    WaveletTree *l = nullptr, *r = nullptr;
    vector<int> b;  // b[i] = how many of the first i elements go left

    // builds on [from, to) with values in [x, y]; REORDERS the array, so pass a copy
    WaveletTree(int* from, int* to, int x, int y) : lo(x), hi(y) {
        if (lo == hi || from >= to) return;
        int mid = (lo + hi) / 2;
        auto f = [mid](int v) { return v <= mid; };
        b.reserve(to - from + 1);
        b.push_back(0);
        for (auto it = from; it != to; ++it) b.push_back(b.back() + f(*it));
        auto pivot = stable_partition(from, to, f);
        l = new WaveletTree(from, pivot, lo, mid);
        r = new WaveletTree(pivot, to, mid + 1, hi);
    }

    // k-th smallest (1-indexed k) in positions [L, R] (1-indexed)
    int kth(int L, int R, int k) {
        if (lo == hi) return lo;
        int lb = b[L - 1], rb = b[R];
        int inLeft = rb - lb;
        if (k <= inLeft) return l->kth(lb + 1, rb, k);
        return r->kth(L - lb, R - rb, k - inLeft);
    }

    // number of elements <= x in [L, R]
    int lte(int L, int R, int x) {
        if (L > R || x < lo) return 0;
        if (hi <= x) return R - L + 1;
        int lb = b[L - 1], rb = b[R];
        return l->lte(lb + 1, rb, x) + r->lte(L - lb, R - rb, x);
    }

    // number of elements == x in [L, R]
    int count(int L, int R, int x) {
        if (L > R || x < lo || x > hi) return 0;
        if (lo == hi) return R - L + 1;
        int lb = b[L - 1], rb = b[R], mid = (lo + hi) / 2;
        if (x <= mid) return l->count(lb + 1, rb, x);
        return r->count(L - lb, R - rb, x);
    }
};

// usage
vector<int> a = {3, 1, 4, 1, 5};
vector<int> tmp = a;  // the build reorders it
WaveletTree wt(tmp.data(), tmp.data() + tmp.size(), 1, 5);
wt.kth(1, 5, 2);      // 2nd smallest of the whole array -> 1
wt.lte(2, 4, 3);      // elements <= 3 among positions 2..4 -> 2