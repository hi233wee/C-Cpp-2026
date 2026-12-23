#pragma once

#include "../../common/type.hpp"
#include "../my/my_any.hpp"
#include "common.hpp"
#include "ui.hpp"

#include <functional>
#include <string>
#include <utility>


namespace _safe_array_
{

namespace _show_
{

inline void part2()
{
    // ============ 第二章 正常使用 my_any ============
    title("第二章  正常使用  my_any —— 全部 API");


    sub("2.1  构造 / 赋值 / 清空 / has_value");

    {
        my_any empty_any;                       out_pair(L"my_any empty_any", L"has_value=" + std::to_wstring(empty_any.has_value()));
        my_any any_i = 7;                       out_pair(L"my_any any_i = 7", L"[" + type_text(any_i) + L"] = " + any_text(any_i));
        my_any any_s = std::string("hello");    out_pair(L"my_any any_s = string", L"[" + type_text(any_s) + L"] = " + any_text(any_s));
        my_any any_d = 7.7;                     out_pair(L"my_any any_d = 7.7", any_text(any_d));
        my_any any_b = true;                    out_pair(L"my_any any_b = true", any_text(any_b));
        my_any any_copy = any_i;                out_pair(L"any_copy = any_i", any_text(any_copy));
        my_any any_move = std::move(any_copy);  out_pair(L"any_move = move(any_copy)", any_text(any_move));
        out_pair(L"被移走的 any_copy", L"has_value=" + std::to_wstring(any_copy.has_value()));
        any_copy = 77;                          out_pair(L"any_copy = 77 复用", any_text(any_copy));
        my_any chain_a, chain_b;
        chain_b = chain_a = 77;                 out_pair(L"chain_b = chain_a = 77", any_text(chain_a) + L" / " + any_text(chain_b));
        any_move.clear();                       out_pair(L"clear()", L"has_value=" + std::to_wstring(any_move.has_value()));
    }


    sub("2.2  emplace<T>() / make_my_any<T>() —— 原地多参构造");

    {
        struct Triple { i32 a, b, c; Triple(i32 x, i32 y, i32 z) : a(x), b(y), c(z) {} };
        my_any triple_box;
        Triple &triple_ref = triple_box.emplace<Triple>(77, 7, 777);
        auto triple_text = [](const my_any &a)
        {
            const Triple &t = cast<Triple>(a);
            return L"(" + std::to_wstring(t.a) + L", " + std::to_wstring(t.b) + L", " + std::to_wstring(t.c) + L")";
        };
        out_pair(L"emplace<Triple>(77,7,777)", triple_text(triple_box));
        triple_ref.a = 77;                              out_pair(L"改引用后(引用有效)", triple_text(triple_box));
        my_any made = make_my_any<Triple>(7, 77, 777);  out_pair(L"make_my_any<Triple>(7,77,777)", triple_text(made));
    }


    sub("2.2b  emplace 覆盖旧值 —— 旧对象正确析构 / clear 清空");

    {
        static i32 ctor_count = 0, dtor_count = 0;  // 局部类不能有 static 数据成员
        struct Counted
        {
            Counted() { ++ctor_count; }
            Counted(const Counted&) { ++ctor_count; }
            ~Counted() { ++dtor_count; }
        };
        my_any life;

        life.emplace<Counted>();
        life.emplace<Counted>();
        out_pair(L"两次 emplace 构造/析构", std::to_wstring(ctor_count) + L" / " + std::to_wstring(dtor_count)
            + L"  存活=" + std::to_wstring(ctor_count - dtor_count));

        life.clear();
        out_pair(L"clear() 后构造/析构", std::to_wstring(ctor_count) + L" / " + std::to_wstring(dtor_count) + L"  存活=0");
        life.clear();
        out_pair(L"再 clear() 一次", L"安全");
    }


    sub("2.3  type() / cast<> 4 重载 / 隐式转换");

    {
        my_any any_i = 7;
        my_any any_s = std::string("hello");
        out_pair(L"type() 判定 int", type_text(any_i));
        out_pair(L"type() 判定 string", type_text(any_s));
        out_pair(L"cast<int>(any_i)", std::to_wstring(cast<i32>(any_i)));
        cast<i32>(any_i) = 77;                  out_pair(L"cast<int>(any_i) = 77", std::to_wstring(cast<i32>(any_i)));
        const my_any &const_any = any_i;        out_pair(L"cast<int>(const any)", std::to_wstring(cast<i32>(const_any)));
        my_any *p_any = &any_i;                 out_pair(L"cast<int>(指针)", std::to_wstring(*cast<i32>(p_any)));
        *cast<i32>(p_any) = 77;                 out_pair(L"*cast<int>(指针) = 77", std::to_wstring(cast<i32>(any_i)));
        const my_any *pc_any = &any_i;          out_pair(L"cast<int>(const 指针)", std::to_wstring(*cast<i32>(pc_any)));
        i32 implicit_i = any_i;                 out_pair(L"int i = any (隐式转换)", std::to_wstring(implicit_i));
        std::string implicit_s = any_s;         out_pair(L"string s = any (隐式转换)", to_wide(implicit_s));
    }


    sub("2.4  判等 / 比较 / 输出 / swap");

    {
        my_any any_s = std::string("hello");
        my_any empty_any;
        my_any zero = 0, one_a = 1, one_b = 1, two = 2;
        out_cols(L"one_a == one_b", std::to_wstring(one_a == one_b),
            L"one_a != two", std::to_wstring(one_a != two));
        out_cols(L"one_a < two", ord_text(one_a <=> two) == L"less" ? L"1" : L"0",
            L"one_a <=> one_b", ord_text(one_a <=> one_b));
        out_pair(L"any_s <=> any_s2 (string)", ord_text(any_s <=> my_any(std::string("world"))));
        out_pair(L"operator<< string", any_text(any_s));
        out_pair(L"operator<< 空对象", L"[" + any_text(empty_any) + L"]");

        my_any sw_a = 77, sw_b = std::string("文本");
        swap(sw_a, sw_b);
        out_pair(L"swap 后 sw_a", any_text(sw_a) + L"  type=" + type_text(sw_a));
        out_pair(L"swap 后 sw_b", any_text(sw_b) + L"  type=" + type_text(sw_b));
        std::swap(sw_a, sw_b);
        out_pair(L"std::swap 换回后 sw_a", any_text(sw_a));
    }


    sub("2.5  存函数指针 / 成员指针 / lambda / std::function / 数组退化 / nullptr");

    {
        my_any fn2_box = demo_add;              out_pair(L"any = 函数名 demo_add", L"type=" + type_text(fn2_box) + L" 调用=" + std::to_wstring(cast<Fn2>(fn2_box)(77, 77)));
        my_any fn1_box = &demo_twice;           out_pair(L"any = &demo_twice", L"调用=" + std::to_wstring(cast<Fn1>(fn1_box)(77)));
        my_any fn2_same = demo_add;
        out_cols(L"函数指针 any ==", std::to_wstring(fn2_box == fn2_same),
            L"函数指针 any <=>", ord_text(fn2_box <=> fn2_same));
        out_pair(L"函数指针 <<", any_text(fn2_box) + L"  (转 bool, 打印 1)");

        DemoCalc calc{777};
        my_any method_box = &DemoCalc::add;     out_pair(L"any = &DemoCalc::add", L"(calc.*cast)=" + std::to_wstring((calc.*cast<CalcMemFn>(method_box))(77)));
        my_any field_box = &DemoCalc::base;     out_pair(L"any = &DemoCalc::base", L"calc.*cast=" + std::to_wstring(calc.*cast<CalcMemData>(field_box)));
        out_pair(L"成员指针 <<", any_text(method_box) + L"  (同样转 bool)");

        auto scale = [factor = 3](i32 x) { return x * factor; };
        my_any lambda_box = scale;              out_pair(L"any = lambda(捕获)", L"type=闭包 调用=" + std::to_wstring(cast<decltype(scale)>(lambda_box)(77)));
        std::function<i32(i32)> callable = demo_twice;
        my_any stdfun_box = callable;           out_pair(L"any = std::function", L"type=" + type_text(stdfun_box) + L" 调用=" + std::to_wstring(cast<decltype(callable)>(stdfun_box)(77)));

        i32 raw_array[2] = {7, 77};
        my_any array_box = raw_array;           out_pair(L"any = 数组名", L"type=" + type_text(array_box) + L" 退化为指针, [1]=" + std::to_wstring(cast<i32*>(array_box)[1]));
        my_any cstr_box = "文字字面量";          out_pair(L"any = 字符串字面量", L"type=" + type_text(cstr_box) + L" 输出=" + any_text(cstr_box));
        my_any null_box = nullptr;              out_pair(L"any = nullptr", L"type=" + type_text(null_box) + L" has_value=" + std::to_wstring(null_box.has_value()) + L" (不是空 any)");
    }

    note("存进去的类型会 decay: 数组/函数名变指针, const 与引用被去掉; lambda 类型只能用 decltype 取");
}

}   // namespace _show_

}   // namespace _safe_array_
