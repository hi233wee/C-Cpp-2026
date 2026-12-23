#pragma once

#include "../../common/type.hpp"
#include "../../common/tools.hpp"
#include "../my/my_error.hpp"
#include "../my/my_vector.hpp"
#include "../my/my_any.hpp"

#include <compare>
#include <cstddef>
#include <functional>
#include <ostream>
#include <string>
#include <typeinfo>


// 这里展示使用

namespace _safe_array_
{

namespace _show_
{

// 这样方便很多了
using _my_::my_vector;
using _my_::my_any;
using _my_::my_error;
using _my_::my_bad_cast;
using _my_::my_out_of_range;
using _my_::make_my_any;


// 演示用的冷门使用
inline i32 demo_add(i32 a, i32 b) { return a + b; }
inline i32 demo_twice(i32 x) { return x << 1; }

struct DemoCalc
{
    i32 base = 7;
    i32 add(i32 x) const { return base + x; }
};
using Fn2 = i32 (*)(i32, i32);
using Fn1 = i32 (*)(i32);
using CalcMemFn = i32 (DemoCalc::*)(i32) const;
using CalcMemData = i32 DemoCalc::*;


// 记录各种运算次数
struct Tracer
{
    i32 v = 0;
    static inline i64 dc = 0, cc = 0, mc = 0, ca = 0, ma = 0, dd = 0;
    static void reset() { dc = cc = mc = ca = ma = dd = 0; }

    Tracer()                                    { ++dc; }
    Tracer(i32 x)                   : v(x)      { ++dc; }
    Tracer(const Tracer &o)         : v(o.v)    { ++cc; }
    Tracer(Tracer &&o) noexcept     : v(o.v)    { o.v = -1; ++mc; }
    Tracer& operator=(const Tracer &o)          { v = o.v; ++ca; return *this; }
    Tracer& operator=(Tracer &&o) noexcept      { v = o.v; o.v = -1; ++ma; return *this; }
    ~Tracer() { ++dd; }
    friend std::ostream& operator<<(std::ostream &os, const Tracer &t) { return os << t.v; }
    friend bool operator<(const Tracer &a, const Tracer &b)  { return a.v < b.v; }
    friend bool operator==(const Tracer &a, const Tracer &b) { return a.v == b.v; }
};


// Tracer 计数文本
inline std::wstring count_text()
{
    return L"构造 " + std::to_wstring(Tracer::dc + Tracer::cc + Tracer::mc)
        + L" / 析构 " + std::to_wstring(Tracer::dd)
        + L" / 拷贝 " + std::to_wstring(Tracer::cc + Tracer::ca)
        + L" / 移动 " + std::to_wstring(Tracer::mc + Tracer::ma);
}


// 提取错误文本
inline std::wstring err_text(const my_error &e)
{
    std::string msg = e.what();
    const size_t nl = msg.find('\n');
    if (nl != std::string::npos)
    {
        std::string loc = msg.substr(nl + 1);
        const size_t slash = loc.find_last_of("/\\");
        if (slash != std::string::npos) { loc = loc.substr(slash + 1); }
        msg = msg.substr(0, nl) + " (" + loc + ")";
    }
    return to_wide(msg);
}


// 超燃 type 表
inline std::wstring type_text(const my_any &a)
{
    if (a.type() == typeid(i8))             { return L"char/i8"; }
    if (a.type() == typeid(ui8))            { return L"uchar/ui8"; }
    if (a.type() == typeid(i16))            { return L"short/i16"; }
    if (a.type() == typeid(ui16))           { return L"ushort/ui16"; }
    if (a.type() == typeid(i32))            { return L"int/i32"; }
    if (a.type() == typeid(i32*))           { return L"int*"; }
    if (a.type() == typeid(ui32))           { return L"uint/ui32"; }
    if (a.type() == typeid(i64))            { return L"long long/i64"; }
    if (a.type() == typeid(ui64))           { return L"ull/ui64"; }
    if (a.type() == typeid(f32))            { return L"float/f32"; }
    if (a.type() == typeid(f64))            { return L"double/f64"; }
    if (a.type() == typeid(f80))            { return L"long double/f80"; }
    if (a.type() == typeid(bool))           { return L"bool"; }
    if (a.type() == typeid(std::string))    { return L"string"; }
    if (a.type() == typeid(const char*))    { return L"const char*"; }
    if (a.type() == typeid(std::nullptr_t)) { return L"nullptr_t"; }
    if (a.type() == typeid(Fn2))            { return L"函数指针 i32(*)(i32,i32)"; }
    if (a.type() == typeid(Fn1))            { return L"函数指针 i32(*)(i32)"; }
    if (a.type() == typeid(CalcMemFn))      { return L"成员函数指针"; }
    if (a.type() == typeid(CalcMemData))    { return L"成员数据指针"; }
    if (a.type() == typeid(std::function<i32(i32)>)) { return L"std::function<i32(i32)>"; }
    return to_wide(a.type().name());
}


// <=> 比较的文本
inline std::wstring ord_text(std::partial_ordering o)
{
    if (o < 0) { return L"less"; }
    if (o > 0) { return L"greater"; }
    if (o == 0) { return L"equivalent"; }
    return L"unordered";
}

}   // namespace _show_

}   // namespace _safe_array_
