#pragma once

#include "../../common/type.hpp"
#include "../my/my_vector.hpp"
#include "../my/my_any.hpp"
#include "common.hpp"
#include "ui.hpp"

#include <algorithm>
#include <numeric>
#include <sstream>
#include <string>
#include <typeinfo>


namespace _safe_array_
{

namespace _show_
{

inline void part3()
{
    // ============ 第三章 正常使用 组合 ============
    title("第三章  正常使用  组合使用 —— 威力在叠加");


    sub("3.1  my_vector<my_any> —— 一个容器装不同类型");

    {
        my_vector<my_any> hetero;
        hetero.in(my_any(42));
        hetero.in(my_any(std::string("文本")));
        hetero.in(my_any(3.14));
        hetero.in(my_any(true)); hetero.in(my_any());
        out_pair(L"my_vector<my_any>", std::to_wstring(hetero.size()) + L" 个元素");
        for (ui64 k = 0; k < hetero.size(); ++k)
        {
            std::wstring kind = L"(空)", val = L"(空)";
            if (hetero[k].has_value())
            {
                if      (hetero[k].type() == typeid(i32))         { kind = L"int";    val = std::to_wstring(cast<i32>(hetero[k])); }
                else if (hetero[k].type() == typeid(std::string)) { kind = L"string"; val = to_wide(cast<std::string>(hetero[k])); }
                else if (hetero[k].type() == typeid(f64))         { kind = L"double"; val = std::to_wstring(cast<f64>(hetero[k])); }
                else if (hetero[k].type() == typeid(bool))        { kind = L"bool";   val = cast<bool>(hetero[k]) ? L"true" : L"false"; }
            }
            out_pair(L"[" + std::to_wstring(k) + L"] 类型=" + pad(kind, 10), val);
        }
    }


    sub("3.2  排序 my_vector<my_any> / my_any 装 my_vector");

    {
        my_vector<my_any> sortable = { 5, 1, 3, 2, 7 };
        std::sort(sortable.begin(), sortable.end());
        {
            std::ostringstream o; o << sortable;
            out_pair(L"after std::sort", to_wide(o.str()));
        }

        my_any boxed_vec;
        boxed_vec.emplace<my_vector<i32>>(my_vector<i32>{1, 2, 3});
        show("cast<vector<int>>(boxed_vec)", cast<my_vector<i32>>(boxed_vec));
        cast<my_vector<i32>>(boxed_vec).in(7);      show("[].in(7) 后", cast<my_vector<i32>>(boxed_vec));
    }


    sub("3.3  二维结构 / 压力测试");

    {
        my_vector<my_vector<i32>> matrix;
        matrix.in(my_vector<i32>{1, 2}); matrix.in(my_vector<i32>{3, 4, 5});
        matrix[0].in(9); matrix[1].out(0);
        {
            std::ostringstream o; o << matrix;
            out_pair(L"matrix 内容", to_wide(o.str()));
        }

        my_vector<i32> many;
        for (i32 k = 0; k < 7777777; ++k) { many.in(k); }
        out_pair(L"7777777 个数", L"n=" + std::to_wstring(many.size()) + L"  cap=" + std::to_wstring(many.capacity()));
        out_pair(L"accumulate / is_sorted",
            std::to_wstring(std::accumulate(many.begin(), many.end(), 0LL)) + L" / "
            + std::to_wstring(std::is_sorted(many.begin(), many.end())));
    }
}

}   // namespace _show_

}   // namespace _safe_array_
