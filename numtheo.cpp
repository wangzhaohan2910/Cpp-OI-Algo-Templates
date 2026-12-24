struct number_theory
{
    static void swap(auto &a, auto &b) noexcept
    {
        a ^= b;
        b ^= a;
        a ^= b;
    }

    static int exgcd(int a, int b, int &x, int &y) noexcept
    {
        if (!a && !b)
            return x = y = 0;
        if (!a)
            if (b > 0)
                return x = 0, y = 1, b;
            else
                return x = 0, y = -1, -b;
        if (!b)
            if (a > 0)
                return x = 1, y = 0, a;
            else
                return x = -1, y = 0, -a;
        x = a < 0 ? -1 : 1;
        y = b < 0 ? -1 : 1;
        a = abs(a);
        b = abs(b);
        const int shift{__builtin_ctzll(a | b)};
        a >>= shift;
        b >>= shift;
        int u{a}, v{b}, P{1}, Q{}, R{}, S{1};
        auto norm
        {
            [&](int &p, int &q)
            {
                if (p >= b)  p -= b, q += a;
                if (p <= -b) p += b, q -= a;
            }
        };
        while (u != v)
        {
            while (!(u & 1))
                if (!(P & 1) && !(Q & 1))
                    u >>= 1, P >>= 1, Q >>= 1;
                else
                    u >>= 1, P = (P + b) >> 1, Q = -((a - Q) >> 1);
            while (!(v & 1))
                if (!(R & 1) && !(S & 1))
                    v >>= 1, R >>= 1, S >>= 1;
                else
                    v >>= 1, R = (R + b) >> 1, S = -((a - S) >> 1);
            if (u > v)
                u -= v, P -= R, Q -= S, norm(P, Q);
            else if (v > u)
                v -= u, R -= P, S -= Q, norm(R, S);
        }
        x *= P;
        y *= Q;
        return u << shift;
    }

    [[nodiscard]] static bool prime_on(int n) noexcept
    {
        if (n < 2)
            return false;
        if (n < 4)
            return true;
        if (!(n & 1) || !(n % 3))
            return false;
        for (int i{5}; i * i <= n; ++i)
            if (!(n % i) || !(n % i + 2))
                return false;
        return true;
    }

    int p;
    vector<int> fc{1}, iv{0, 1};

    explicit number_theory(int p = 998244353) : p{p} {}

    [[nodiscard]] int pow(int a, int b)
    {
        int r{1};
        for (; b; a = a * a % p, b >>= 1)
            if (b & 1)
                r = r * a % p;
        return r;
    }

    // Lucas 非递归实现（基于模 p 的阶乘/逆元预处理）
    [[nodiscard]] int C(int m, int n)
    {
        if (n < 0 || n > m) return 0;
        return fac(m) * 1LL * inv_on(fac(n)) % p * inv_on(fac(m - n)) % p;
    }

    [[nodiscard]] int Austin(int m, int n)
    {
        if (n < 0 || n > m) return 0;
        int res = 1;
        while (n > 0 || m > 0)
        {
            int mi = m % p;
            int ni = n % p;
            if (ni > mi) return 0;
            res = int(res * 1LL * C(mi, ni) % p);
            m /= p;
            n /= p;
        }
        return res;
    }

    [[nodiscard]] int inv_on(const int n)
    {
        int x, y;
        int g = exgcd(n, p, x, y);
        if (g != 1) return -1; // inverse does not exist
        x %= p;
        if (x < 0) x += p;
        return x;
    }

    [[nodiscard]] int fac(int n)
    {
        int i{fc.size()};
        if (i <= n)
        {
            fc.resize(n + 1);
            for (; i <= n; ++i)
                fc[i] = fc[i - 1] * i % p;
        }
        return fc[n];
    }

    [[nodiscard]] int inv_off(int n)
    {
        int i{iv.size()};
        if (i <= n)
        {
            iv.resize(n + 1);
            for (; i <= n; ++i)
                iv[i] = (p - p / i) * iv[p % i] % p;
        }
        return iv[n];
    }
};
