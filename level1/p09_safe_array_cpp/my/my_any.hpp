#pragma once // 头文件包含保护

#include "../../common/type.hpp"
#include "my_error.hpp"

#include <compare>
#include <concepts>
#include <cstring>
#include <initializer_list>
#include <iostream>
#include <string>
#include <type_traits>
#include <typeinfo>
#include <utility>


namespace _my_
{

class my_any
{
private:

    // 抽象接口 //
    class Base
    {
    public:
        virtual ~Base() noexcept = default;

        virtual Base* clone() const = 0; // 复制一份

        virtual const std::type_info& type() const = 0; // 取类型

        virtual       void* addr()       noexcept = 0;
        virtual const void* addr() const noexcept = 0; // 取地址

        virtual bool operator == (const Base &other) const = 0;
        virtual std::partial_ordering operator <=> (const Base &other) const = 0;

        virtual std::ostream& operator << (std::ostream &os) const = 0;
    };

    // 具体存储 //
    template<class T> class Holder : public Base
    {
    private:
        T val_; // 不需要手动释放空间
    public:
        template<class... A> Holder(A &&... a) : val_(std::forward<A>(a)...) {} // 多种构造

        Holder* clone() const override { return new Holder(val_); }

        const std::type_info& type() const noexcept override { return typeid(T); }

              void* addr()       noexcept override { return &val_; }
        const void* addr() const noexcept override { return &val_; }

        bool operator == (const Base &other) const override
        {
            if (type() != other.type()) { return false; }

            if constexpr (std::equality_comparable<std::remove_cvref_t<T>>)
            {
                return val_ == cast_<const Holder&>(other).val_;
            }
            else if constexpr (std::is_trivially_copyable_v<T>)
            {
                return std::memcmp(&val_, &cast_<const Holder&>(other).val_, sizeof(T)) == 0;
            }
            return false;
        }

        std::partial_ordering operator <=> (const Base &other) const override
        {
            if (type() != other.type()) { return std::partial_ordering::unordered; }

            if constexpr (requires { val_ <=> val_; } )
            {
                return val_ <=> cast_<const Holder&>(other).val_;
            }
            else { return std::partial_ordering::unordered; }
        }

        std::ostream& operator << (std::ostream &os) const override
        {
            if constexpr (requires { os << val_; } ) { os << val_; }
            else { throw my_error(std::string(type().name()) + " 不支持 << 输出"); }

            return os;
        }
    };


    Base *p_ = nullptr; // 实际指向Holder

    template<class T, class... A> Base* make(A &&... a)
    {
        return new Holder<T>(std::forward<A>(a)...); // 造一个 Base*
    }

public:

    // 构造 //
    my_any(                   ) noexcept = default;                                         // 空
    my_any(const my_any &other)          : p_(other.p_ ? other.p_->clone() : nullptr) {}    // 拷贝
    my_any(     my_any &&other) noexcept : p_(other.p_) { other.p_ = nullptr; }             // 移动
    template<class T> requires (!std::is_same_v<std::decay_t<T>, my_any>)   // 防止 Holder<my_any> 无限递归
    my_any(T &&val) : p_(make<std::decay_t<T>>(std::forward<T>(val))) {}  // 自动匹配左右值 (不能多参)

    template<class T> my_any(std::initializer_list<T>) = delete; // 防止传入多参时隐式转换到这个, 可能出事

    template<class T, class... A> std::decay_t<T>& emplace(A &&... val)  // 多参构造, 直接返回引用, 方便外面操作
    {
        using TT = std::decay_t<T>;
        static_assert(!std::is_same_v<TT, my_any>, "把 any 存到 any 很好玩吗?"); // 防止出事

        Base *tmp = make<TT>(std::forward<A>(val)...);
        std::swap(p_, tmp);
        delete tmp;

        return *cast_<TT*>(p_->addr());
    }

    // 清空 //
    ~my_any()    noexcept { delete p_; p_ = nullptr; }
    void clear() noexcept { delete p_; p_ = nullptr; }

    // 空否 //
    bool has_value() const noexcept { return p_ != nullptr; }

    // 交换 //
    friend void swap(my_any &a, my_any &b) noexcept { std::swap(a.p_, b.p_); } // 就只有指针

    // 类型 //
    const std::type_info& type() const
    {
        if(p_ == nullptr) { throw my_bad_cast("这是空的! ", "没有类型"); }

        return p_->type();
    }

    // 取值 //
    template<class T> friend const T& cast(const my_any &any)
    {
        if (typeid(T) != any.type()) { throw my_bad_cast("我的类型: ", any.type().name()); } // type() 里判空了

        return *cast_<const T*>(any.p_->addr());
    }

    template<class T> friend       T& cast(      my_any &any)
    {
        return const_cast<T&>( cast<T>( cast_<const my_any&>(any) ) );
    }

    template<class T> friend const T* cast(const my_any *any)
    {
        if (!any    ) { return nullptr; }
        if (!any->p_) { return nullptr; }
        if (typeid(T) != any->p_->type()) { return nullptr; }

        return cast_<const T*>(any->p_->addr());
    }

    template<class T> friend       T* cast(      my_any *any)
    {
        return const_cast<T*>( cast<T>( cast_<const my_any*>(any) ) );
    }

    template<class T> operator T() const { return cast<T>(*this); } // 类型转换, 在这相当于取值, 还有我把隐式转换开了

    // 赋值 //
    my_any& operator = (const my_any &other)    // 拷贝
    {
        if (this != &other)
        {
            my_any tmp(other); // tmp 离开后调 ~my_any()
            swap(*this, tmp); // 把原本的指针丢给 tmp 析构
        }
        return *this;
    }

    my_any& operator = (     my_any &&other) noexcept   // 移动
    {
        if (this != &other) { swap(*this, other); } // 同上

        return *this;
    }

    template<class T> requires (!std::is_same_v<std::decay_t<T>, my_any>)   // 防止 emplace<my_any>
    my_any& operator = (T &&val)    // 多种赋值 (除了多参)
    {
        emplace<std::decay_t<T>>(std::forward<T>(val));
        return *this;
    }

    // 判等 //
    friend bool operator == (const my_any &a, const my_any &b)
    {
        if ( a.p_ ==  b.p_) { return true; }
        if (!a.p_ || !b.p_) { return false; }
        return *a.p_ == *b.p_; // 因为这里拿不到类型
    }

    friend bool operator != (const my_any &a, const my_any &b) { return !(a == b); }

    // 比较 //
    friend std::partial_ordering operator <=> (const my_any &a, const my_any &b)
    {
        if (a.p_ == b.p_) { return std::partial_ordering::equivalent; }
        if (!a.p_) { return std::partial_ordering::less;    }
        if (!b.p_) { return std::partial_ordering::greater; }
        return *a.p_ <=> *b.p_; // 因为这里拿不到类型
    }

    // 输出 //
    friend std::ostream& operator << (std::ostream &os, const my_any &a)
    {
        if (!a.p_) { return os; }
        return *a.p_ << os; // 为什么要求成员函数的左操作数是本类对象
    }

    // 很多标准函数用这些就能带替, 只是麻烦点
    // 更多运算符不想加了, 老老实实 cast 吧
    // 没写小对象优化
};

template<class T, class... A>
    requires (!std::is_same_v<std::decay_t<T>, my_any> &&   // 不允许套 any
        (!std::is_same_v<std::decay_t<A>, my_any> && ...))
my_any make_my_any(A &&... a)    // 构造临时
{
    my_any tmp;
    tmp.emplace<std::decay_t<T>>(std::forward<A>(a)...);

    return tmp;
} // 呜呜呜, 放不进去


}   // namespace _my_
