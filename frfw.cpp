#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>

class MmapIO
{
    static constexpr size_t WINDOW = 1ull << 30, OBUFSZ = 1ull << 24;
    int in_fd, out_fd;
    size_t file_size{}, next_off{};
    const char *base{}, *cur{}, *end{};
    char *obuf, *optr;

    void flush()
    {
        if (optr > obuf)
            ::write(out_fd, obuf, optr - obuf), optr = obuf;
    }

    void slide()
    {
        if (base)
            munmap(const_cast<char *>(base), size_t(end - base)), base = cur = end = nullptr;
        if (next_off >= file_size)
            return;
        size_t len = min(WINDOW, file_size - next_off);
        void *p = mmap(nullptr, len, PROT_READ, MAP_PRIVATE | MAP_POPULATE, in_fd, next_off);
        if (p == MAP_FAILED)
            return void(file_size = next_off);
        base = static_cast<const char *>(p);
        cur  = base;
        end  = base + len;
        next_off += len;
    }

public:
    explicit MmapIO(int infd = STDIN_FILENO, int outfd = STDOUT_FILENO)
        : in_fd(infd), out_fd(outfd), obuf(new char[OBUFSZ]), optr(obuf)
    {
        struct stat st;
        if (!fstat(in_fd, &st))
            file_size = st.st_size;
        if (file_size > 0)
            slide();
    }

    ~MmapIO()
    {
        flush();
        delete[] obuf;
        if (base)
            munmap(const_cast<char * >(base), size_t(end - base));
    }

    MmapIO(const MmapIO &) = delete;
    MmapIO &operator=(const MmapIO &) = delete;

    inline char get()
    {
        if (__builtin_expect(cur < end, 1))
            return *cur++;
        slide();
        if (__builtin_expect(cur < end, 0))
            return *cur++;
        return 0;
    }

    inline void put(char c)
    {
        if (__builtin_expect(optr >= obuf + OBUFSZ, 0))
            flush();
        *optr++ = c;
    }
    inline char *gets_s(char *s, size_t n)
    {
        if (!s || !n)
            return nullptr;
        size_t i{};
        bool over{}, hit_nl{};
        for (;;)
        {
            if (__builtin_expect(cur >= end, 0))
            {
                slide();
                if (cur >= end)
                    break;                       // EOF
            }
            const char *p = static_cast<const char *>(
                                memchr(cur, '\n', size_t(end - cur)));
            size_t seg = p ? size_t(p - cur) : size_t(end - cur);

            if (!over)
            {
                size_t room = n - 1 - i;
                if (seg <= room)
                    memcpy(s + i, cur, seg),
                    i += seg;
                else
                    memcpy(s + i, cur, room),
                    i += room,
                         over = true;
            }
            if (p)
            {
                cur = p + 1;
                hit_nl = true;
                break;
            }    // 消费 '\n'
            cur = end;                                       // 跨窗口
        }
        if (!hit_nl && !i || over)
            return nullptr;                            // 超长：丢弃余行后失败
        s[i] = 0;
        return s;
    }
    // 行为对齐 puts：输出到 '\0' 为止，再补一个 '\n'
    inline int puts(const char *s)
    {
        if (!s) return -1;
        size_t len = strlen(s);
        while (len > 0)
        {
            size_t avail = OBUFSZ - size_t(optr - obuf);
            if (avail == 0)
                flush(),
                avail = OBUFSZ;
            size_t k = min(len, avail);
            memcpy(optr, s, k);
            optr += k;
            s += k;
            len -= k;
        }
        put('\n');
        return 0;
    }
};

class FastIO : public MmapIO
{
private:
    char cache_{};
    bool has_cache_{};

    inline char get_char()
    {
        if (__builtin_expect(!has_cache_, 1))
            return MmapIO::get();
        has_cache_ = false;
        return cache_;
    }

    inline void unget_char(char c)
    {
        cache_ = c;
        has_cache_ = true;
    }

    inline void skip_whitespace_and_cache()
    {
        char c = get_char();
        while (__builtin_expect(c, 1) && c < 33)
            c = get_char();
        unget_char(c);
    }

    template <integral T>
    T parse_integer()
    {
        skip_whitespace_and_cache();

        char c = get_char();
        bool f{};

        if constexpr(is_signed_v<T>)
        {
            if (c == 45)
                f = true,
                c = get_char();
            else if (c == 43)
                c = get_char();
        }
        else if (c == 43)
            c = get_char();

        T value{};
        for (; c && __builtin_expect(c > 47 && c < 58, 1); c = get_char())
            if (f)
                value = value * 10 - (c ^ 48);
            else
                value = value * 10 + (c ^ 48);
        if (__builtin_expect(c, 1))
            unget_char(c);
        return value;
    }

    // ---------- 浮点数解析 ----------
    template <floating_point T>
    T parse_float()
    {
        skip_whitespace_and_cache();

        char c = get_char();
        int sign{1};
        if (c == 45)
            sign = -1,
            c = get_char();
        else if (c == 43)
            c = get_char();

        long double value{};
        while (c && __builtin_expect(c > 47 && c < 58, 1))
            value = value * 10.L + (c ^ 48),
            c = get_char();

        if (c == 46)
        {
            c = get_char();
            long double frac{};
            for (long double factor{.1L}; c && __builtin_expect(c > 47 && c < 58, 1); c = get_char())
                frac += (c ^ 48) * factor, factor *= .1L;
            value += frac;
        }

        if (c == 69 || c == 101)
        {
            c = get_char();
            int exp_sign = 1;
            if (c == 45)
                exp_sign = -1,
                c = get_char();
            else if (c == 43)
                c = get_char();
            unsigned short exp_val{};
            while (c && __builtin_expect(c > 47 && c < 58, 1))
                exp_val = exp_val * 10 + (c ^ 48),
                c = get_char();
            long double exp_pow{1.L};
            for (int i{}; i < exp_val; ++i)
                exp_pow *= 10.L;
            if (exp_sign == -1)
                exp_pow = 1.L / exp_pow;
            value *= exp_pow;
        }

        if (__builtin_expect(c, 1))
            unget_char(c);

        return static_cast<T>(value * sign);
    }

    // ---------- 输出无符号整数 ----------
    template <typename U>
    void write_unsigned_impl(U value)
    {
        char buf[40];
        int n{};
        do
            buf[n++] = static_cast<char>(48 ^ (value % 10));
        while (value /= 10);
        while (n--)
            MmapIO::put(buf[n]);
    }

public:
    FastIO(int infd = STDIN_FILENO, int outfd = STDOUT_FILENO) : MmapIO(infd, outfd) {}

    // ---------- 重载 >> ----------
    template <typename T>
    FastIO &operator>>(T& value)
    {
        using DecayT = decay_t<T>;
        if constexpr(is_same_v<DecayT, char>)
        {
            skip_whitespace_and_cache();
            char c = get_char();
            value = static_cast<DecayT>(c);
        }
        else if constexpr(is_integral_v<DecayT>)
            value = parse_integer<DecayT>();
        else if constexpr(is_floating_point_v<DecayT>)
            value = parse_float<DecayT>();
        else if constexpr(is_same_v<DecayT, string>)
        {
            skip_whitespace_and_cache();
            string s;
            char c = get_char();
            while (__builtin_expect(c, 1) && c > 32)
                s.push_back(c),
                c = get_char();
            if (__builtin_expect(c, 1))
                unget_char(c);
            value = move(s);
        }
        return *this;
    }

    // ---------- 重载 << ----------
    template <typename T>
    FastIO &operator<<(const T& value)
    {
        using DecayT = decay_t<T>;
        if constexpr(is_same_v<DecayT, char>)
            MmapIO::put(static_cast<char>(value));
        else if constexpr(is_same_v<DecayT, const char * >
                          || is_same_v<DecayT, char * >)
            for (const char *p = value; *p; ++p)
                MmapIO::put(*p);
        else if constexpr(is_integral_v<DecayT>)
            if constexpr(is_signed_v<DecayT>)
                if (value < 0)
                {
                    MmapIO::put(45);
                    using UT = make_unsigned_t<DecayT>;
                    write_unsigned_impl(static_cast<UT>(-static_cast<UT>(value)));
                }
                else
                    write_unsigned_impl(static_cast<make_unsigned_t<DecayT>>(value));
            else
                write_unsigned_impl(value);
        else if constexpr(is_floating_point_v<DecayT>)
        {
            char buf[64];
            if constexpr(is_same<DecayT, float>::value)
                snprintf(buf, sizeof(buf), "%.9g", static_cast<double>(value));
            else if constexpr(is_same<DecayT, double>::value)
                snprintf(buf, sizeof(buf), "%.17g", value);
            else if constexpr(is_same<DecayT, long double>::value)
                snprintf(buf, sizeof(buf), "%.21Lg", value);
            for (int i{}; buf[i]; ++i)
                MmapIO::put(buf[i]);
        }
        else if constexpr(is_same<DecayT, string>::value)
            for (char c : value)
                MmapIO::put(c);
        return *this;
    }
} cio;
