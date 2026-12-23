#pragma once // 头文件包含保护

#include "../../common/type.hpp"
#include "my_error.hpp"

#include <algorithm>
#include <compare>
#include <concepts>
#include <cstddef>
#include <cstring>
#include <initializer_list>
#include <iterator>
#include <iostream>
#include <memory>
#include <type_traits>
#include <utility>


namespace _my_
{

template<class T> class my_vector
{
private:
    template<class It>
    static inline constexpr bool ValidIt = requires(It it)  // 模版约束
    {
        requires std::contiguous_iterator<It>;                  // 连续
        // 它同时也要满足下面注释掉的三个

        requires std::same_as<std::iter_value_t<It>, T>;        // 类型同 T

        { std::to_address(it) } -> std::convertible_to<const T*>;
        // 能还原成 const T* 地址

        // requires !std::is_integral_v<std::remove_cvref_t<It>>;   // 非整形

        // requires std::convertible_to<std::iter_reference_t<It>, const T&>;
        // 解引用 (*it) 能转成 const T&

        // requires std::same_as<std::remove_cvref_t<std::iter_reference_t<It>>, T>;
        // 非代理迭代器, 挡掉例如 *it 是 std::vector<bool>::reference 的
    };


    T *buf_ = nullptr;
    ui64 n_ = 0, cap_ = 0;

    // 带 size 的 grow() // 外面自己判断越界等等
    void new_move(cui64 size, cui64 pos = 0, cui64 place = 0)
    {
        T *tmp = new T[size]{};

        if (n_ > size) { n_ = size; }

        std::swap(buf_, tmp);
        for (ui64 i = pos; i < n_; ++i) { buf_[i + place] = std::move(tmp[i]); }
        for (ui64 i = 0; i < pos; ++i) { buf_[i] = std::move(tmp[i]); }
        delete[] tmp;

        cap_ = size;
    }


    // 区间插入扩容
    void new_in(cui64 pos, cui64 place, const T *b, const T *e)
    {
        ui64 size = cap_ ? cap_ << 1 : 7;
        while (size < n_ + place) { size <<= 1; }
        T *tmp = new T[size]{};

        cui64 to = pos + place;
        cap_ = size;
        n_ += place;
        for (const T *i = b; i < e; ++i) { tmp[i - b + pos] = *i; }
        for (ui64 i = n_ - 1; i >= to; --i) { tmp[i] = std::move(buf_[i - place]); }
        for (ui64 i = 0; i < pos; ++i) { tmp[i] = std::move(buf_[i]); }

        std::swap(buf_, tmp);
        delete[] tmp;
        return;
    }

    // 将 pos 以后的右移 place, 新内存 // 千万别在调用前改 n_
    void grow(ui64 pos = 0, ui64 place = 0)
    {
        cui64 size = n_ + place;
        ui64 size_ = cap_ ? cap_ << 1 : 7;
        while (size_ < size) { size_ <<= 1; }
        new_move(size_, pos, place);
    }

public:

    // 构造 //
    my_vector(                      ) noexcept = default;
    my_vector(const my_vector &other)          : n_(other.n_), cap_(other.cap_) // 拷贝
    {
        if(!cap_) { return; }

        buf_ = new T[cap_]{};
        for (ui64 i = 0; i < n_; ++i) { buf_[i] = other.buf_[i]; }
    }

    my_vector(     my_vector &&other) noexcept : n_(other.n_), cap_(other.cap_) // 移动
    {
        buf_ = std::move(other.buf_);
        other.buf_ = nullptr;
        other.n_ = other.cap_ = 0; // 防止你作死传变量右值
    }

    my_vector(std::initializer_list<T> il) : cap_(il.size())    // {} 构造 (只能拷贝)
    {
        if (!cap_) { return; }

        buf_ = new T[cap_]{};
        for (const T &x : il) { buf_[n_++] = x; } // 这个语法真是太好用了
    }

    // 清空 //
    ~my_vector() noexcept { delete[] buf_; buf_ = nullptr; }
    void clear() noexcept
    {
        delete[] buf_;
        buf_ = nullptr;
        n_ = cap_ = 0;
    }

    // 空否 //
    bool empty() const noexcept { return n_ == 0; }

    // 交换 //
    friend void swap(my_vector &a, my_vector &b) noexcept
    {
        std::swap(a.buf_, b.buf_);
        std::swap(a.n_  , b.n_  );
        std::swap(a.cap_, b.cap_);
    }

    // 大小 //
    ui64 size() const noexcept { return n_; }

    void resize(ci64 size)
    {
        if (size < 0) { throw my_error("改大小也不能为负啊"); }

        if (cast_<ui64>(size) != cap_) { new_move(size); } // 标准不改cap_
        n_ = size;
    }
    void resize(ci64 size, const T val) // 填满 val
    {
        if (size < 0) { throw my_error("改大小也不能为负啊"); }

        if (cast_<ui64>(size) != cap_) { new_move(size); } // 标准不改cap_
        while (n_ < cast_<ui64>(size)) { buf_[n_++] = val; }
        n_ = size;
    }

    ui64 capacity() const noexcept { return cap_; }

    void reserve(ci64 size)
    {
        if (size < 0) { throw my_error("改大小也不能为负啊"); }

        if (cast_<ui64>(size) > cap_) { new_move(size); }
        if (cast_<ui64>(size) <=  n_) { new_move(n_  ); } // 标准 <n_ 不干
    }

    // 插入 //
    void in() { in(T{}); }

    void in(const T &val)
    {
        if (n_ == cap_) { grow(); }
        buf_[n_++] = val;
    }

    void in(     T &&val)
    {
        if (n_ == cap_) { grow(); }
        buf_[n_++] = std::move(val);
    }

    void in(ci64 pos, const T &val)
    {
        if (pos < 0 || cast_<ui64>(pos) > n_) { throw my_out_of_range("往哪插呢? ", n_); }

        T keep = val;   // 鬼知道你这值从哪来

        if (n_ == cap_) { grow(pos, 1); }
        else
        {
            for (ui64 i = n_; i > cast_<ui64>(pos); --i) { buf_[i] = std::move(buf_[i - 1]); }
        }
        ++n_;
        buf_[pos] = std::move(keep);
    }

    void in(ci64 pos,      T &&val)
    {
        if (pos < 0 || cast_<ui64>(pos) > n_) { throw my_out_of_range("往哪插呢? ", n_); }

        T keep = std::move(val);

        if (n_ == cap_) { grow(pos, 1); }
        else
        {
            for (ui64 i = n_; i > cast_<ui64>(pos); --i) { buf_[i] = std::move(buf_[i - 1]); }
        }
        ++n_;
        buf_[pos] = std::move(keep);
    }

    void in(ci64 pos, ci64 count, const T val)  // 反正拷贝这么多次就不引用了
    {
        if (count <= 0) { return; } // 我觉得还是静默好
        if (pos < 0 || cast_<ui64>(pos) > n_) { throw my_out_of_range("往哪插呢? ", n_); }

        cui64 to = pos + count;

        if (n_ + count > cap_) { grow(pos, count); }
        else
        {
            for (ui64 i = n_ + count - 1; i >= to; --i) { buf_[i] = std::move(buf_[i - count]); } // pos + count > 0
        }
        n_ += count;
        for (ui64 i = pos; i < to; ++i) { buf_[i] = val ; }
    }

    void in(std::initializer_list<T> il) { in(n_, il.begin(), il.end()); }

    void in(ci64 pos, std::initializer_list<T> il) { in(pos, il.begin(), il.end()); }


    template<class It1, class It2>  // 你要是敢传跨内存分配的你就敢 UB // 我默认你不是在内就是在外了
        requires ValidIt<It1> &&ValidIt<It2>
    void in (ci64 pos, It1 begin, It2 end)  // end 是末尾 + 1
    {
        const T *src_b = std::to_address(begin);
        const T *src_e = std::to_address(end);

        if (src_e <= src_b) { return; } // 我觉得还是静默好
        if (pos < 0 || cast_<ui64>(pos) > n_) { throw my_out_of_range("往哪插呢? ", n_); }

        cui64 place = src_e - src_b;
        cui64 to = pos + place;

        const T *first = std::max(cast_<const T*>(buf_), src_b);    // 插入元素区间与容器元素区间交集
        const T *last = std::min(cast_<const T*>(buf_ + n_), src_e);

        if (n_ + place > cap_)
        {
            new_in(pos, place, src_b, src_e);
            return;
        }

        first = std::max(cast_<const T*>(buf_ + pos), first);   // 插入元素区间与被影响区间交集

        n_ += place;
        for (ui64 i = n_ - 1; i >= to; --i) { buf_[i] = std::move(buf_[i - place]); }

        if (first >= last)  // 无交集 (含外部源): 源整体拷到 pos
        {
            for (const T *i = src_b; i < src_e; ++i) { buf_[i - src_b + pos] = *i; }
            return;
        }
        for (const T *i = first; i < last; ++i) { buf_[i - src_b + pos] = i[place]; }   // 交集元素右移了
        for (const T *i = src_b; i < first; ++i) { buf_[i - src_b + pos] = *i; }
    }

    // 清除 //
    void out()  // 末尾
    {
        if (!n_) { throw my_error("空的你还删"); }

        buf_[--n_] = T{};
    }

    void out(ci64 pos)  // 位置
    {
        if (pos < 0 || cast_<ui64>(pos) >= n_) { throw my_out_of_range("想删哪呢? ", n_); }

        --n_;
        for (ui64 i = pos; i < n_; ++i) { buf_[i] = std::move(buf_[i + 1]); }
        buf_[n_] = T{};
    }

    void out(ci64 left, ci64 right) // 区间
    {
        if (right < left) { return; } // 我觉得还是静默好
        if (left < 0 || cast_<ui64>(right) >= n_) { throw my_out_of_range("想删哪呢? ", n_); }

        const ui64 empty = right - left + 1;

        n_ -= empty;
        for (ui64 i = left; i < n_; ++i) { buf_[i] = std::move(buf_[i + empty]); }
        for (ui64 i = 0; i < empty; ++i) { buf_[n_ + i] = T{} ; }
    }

    // 指针 //
    T* begin()       noexcept { return buf_;      }
    const T* begin() const noexcept { return buf_;      }
    T* end()       noexcept
    {
        if (buf_ == nullptr) { return nullptr; }
        return buf_ + n_;
    }
    const T* end() const noexcept
    {
        if (buf_ == nullptr) { return nullptr; }
        return buf_ + n_;
    }

    // 下标 //
    T& operator [] (ci64 pos)   // 不写 at() 了
    {
        if (pos < 0 || cast_<ui64>(pos) >= n_) { throw my_out_of_range("下标越界 ", n_); }
        return buf_[pos];
    }

    const T& operator [] (ci64 pos) const
    {
        if (pos < 0 || cast_<ui64>(pos) >= n_) { throw my_out_of_range("下标越界 ", n_); }
        return buf_[pos];
    }

    // 赋值 //
    my_vector& operator = (const my_vector &other)
    {
        if (this != &other)
        {
            my_vector tmp(other);
            swap(*this, tmp); // 同 my_any
        }
        return *this;
    }

    my_vector& operator = (     my_vector &&other) noexcept
    {
        if (this != &other) { swap(*this, other); } // 我去, 你传变量右值有惊喜
        return *this;
    }

    // 判等 //
    friend bool operator == (const my_vector &a, const my_vector &b)
    {
        if (a.n_ != b.n_) { return false; }
        if (a.n_ == 0) { return true; }

        if constexpr (std::equality_comparable<T>)  // 有 == 就逐项比
        {
            for (ui64 i = 0; i < a.n_; ++i) { if (!(a[i] == b[i])) { return false; } }
            return true;
        }
        else if constexpr (std::is_trivially_copyable_v<T>) // 无 == 但可按字节比
        {
            return std::memcmp(a.buf_, b.buf_, cast_<size_t>(a.n_) * sizeof(T)) == 0;
        }
        else
        {
            return false;
        }
    }

    friend bool operator != (const my_vector &a, const my_vector &b) { return !(a == b); }

    // 比较 //
    friend std::partial_ordering operator <=> (const my_vector &a, const my_vector &b)
    {
        const ui64 mn = (a.n_ < b.n_) ? a.n_ : b.n_;
        if (!mn) { return a.n_ <=> b.n_; }

        if constexpr (requires { a[0] <=> a[0]; } ) // 尝试有没有比较
        {
            for (ui64 i = 0; i < mn; ++i)
            {
                if (auto o = (a[i] <=> b[i]); o != 0) { return o; } // 这里隐式转换了
            }
        }
        else { return std::partial_ordering::unordered; }
        return a.n_ <=> b.n_; // 这里隐式转换了
    }

    // 输出 //
    friend std::ostream& operator << (std::ostream &os, const my_vector &v)
    {
        os << "{ ";
        if(v.n_) { os << v.buf_[0]; }
        for (ui64 i = 1; i < v.n_; ++i) { os << " , " << v.buf_[i]; }
        os << " }";

        return os;
    }

    // 下标, 大小传入都不能用 unsigned
    // 一堆无符号比较已经拦了 <0 的情况, 但是没转类型
    // 定义时实例化天然挡不同类型操作
    // out 内存释放晚
    // 很多标准函数用这些就能带替, 只是麻烦点
    // 把指针当迭代器应该没问题
};

}   // namespace _my_