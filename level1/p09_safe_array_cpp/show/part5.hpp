#pragma once

#include "../../common/type.hpp"
#include "../my/my_vector.hpp"
#include "../my/my_any.hpp"
#include "common.hpp"
#include "ui.hpp"

#include <algorithm>
#include <string>
#include <utility>


namespace _safe_array_
{

namespace _show_
{

inline void part5()
{
    // ============ 第五章 冷门 ============
    title("第五章  冷门 —— 很少用但合法的用法");


    sub("5.1  扩容次数 / 空容器细节");

    {
        my_vector<i32> grow_nums;
        ui64 prev_cap = 0, allocs = 0;
        std::wstring cap_seq;
        for (i32 k = 0; k < 777; ++k)
        {
            if (grow_nums.capacity() != prev_cap)
            {
                prev_cap = grow_nums.capacity();
                ++allocs;
                if (!cap_seq.empty()) { cap_seq += L" -> "; }
                cap_seq += std::to_wstring(prev_cap);
            }
            grow_nums.in(k);
        }
        out_pair(L"push 777 次分配次数", std::to_wstring(allocs) + L" 次");
        out_pair(L"容量序列", cap_seq);
    }

    {
        my_vector<Tracer> shrink_room = {7, 77, 777};
        in_show("reserve(2) 当 n=3", shrink_room, [&]{ shrink_room.reserve(2); }, "缩到 n, 不缩到 size");
        in_show("reserve(0) 当 n=3", shrink_room, [&]{ shrink_room.reserve(0); }, "仍是 n");
        in_show("resize(0)", shrink_room, [&]{ shrink_room.resize(0); }, "n=0 且 cap=0");
        in_show("空上 clear()", shrink_room, [&]{ shrink_room.clear(); }, "安全");
        my_vector<Tracer> clear_me = {7, 77, 777};
        in_show("clear() 非空容器", clear_me, [&]{ clear_me.clear(); }, "n=0 cap=0");
    }

    {
        my_vector<i32> no_alg;
        std::sort(no_alg.begin(), no_alg.end());
        out_pair(L"空容器 begin()==end()", std::to_wstring(no_alg.begin() == no_alg.end()));
        out_pair(L"空容器 begin()==nullptr", std::to_wstring(no_alg.begin() == nullptr));
        out_pair(L"空容器 std::sort", L"不崩");
    }


    sub("5.2  自赋值 / 自移动 / 自交换");

    {
        my_vector<Tracer> self = {7, 77, 777};
        my_vector<Tracer> *self_ptr = &self;
        in_show("self = *&self (拷贝自赋值)", self, [&]{ self = *self_ptr; }, "安全");
        in_show("self = move(*&self)", self, [&]{ self = std::move(*self_ptr); }, "安全");
        in_show("swap(self, self)", self, [&]{ swap(self, *self_ptr); }, "安全");
    }

    {
        my_any chain_a = 77;
        my_any *any_self_ptr = &chain_a;
        chain_a = *any_self_ptr;                        out_pair(L"any 拷贝自赋值", any_text(chain_a));
        chain_a = std::move(*any_self_ptr);             out_pair(L"any 移动自赋值", any_text(chain_a));
    }


    sub("5.3  自引用插入 —— 元素 / 区间, 扩容 / 不扩容 (结果 + 次数)");

    note("自插入 = 源区间落在自己内部; 难点是搬迁会覆盖源, 有交集要先存住源(keep)");
    note("分四路: 扩容无交集直接写; 扩容有交集先 keep 再写; 不扩容有交集 keep; 无交集直接搬迁+写回");
    note("约定: 外部源偶数, 自身元素奇数 1/3/5/7; 同组共用一个初始且只展示一次");

    // ---- 不扩容组: 初始 {1,3,5,7}, reserve(77), 初始只展示一次 ----
    {
        my_vector<Tracer> self = {1, 3, 5, 7};
        self.reserve(77);
        show("初始(本组共用)", self);

        my_vector<Tracer> elem_self = {1, 3, 5, 7}; elem_self.reserve(77);
        in_show("in(0, self[1])  插3", elem_self, [&]{ elem_self.in(0, elem_self[1]); }, "元素自插");
        note("keep=val 拷贝构造1, 搬迁+回写=移动5; 结果 {3,1,3,5,7}");
        std::sort(elem_self.begin(), elem_self.end());     show("after std::sort", elem_self);
        auto found = std::lower_bound(elem_self.begin(), elem_self.end(), Tracer{3});
        out_pair(L"lower_bound(3) 下标",
            found != elem_self.end() ? std::to_wstring(found - elem_self.begin()) : L"未找到");

        my_vector<Tracer> elem_move = {1, 3, 5, 7}; elem_move.reserve(77);
        in_show("in(1, move(self[0]))", elem_move, [&]{ elem_move.in(1, std::move(elem_move[0])); }, "源被move空(-1)");

        my_vector<Tracer> elem_count = {1, 3, 5, 7}; elem_count.reserve(77);
        in_show("in(0, 2, self[2])  插两个5", elem_count, [&]{ elem_count.in(0, 2, elem_count[2]); }, "val按值传入");

        my_vector<Tracer> wipe = {1, 3, 5, 7};
        wipe.out(0, cast_<i64>(wipe.size()) - 1);          show("out(0, size-1)", wipe, "一次删空");

        my_vector<Tracer> range_overlap = {1, 3, 5, 7}; range_overlap.reserve(77);
        in_show("in(1, self[1..3))  插{3,5}", range_overlap,
            [&]{ range_overlap.in(1, range_overlap.begin() + 1, range_overlap.begin() + 3); }, "源落覆盖区, 计数");
        note("交集: 无 keep; 拷贝2(交集从右移后 i+place 取), 移动=搬迁3; 构造/析构 0");

        my_vector<Tracer> range_overlap_v = {1, 3, 5, 7}; range_overlap_v.reserve(77);
        range_overlap_v.in(2, range_overlap_v.begin() + 1, range_overlap_v.begin() + 3);
        show("变体 in(2, self[1..3))", range_overlap_v, "交集同类: 源落尾部前, 不计数");

        my_vector<Tracer> range_disjoint = {1, 3, 5, 7}; range_disjoint.reserve(77);
        in_show("in(3, self[1..3))  插{3,5}", range_disjoint,
            [&]{ range_disjoint.in(3, range_disjoint.begin() + 1, range_disjoint.begin() + 3); }, "源全在pos前, 计数");
        note("无交集(源全在 pos 前): 无 keep, 构造/析构 0, 拷贝=写回, 移动=搬迁");
        note("与上一行结果相同(插的正是源值), 但少 2 次搬迁移动, 次数不同");

        // ---- 扩容组: 初始 {1,3,5,7}, cap=4, 初始只展示一次 ----
        my_vector<Tracer> growing = {1, 3, 5, 7};
        show("初始(本组共用, cap=4)", growing);
        in_show("in(1, self[1..3)) 扩容", growing,
            [&]{ growing.in(1, growing.begin() + 1, growing.begin() + 3); }, "扩容路");
        note("扩容有交集: new_in 新块构造8/旧块析构4, 源拷贝2, 旧元素搬移4; 合计 构造8/析构4/拷贝2/移动4");
    }


    sub("5.4  冷门比较 / 指针版 cast / 编译期约束");

    {
        struct Point { i32 x, y; };
        my_vector<Point> same_points;
        same_points.in(Point{1, 2}); same_points.in(Point{3, 7});
        my_vector<Point> same_points2;
        same_points2.in(Point{1, 2}); same_points2.in(Point{3, 7});
        out_pair(L"vector<Point> == (memcmp)", std::to_wstring(same_points == same_points2));
        out_pair(L"vector<Point> <=>", ord_text(same_points <=> same_points2) + L" (无 <=> 则 unordered)");

        my_any point_a = Point{1, 2}, point_b = Point{1, 2};
        out_pair(L"any<Point> == (memcmp)", std::to_wstring(point_a == point_b));
        out_pair(L"any<Point> <=>", ord_text(point_a <=> point_b));

        my_any *null_any = nullptr;
        out_pair(L"cast<int>(nullptr)", cast<i32>(null_any) ? L"非空" : L"nullptr");
        my_any any_i = 77;
        out_pair(L"cast<double>(&int any)", cast<f64>(&any_i) ? L"非空" : L"nullptr");
        my_any empty_any;
        out_pair(L"cast<int>(&空 any)", cast<i32>(&empty_any) ? L"非空" : L"nullptr");

        note("编译期挡住: my_any 套 my_any / initializer_list 构造 / vector<bool> 代理迭代器");
        note("my_vector 要求 T 可默认构造且可赋值, 空位值初始化为 T{}; my_any 要求可拷贝才能 clone");
        note("函数/成员指针可存进 any, 调用要 cast 回原签名");
        note("区间 in(pos,begin,end) 要求两个迭代器指向同一块内存, 跨分配是 UB");
    }
}

}   // namespace _show_

}   // namespace _safe_array_
