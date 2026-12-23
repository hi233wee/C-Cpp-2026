#pragma once

#include "../../common/type.hpp"
#include "../my/my_vector.hpp"
#include "../my/my_any.hpp"
#include "common.hpp"
#include "ui.hpp"

#include <initializer_list>
#include <sstream>


namespace _safe_array_
{

namespace _show_
{

inline void part4()
{
    // ============ 第四章 非正常使用 ============
    title("第四章  非正常使用 —— 非法输入 / 异常 / 静默");


    sub("4.1  容量接口非法参数");

    {
        my_vector<i32> room = {7, 77, 777};
        err_case(L"reserve(-1)", [&]{ room.reserve(-1); });
        err_case(L"resize(-1)",  [&]{ room.resize(-1); });
    }


    sub("4.2  插入越界 / 空区间静默");

    {
        my_vector<i32> ins = {7, 77, 777};
        i32 raw[2] = {7, 7};

        err_case(L"in(size+1, 1)",      [&]{ ins.in(cast_<i64>(ins.size() + 1), 1); });
        err_case(L"in(-1, 1)",          [&]{ ins.in(-1, 1); });
        err_case(L"in(size+1, 左值)",   [&]{ i32 z = 1; ins.in(cast_<i64>(ins.size() + 1), z); });
        err_case(L"in(size+1, count)",  [&]{ ins.in(cast_<i64>(ins.size() + 1), 1, 1); });
        err_case(L"in(-1, {1})",        [&]{ ins.in(-1, std::initializer_list<i32>{1}); });
        err_case(L"in(size+1, 区间)",   [&]{ ins.in(cast_<i64>(ins.size() + 1), raw, raw + 1); });
    }

    note("下面静默操作: 结果不变, 次数全 0 (源被挡在门外, 一个元素都没动); 每类计一次");
    {
        my_vector<Tracer> s_ins = {7, 77, 777};
        in_show("in(0, 0, 77)", s_ins, [&]{ s_ins.in(0, 0, Tracer{77}); }, "① count<=0 静默");
        in_show("in(空列表)", s_ins, [&]{ s_ins.in(std::initializer_list<Tracer>{}); }, "② 空列表静默");
        Tracer s_raw[2] = {7, 7};
        in_show("in(0, raw, raw)", s_ins, [&]{ s_ins.in(0, s_raw, s_raw); }, "③ 空/反向区间静默");
        in_show("in(size+1, 空区间)", s_ins, [&]{ s_ins.in(cast_<i64>(s_ins.size() + 1), s_raw, s_raw); }, "④ 空区间先返回, 不检查 pos");
        note("同类变体只显示结果, 不重复计数");
        s_ins.in(0, -3, Tracer{77});                    show("变体 in(0, -3, 77)", s_ins, "① 同类");
        s_ins.in(0, std::initializer_list<Tracer>{});   show("变体 in(0, 空列表)", s_ins, "② 同类");
        s_ins.in(0, s_raw + 2, s_raw);                  show("变体 in(0, raw+2, raw)", s_ins, "③ 反向区间");
    }

    note("空区间 / count<=0 先返回, 非法 pos 也拦不住; 非空源才检查 pos");


    sub("4.3  删除 / 下标越界");

    {
        my_vector<i32> bad_del = {7, 77, 777};
        err_case(L"out(size)",      [&]{ bad_del.out(3); });
        err_case(L"out(-1)",        [&]{ bad_del.out(-1); });
        err_case(L"out(-1, 0)",     [&]{ bad_del.out(-1, 0); });
        err_case(L"out(0, size)",   [&]{ bad_del.out(0, cast_<i64>(bad_del.size())); });
        my_vector<i32> nums_idx = {7, 77, 777};
        err_case(L"nums_idx[size]", [&]{ (void)nums_idx[3]; });
        err_case(L"nums_idx[-1]",   [&]{ (void)nums_idx[-1]; });
        my_vector<i32> empty_nums;
        err_case(L"空容器 [0]",     [&]{ (void)empty_nums[0]; });
        bad_del.out(); bad_del.out(); bad_del.out();
        err_case(L"空容器 out()",   [&]{ bad_del.out(); });
        err_case(L"空容器 out(0)",  [&]{ bad_del.out(0); });
    }
    {
        my_vector<Tracer> silent_del = {7, 77, 777};
        in_show("out(2, 1)", silent_del, [&]{ silent_del.out(2, 1); }, "right<left 静默, 0 次");
    }


    sub("4.4  my_any 取错类型 / 空对象");

    {
        my_any empty_any;
        err_case(L"空对象 type()",          [&]{ (void)empty_any.type(); });
        my_any any_i = 77;
        err_case(L"cast<double>(any_i)",    [&]{ (void)cast<f64>(any_i); });
        const my_any &const_any = any_i;
        err_case(L"cast<double>(const)",    [&]{ (void)cast<f64>(const_any); });
        err_case(L"cast<int>(空对象)",      [&]{ (void)cast<i32>(empty_any); });
        err_case(L"double d = any_i",       [&]{ f64 wrong = any_i; (void)wrong; });
        out_pair(L"异常后 any_i 还活着", any_text(any_i));

        struct NoOut { i32 v; };
        my_any no_out = NoOut{1};
        err_case(L"<< 无 << 的类型",        [&]{ std::ostringstream o; o << no_out; });
        auto scale = [factor = 3](i32 x) { return x * factor; };
        my_any lambda_box = scale;
        err_case(L"<< lambda 闭包",         [&]{ std::ostringstream o; o << lambda_box; });
        my_any null_box = nullptr;
        out_pair(L"nullptr_t <<", any_text(null_box) + L"  (未抛异常, 输出 nullptr)");
    }


    sub("4.5  异常类分层: 派生类捕获 / 基类捕获");

    {
        my_vector<i32> bad_del;
        my_any any_i = 77;
        my_any empty_any;
        try { bad_del.out(0); }
        catch (const my_out_of_range &e)    { out_pair(L"catch(my_out_of_range)", L"命中: " + err_text(e)); }
        try { (void)cast<f64>(any_i); }
        catch (const my_bad_cast &e)        { out_pair(L"catch(my_bad_cast)", L"命中: " + err_text(e)); }
        try { (void)empty_any.type(); }
        catch (const my_error &e)           { out_pair(L"catch(my_error)", L"命中: " + err_text(e)); }
    }
}

}   // namespace _show_

}   // namespace _safe_array_
