#include <bits/stdc++.h>
using namespace std;

/*
 * 2D Mo's algorithm: offline queries on sub-rectangles of an n x m grid.
 *
 *   T = type of the answer (int, long long, pair<int,int>, ...).
 *
 * The current window is the rectangle rows [cx1, cx2] x cols [cy1, cy2].
 * Moving a row pointer adds/removes one row segment (cy2-cy1+1 cells),
 * moving a column pointer adds/removes one column segment (cx2-cx1+1 cells).
 * add(x, y) / rem(x, y) are called once per cell.
 *
 * Queries are 0-indexed and inclusive: rows [x1, x2], cols [y1, y2].
 *
 * Roughly O(N^2 * Q^(3/4)) for an N x N grid.
 */
template <typename T>
struct MO2D {
    struct Query {
        int x1, y1, x2, y2, id;
        int bx1, by1, bx2;
    };

    int n, m;           // grid dimensions (rows, cols)
    int B;              // block size
    vector<Query> Q;

    MO2D(int n_, int m_) : n(n_), m(m_), B(1) {}

    // returns the query id (order of insertion)
    int addQuery(int x1, int y1, int x2, int y2) {
        int id = (int)Q.size();
        Q.push_back({x1, y1, x2, y2, id, 0, 0, 0});
        return id;
    }

    // optional: override the automatically chosen block size
    void setBlock(int b) { B = max(1, b); }

    template <typename AddF, typename RemF, typename GetF>
    vector<T> process(AddF add, RemF rem, GetF get, bool autoBlock = true) {
        vector<T> res(Q.size());
        if (Q.empty()) return res;

        if (autoBlock) {
            double N = max(n, m);
            B = max(1, (int)pow(N * N * N * N / (double)Q.size(), 0.25));
        }
        for (auto &q : Q) {
            q.bx1 = q.x1 / B;
            q.by1 = q.y1 / B;
            q.bx2 = q.x2 / B;
        }

        // 4-level ordering with "snake" direction flips to shorten pointer travel
        sort(Q.begin(), Q.end(), [](const Query &a, const Query &b) {
            if (a.bx1 != b.bx1) return a.bx1 < b.bx1;
            if (a.by1 != b.by1) return (a.bx1 & 1) ? a.by1 > b.by1 : a.by1 < b.by1;
            if (a.bx2 != b.bx2) return (a.by1 & 1) ? a.bx2 > b.bx2 : a.bx2 < b.bx2;
            return (a.bx2 & 1) ? a.y2 > b.y2 : a.y2 < b.y2;
        });

        int cx1 = 0, cx2 = -1, cy1 = 0, cy2 = -1;   // empty window

        auto addRow = [&](int x) { for (int y = cy1; y <= cy2; ++y) add(x, y); };
        auto remRow = [&](int x) { for (int y = cy1; y <= cy2; ++y) rem(x, y); };
        auto addCol = [&](int y) { for (int x = cx1; x <= cx2; ++x) add(x, y); };
        auto remCol = [&](int y) { for (int x = cx1; x <= cx2; ++x) rem(x, y); };

        for (auto &q : Q) {
            // 1) expand first: the window always stays a valid rectangle
            while (cx1 > q.x1) addRow(--cx1);
            while (cx2 < q.x2) addRow(++cx2);
            while (cy1 > q.y1) addCol(--cy1);
            while (cy2 < q.y2) addCol(++cy2);
            // 2) then shrink: the window always contains the target
            while (cx1 < q.x1) remRow(cx1++);
            while (cx2 > q.x2) remRow(cx2--);
            while (cy1 < q.y1) remCol(cy1++);
            while (cy2 > q.y2) remCol(cy2--);

            res[q.id] = get();
        }
        return res;
    }
};

// ---------------------------------------------------------------
// Example: number of distinct values in each sub-rectangle
// Input:  n m, grid (n lines), q, then q lines "x1 y1 x2 y2" (1-indexed)
// ---------------------------------------------------------------
int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int n, m;
    cin >> n >> m;
    vector<vector<int>> a(n, vector<int>(m));
    vector<int> vals;
    for (auto &row : a)
        for (auto &v : row) cin >> v, vals.push_back(v);

    // coordinate compression so cnt[] stays small
    sort(vals.begin(), vals.end());
    vals.erase(unique(vals.begin(), vals.end()), vals.end());
    for (auto &row : a)
        for (auto &v : row)
            v = lower_bound(vals.begin(), vals.end(), v) - vals.begin();

    int q;
    cin >> q;
    MO2D<int> mo(n, m);
    for (int i = 0; i < q; i++) {
        int x1, y1, x2, y2;
        cin >> x1 >> y1 >> x2 >> y2;
        mo.addQuery(x1 - 1, y1 - 1, x2 - 1, y2 - 1);
    }

    vector<int> cnt(vals.size(), 0);
    int distinct = 0;

    auto add = [&](int x, int y) { if (cnt[a[x][y]]++ == 0) ++distinct; };
    auto rem = [&](int x, int y) { if (--cnt[a[x][y]] == 0) --distinct; };
    auto get = [&]() { return distinct; };

    vector<int> ans = mo.process(add, rem, get);
    for (int x : ans) cout << x << '\n';
    return 0;
}