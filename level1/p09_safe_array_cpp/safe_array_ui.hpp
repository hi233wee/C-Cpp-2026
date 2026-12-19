#pragma once

#include "../common/console.hpp"
#include "safe_array.hpp"

#include <algorithm>
#include <compare>
#include <cstddef>
#include <cstdio>
#include <functional>
#include <iostream>
#include <numeric>
#include <sstream>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include <windows.h>


// 这里展示使用

namespace safe_array
{

namespace ui
{

// 颜色规范: 标题 / 小节 / 代码 / 结果 / 异常 / 注释
inline constexpr ui16 C_TITLE = 14;
inline constexpr ui16 C_SUB   = 11;
inline constexpr ui16 C_CODE  = 7;
inline constexpr ui16 C_VAL   = 10;
inline constexpr ui16 C_ERR   = 12;
inline constexpr ui16 C_NOTE  = 8;

// 演示用的冷门使用
inline i32 demo_add(i32 a, i32 b) { return a + b; }
inline i32 demo_twice(i32 x) { return x << 1; }

struct DemoCalc
{
	i32 base = 10;
	i32 add(i32 x) const { return base + x; }
};
using Fn2 = i32 (*)(i32, i32);
using Fn1 = i32 (*)(i32);
using CalcMemFn = i32 (DemoCalc::*)(i32) const;
using CalcMemData = i32 DemoCalc::*;


// 右侧填充空格
inline std::wstring pad(std::wstring s, i32 w)
{
	const i32 d = w - con::disp_width(s);
	if (d > 0) { s.append(static_cast<size_t>(d), L' '); }
	return s;
}


// 左右填充空格, 字符串居中
inline std::wstring center(const std::wstring& s, i32 w)
{
	const i32 d = w - con::disp_width(s);
	if (d <= 0) { return s; }
	return std::wstring(static_cast<size_t>(d / 2), L' ') + s
		+ std::wstring(static_cast<size_t>(d - d / 2), L' ');
}


// 转宽字符串
inline std::wstring to_wide(const std::string& u)
{
	if (u.empty()) { return {}; }

	const int n = MultiByteToWideChar(CP_UTF8, 0, u.c_str(), static_cast<int>(u.size()), nullptr, 0);
	std::wstring s(static_cast<size_t>(n), L'\0');
	MultiByteToWideChar(CP_UTF8, 0, u.c_str(), static_cast<int>(u.size()), s.data(), n);

	return s;
}


// 设置字色
inline void put_attr(ui16 attr) { SetConsoleTextAttribute(con::H_out, attr); }


// 在当前光标写一段文字, 不换行
inline void write(const std::wstring& s)
{
	if (s.empty()) { return; }

	DWORD n = 0;
	if (WriteConsoleW(con::H_out, s.data(), static_cast<DWORD>(s.size()), &n, nullptr)) { return; }
	// 非控制台 (重定向到文件/管道) 时退化为 UTF-8 输出

	const int len = WideCharToMultiByte(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), nullptr, 0, nullptr, nullptr);
	if (len <= 0) { return; }

	std::string u(static_cast<size_t>(len), '\0');
	WideCharToMultiByte(CP_UTF8, 0, s.data(), static_cast<int>(s.size()), u.data(), len, nullptr, nullptr);

	std::fwrite(u.data(), 1, u.size(), stdout);
}


// 换行 + 默认字色
inline void endl()
{
	write(L"\r\n");
	put_attr(C_CODE);
}


// 宽字符输出
inline void out(i32 x, ui16 attr, const std::wstring& s)
{
	if (x > 0) { put_attr(C_CODE); write(std::wstring(static_cast<size_t>(x), L' ')); }
	put_attr(attr); write(s);
	endl();
}
inline void out(const std::wstring& s) { out(0, C_CODE, s); }


// 左列代码 (白) + 右列结果 (绿), 统一 34 列
inline void out_pair(const std::wstring& code, const std::wstring& val, i32 w = 34)
{
	put_attr(C_CODE); write(L"  " + pad(code, w) + L"  ");
	put_attr(C_VAL);  write(val);
	endl();
}


// 两列并排, 每列表达式 18 列
inline void out_cols(const std::wstring& l1, const std::wstring& v1,
	const std::wstring& l2, const std::wstring& v2)
{
	out(2, C_CODE, pad(l1, 18) + v1 + L"  " + pad(l2, 18) + v2);
}


// 标题框字符行
inline std::wstring frame(const std::wstring& s)
{
	return L"║" + center(s, 58) + L"║";
}


// 框宽 60 列, 标题居中 (C_TITLE)
inline void title(const char* s)
{
	out(L"");
	out(0, C_TITLE, L"╔" + std::wstring(58, L'═') + L"╗");
	out(0, C_TITLE, frame(to_wide(s)));
	out(0, C_TITLE, L"╚" + std::wstring(58, L'═') + L"╝");
}


// 小节
inline void sub(const char* s)
{
	out(L"");
	out(2, C_SUB, L"  ── " + to_wide(s) + L" ──");
}


// 注释
inline void note(const char* s) { out(2, C_NOTE, L"  " + to_wide(s)); }


// 打印 my_vector ( 要求 T 能 << 输出 )
template<class T>
inline void show(const char* sig, const my_vector<T>& v, const char* note_s = "")
{
	std::ostringstream o;
	o << v;
	std::wstring s = L"  " + pad(to_wide(sig), 34) + L"  " + to_wide(o.str())
		+ L";   n = " + std::to_wstring(v.size()) + L"; cap = " + std::to_wstring(v.capacity());
	if (note_s && *note_s) { s += L"   " + to_wide(note_s); }
	out(0, C_VAL, s);
}


// 提取错误文本
inline std::wstring err_text(const my_error& e)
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


// 捕获异常, 打印一行 (演示"非正常使用")
template<class F>
inline void err_case(const std::wstring& code, F f, i32 w = 34)
{
	try { f(); out_pair(code, L"(居然没抛异常!)", w); }
	catch (const my_error& e) { out_pair(code, L"异常: " + err_text(e), w); }
}


// 输出 my_any, 返回文本
inline std::wstring any_text(const my_any& a)
{
	if (!a.has_value()) { return L"(空)"; }
	std::ostringstream o;
	o << a;
	return to_wide(o.str());
}


// 超燃 type 表
inline std::wstring type_text(const my_any& a)
{
	if (a.type() == typeid(i8))          	{ return L"char/i8"; }
	if (a.type() == typeid(ui8))         	{ return L"uchar/ui8"; }
	if (a.type() == typeid(i16))         	{ return L"short/i16"; }
	if (a.type() == typeid(ui16))        	{ return L"ushort/ui16"; }
	if (a.type() == typeid(i32))         	{ return L"int/i32"; }
	if (a.type() == typeid(i32*))        	{ return L"int*"; }
	if (a.type() == typeid(ui32))        	{ return L"uint/ui32"; }
	if (a.type() == typeid(i64))         	{ return L"long long/i64"; }
	if (a.type() == typeid(ui64))        	{ return L"ull/ui64"; }
	if (a.type() == typeid(f32))         	{ return L"float/f32"; }
	if (a.type() == typeid(f64))         	{ return L"double/f64"; }
	if (a.type() == typeid(f80))         	{ return L"long double/f80"; }
	if (a.type() == typeid(bool))        	{ return L"bool"; }
	if (a.type() == typeid(std::string)) 	{ return L"string"; }
	if (a.type() == typeid(const char*)) 	{ return L"const char*"; }
	if (a.type() == typeid(std::nullptr_t)) { return L"nullptr_t"; }
	if (a.type() == typeid(Fn2))         	{ return L"函数指针 i32(*)(i32,i32)"; }
	if (a.type() == typeid(Fn1))         	{ return L"函数指针 i32(*)(i32)"; }
	if (a.type() == typeid(CalcMemFn))   	{ return L"成员函数指针"; }
	if (a.type() == typeid(CalcMemData)) 	{ return L"成员数据指针"; }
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


// 演示
inline i32 run()
{
	con::init_cp(); // UTF-8, 保证中文不乱码
	con::set_console_font();
	con::clear_screen();

	setvbuf(stdout, nullptr, _IONBF, 0);   // 关缓冲: 实时输出, 崩了也能看到位置
	out(0, C_TITLE, L"╔" + std::wstring(58, L'═') + L"╗");
	out(0, C_TITLE, frame(L"自实现容器  my_vector<T>  /  my_any"));
	out(0, C_TITLE, frame(L"全 功 能 演 示  (正常 / 非正常 / 冷门)"));
	out(0, C_TITLE, L"╚" + std::wstring(58, L'═') + L"╝");


	// ============ 第一章 正常使用 my_vector ============
	title("第一章  正常使用  my_vector<T> —— 全部 API");


	sub("1.1  构造 / 拷贝 / 移动 / 赋值");

	my_vector<i32> empty_nums;							show("my_vector<int> empty_nums", empty_nums, "默认: 空, cap=0");
	my_vector<i32> nums = {1, 2, 3};					show("my_vector<i32> nums = {1,2,3}", nums);
	my_vector<i32> copy_nums = nums;					show("my_vector<i32> copy_nums = nums", copy_nums, "拷贝构造");
	copy_nums[0] = 99;									show("改 copy_nums[0] 后 nums", nums, "深拷贝, nums 不变");
														show("改 copy_nums[0] 后 copy_nums", copy_nums);
	my_vector<i32> moved_nums = std::move(copy_nums);	show("moved_nums = move(copy_nums)", moved_nums);
														show("被移走的 copy_nums", copy_nums, "n=0 cap=0");
	copy_nums = {7, 8};									show("copy_nums = {7,8}", copy_nums, "移走后可复用");
	my_vector<i32> assigned_nums;
	assigned_nums = nums;								show("assigned_nums = nums", assigned_nums, "拷贝赋值");
	my_vector<i32> move_assigned;
	move_assigned = std::move(assigned_nums);			show("move_assigned = move(assigned)", move_assigned);
														show("被移走的 assigned_nums", assigned_nums);
	my_vector<i32> empty_list{};						show("empty_list{}", empty_list, "空列表构造");


	sub("1.2  能装什么: 整数族 / 浮点族 / 字符与串 / bool / 自定义 / 嵌套");

	my_vector<i8> int8_nums = {1, 2, 3};
	my_vector<i16> int16_nums = {-1, 0, 1};
	my_vector<i64> int64_nums = {-1, 0, 1};
	my_vector<ui64> uint64_nums = {0, 1, 2};
	out_cols(L"my_vector<i8>", std::to_wstring(int8_nums.size()) + L" 首位=" + std::to_wstring(cast_<i32>(int8_nums[0])),
		L"my_vector<i16>", std::to_wstring(int16_nums.size()) + L" 首位=" + std::to_wstring(int16_nums[0]));
	out_cols(L"my_vector<i64>", std::to_wstring(int64_nums.size()) + L" 首位=" + std::to_wstring(int64_nums[0]),
		L"my_vector<ui64>", std::to_wstring(uint64_nums.size()) + L" 首位=" + std::to_wstring(uint64_nums[0]));

	my_vector<f32> float_nums = {1.5f, 2.5f};
	my_vector<f80> long_double_nums = {1.5L, 2.5L};
	out_cols(L"my_vector<f32>", std::to_wstring(float_nums.size()) + L" 首位=" + std::to_wstring(float_nums[0]),
		L"my_vector<f80>", std::to_wstring(long_double_nums.size()) + L" 首位=" + std::to_wstring(long_double_nums[0]));

	note("整数族 i8/i16/i32/i64/ui* 与浮点族 f32/f64/f80 用法相同, 上面只列代表");

	my_vector<char> chars = {'a', 'b', 'c'};				show("my_vector<char> chars", chars);
	my_vector<std::string> texts = {"hello", "world", "!"};	show("my_vector<string> texts", texts);
	my_vector<bool> flags = {true, false, true};      		show("my_vector<bool> flags", flags, "std::vector<bool> 的代理迭代器被挡");

	struct Point { i32 x, y; };
	my_vector<Point> points;
	points.in(Point{1, 2});	points.in(Point{3, 4});
	out_pair(L"my_vector<Point>", L"size=" + std::to_wstring(points.size())
		+ L"  first=(" + std::to_wstring(points[0].x) + L"," + std::to_wstring(points[0].y) + L")");

	my_vector<my_vector<i32>> nest;
	nest.in(my_vector<i32>{1, 2}); nest.in(my_vector<i32>{3});
	out_pair(L"vector<vector<int>>", L"size=" + std::to_wstring(nest.size())
		+ L"  [0].size=" + std::to_wstring(nest[0].size())
		+ L"  [1][0]=" + std::to_wstring(nest[1][0]));


	sub("1.3  容量: size / capacity / empty / reserve / resize");

	my_vector<i32> room = {1, 2, 3};               show("room = {1,2,3}", room);
	out_pair(L"size() / capacity() / empty()",
		std::to_wstring(room.size()) + L" / " + std::to_wstring(room.capacity())
		+ L" / " + std::to_wstring(static_cast<i32>(room.empty())));

	room.reserve(8);			show("reserve(8)", room, "只扩容量不填值");
	room.resize(5);				show("resize(5)", room, "新增位置填 T{} = 0");
	room.resize(7, 9);			show("resize(7, 9)", room, "新增位置填 9");
	room.resize(2);				show("resize(2)", room, "截短");
	room.reserve(5);			show("reserve(5) 大于 cap", room, "只扩容量");
	room = {1, 2, 3};			show("clear 后 room = {1,2,3}", room);


	sub("1.4  插入 in() —— 全部 9 个重载");

	my_vector<i32> ins = {2, 3};                   		show("ins = {2,3}", ins);
	ins.in();                                      		show("in()", ins, "追加 T{}");

	i32 left_value = 8;
	ins = {2, 3}; ins.in(left_value);               				show("in(left_value)", ins, "左值: 拷贝");
	ins = {2, 3}; ins.in(9);                        				show("in(9)", ins, "右值");
	ins = {2, 3}; ins.in(std::initializer_list<i32>{10, 11});		show("in({10,11})", ins, "列表走区间重载");
	ins = {2, 3}; ins.in(0, left_value);            				show("in(0, left_value)", ins);
	ins = {2, 3}; ins.in(0, 99);                    				show("in(0, 99)", ins);
	ins = {2, 3}; ins.in(0, 2, 100);                				show("in(0, 2, 100)", ins, "count 重载");
	ins = {2, 3}; ins.in(0, std::initializer_list<i32>{-1, -2});	show("in(0, {-1,-2})", ins);

	i32 raw[2] = {7, 7};
	ins = {2, 3}; ins.in(0, raw, raw + 2);          	show("in(0, raw, raw+2)", ins, "数组指针区间");

	std::vector<i32> src = {5, 6};
	ins = {2, 3}; ins.in(0, src.begin(), src.end()); 	show("in(0, src.begin(), src.end())", ins, "随机访问迭代器");

	const i32* src_end = src.data() + src.size();
	ins = {2, 3}; ins.in(0, src.begin(), src_end);  	show("in(0, 不同迭代器类型)", ins, "It1 != It2 也允许");

	const std::vector<i32>& const_src = src;
	ins = {2, 3}; ins.in(0, const_src.begin(), const_src.end());	show("in(0, const 迭代器)", ins, "const T* 也能读");
	ins = {2, 3}; ins.in(0, 2, ins[0]);             				show("in(0, 2, ins[0])", ins, "count 版 val 按值传入");
	ins = {2, 3}; ins.in(cast_<i64>(ins.size()), 42); 				show("in(size, 42)", ins, "pos==size 就是尾插");


	sub("1.5  删除 out() —— 3 个重载");

	my_vector<i32> del = {1, 2, 3, 4, 5};          	show("del = {1,2,3,4,5}", del);
	del.out();                                     	show("out()", del, "删末尾");
	del.out(0);                                    	show("out(0)", del, "删指定位置");
	del.out(0, 1);                                 	show("out(0, 1)", del, "删闭区间");


	sub("1.6  下标 / 迭代器 / STL 算法");

	my_vector<i32> nums_idx = {10, 20, 30};
	out_pair(L"nums_idx[1]", std::to_wstring(nums_idx[1]));
	nums_idx[1] = 99;                              	show("nums_idx[1] = 99", nums_idx);

	const my_vector<i32>& const_idx = nums_idx;
	out_pair(L"const 对象 [] 返回 const 引用",
		std::to_wstring(static_cast<i32>(std::is_const_v<std::remove_reference_t<decltype(const_idx[0])>>)));

	my_vector<i32> alg = {5, 3, 8, 1, 9, 2};       	show("alg = {5,3,8,1,9,2}", alg);
	
	std::sort(alg.begin(), alg.end());             	show("std::sort", alg);
	out_pair(L"max_element(...) - begin",
		std::to_wstring(cast_<ui64>(std::max_element(alg.begin(), alg.end()) - alg.begin())));
	out_pair(L"std::accumulate", std::to_wstring(std::accumulate(alg.begin(), alg.end(), 0)));
	out_pair(L"std::find(..., 8) 下标",
		std::to_wstring(cast_<ui64>(std::find(alg.begin(), alg.end(), 8) - alg.begin())));
	std::reverse(alg.begin(), alg.end());          	show("std::reverse", alg);
	out_pair(L"end() - begin() == size()",
		std::to_wstring(static_cast<i32>(alg.end() - alg.begin() == cast_<i64>(alg.size()))));
	out_pair(L"count_if(偶数个数)",
		std::to_wstring(std::count_if(alg.begin(), alg.end(), [](i32 k){ return k % 2 == 0; })));
	std::sort(alg.begin(), alg.end(), std::greater<i32>()); show("sort(greater)", alg);

	const my_vector<i32>& const_alg = alg;
	out_pair(L"const 迭代器 accumulate", std::to_wstring(std::accumulate(const_alg.begin(), const_alg.end(), 0)));
	out_pair(L"range-for 求和", std::to_wstring([&]{ i32 sum = 0; for (i32 k : alg) { sum += k; } return sum; }()));


	sub("1.7  赋值 / swap / 比较 / 输出");

	my_vector<i32> cmp_a = {1, 2}, cmp_b = {9, 9, 9};
	out_cols(L"cmp_a", std::to_wstring(cmp_a.size()), L"cmp_b", std::to_wstring(cmp_b.size()));

	cmp_b = cmp_a;                                 	show("cmp_b = cmp_a", cmp_b, "拷贝赋值");
	cmp_b = my_vector<i32>{9, 9, 9};               	show("cmp_b = my_vector<i32>{9,9,9}", cmp_b);

	my_vector<i32> cmp_c = {1, 2, 3}, cmp_d = {1, 2, 4}, cmp_e = {1, 2, 3};
	out_cols(L"cmp_c == cmp_e", std::to_wstring(static_cast<i32>(cmp_c == cmp_e)),
		L"cmp_c != cmp_d", std::to_wstring(static_cast<i32>(cmp_c != cmp_d)));
	out_cols(L"cmp_c < cmp_d", std::to_wstring(static_cast<i32>(cmp_c < cmp_d)),
		L"cmp_d > cmp_c", std::to_wstring(static_cast<i32>(cmp_d > cmp_c)));
	out_pair(L"cmp_c <=> cmp_d", ord_text(cmp_c <=> cmp_d));
	out_pair(L"cmp_c <=> cmp_e", ord_text(cmp_c <=> cmp_e));

	swap(cmp_c, cmp_d);                            	show("swap(cmp_c, cmp_d) 后 cmp_c", cmp_c);
	std::swap(cmp_c, cmp_d);                       	show("std::swap 换回后 cmp_c", cmp_c);
	{
		std::ostringstream o; o << cmp_c;
		out_pair(L"operator<<", to_wide(o.str()));
	}


	// ============ 第二章 正常使用 my_any ============
	title("第二章  正常使用  my_any —— 全部 API");


	sub("2.1  构造 / 赋值 / 清空 / has_value");

	my_any empty_any;						out_pair(L"my_any empty_any", L"has_value=" + std::to_wstring(empty_any.has_value()));
	my_any any_i = 42;						out_pair(L"my_any any_i = 42", L"[" + type_text(any_i) + L"] = " + any_text(any_i));
	my_any any_s = std::string("hello");	out_pair(L"my_any any_s = string", L"[" + type_text(any_s) + L"] = " + any_text(any_s));
	my_any any_d = 3.14;					out_pair(L"my_any any_d = 3.14", any_text(any_d));
	my_any any_b = true;					out_pair(L"my_any any_b = true", any_text(any_b));
	my_any any_copy = any_i;				out_pair(L"any_copy = any_i", any_text(any_copy));
	my_any any_move = std::move(any_copy);	out_pair(L"any_move = move(any_copy)", any_text(any_move));
											out_pair(L"被移走的 any_copy", L"has_value=" + std::to_wstring(any_copy.has_value()));
	any_copy = 7;							out_pair(L"any_copy = 7 复用", any_text(any_copy));
	my_any chain_a, chain_b;
	chain_b = chain_a = 123;				out_pair(L"chain_b = chain_a = 123", any_text(chain_a) + L" / " + any_text(chain_b));
	any_move.clear();						out_pair(L"clear()", L"has_value=" + std::to_wstring(any_move.has_value()));


	sub("2.2  emplace<T>() / make_my_any<T>() —— 原地多参构造");

	struct Triple { i32 a, b, c; Triple(i32 x, i32 y, i32 z) : a(x), b(y), c(z) {} };
	my_any triple_box;
	Triple& triple_ref = triple_box.emplace<Triple>(1, 2, 3);
	auto triple_text = [](const my_any& a)
	{
		const Triple& t = cast<Triple>(a);
		return L"(" + std::to_wstring(t.a) + L", " + std::to_wstring(t.b) + L", " + std::to_wstring(t.c) + L")";
	};
	out_pair(L"emplace<Triple>(1,2,3)", triple_text(triple_box));
	triple_ref.a = 40;                             	out_pair(L"改引用后(引用有效)", triple_text(triple_box));
	my_any made = make_my_any<Triple>(4, 5, 6);    	out_pair(L"make_my_any<Triple>(4,5,6)", triple_text(made));


	sub("2.2b  emplace 覆盖旧值 —— 旧对象正确析构 / clear 清空");

	static i32 ctor_count = 0, dtor_count = 0;	// 局部类不能有 static 数据成员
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


	sub("2.3  type() / cast<> 4 重载 / 隐式转换");
	
											out_pair(L"type() 判定 int", type_text(any_i));
											out_pair(L"type() 判定 string", type_text(any_s));
											out_pair(L"cast<int>(any_i)", std::to_wstring(cast<i32>(any_i)));
	cast<i32>(any_i) = 99;                  out_pair(L"cast<int>(any_i) = 99", std::to_wstring(cast<i32>(any_i)));
	const my_any& const_any = any_i;		out_pair(L"cast<int>(const any)", std::to_wstring(cast<i32>(const_any)));
	my_any* p_any = &any_i;					out_pair(L"cast<int>(指针)", std::to_wstring(*cast<i32>(p_any)));
	*cast<i32>(p_any) = 100;                out_pair(L"*cast<int>(指针) = 100", std::to_wstring(cast<i32>(any_i)));
	const my_any* pc_any = &any_i;			out_pair(L"cast<int>(const 指针)", std::to_wstring(*cast<i32>(pc_any)));
	i32 implicit_i = any_i;                 out_pair(L"int i = any (隐式转换)", std::to_wstring(implicit_i));
	std::string implicit_s = any_s;         out_pair(L"string s = any (隐式转换)", to_wide(implicit_s));


	sub("2.4  判等 / 比较 / 输出 / swap");

	my_any n0 = 0, n1 = 1, n1b = 1, n2 = 2;
	out_cols(L"n1 == n1b", std::to_wstring(static_cast<i32>(n1 == n1b)),
		L"n1 != n2", std::to_wstring(static_cast<i32>(n1 != n2)));
	out_cols(L"n1 < n2", ord_text(n1 <=> n2) == L"less" ? L"1" : L"0",
		L"n1 <=> n1b", ord_text(n1 <=> n1b));
	out_pair(L"any_s <=> any_s2 (string)", ord_text(any_s <=> my_any(std::string("world"))));
	out_pair(L"operator<< string", any_text(any_s));
	out_pair(L"operator<< 空对象", L"[" + any_text(empty_any) + L"]");

	my_any sw_a = 1, sw_b = std::string("文本");
	swap(sw_a, sw_b);
	out_pair(L"swap 后 sw_a", any_text(sw_a) + L"  type=" + type_text(sw_a));
	out_pair(L"swap 后 sw_b", any_text(sw_b) + L"  type=" + type_text(sw_b));
	std::swap(sw_a, sw_b);
	out_pair(L"std::swap 换回后 sw_a", any_text(sw_a));


	sub("2.5  存函数指针 / 成员指针 / lambda / std::function / 数组退化 / nullptr");

	my_any fn2_box = demo_add;				out_pair(L"any = 函数名 demo_add", L"type=" + type_text(fn2_box) + L" 调用=" + std::to_wstring(cast<Fn2>(fn2_box)(20, 22)));
	my_any fn1_box = &demo_twice;			out_pair(L"any = &demo_twice", L"调用=" + std::to_wstring(cast<Fn1>(fn1_box)(21)));
	my_any fn2_same = demo_add;
	out_cols(L"函数指针 any ==", std::to_wstring(static_cast<i32>(fn2_box == fn2_same)),
		L"函数指针 any <=>", ord_text(fn2_box <=> fn2_same));
	out_pair(L"函数指针 <<", any_text(fn2_box) + L"  (转 bool, 打印 1)");

	DemoCalc calc{10};
	my_any method_box = &DemoCalc::add;		out_pair(L"any = &DemoCalc::add", L"(calc.*cast)=" + std::to_wstring((calc.*cast<CalcMemFn>(method_box))(5)));
	my_any field_box = &DemoCalc::base;		out_pair(L"any = &DemoCalc::base", L"calc.*cast=" + std::to_wstring(calc.*cast<CalcMemData>(field_box)));
											out_pair(L"成员指针 <<", any_text(method_box) + L"  (同样转 bool)");

	auto scale = [factor = 3](i32 x) { return x * factor; };
	my_any lambda_box = scale;				out_pair(L"any = lambda(捕获)", L"type=闭包 调用=" + std::to_wstring(cast<decltype(scale)>(lambda_box)(7)));
	std::function<i32(i32)> callable = demo_twice;
	my_any stdfun_box = callable;			out_pair(L"any = std::function", L"type=" + type_text(stdfun_box) + L" 调用=" + std::to_wstring(cast<decltype(callable)>(stdfun_box)(8)));

	i32 raw_array[2] = {7, 8};
	my_any array_box = raw_array;			out_pair(L"any = 数组名", L"type=" + type_text(array_box) + L" 退化为指针, [1]=" + std::to_wstring(cast<i32*>(array_box)[1]));
	my_any cstr_box = "文字字面量";			out_pair(L"any = 字符串字面量", L"type=" + type_text(cstr_box) + L" 输出=" + any_text(cstr_box));
	my_any null_box = nullptr;				out_pair(L"any = nullptr", L"type=" + type_text(null_box) + L" has_value=" + std::to_wstring(null_box.has_value()) + L" (不是空 any)");
	
	note("存进去的类型会 decay: 数组/函数名变指针, const 与引用被去掉; lambda 类型只能用 decltype 取");


	// ============ 第三章 正常使用 组合 ============
	title("第三章  正常使用  组合使用 —— 威力在叠加");


	sub("3.1  my_vector<my_any> —— 一个容器装不同类型");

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


	sub("3.2  排序 my_vector<my_any> / my_any 装 my_vector");

	my_vector<my_any> sortable = { 5, 1, 3, 2, 4 };
	std::sort(sortable.begin(), sortable.end());
	{
		std::ostringstream o; o << sortable;
		out_pair(L"after std::sort", to_wide(o.str()));
	}

	my_any boxed_vec;
	boxed_vec.emplace<my_vector<i32>>(my_vector<i32>{1, 2, 3});
												show("cast<vector<int>>(boxed_vec)", cast<my_vector<i32>>(boxed_vec));
	cast<my_vector<i32>>(boxed_vec).in(4);		show("[].in(4) 后", cast<my_vector<i32>>(boxed_vec));


	sub("3.3  二维结构 / 压力测试");
	
	my_vector<my_vector<i32>> matrix;
	matrix.in(my_vector<i32>{1, 2}); matrix.in(my_vector<i32>{3, 4, 5});
	matrix[0].in(9); matrix[1].out(0);
	{
		std::ostringstream o; o << matrix;
		out_pair(L"matrix 内容", to_wide(o.str()));
	}

	my_vector<i32> many;
	for (i32 k = 0; k < 100000; ++k) { many.in(k); }
	out_pair(L"10 万个数", L"n=" + std::to_wstring(many.size()) + L"  cap=" + std::to_wstring(many.capacity()));
	out_pair(L"accumulate / is_sorted",
		std::to_wstring(std::accumulate(many.begin(), many.end(), 0LL)) + L" / "
		+ std::to_wstring(static_cast<i32>(std::is_sorted(many.begin(), many.end()))));


	// ============ 第四章 非正常使用 ============
	title("第四章  非正常使用 —— 非法输入 / 异常 / 静默");


	sub("4.1  容量接口非法参数");

	err_case(L"reserve(-1)", [&]{ room.reserve(-1); });
	err_case(L"resize(-1)",  [&]{ room.resize(-1); });


	sub("4.2  插入越界 / 空区间静默");

	err_case(L"in(size+1, 1)",		[&]{ ins.in(cast_<i64>(ins.size() + 1), 1); });
	err_case(L"in(-1, 1)",			[&]{ ins.in(-1, 1); });
	err_case(L"in(size+1, 左值)",	[&]{ i32 z = 1; ins.in(cast_<i64>(ins.size() + 1), z); });
	err_case(L"in(size+1, count)",	[&]{ ins.in(cast_<i64>(ins.size() + 1), 1, 1); });
	err_case(L"in(-1, {1})",		[&]{ ins.in(-1, std::initializer_list<i32>{1}); });
	err_case(L"in(size+1, 区间)",	[&]{ ins.in(cast_<i64>(ins.size() + 1), raw, raw + 1); });

	i32 before = static_cast<i32>(ins.size());
	ins = { 1, 2, 3 };
	ins.in(0, 0, 55);							show("in(0, 0, 55)", ins, "count=0 静默");
	ins.in(0, -3, 55);							show("in(0, -3, 55)", ins, "count<0 静默");
	ins.in(std::initializer_list<i32>{});		show("in(空列表)", ins, "静默");
	ins.in(0, std::initializer_list<i32>{});	show("in(0, 空列表)", ins, "静默");
	ins.in(0, raw, raw);						show("in(0, raw, raw)", ins, "空区间静默");
	ins.in(0, raw + 2, raw);					show("in(0, raw+2, raw)", ins, "反向区间静默");
	out_pair(L"以上静默操作前后 size", std::to_wstring(before) + L" -> " + std::to_wstring(ins.size()));
	ins.in(cast_<i64>(ins.size() + 1), raw, raw);
	out_pair(L"in(size+1, 空区间)", L"静默 (空区间先返回, 不检查 pos)");

	note("空区间 / count<=0 先返回, 非法 pos 也拦不住; 非空源才检查 pos");


	sub("4.3  删除 / 下标越界");

	my_vector<i32> bad_del = {1, 2, 3};
	err_case(L"out(size)",		[&]{ bad_del.out(3); });
	err_case(L"out(-1)",		[&]{ bad_del.out(-1); });
	err_case(L"out(-1, 0)",		[&]{ bad_del.out(-1, 0); });
	err_case(L"out(0, size)",	[&]{ bad_del.out(0, cast_<i64>(bad_del.size())); });
	err_case(L"nums_idx[size]",	[&]{ (void)nums_idx[3]; });
	err_case(L"nums_idx[-1]",	[&]{ (void)nums_idx[-1]; });
	err_case(L"空容器 [0]",		[&]{ (void)empty_nums[0]; });
	bad_del.out(); bad_del.out(); bad_del.out();
	err_case(L"空容器 out()",	[&]{ bad_del.out(); });
	err_case(L"空容器 out(0)",	[&]{ bad_del.out(0); });
	my_vector<i32> silent_del = {1, 2, 3};
	silent_del.out(2, 1);					show("out(2, 1)", silent_del, "right<left 静默");


	sub("4.4  my_any 取错类型 / 空对象");

	err_case(L"空对象 type()",			[&]{ (void)empty_any.type(); });
	err_case(L"cast<double>(any_i)",	[&]{ (void)cast<f64>(any_i); });
	err_case(L"cast<double>(const)",	[&]{ (void)cast<f64>(const_any); });
	err_case(L"cast<int>(空对象)",		[&]{ (void)cast<i32>(empty_any); });
	err_case(L"double d = any_i",		[&]{ f64 wrong = any_i; (void)wrong; });
	out_pair(L"异常后 any_i 还活着", any_text(any_i));

	struct NoOut { i32 v; };
	my_any no_out = NoOut{1};
	err_case(L"<< 无 << 的类型",		[&]{ std::ostringstream o; o << no_out; });
	err_case(L"<< lambda 闭包",			[&]{ std::ostringstream o; o << lambda_box; });
	out_pair(L"nullptr_t <<", any_text(null_box) + L"  (未抛异常, 输出 nullptr)");


	sub("4.5  异常类分层: 派生类捕获 / 基类捕获");

	try { bad_del.out(0); }
	catch (const my_out_of_range& e)	{ out_pair(L"catch(my_out_of_range)", L"命中: " + err_text(e)); }
	try { (void)cast<f64>(any_i); }
	catch (const my_bad_cast& e)		{ out_pair(L"catch(my_bad_cast)", L"命中: " + err_text(e)); }
	try { (void)empty_any.type(); }
	catch (const my_error& e)			{ out_pair(L"catch(my_error)", L"命中: " + err_text(e)); }


	// ============ 第五章 冷门 ============
	title("第五章  冷门 —— 很少用但合法的用法");


	sub("5.1  扩容次数 / 空容器细节");

	my_vector<i32> grow_nums;
	ui64 prev_cap = 0, allocs = 0;
	std::wstring cap_seq;
	for (i32 k = 0; k < 100; ++k)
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
	out_pair(L"push 100 次分配次数", std::to_wstring(allocs) + L" 次");
	out_pair(L"容量序列", cap_seq);

	my_vector<i32> shrink_room = {1, 2, 3};
	shrink_room.reserve(2);							show("reserve(2) 当 n=3", shrink_room, "缩到 n, 不缩到 size");
	shrink_room.reserve(0);							show("reserve(0) 当 n=3", shrink_room, "仍是 n");
	shrink_room.resize(0);							show("resize(0)", shrink_room, "n=0 且 cap=0");
	shrink_room.clear();                           	show("空上 clear()", shrink_room, "安全");
	my_vector<i32> clear_me = {1, 2, 3};
	clear_me.clear();                              	show("clear() 非空容器", clear_me, "n=0 cap=0");

	my_vector<i32> no_alg;
	std::sort(no_alg.begin(), no_alg.end());
	out_pair(L"空容器 begin()==end()", std::to_wstring(static_cast<i32>(no_alg.begin() == no_alg.end())));
	out_pair(L"空容器 begin()==nullptr", std::to_wstring(static_cast<i32>(no_alg.begin() == nullptr)));
	out_pair(L"空容器 std::sort", L"不崩");


	sub("5.2  自赋值 / 自移动 / 自交换");

	my_vector<i32>* self_ptr = &cmp_c;
	cmp_c = *self_ptr;                             	show("self = *&self (拷贝自赋值)", cmp_c, "安全");
	cmp_c = std::move(*self_ptr);                  	show("self = move(*&self)", cmp_c, "安全");
	swap(cmp_c, cmp_c);                            	show("swap(self, self)", cmp_c, "安全");

	my_any* any_self_ptr = &chain_a;
	chain_a = *any_self_ptr;                       	out_pair(L"any 拷贝自赋值", any_text(chain_a));
	chain_a = std::move(*any_self_ptr);            	out_pair(L"any 移动自赋值", any_text(chain_a));


	sub("5.3  自引用插入 —— 元素 / 区间, 扩容 / 不扩容");

	my_vector<std::string> words = {"pear", "apple", "banana", "apple"};
	show("words", words);
	words.in(0, words[1]);                         	show("in(0, words[1])", words, "元素自己插自己");
	std::sort(words.begin(), words.end());         	show("after std::sort", words);
	auto found = std::lower_bound(words.begin(), words.end(), std::string("banana"));
	out_pair(L"lower_bound(banana) 下标",
		found != words.end() ? std::to_wstring(found - words.begin()) : L"未找到");

	my_vector<std::string> moved_self = {"a", "bb", "ccc"};
	moved_self.in(1, std::move(moved_self[0]));    	show("in(1, move(self[0]))", moved_self, "源被 move 空");
	my_vector<i32> count_self = {1, 2, 3};
	count_self.in(1, 2, count_self[0]);            	show("in(1, 2, self[0])", count_self, "val 按值传入");

	my_vector<i32> wipe = {1, 2, 3};
	wipe.out(0, cast_<i64>(wipe.size()) - 1);      	show("out(0, size-1)", wipe, "一次删空");

	my_vector<std::string> sr = {"a", "bb", "ccc", "dddd"};
	sr.reserve(10);
	sr.in(1, sr.begin() + 1, sr.begin() + 3);      	show("in(1, self[1..3)) 不扩容", sr, "源落在覆盖区");
	my_vector<std::string> sr2 = {"a", "bb", "ccc", "dddd"};
	sr2.reserve(10);
	sr2.in(1, sr2.begin() + 2, sr2.begin() + 4);   	show("in(1, self[2..4)) 不扩容", sr2, "源落在尾部");
	my_vector<std::string> sr3 = {"a", "bb", "ccc"};
	sr3.in(0, sr3.begin(), sr3.begin() + 2);       	show("in(0, self[0..2)) 扩容", sr3, "扩容时自引用");
	my_vector<std::string> sr4 = {"a", "bb", "ccc", "dddd"};
	sr4.reserve(16);
	sr4.in(3, sr4.begin(), sr4.begin() + 4);       	show("in(3, self[0..4)) 不扩容", sr4, "源跨越 pos");
	my_vector<std::string> sr5 = {"a", "bb", "ccc", "dddd"};
	sr5.reserve(16);
	sr5.in(3, sr5.begin(), sr5.begin() + 2);       	show("in(3, self[0..2)) 不扩容", sr5, "源全在 pos 前");


	sub("5.4  冷门比较 / 指针版 cast / 编译期约束");

	my_vector<Point> same_points;
	same_points.in(Point{1, 2}); same_points.in(Point{3, 4});
	my_vector<Point> same_points2;
	same_points2.in(Point{1, 2}); same_points2.in(Point{3, 4});
	out_pair(L"vector<Point> == (memcmp)", std::to_wstring(static_cast<i32>(same_points == same_points2)));
	out_pair(L"vector<Point> <=>", ord_text(same_points <=> same_points2) + L" (无 <=> 则 unordered)");

	my_any pp1 = Point{1, 2}, pp2 = Point{1, 2};
	out_pair(L"any<Point> == (memcmp)", std::to_wstring(static_cast<i32>(pp1 == pp2)));
	out_pair(L"any<Point> <=>", ord_text(pp1 <=> pp2));

	my_any* null_any = nullptr;
	out_pair(L"cast<int>(nullptr)", cast<i32>(null_any) ? L"非空" : L"nullptr");
	out_pair(L"cast<double>(&int any)", cast<f64>(&any_i) ? L"非空" : L"nullptr");
	out_pair(L"cast<int>(&空 any)", cast<i32>(&empty_any) ? L"非空" : L"nullptr");
	
	note("编译期挡住: my_any 套 my_any / initializer_list 构造 / vector<bool> 代理迭代器");
	note("my_vector 要求 T 可默认构造且可赋值; my_any 要求可拷贝才能 clone");
	note("函数/成员指针可存进 any, 调用要 cast 回原签名");
	note("区间 in(pos,begin,end) 要求两个迭代器指向同一块内存, 跨分配是 UB");

	out(L"");
	out(0, C_TITLE, L"╔" + std::wstring(58, L'═') + L"╗");
	out(0, C_TITLE, frame(L"演 示 结 束"));
	out(0, C_TITLE, L"╚" + std::wstring(58, L'═') + L"╝");

	con::then();
	return 0;
}

}	// namespace ui

}	// namespace safe_array
