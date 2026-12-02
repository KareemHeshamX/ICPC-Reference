#include <bits/stdc++.h>
using namespace std;
typedef long long ll;

// All helpers assume inputs are already in [0, mod).
ll mul(ll a, ll b, ll mod) { return (__int128)a * b % mod; }
ll add(ll a, ll b, ll mod) { return ((__int128)a + b) % mod; }
ll sub(ll a, ll b, ll mod) { return ((__int128)a - b + mod) % mod; }

ll norm(ll x, ll mod) {
    x %= mod;
    if (x < 0) x += mod;
    return x;
}

ll fp(ll a, ll b, ll mod) {
    ll res = 1 % mod;
    a %= mod;
    while (b) {
        if (b & 1) res = mul(res, a, mod);
        a = mul(a, a, mod);
        b >>= 1;
    }
    return res;
}

// Returns a square root of n modulo p, or -1 if none exists.
// p must be an odd prime.
ll sqrt_mod(ll n, ll p) {
    n = norm(n, p);
    if (n == 0) return 0;

    if (fp(n, (p - 1) / 2, p) != 1)
        return -1;

    if (p % 4 == 3)
        return fp(n, (p + 1) / 4, p);

    // Tonelli-Shanks
    ll q = p - 1, s = 0;
    while (q % 2 == 0) {
        q /= 2;
        s++;
    }

    ll z = 2;
    while (fp(z, (p - 1) / 2, p) != p - 1)
        z++;

    ll c = fp(z, q, p);
    ll x = fp(n, (q + 1) / 2, p);
    ll t = fp(n, q, p);
    ll m = s;

    while (t != 1) {
        ll i = 0, temp = t;
        while (temp != 1 && i < m) {
            temp = mul(temp, temp, p);
            i++;
        }
        if (i == m) return -1;  // unreachable after the Euler check

        ll b = fp(c, 1LL << (m - i - 1), p);
        x = mul(x, b, p);
        ll b2 = mul(b, b, p);
        t = mul(t, b2, p);
        c = b2;
        m = i;
    }
    return x;
}

struct RootSet {
    bool all = false;   // every residue is a root
    vector<ll> roots;   // sorted, distinct
};

// Solves ax^2 + bx + c = 0 (mod p). p must be prime (p = 2 is handled).
RootSet quadratic_roots(ll a, ll b, ll c, ll p) {
    a = norm(a, p);
    b = norm(b, p);
    c = norm(c, p);

    // Linear / constant (also correct for p = 2)
    if (a == 0) {
        if (b == 0) {
            if (c == 0) return {true, {}};
            return {};
        }
        ll root = mul((p - c) % p, fp(b, p - 2, p), p);
        return {false, {root}};
    }

    // p = 2: 2a is 0, so the formula doesn't apply; just test both residues
    if (p == 2) {
        RootSet res;
        for (ll x = 0; x < 2; x++)
            if ((a * x * x + b * x + c) % 2 == 0) res.roots.push_back(x);
        return res;
    }

    // D = b^2 - 4ac
    ll D = sub(mul(b, b, p), mul(mul(4 % p, a, p), c, p), p);

    ll s = sqrt_mod(D, p);
    if (s == -1) return {};

    // x = (-b +/- sqrt(D)) / (2a)
    ll inv = fp(mul(2, a, p), p - 2, p);
    ll minus_b = (p - b) % p;

    ll x1 = mul(add(minus_b, s, p), inv, p);
    ll x2 = mul(sub(minus_b, s, p), inv, p);

    vector<ll> roots = {x1};
    if (x1 != x2) roots.push_back(x2);
    sort(roots.begin(), roots.end());

    return {false, roots};
}


// Non-Modular

const int NONE = INT_MIN;

// Integer roots of ax^2 + bx + c = 0, with a != 0 and |a|,|b|,|c| <= 1e9.
// Returns sorted roots; unused slots are NONE.
array<int, 2> solve_quadratic(int a, int b, int c) {
    ll D = (ll)b * b - 4LL * a * c;
    if (D < 0) return {NONE, NONE};

    ll s = sqrtl(D);                           // exact integer sqrt
    while (s * s > D) s--;
    while ((s + 1) * (s + 1) <= D) s++;
    if (s * s != D) return {NONE, NONE};       // roots are irrational

    array<int, 2> res = {NONE, NONE};
    int k = 0;
    for (int sign : {-1, 1}) {
        if (s == 0 && sign == 1) break;        // double root, count once
        ll num = -(ll)b + sign * s;
        if (num % (2LL * a) == 0) res[k++] = num / (2LL * a);
    }
    if (k == 2 && res[0] > res[1]) swap(res[0], res[1]);
    return res;
}