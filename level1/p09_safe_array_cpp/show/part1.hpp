#pragma once

#include "../../common/type.hpp"
#include "../my/my_vector.hpp"
#include "common.hpp"
#include "ui.hpp"

#include <algorithm>
#include <functional>
#include <initializer_list>
#include <numeric>
#include <sstream>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>


namespace _safe_array_
{

namespace _show_
{

inline void part1()
{
    // ============ 第一章 正常使用 my_vector ============
    title("第一章  正常使用  my_vector<T> —— 全部 API");


    sub("1.1  构造 / 拷贝 / 移动 / 赋值");

    note("每个函数每种用法只计一次; '操作'行是本次 构造/析构/拷贝/移动 次数, 清零只数本次");
    note("构造=默认+拷贝+移动构造, 拷贝=拷贝构造+拷贝赋值, 移动=移动构造+移动赋值 (有交叉)");

    count_case(L"默认构造 my_vector<Tracer> v;", [&]{ my_vector<Tracer> v; (void)v; });
    count_case(L"列表构造 v = {1,2,3}", [&]{ my_vector<Tracer> v = {7, 77, 777}; (void)v; });
    {
        my_vector<Tracer> src = {7, 77, 777};
        count_case(L"拷贝构造 v = src", [&]{ my_vector<Tracer> v = src; (void)v; });
        count_case(L"移动构造 v = move(src)", [&]{ my_vector<Tracer> v = std::move(src); (void)v; });
    }
    {
        my_vector<Tracer> src = {7, 77, 777};
        my_vector<Tracer> dst;
        in_show("拷贝赋值 dst = src", dst, [&]{ dst = src; }, "深拷贝");
    }
    {
        my_vector<Tracer> src = {7, 77, 777};
        my_vector<Tracer> dst;
        in_show("移动赋值 dst = move(src)", dst, [&]{ dst = std::move(src); }, "只搬指针");
    }


    sub("1.2  能装什么: 整数族 / 浮点族 / 字符与串 / bool / 自定义 / 嵌套");

    note("本节展示可装类型, 不做计数; 其余各节统一用 Tracer 计数");

    {
        my_vector<i8> int8_nums = {1, 2, 3};
        my_vector<i16> int16_nums = {-1, 0, 1};
        my_vector<i64> int64_nums = {-1, 0, 1};
        my_vector<ui64> uint64_nums = {0, 1, 2};
        out_cols(L"my_vector<i8>", std::to_wstring(int8_nums.size()) + L" 首位=" + std::to_wstring(cast_<i32>(int8_nums[0])),
            L"my_vector<i16>", std::to_wstring(int16_nums.size()) + L" 首位=" + std::to_wstring(int16_nums[0]));
        out_cols(L"my_vector<i64>", std::to_wstring(int64_nums.size()) + L" 首位=" + std::to_wstring(int64_nums[0]),
            L"my_vector<ui64>", std::to_wstring(uint64_nums.size()) + L" 首位=" + std::to_wstring(uint64_nums[0]));

        my_vector<f32> float_nums = {7.7f, 77.7f};
        my_vector<f80> long_double_nums = {7.7L, 77.7L};
        out_cols(L"my_vector<f32>", std::to_wstring(float_nums.size()) + L" 首位=" + std::to_wstring(float_nums[0]),
            L"my_vector<f80>", std::to_wstring(long_double_nums.size()) + L" 首位=" + std::to_wstring(long_double_nums[0]));

        note("整数族 i8/i16/i32/i64/ui* 与浮点族 f32/f64/f80 用法相同, 上面只列代表");

        my_vector<char> chars = {'a', 'b', '7'};                            show("my_vector<char> chars", chars);
        my_vector<std::string> texts = {"hello", "77", "!"};                show("my_vector<string> texts", texts);
        my_vector<bool> flags = {true, false, true};                        show("my_vector<bool> flags", flags, "std::vector<bool> 的代理迭代器被挡");

        struct Point { i32 x, y; };
        my_vector<Point> points;
        points.in(Point{1, 2}); points.in(Point{3, 7});
        out_pair(L"my_vector<Point>", L"size=" + std::to_wstring(points.size())
            + L"  first=(" + std::to_wstring(points[0].x) + L"," + std::to_wstring(points[0].y) + L")");

        my_vector<my_vector<i32>> nest;
        nest.in(my_vector<i32>{1, 2}); nest.in(my_vector<i32>{7});
        out_pair(L"vector<vector<int>>", L"size=" + std::to_wstring(nest.size())
            + L"  [0].size=" + std::to_wstring(nest[0].size())
            + L"  [1][0]=" + std::to_wstring(nest[1][0]));
    }


    sub("1.3  容量: size / capacity / empty / reserve / resize");

    {
        my_vector<Tracer> v = {7, 77, 777};
        out_pair(L"size() / capacity() / empty()",
            std::to_wstring(v.size()) + L" / " + std::to_wstring(v.capacity())
            + L" / " + std::to_wstring(v.empty()));
        note("查询/清空(size·capacity·empty·clear)不产生元素拷贝; resize(size) 新位值初始化为 T{}; 后面只列改动容量的函数");
        in_show("reserve(77)", v, [&]{ v.reserve(77); }, "① 扩容量");
        in_show("resize(5)", v, [&]{ v.resize(5); }, "② 填默认值");
        in_show("resize(7, 7)", v, [&]{ v.resize(7, Tracer{7}); }, "③ 填指定值");
        note("以下为 ①②③ 的变体, 只显示结果不重复计数");
        v.resize(2);                                show("变体 resize(2)", v, "② 截短");
        v.reserve(1);                               show("变体 reserve(1) 小于 n", v, "① 缩到 n");
        v = {1, 2, 3};                              show("变体 v = {1,2,3}", v, "拷贝赋值");
    }


    sub("1.4  插入 in() —— 全部 9 个重载 (每种用法计一次)");

    note("9 个重载编号 ①-⑨, 每个计一次; 无参 in() 取已值初始化的空位; 同重载变体只显示结果不重复计数");
    note("约定: 外部源一律偶数, 容器自身元素用奇数 1/3/5/7, 便于区分来源");
    {
        my_vector<Tracer> ins = {1, 7};
        show("ins = {1,7}", ins);

        in_show("in()", ins, [&]{ ins.in(); }, "① 无参 T{}");

        Tracer left_value = 8;
        ins = {1, 7}; in_show("in(left_value)", ins, [&]{ ins.in(left_value); }, "② 左值");
        ins = {1, 7}; in_show("in(10)", ins, [&]{ ins.in(Tracer{10}); }, "③ 右值");
        ins = {1, 7}; in_show("in(0, left_value)", ins, [&]{ ins.in(0, left_value); }, "④ 位置+左值");
        ins = {1, 7}; in_show("in(0, 12)", ins, [&]{ ins.in(0, Tracer{12}); }, "⑤ 位置+右值");
        ins = {1, 7}; in_show("in(0, 2, 14)", ins, [&]{ ins.in(0, 2, Tracer{14}); }, "⑥ count");
        ins = {1, 7}; in_show("in({16,18})", ins, [&]{ ins.in(std::initializer_list<Tracer>{Tracer{16}, Tracer{18}}); }, "⑦ 列表");
        ins = {1, 7}; in_show("in(0, {-4,-6})", ins, [&]{ ins.in(0, std::initializer_list<Tracer>{Tracer{-4}, Tracer{-6}}); }, "⑧ 位置+列表");

        std::vector<Tracer> rng = {6, 8};
        ins = {1, 7}; in_show("in(0, rng.begin(), rng.end())", ins, [&]{ ins.in(0, rng.begin(), rng.end()); }, "⑨ 区间");

        note("以下是 ②-⑨ 的变体 (左值/右值/count/区间/size), 只显示结果, 不再计数");
        ins = {1, 7}; ins.in(Tracer{10});                               show("变体 in(右值)", ins, "③ 同类");
        ins = {1, 7}; ins.in(0, Tracer{12});                            show("变体 in(0, 右值)", ins, "⑤ 同类");
        ins = {1, 7}; ins.in(0, 2, ins[0]);                             show("变体 in(0, 2, ins[0])", ins, "⑥ count 自引用");
        ins = {1, 7}; ins.in(cast_<i64>(ins.size()), Tracer{20});       show("变体 in(size, 20)", ins, "⑤ pos==size 尾插");

        Tracer raw[2] = {8, 10};
        ins = {1, 7}; ins.in(0, raw, raw + 2);                          show("变体 in(0, raw, raw+2)", ins, "⑨ 指针区间");
        const Tracer *rng_end = rng.data() + rng.size();
        ins = {1, 7}; ins.in(0, rng.begin(), rng_end);                  show("变体 in(0, 不同迭代器类型)", ins, "⑨ It1 != It2");
        const std::vector<Tracer> &const_rng = rng;
        ins = {1, 7}; ins.in(0, const_rng.begin(), const_rng.end());    show("变体 in(0, const 迭代器)", ins, "⑨ const T*");
    }


    sub("1.5  删除 out() —— 3 个重载");

    {
        my_vector<Tracer> v = {1, 2, 3, 4, 5};
        in_show("out()", v, [&]{ v.out(); }, "删末尾");
        in_show("out(0)", v, [&]{ v.out(0); }, "删指定位置");
        in_show("out(0, 1)", v, [&]{ v.out(0, 1); }, "删闭区间");
    }


    sub("1.6  下标 / 迭代器 / STL 算法");

    {
        my_vector<i32> nums_idx = {7, 77, 777};
        out_pair(L"nums_idx[1]", std::to_wstring(nums_idx[1]));
        nums_idx[1] = 7777777;                                   show("nums_idx[1] = 7777777", nums_idx);

        const my_vector<i32> &const_idx = nums_idx;
        out_pair(L"const 对象 [] 返回 const 引用",
            std::to_wstring(std::is_const_v<std::remove_reference_t<decltype(const_idx[0])>>));

        my_vector<i32> alg = {7, 3, 8, 1, 9, 2};                 show("alg = {7,3,8,1,9,2}", alg);

        std::sort(alg.begin(), alg.end());                       show("std::sort", alg);
        out_pair(L"max_element(...) - begin",
            std::to_wstring(cast_<ui64>(std::max_element(alg.begin(), alg.end()) - alg.begin())));
        out_pair(L"std::accumulate", std::to_wstring(std::accumulate(alg.begin(), alg.end(), 0)));
        out_pair(L"std::find(..., 8) 下标",
            std::to_wstring(cast_<ui64>(std::find(alg.begin(), alg.end(), 8) - alg.begin())));
        std::reverse(alg.begin(), alg.end());                    show("std::reverse", alg);
        out_pair(L"end() - begin() == size()",
            std::to_wstring(alg.end() - alg.begin() == cast_<i64>(alg.size())));
        out_pair(L"count_if(偶数个数)",
            std::to_wstring(std::count_if(alg.begin(), alg.end(), [](i32 k){ return k % 2 == 0; })));
        std::sort(alg.begin(), alg.end(), std::greater<i32>());  show("sort(greater)", alg);

        const my_vector<i32> &const_alg = alg;
        out_pair(L"const 迭代器 accumulate", std::to_wstring(std::accumulate(const_alg.begin(), const_alg.end(), 0)));
        out_pair(L"range-for 求和", std::to_wstring([&]{ i32 sum = 0; for (i32 k : alg) { sum += k; } return sum; }()));
    }

    note("以上是读算法/下标, 不产生元素拷贝; 下面用 Tracer 看 sort / reverse 的真实移动次数");
    {
        my_vector<Tracer> alg_t = {7, 3, 8, 1, 9, 2};
        in_show("std::sort (Tracer)", alg_t, [&]{ std::sort(alg_t.begin(), alg_t.end()); }, "交换走移动");
        in_show("std::reverse (Tracer)", alg_t, [&]{ std::reverse(alg_t.begin(), alg_t.end()); });
    }


    sub("1.7  赋值 / swap / 比较 / 输出");

    {
        my_vector<Tracer> assign_src = {1, 2}, assign_dst = {7, 7, 7};
        out_pair(L"size(assign_src) / size(assign_dst)", std::to_wstring(assign_src.size()) + L" / " + std::to_wstring(assign_dst.size()));
        in_show("assign_dst = assign_src (拷贝赋值)", assign_dst, [&]{ assign_dst = assign_src; });
        in_show("assign_dst = {9,9,9}", assign_dst, [&]{ assign_dst = {Tracer{9}, Tracer{9}, Tracer{9}}; });
    }
    {
        my_vector<Tracer> cmp_a = {1, 2, 3}, cmp_b = {1, 2, 7}, cmp_same = {1, 2, 3};
        note("比较/输出是读操作, 不产生拷贝, 只用 out_pair 显示结果");
        out_cols(L"cmp_a == cmp_same", std::to_wstring(cmp_a == cmp_same),
            L"cmp_a != cmp_b", std::to_wstring(cmp_a != cmp_b));
        out_cols(L"cmp_a < cmp_b", std::to_wstring(cmp_a < cmp_b),
            L"cmp_b > cmp_a", std::to_wstring(cmp_b > cmp_a));
        out_pair(L"cmp_a <=> cmp_b", ord_text(cmp_a <=> cmp_b));
        out_pair(L"cmp_a <=> cmp_same", ord_text(cmp_a <=> cmp_same));
        in_show("swap(cmp_a,cmp_b) 后 cmp_a", cmp_a, [&]{ swap(cmp_a, cmp_b); });
        in_show("std::swap 换回后 cmp_a", cmp_a, [&]{ std::swap(cmp_a, cmp_b); });
        {
            std::ostringstream o; o << cmp_a;
            out_pair(L"operator<<", to_wide(o.str()));
        }
    }
}

}   // namespace _show_

}   // namespace _safe_array_
