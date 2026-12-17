#pragma once

#include "../common/console.hpp"
#include "safe_array.hpp"

#include <algorithm>
#include <compare>
#include <cstdio>
#include <iostream>
#include <numeric>
#include <sstream>
#include <string>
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

inline std::wstring to_wide(const std::string& u)
{
	if (u.empty()) { return {}; }
	const int n = MultiByteToWideChar(CP_UTF8, 0, u.c_str(), static_cast<int>(u.size()), nullptr, 0);
	std::wstring s(static_cast<size_t>(n), L'\0');
	MultiByteToWideChar(CP_UTF8, 0, u.c_str(), static_cast<int>(u.size()), s.data(), n);
	return s;
}

inline std::wstring pad(std::wstring s, i32 w);

// 写一行, 从当前光标处顺序输出, 由控制台自己滚屏 (保留回滚历史, 不再局部搬移窗口)
inline void put_attr(ui16 attr) { SetConsoleTextAttribute(con::H_out, attr); }

inline void write(const std::wstring& s)	// 在当前光标写一段文字, 不换行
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

inline void endl()
{
	write(L"\r\n");
	put_attr(C_CODE);
}

inline void out(i32 x, ui16 attr, const std::wstring& s)
{
	if (x > 0) { put_attr(C_CODE); write(std::wstring(static_cast<size_t>(x), L' ')); }
	put_attr(attr); write(s);
	endl();
}
inline void out(const std::wstring& s) { out(0, C_CODE, s); }

// 左列代码(白) + 右列结果(绿), 统一 34 列
inline void out_pair(const std::wstring& code, const std::wstring& val, i32 w = 34)
{
	put_attr(C_CODE); write(L"  " + pad(code, w));
	put_attr(C_VAL);  write(val);
	endl();
}

// 两列并排, 每列表达式 18 列
inline void out_cols(const std::wstring& l1, const std::wstring& v1,
	const std::wstring& l2, const std::wstring& v2)
{
	out(2, C_CODE, pad(l1, 18) + v1 + L"  " + pad(l2, 18) + v2);
}

inline std::wstring pad(std::wstring s, i32 w)
{
	const i32 d = w - con::disp_width(s);
	if (d > 0) { s.append(static_cast<size_t>(d), L' '); }
	return s;
}

inline std::wstring center(const std::wstring& s, i32 w)
{
	const i32 d = w - con::disp_width(s);
	if (d <= 0) { return s; }
	return std::wstring(static_cast<size_t>(d / 2), L' ') + s
		+ std::wstring(static_cast<size_t>(d - d / 2), L' ');
}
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

inline void sub(const char* s)
{
	out(L"");
	out(2, C_SUB, L"  ── " + to_wide(s) + L" ──");
}
inline void note(const char* s) { out(2, C_NOTE, L"  " + to_wide(s)); }
inline void note_err(const std::wstring& s) { out(2, C_ERR, L"  " + s); }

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


inline i32 run()
{
	con::init_cp(); // UTF-8, 保证中文不乱码
	con::set_console_font();

	con::clear_screen();

	setvbuf(stdout, nullptr, _IONBF, 0);   // 关缓冲: 实时输出, 崩了也能看到位置
	out(0, C_TITLE, L"╔" + std::wstring(58, L'═') + L"╗");
	out(0, C_TITLE, frame(L"自实现容器  my_vector<T>  /  my_any"));
	out(0, C_TITLE, frame(L"全 功 能 演 示"));
	out(0, C_TITLE, L"╚" + std::wstring(58, L'═') + L"╝");


	// my_vector //
	title("第一章  my_vector<T> —— 动态数组");

	// 1. 构造 //
	sub("1.1  构造: 默认 / 初始化列表 / 拷贝 / 移动");
	my_vector<i32> v1;                  show("my_vector<int> v1", v1);
	my_vector<i32> v2 = {1, 2, 3};      show("my_vector<int> v2 = {1, 2, 3}", v2);
	my_vector<i32> v3 = v2;             show("my_vector<int> v3 = v2", v3);
	my_vector<i32> v4 = std::move(v3);  show("my_vector<int> v4 = std::move(v3)", v4);
	                                    show("v3", v3);

	// 2. 能装 //
	sub("1.2  能装: string / double / 嵌套 / 自定义类型");
	my_vector<std::string> sv = {"hello", "world", "!"};
	show("my_vector<string>", sv);

	my_vector<f64> dv = {1.5, 2.5, 3.5};
	show("my_vector<double>", dv);

	my_vector<my_vector<i32>> iv;
	iv.in(my_vector<i32>{1, 2});
	iv.in(my_vector<i32>{3});
	out_pair(L"my_vector<my_vector<int>>", L"size=" + std::to_wstring(iv.size())
		+ L"  [0].size=" + std::to_wstring(iv[0].size())
		+ L"  [1][0]=" + std::to_wstring(iv[1][0]));

	struct Point { i32 x, y; };
	my_vector<Point> pv;
	pv.in(Point{1, 2});
	pv.in(Point{3, 4});
	out_pair(L"my_vector<struct Point>", L"size=" + std::to_wstring(pv.size())
		+ L"  first=(" + std::to_wstring(pv[0].x) + L"," + std::to_wstring(pv[0].y) + L")");

	// 3. 容量接口 //
	sub("1.3  容量接口: size / capacity / empty / reserve / resize");
	                        show("v2", v2);
	v2.resize(7);       show("resize(7)"   , v2, "初始伸长");
	v2.resize(2);       show("resize(2)"   , v2, "截短");
	v2.resize(7, 7);    show("resize(7, 7)", v2, "不够的位置填 7");
	v2.reserve(10);     show("reserve(10)" , v2, "只留坑不填");
	v2.reserve(0);      show("reserve(0)"  , v2, "收缩到实际大小");
	out_pair(L"empty()", std::to_wstring(static_cast<i32>(v2.empty())));
	out_pair(L"size()", std::to_wstring(static_cast<i32>(v2.size())));
	out_pair(L"capacity()", std::to_wstring(static_cast<i32>(v2.capacity())));

	// 4. 扩容 //
	sub("1.4  扩容: 翻倍策略, 均摊 O(1)");
	my_vector<i32> p;
	ui64 last = 0, allocs = 0;
	std::wstring seq;

	for (i32 i = 0; i < 1000; ++i)
	{
		if (p.capacity() != last)
		{
			last = p.capacity();
			++allocs;
			if (!seq.empty()) { seq += L" -> "; }
			seq += std::to_wstring(last);
		}
		p.in(i);
	}

	out_pair(L"分配次数", std::to_wstring(allocs) + L" 次");
	out_pair(L"容量序列", seq);
	note("从 cap=7 翻倍到覆盖 1000: 7 -> 14 -> 28 -> 56 -> 112 -> 224 -> 448 -> 896 -> 1792, 共 9 次分配");

	// 5. 插入 //
	sub("1.5  插入 in() —— 9 个重载");
	                        show("v1", v1);
	v1.in();                show("in()", v1, "默认值 T{}");
	i32 lv = 8;
	v1.in(lv);              show("in(lv)"      , v1, "左值 -> 拷贝");
	v1.in(9);               show("in(9)"       , v1, "右值 -> 移动");
	v1.in({10, 11});        show("in({10, 11})", v1, "一次追加一批");
	i32 ev = 0;
	v1.in(0, ev);           show("in(0, ev)"      , v1, "插到中间(左值)");
	v1.in(0, 99);           show("in(0, 99)"      , v1, "插到中间(右值)");
	v1.in(0, 2, 100);       show("in(0, 2, 100)"  , v1, "插 count 个");
	v1.in(0, {-1, -2});     show("in(0, {-1, -2})", v1, "位置 + 列表");
	i32 arr[2] = {7, 7};
	out_pair(L"arr[0] / arr[1]", std::to_wstring(arr[0]) + L" / " + std::to_wstring(arr[1]));
	v1.in(0, arr, arr + 2); show("in(0, arr, arr + 2)", v1, "区间");

	try { (void)v1.in(77, 0); }
	catch (const my_error& e) { note_err(L"v1.in(77, 0): " + to_wide(e.what())); }
	try { (void)v1.in(-1, 0); }
	catch (const my_error& e) { note_err(L"v1.in(-1, 0): " + to_wide(e.what())); }
	note("注意: 插入越界抛异常, 而不是 UB, 也不是自动扩容");

	// 6. 删除 //
	sub("1.6  删除 out() —— 3 个重载");
	                    show("v1", v1);
	v1.out();       show("out()"    , v1, "删末尾");
	v1.out(0);      show("out(0)"   , v1, "删一个");
	v1.out(1, 3);   show("out(1, 3)", v1, "删一段");

	try { (void)v1.out(77); }
	catch (const my_error& e) { note_err(L"v1.out(77): " + to_wide(e.what())); }
	try { (void)v1.out(-1); }
	catch (const my_error& e) { note_err(L"v1.out(-1): " + to_wide(e.what())); }
	note("注: 删除越界抛异常, 而不是 UB");

	// 7. 下标访问 //
	sub("1.7  operator[] —— 和 std::vector 不同, 这个带检查");
	out_pair(L"v2[1]", std::to_wstring(v2[1]));
	v2[1] = 99;                 show("v2[1] = 99", v2, "写入后");
	try { (void)v2[77]; }
	catch (const my_error& e) { note_err(L"v2[77]: " + to_wide(e.what())); }
	try { (void)v2[-1]; }
	catch (const my_error& e) { note_err(L"v2[-1]: " + to_wide(e.what())); }
	note("注: 下标越界抛异常, 而不是 UB, 也不是自动扩容");

	// 8. 迭代器 //
	sub("1.8  迭代器就是裸指针 —— 全套 STL 算法都能用");
	show("v1", v1);
	std::sort(v1.begin(), v1.end());                 show("std::sort", v1);
	std::reverse(v1.begin(), v1.end());              show("std::reverse", v1 );

	out_pair(L"std::accumulate(begin, end, 0)",
		std::to_wstring(std::accumulate(v1.begin(), v1.end(), 0)));

	auto it = std::find(v1.begin(), v1.end(), 7);
	out_pair(L"std::find(begin, end, 7)", (it != v1.end() ? L"found" : L"not found"));

	out_pair(L"std::max_element(begin, end) - begin",
		std::to_wstring(cast_<ui64>(std::max_element(v1.begin(), v1.end()) - v1.begin())));

	// 9. 赋值运算符 + swap //
	sub("1.9  赋值运算符 + swap");
	my_vector<i32> i1 = {1, 2}, i2 = {9, 9, 9};
	                        show("i1", i1);
	                        show("i2", i2);
	i1 = v1;            	show("i1 = v1"      , i1, "拷贝赋值");
	i1 = std::move(i2); 	show("i1 = move(i2)", i1, "移动赋值");
	                        show("i2"           , i2, "移动后");
	std::swap(i1, v3);  	show("swap(i1, v3)" , i1, "i1和空容器交换");
	v1.clear();     show("clear()"  , v1, "清空");

	// 10. 比较 //
	sub("1.10  比较 —— == != 和 一个 <=> 生成四个");
	my_vector<i32> x = {1, 2, 3}, y = {1, 2, 4}, z = {1, 2, 3};
	p.clear();
	out(2, C_CODE, L"x={1,2,3}  y={1,2,4}  z={1,2,3}  p={}");
	out_cols(L"x == z", std::to_wstring(static_cast<i32>(x == z)),
		L"x != y", std::to_wstring(static_cast<i32>(x != y)));
	out_cols(L"x <  y", std::to_wstring(static_cast<i32>(x <  y)),
		L"y >  x", std::to_wstring(static_cast<i32>(y >  x)));
	out_cols(L"x <= z", std::to_wstring(static_cast<i32>(x <= z)),
		L"x >= z", std::to_wstring(static_cast<i32>(x >= z)));
	out_pair(L"p < x", std::to_wstring(static_cast<i32>(p < x)) + L"  (前缀更小, 字典序)");


	// my_any //
	title("第二章  my_any —— 类型擦除的任意值容器");

	// 1. 构造 //
	sub("2.1  构造: 空 / 装值 / 拷贝 / 移动");
	my_any e;                       	out_pair(L"my_any e", L"has_value=" + std::to_wstring(static_cast<i32>(e.has_value())));
	my_any i = 42;                  	out_pair(L"my_any i = 42  [int]", L"has_value=" + std::to_wstring(static_cast<i32>(i.has_value())));
	my_any s = std::string("hello"); 	out_pair(L"my_any s = \"hello\"  [string]", L"has_value=" + std::to_wstring(static_cast<i32>(s.has_value())));
	my_any d = 3.14;                	out_pair(L"my_any d = 3.14  [double]", L"has_value=" + std::to_wstring(static_cast<i32>(d.has_value())));
	my_any cp = i;                  	out_pair(L"my_any cp = i  拷贝[int]", L"has_value=" + std::to_wstring(static_cast<i32>(cp.has_value())));
	my_any mv = std::move(cp);      	out_pair(L"my_any mv = move(cp)  移动[int]", L"has_value=" + std::to_wstring(static_cast<i32>(mv.has_value())));
	                                	out_pair(L"被移走的 cp", L"has_value=" + std::to_wstring(static_cast<i32>(cp.has_value())));

	// 2. 装值 //
	sub("2.2  emplace<T>(args...) —— 原地构造, 连多参构造都能用");
	struct Pair3 { i32 a, b, c; Pair3(i32 x, i32 y, i32 z) : a(x), b(y), c(z) {} };
	my_any p3;
	Pair3& pr = p3.emplace<Pair3>(1, 2, 3);
	out_pair(L"p3.emplace<Pair3>(1,2,3)", L"(" + std::to_wstring(cast<Pair3>(p3).a)
		+ L", " + std::to_wstring(cast<Pair3>(p3).b) + L", " + std::to_wstring(cast<Pair3>(p3).c) + L")");
	pr.a = 40;
	out_pair(L"pr.a = 40 后 p3", L"(" + std::to_wstring(cast<Pair3>(p3).a)
		+ L", " + std::to_wstring(cast<Pair3>(p3).b) + L", " + std::to_wstring(cast<Pair3>(p3).c) + L")");

	// 2.2b emplace 覆盖旧值会正确释放
	sub("2.2b emplace 覆盖旧值 —— 旧对象正确析构");
	static i32 counted_ctor = 0, counted_dtor = 0;	// 局部类不能有 static 数据成员
	struct Counted
	{
		Counted() { ++counted_ctor; }
		Counted(const Counted&) { ++counted_ctor; }
		~Counted() { ++counted_dtor; }
	};
	my_any life;
	life.emplace<Counted>();
	life.emplace<Counted>();
	out_pair(L"Counted 构造次数", std::to_wstring(counted_ctor));
	out_pair(L"Counted 析构次数", std::to_wstring(counted_dtor));
	out_pair(L"当前存活", std::to_wstring(counted_ctor - counted_dtor));
	note("两次 emplace=2 次构造, 旧值被覆盖时析构 1 次, 存活 1 个, 无泄漏");

	// 3. 装值自由函数 //
	sub("2.3  make_my_any<T>(args...) —— 自由函数版的多参构造");
	my_any mp = make_my_any<Pair3>(4, 5, 6);
	out_pair(L"make_my_any<Pair3>(4,5,6)", L"(" + std::to_wstring(cast<Pair3>(mp).a)
		+ L", " + std::to_wstring(cast<Pair3>(mp).b) + L", " + std::to_wstring(cast<Pair3>(mp).c) + L")");

	// 4. 类型信息 //
	sub("2.4  type() —— 运行时类型信息");
	out_pair(L"i.type()  [int]", to_wide(i.type().name()));
	out_pair(L"s.type()  [string]", to_wide(s.type().name()));
	out_pair(L"type()  [空]", L"(会抛异常, 见 2.7)");

	// 5. 取值 //
	sub("2.5  cast<> —— 四个重载, 类型安全取值");
	out_pair(L"cast<int>(i)", std::to_wstring(cast<i32>(i)));
	out_pair(L"cast<int>(i) = 99", std::to_wstring(cast<i32>(i) = 99));
	out_pair(L"cast<int>(&i)", (cast<i32>(&i) ? L"非空" : L"nullptr"));
	const my_any& ci = i;
	out_pair(L"const my_any& ci = i; cast<int>(ci)", std::to_wstring(cast<i32>(ci)));
	my_any* nul = nullptr;
	out_pair(L"my_any* nul = nullptr; cast<int>(nul)", (cast<i32>(nul) ? L"非空" : L"nullptr"));

	// 6. 赋值运算符 + swap //
	sub("2.6  operator= —— 赋值 / 拷贝 / 移动");
	my_any a1, a2, a3;
	a2 = a1 = 123;						out_pair(L"a2 = a1 = 123", std::to_wstring(cast<i32>(a1)));
	a1 = std::string("int->string");	out_pair(L"a1 = string(\"int->string\")", to_wide(cast<std::string>(a1)));
	a3 = std::move(a2);					out_pair(L"a3 = move(a2)", std::to_wstring(cast<i32>(a3)));
	                                    out_pair(L"被移走的 a2", L"has_value=" + std::to_wstring(static_cast<i32>(a2.has_value())));
	std::swap(a1, a3);					out_pair(L"swap(a1, a3)", L"a1:" + std::to_wstring(cast<i32>(a1))
		+ L"  a3:" + to_wide(cast<std::string>(a3)));
	a1.clear();
	out_pair(L"a1.clear()", L"has_value=" + std::to_wstring(static_cast<i32>(a1.has_value())));

	// 7. 异常安全 //
	sub("2.7  异常安全 —— 取错类型抛异常, 本体不受影响");
	try { (void)cast<f64>(i); }
	catch (const my_error& ex) { note_err(L"cast<double>(i): " + to_wide(ex.what())); }
	out_pair(L"cast<int>(i)", std::to_wstring(cast<i32>(i)) + L"  (还活着)");
	try { (void)e.type(); }
	catch (const my_error& ex) { note_err(L"e.type()  (nullptr): " + to_wide(ex.what())); }

	// 8. 隐式类型转换 //
	sub("2.8  operator T() —— 不用写 cast 也能取");
	i32 ii = i;         	out_pair(L"int ii = i", std::to_wstring(ii));
	std::string ss = s; 	out_pair(L"string ss = s", to_wide(ss));

	// 9. 比较 //
	sub("2.9  比较 —— 值比较 (空值最小)");
	my_any n0 = 0, n1 = 1, n1_ = 2, ne;
	out_cols(L"n0 == n1", std::to_wstring(static_cast<i32>(n0 == n1)),
		L"n1 == n1_", std::to_wstring(static_cast<i32>(n1 == n1_)));
	out_cols(L"n1 < n1_", std::to_wstring(static_cast<i32>(n1 < n1_)),
		L"ne < n1", std::to_wstring(static_cast<i32>(ne < n1)));
	out_pair(L"s == d", std::to_wstring(static_cast<i32>(s == d)));
	out_pair(L"(s <=> d) == partial_ordering::unordered",
		std::to_wstring(static_cast<i32>((s <=> d) == std::partial_ordering::unordered)));

	// 10. 输出 //
	sub("2.10  输出 —— << 重载");
	{
		std::ostringstream o;
		o << i; out_pair(L"cout << i", to_wide(o.str()));
	}
	{
		std::ostringstream o;
		o << s; out_pair(L"cout << s", to_wide(o.str()));
	}

	note("my_any 不套 my_any (编译期约束), 和 std::any 语义一致; 但 my_vector 嵌套没问题");

	// 组合使用 //
	title("第三章  组合使用 —— 威力在叠加");

	// 1. my_vector<my_any> //
	sub("3.1  my_vector<my_any> —— 一个容器装不同类型");
	my_vector<my_any> het;
	het.in(my_any(42));
	het.in(my_any(std::string("文本")));
	het.in(my_any(3.14));
	het.in(my_any(true));
	out_pair(L"my_vector<my_any>", std::to_wstring(het.size()) + L" 个元素:");

	for (ui64 k = 0; k < het.size(); ++k)
	{
		std::wstring type, v;
		if      (het[k].type() == typeid(i32))			{ type = L"int";    v = std::to_wstring(cast<i32>(het[k])); }
		else if (het[k].type() == typeid(std::string))	{ type = L"string"; v = to_wide(cast<std::string>(het[k])); }
		else if (het[k].type() == typeid(f64))			{ type = L"double"; v = std::to_wstring(cast<f64>(het[k])); }
		else if (het[k].type() == typeid(bool))			{ type = L"bool";   v = cast<bool>(het[k]) ? L"true" : L"false"; }
		out_pair(L"[" + std::to_wstring(k) + L"] 类型=" + pad(type, 10), v);
	}

	// 2. 排序 //
	sub("3.2  std::sort 直接排 my_vector<my_any>");
	my_vector<my_any> sortable;
	sortable.in(5); sortable.in(1); sortable.in(3);
	sortable.in(2); sortable.in(4); // 构造没加 explicit, 直接用 int 转 my_any
	std::sort(sortable.begin(), sortable.end());
	std::wstring vals = pad(L"after std::sort", 34);
	for (ui64 k = 0; k < sortable.size(); ++k) { vals += std::to_wstring(cast<i32>(sortable[k])) + L" "; }
	out(0, C_VAL, vals);

	// 3. 嵌套 //
	sub("3.3  my_any 里装一个 my_vector —— 任意嵌套");
	my_any boxed;
	boxed.emplace<my_vector<i32>>(my_vector<i32>{1, 2, 3});
	show("cast<my_vector<int>>(boxed)", cast<my_vector<i32>>(boxed));
	cast<my_vector<i32>>(boxed).in(4);
	show("cast<my_vector<int>>(boxed)", cast<my_vector<i32>>(boxed));

	// 4. 压力测试 //
	sub("3.4  压力测试: 10 万个数");
	my_vector<i32> big;
	for (i32 k = 0; k < 100000; ++k) { big.in(k); }
	out_pair(L"big", L"n=" + std::to_wstring(big.size()) + L"  cap=" + std::to_wstring(big.capacity()));
	out_pair(L"std::accumulate(begin,end,0LL)",
		std::to_wstring(std::accumulate(big.begin(), big.end(), 0LL)));
	out_pair(L"std::is_sorted", std::to_wstring(static_cast<i32>(std::is_sorted(big.begin(), big.end()))));

	out(L"");
	out(0, C_TITLE, L"╔" + std::wstring(58, L'═') + L"╗");
	out(0, C_TITLE, frame(L"演 示 结 束"));
	out(0, C_TITLE, L"╚" + std::wstring(58, L'═') + L"╝");

	con::then();
	return 0;
}

}	// namespace ui

}	// namespace safe_array
