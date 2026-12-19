#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
template<typename T>
concept chars = std::is_same_v<std::remove_cv_t<T>, char>
                || std::is_same_v<std::remove_cv_t<T>, signed char>
                || std::is_same_v<std::remove_cv_t<T>, unsigned char>;
struct MmapIO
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

    char get()
    {
        if (__builtin_expect(cur < end, 1))
            return *cur++;
        slide();
        if (__builtin_expect(cur < end, 1))
            return *cur++;
        return 0;
    }

    void put(char c)
    {
        if (__builtin_expect(optr >= obuf + OBUFSZ, 0))
            flush();
        *optr++ = c;
    }

    char *gets_s(char *s, size_t n)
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
                                memchr(cur, 10, size_t(end - cur)));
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
    int puts(const char *s)
    {
        if (!s) return -1;
        size_t len = strlen(s);
        while (len > 0)
        {
            size_t avail = OBUFSZ - size_t(optr - obuf);
            if (!avail)
                flush(),
                avail = OBUFSZ;
            size_t k = min(len, avail);
            memcpy(optr, s, k);
            optr += k;
            s += k;
            len -= k;
        }
        put(10);
        return 0;
    }
};

class FastIO : public MmapIO
{
    char cache_{};
    bool has_cache_{};

    char get()
    {
        if (__builtin_expect(!has_cache_, 1))
            return get();
        has_cache_ = false;
        return cache_;
    }

    void unget(char c)
    {
        cache_ = c;
        has_cache_ = true;
    }

    void trim()
    {
        char c = get();
        while (__builtin_expect(c, 1) && c < 33)
            c = get();
        unget(c);
    }

    template <integral T>
    T parse()
    {
        trim();

        char c = get();
        bool f{};

        if constexpr(is_signed_v<T>)
        {
            if (c == 45)
                f = true,
                c = get();
            else if (c == 43)
                c = get();
        }
        else if (c == 43)
            c = get();

        T value{};
        for (; __builtin_expect(c > 47 && c < 58, 1); c = get())
            if (f)
                value = value * 10 - (c ^ 48);
            else
                value = value * 10 + (c ^ 48);
        if (__builtin_expect(c, 1))
            unget(c);
        return value;
    }

    // ---------- 浮点数解析 ----------
    template<floating_point T>
    T parse()
    {
        trim();

        char c = get();
        int sign{1};
        if (c == 45)
            sign = -1,
            c = get();
        else if (c == 43)
            c = get();

        long double value{};
        while (__builtin_expect(c > 47 && c < 58, 1))
            value = value * 10.L + (c ^ 48),
            c = get();

        if (c == 46)
        {
            c = get();
            long double frac{};
            for (long double factor{.1L}; __builtin_expect(c > 47 && c < 58, 1); c = get())
                frac += (c ^ 48) * factor, factor *= .1L;
            value += frac;
        }

        if (c == 69 || c == 101)
        {
            c = get();
            int exp_sign = 1;
            if (c == 45)
                exp_sign = -1,
                c = get();
            else if (c == 43)
                c = get();
            unsigned short exp_val{};
            while (__builtin_expect(c > 47 && c < 58, 1))
                exp_val = exp_val * 10 + (c ^ 48),
                c = get();
            long double exp_pow{1.L};
            for (int i{}; i < exp_val; ++i)
                exp_pow *= 10.L;
            if (exp_sign == -1)
                exp_pow = 1.L / exp_pow;
            value *= exp_pow;
        }

        if (__builtin_expect(c, 1))
            unget(c);

        return value * sign;
    }

    // ---------- 输出无符号整数 ----------
    void writepositive(integral auto value)
    {
        char buf[40];
        int n{};
        do
            buf[n++] = static_cast<char>(48 ^ (value % 10));
        while (value /= 10);
        while (n--)
            put(buf[n]);
    }

public:
    FastIO(int infd = STDIN_FILENO, int outfd = STDOUT_FILENO) : MmapIO(infd, outfd) {}

    // ---------- 重载 >> ----------
    template <integral T> requires(!chars<T>)
    FastIO &operator>>(T& value)
    {
        value = parse<T>();
        return *this;
    }
    template <floating_point T>
    FastIO &operator>>(T& value)
    {
        value = parse<T>();
        return *this;
    }
    FastIO &operator>>(chars auto& value)
    {
        trim();
        value = get();
        return *this;
    }
    FastIO &operator>>(chars auto* value)
    {
        trim();
        char c = get();
        while (__builtin_expect(c, 1) && c > 32)
            *value++ = c,
            c = get();
        *value = 0;
        if (__builtin_expect(c, 1))
            unget(c);
        return *this;
    }
    FastIO &operator>>(string& value)
    {
        trim();
        value = "";
        char c = get();
        while (__builtin_expect(c, 1) && c > 32)
            value.push_back(c),
            c = get();
        if (__builtin_expect(c, 1))
            unget(c);
        value = move(value);
        return *this;
    }

    // ---------- 重载 << ----------
    template <integral T> requires(!chars<T>)
    FastIO &operator<<(const T& value)
    {
        if constexpr(is_signed_v<T>)
            if (value < 0)
                return put(45),
                       writepositive(-static_cast<make_unsigned_t<T>>(value)),
                       *this;
        writepositive(value);
        return *this;
    }
    FastIO &operator<<(const floating_point auto &value)
    {
        char buf[64];
        if constexpr(is_same<DecayT, float>::value)
            snprintf(buf, sizeof(buf), "%.9g", static_cast<double>(value));
        else if constexpr(is_same<DecayT, double>::value)
            snprintf(buf, sizeof(buf), "%.17g", value);
        else if constexpr(is_same<DecayT, long double>::value)
            snprintf(buf, sizeof(buf), "%.21Lg", value);
        for (int i{}; buf[i]; ++i)
            put(buf[i]);
        return *this;
    }
    FastIO &operator<<(chars auto *value)
    {
        while (*value)
            put(*value++);
        return *this;
    }
    FastIO &operator<<(const chars auto &value)
    {
        put(value);
        return *this;
    }
    FastIO &operator<<(const string &value)
    {
        for (char c : value)
            put(c);
        return *this;
    }
} cio;
