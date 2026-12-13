struct bigint final : std::vector<unsigned long long>
{
    bool is_negative{};

    // ==========================================
    // 0. 内部辅助
    // ==========================================
    void normalize();

    // ==========================================
    // 1. 构造、析构与基础赋值
    // ==========================================
    bigint() = default;
    bigint(integral auto);

    // ==========================================
    // 2. 复合赋值运算符 (10个)
    // ==========================================
    // 算术
    bigint &operator+=(const bigint &x) &
    {
        if (*this < 0)
            if (x < 0)
                *this = -(- *this + -x);
            else
                *this = x - - *this;
        else if (x < 0)
            *this -= -x;
        else
        {
            bool f{};
            if (size() < x.size())
                resize(x.size());
            for (int i{}; i < size(); i++)
                if (i < x.size())
                    (*this)[i] += f,
                                  f = (*this)[i] < f,
                                  (*this)[i] += x[i],
                                                f || = (*this)[i] < x[i];
                else if (f)
                    f = !++(*this)[i];
                else
                    break;
            if (f)
                push_back(1);
        }
        return *this;
    }
    bigint &operator-=(const bigint &x) &
    {
        if (*this < 0)
            if (x < 0)
                *this = -x - - *this;
            else
                *this = -(-*this + x);
        else if (x < 0)
            *this += -x;
        else if (*this < x)
            *this = -(x - *this);
    }
    bigint &operator*=(const bigint &) &;
    bigint &operator/=(const bigint &) &;
    bigint &operator%=(const bigint &) &;
    // 位运算
    bigint &operator&=(const bigint &) &;
    bigint &operator|=(const bigint &) &;
    bigint &operator^=(const bigint &) &;
    bigint &operator<<=(const bigint &) &;
    bigint &operator>>=(const bigint &) &;

    // ==========================================
    // 3. 双目算术运算符 (5个)
    // ==========================================
    bigint operator+(const bigint &) const;
    bigint operator-(const bigint &) const;
    bigint operator*(const bigint &) const;
    bigint operator/(const bigint &) const;
    bigint operator%(const bigint &) const;

    // ==========================================
    // 4. 双目位运算符 (5个)
    // ==========================================
    bigint operator&(const bigint &) const;
    bigint operator|(const bigint &) const;
    bigint operator^(const bigint &) const;
    bigint operator<<(const bigint &) const;
    bigint operator>>(const bigint &) const;

    // ==========================================
    // 5. 一元运算符 (9个)
    // ==========================================
    bigint operator+() const;       // 一元正
    bigint operator-() const;       // 一元负
    bigint operator~() const;       // 按位取反

    bigint &operator++() &;           // 前置 ++
    bigint  operator++(int) &;        // 后置 ++
    bigint &operator--() &;           // 前置 --
    bigint  operator--(int) &;        // 后置 --

    bool operator!() const;         // 逻辑非

    // ==========================================
    // 6. 比较运算符 (C++20)
    // ==========================================
    bool operator==(const bigint &) const = default;
    std::strong_ordering operator<=>(const bigint &) const;

    // ==========================================
    // 7. 类型转换
    // ==========================================
    explicit operator bool() const;
};
