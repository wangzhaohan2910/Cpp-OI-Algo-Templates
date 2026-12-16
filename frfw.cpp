#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>

class MmapIO
{
    static constexpr size_t WINDOW = 1ull << 30;
    static constexpr size_t OBUFSZ = 1ull << 24;

    int in_fd, out_fd;
    size_t file_size = 0;      // 输入文件总大小
    size_t next_off  = 0;      // 下一次 mmap 的文件偏移
    const char *base = nullptr; // 当前窗口 mmap 基址
    const char *cur  = nullptr; // 当前读指针
    const char *end  = nullptr; // 当前窗口末尾

    char *obuf;
    char *optr;

    void flush()
    {
        if (optr > obuf)
        {
            ::write(out_fd, obuf, optr - obuf);
            optr = obuf;
        }
    }

    void slide()
    {
        if (base)
        {
            munmap(const_cast<char *>(base), size_t(end - base));
            base = cur = end = nullptr;
        }
        if (next_off >= file_size) return;

        size_t len = std::min(WINDOW, file_size - next_off);
        void *p = mmap(nullptr, len, PROT_READ,
                       MAP_PRIVATE | MAP_POPULATE, in_fd, next_off);
        if (p == MAP_FAILED) { file_size = next_off; return; }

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
        if (fstat(in_fd, &st) == 0) file_size = st.st_size;
        if (file_size > 0) slide();
    }

    ~MmapIO()
    {
        flush();
        delete[] obuf;
        if (base) munmap(const_cast<char * >(base), size_t(end - base));
    }

    MmapIO(const MmapIO &) = delete;
    MmapIO &operator=(const MmapIO &) = delete;

    inline char get()
    {
        if (__builtin_expect(cur < end, 1)) return *cur++;
        slide();
        if (__builtin_expect(cur < end, 0)) return *cur++;
        return '\0';
    }

    inline void put(char c)
    {
        if (__builtin_expect(optr >= obuf + OBUFSZ, 0)) flush();
        *optr++ = c;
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
        while (__builtin_expect(c != '\0', 1) && c <= ' ')
            c = get_char();
        unget_char(c);
    }

    // ---------- 整数解析 ----------
    template <typename T>
    T parse_integer()
    {
        static_assert(std::is_integral<T>::value, "parse_integer requires integral type");

        skip_whitespace_and_cache();

        char c = get_char();
        int sign = 1;

        if constexpr(std::is_signed<T>::value)
        {
            if (c == '-')
                sign = -1,
                c = get_char();
            else if (c == '+')
                c = get_char();
        }
        else if (c == '+')
            c = get_char();

        using UT = std::make_unsigned<T>::type;
        __uint128_t value = 0;
        while (__builtin_expect(c >= '0' && c <= '9', 1) && c != '\0')
            value = value * 10 + (c - '0'),
            c = get_char();
        if (__builtin_expect(c != '\0', 0))
            unget_char(c);

        if constexpr(std::is_signed<T>::value)
            if (sign == -1)
                return static_cast<T>(-static_cast<__int128_t>(value));
            else
                return static_cast<T>(static_cast<__int128_t>(value));
        else
            return static_cast<T>(value);
    }

    // ---------- 浮点数解析 ----------
    template <typename T>
    T parse_float()
    {
        static_assert(std::is_floating_point<T>::value, "parse_float requires floating type");

        skip_whitespace_and_cache();

        char c = get_char();
        int sign = 1;
        if (c == '-')
            sign = -1,
            c = get_char();
        else if (c == '+')
            c = get_char();

        long double value = 0.0L;
        while (__builtin_expect(c >= '0' && c <= '9', 1) && c != '\0')
            value = value * 10.0L + (c - '0'),
            c = get_char();

        if (c == '.')
        {
            c = get_char();
            long double frac = 0.0L, factor = 0.1L;
            while (__builtin_expect(c >= '0' && c <= '9', 1) && c != '\0')
                frac += (c - '0') * factor,
                        factor *= 0.1L,
                                  c = get_char();
            value += frac;
        }

        if (c == 'e' || c == 'E')
        {
            c = get_char();
            int exp_sign = 1;
            if (c == '-')
                exp_sign = -1,
                c = get_char();
            else if (c == '+')
                c = get_char();
            int exp_val = 0;
            while (__builtin_expect(c >= '0' && c <= '9', 1) && c != '\0')
                exp_val = exp_val * 10 + (c - '0'),
                c = get_char();
            long double exp_pow = 1.0L;
            for (int i = 0; i < exp_val; ++i)
                exp_pow *= 10.0L;
            if (exp_sign == -1)
                exp_pow = 1.0L / exp_pow;
            value *= exp_pow;
        }

        if (__builtin_expect(c != '\0', 0))
            unget_char(c);

        return static_cast<T>(value * sign);
    }

    // ---------- 输出无符号整数 ----------
    template <typename U>
    void write_unsigned_impl(U value)
    {
        char buf[25];
        int n = 0;
        do
        {
            buf[n++] = static_cast<char>('0' + (value % 10));
            value /= 10;
        }
        while (value);
        while (n--)
            MmapIO::put(buf[n]);
    }

public:
    FastIO(int infd = STDIN_FILENO, int outfd = STDOUT_FILENO) : MmapIO(infd, outfd) {}

    // ---------- 重载 >> ----------
    template <typename T>
    FastIO &operator>>(T& value)
    {
        using DecayT = std::decay_t<T>;

        // 优先处理字符类型（避免被当作整数）
        if constexpr(std::is_same<DecayT, char>::value ||
                     std::is_same<DecayT, unsigned char>::value ||
                     std::is_same<DecayT, signed char>::value)
        {
            skip_whitespace_and_cache();
            char c = get_char();
            value = static_cast<DecayT>(c);
        }
        else if constexpr(std::is_integral<DecayT>::value)
            value = parse_integer<DecayT>();
        else if constexpr(std::is_floating_point<DecayT>::value)
            value = parse_float<DecayT>();
        else if constexpr(std::is_same<DecayT, std::string>::value)
        {
            skip_whitespace_and_cache();
            std::string s;
            char c = get_char();
            while (__builtin_expect(c != '\0', 1) && c > ' ')
                s.push_back(c),
                c = get_char();
            if (__builtin_expect(c != '\0', 0))
                unget_char(c);
            value = std::move(s);
        }
        else
            static_assert(sizeof(DecayT) == 0, "Unsupported type for operator>>");
        return *this;
    }

    // ---------- 重载 << ----------
    template <typename T>
    FastIO &operator<<(const T& value)
    {
        using DecayT = std::decay_t<T>;

        // 优先处理字符类型（避免被当作整数输出ASCII码）
        if constexpr(std::is_same<DecayT, char>::value ||
                     std::is_same<DecayT, unsigned char>::value ||
                     std::is_same<DecayT, signed char>::value)
            MmapIO::put(static_cast<char>(value));
        else if constexpr(std::is_integral<DecayT>::value)
            if constexpr(std::is_signed<DecayT>::value)
                if (value < 0)
                {
                    MmapIO::put('-');
                    using UT = std::make_unsigned<DecayT>::type;
                    write_unsigned_impl(static_cast<UT>(-static_cast<UT>(value)));
                }
                else
                    write_unsigned_impl(static_cast<std::make_unsigned_t<DecayT>>(value));
            else
                write_unsigned_impl(value);
        else if constexpr(std::is_floating_point<DecayT>::value)
        {
            char buf[64];
            if constexpr(std::is_same<DecayT, float>::value)
                snprintf(buf, sizeof(buf), "%.9g", static_cast<double>(value));
            else if constexpr(std::is_same<DecayT, double>::value)
                snprintf(buf, sizeof(buf), "%.17g", value);
            else if constexpr(std::is_same<DecayT, long double>::value)
                snprintf(buf, sizeof(buf), "%.21Lg", value);
            else
                static_assert(sizeof(DecayT) == 0, "Unsupported floating type");
            for (int i = 0; buf[i]; ++i)
                MmapIO::put(buf[i]);
        }
        else if constexpr(std::is_same<DecayT, const char * >::value ||
                          std::is_same<DecayT, char * >::value)
            for (const char *p = value; *p; ++p)
                MmapIO::put(*p);
        else if constexpr(std::is_same<DecayT, std::string>::value)
            for (char c : value)
                MmapIO::put(c);
        else
            static_assert(sizeof(DecayT) == 0, "Unsupported type for operator<<");
        return *this;
    }

    // 针对 C 字符串字面量的重载（避免模板歧义）
    FastIO &operator<<(const char* s)
    {
        return this->operator<<<const char* > (s);
    }
    FastIO &operator<<(char* s)
    {
        return this->operator<<<char* > (s);
    }
} cio;
