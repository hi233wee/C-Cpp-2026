#pragma once

#include "../common/console.hpp"
#include "safe_array.hpp"

#include <algorithm>
#include <compare>
#include <cstdio>
#include <iostream>
#include <numeric>
#include <string>
#include <utility>
#include <vector>


// 这里展示使用

namespace safe_array
{

namespace ui
{

static void title(ci8* s)
{
	std::putchar('\n');
	std::printf("╔══════════════════════════════════════════════════════════╗\n");
	std::printf("║  %-65s  ║\n", s);
	std::printf("╚══════════════════════════════════════════════════════════╝\n");
}

static void sub(ci8* s) { std::printf("\n  ── %s ──  \n", s); }
static void note(ci8* s) { std::printf("  %s\n",           s); }

// 打印 my_vector ( 要求 T 能 << 输出 )
template<class T>
static void show(ci8* sig, const my_vector<T>& v, ci8* note = "")
{
	std::printf("  %-37s  ", sig);
	std::cout << v;
	std::printf(";   n = %zu; cap = %zu", v.size(), v.capacity());
	if (note && *note) { std::printf("   %s", note); }
	std::putchar('\n');
}


inline i32 run()
{
	con::init_cp(); // UTF-8, 保证中文不乱码

	con::clear_screen();

	setvbuf(stdout, nullptr, _IONBF, 0);   // 关缓冲: 实时输出, 崩了也能看到位置
	std::printf("╔══════════════════════════════════════════════════════════╗\n");
	std::printf("║           自实现容器  my_vector<T>  /  my_any            ║\n");
	std::printf("║                    全 功 能 演 示                        ║\n");
	std::printf("╚══════════════════════════════════════════════════════════╝\n");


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
	std::printf("  %-30s %zu 个元素, [0].size=%zu, [1][0]=%d\n",
				"my_vector<my_vector<int>>", iv.size(), iv[0].size(), iv[1][0]);

	struct Point { i32 x, y; };
	my_vector<Point> pv;
	pv.in(Point{1, 2});
	pv.in(Point{3, 4});
	std::printf("  %-30s %zu 个, 第一个 = (%d, %d)\n",
				"my_vector<struct Point>", pv.size(), pv[0].x, pv[0].y);

	// 3. 容量接口 //
	sub("1.3  容量接口: size / capacity / empty / reserve / resize");
						show("v2", v2);
	v2.resize(7);       show("resize(7)"   , v2, "初始伸长");
	v2.resize(2);       show("resize(2)"   , v2, "截短");
	v2.resize(7, 7);    show("resize(7, 7)", v2, "不够的位置填 7");
	v2.reserve(10);     show("reserve(10)" , v2, "只留坑不填");
	v2.reserve(0);      show("reserve(0)"  , v2, "收缩到实际大小");
	std::printf("  %-30s %d\n", "empty()"   , cast_<i32>(v2.empty()));
	std::printf("  %-30s %d\n", "size()"    , cast_<i32>(v2.size()));
	std::printf("  %-30s %d\n", "capacity()", cast_<i32>(v2.capacity()));

	// 4. 扩容 //
	sub("1.4  扩容：翻倍策略，均摊 O(1)");
	my_vector<i32> p;
	ui64 last = 0;
	std::printf("  ");

	for (i32 i = 0; i < 100; ++i)
	{
		if (p.capacity() != last) { last = p.capacity(); std::printf("cap=%zu ", last); }
		p.in(i);
	}

	std::putchar('\n');
	note("容量按 7 → 14 → 28 → 56 → 112 → ... 翻倍, 1000 个元素只需 9 次分配");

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
	i32 arr[2] = {7, 7};    std::printf("  arr[0] = %d, arr[1] = %d\n", arr[0], arr[1]);
	v1.in(0, arr, arr + 2); show("in(0, arr, arr + 2)", v1, "区间");

	try { (void)v1.in(77, 0); }
	catch (const my_error& e) { note( ( "v1.in(77, 0): " + std::string(e.what()) ).c_str() ); }
	try { (void)v1.in(-1, 0); }
	catch (const my_error& e) { note( ( "v1.in(-1, 0): " + std::string(e.what()) ).c_str() ); }
	note("注意：插入越界抛异常，而不是 UB, 也不是自动扩容");

	// 6. 删除 //
	sub("1.6  删除 out() —— 3 个重载");
					show("v1", v1);
	v1.out();       show("out()"    , v1, "删末尾");
	v1.out(0);      show("out(0)"   , v1, "删一个");
	v1.out(1, 3);   show("out(1, 3)", v1, "删一段");
	v1.clear();     show("clear()"  , v1, "清空");

	try { (void)v1.out(77); }
	catch (const my_error& e) { note( ( "v1.out(77): " + std::string(e.what()) ).c_str() ); }
	try { (void)v1.out(-1); }
	catch (const my_error& e) { note( ( "v1.out(-1): " + std::string(e.what()) ).c_str() ); }
	note("注：删除越界抛异常，而不是 UB");

	// 7. 下标访问 //
	sub("1.7  operator[] —— 和 std::vector 不同，这个带检查");
								std::printf("  v2[1] = %d\n", v2[1]);
	v2[1] = 99;                 show("v2[1] = 99", v2, "写入后");
	try { (void)v2[77]; }
	catch (const my_error& e) { note( ( "v2[77]: " + std::string(e.what()) ).c_str() ); }
	try { (void)v2[-1]; }
	catch (const my_error& e) { note( ( "v2[-1]: " + std::string(e.what()) ).c_str() ); }
	note("注：下标越界抛异常，而不是 UB, 也不是自动扩容");

	// 8. 迭代器 //
	sub("1.8  迭代器就是裸指针 —— 全套 STL 算法都能用");
	show("v1", v1);
	std::sort(v1.begin(), v1.end());                 show("std::sort", v1);
	std::reverse(v1.begin(), v1.end());              show("std::reverse", v1 );

	std::printf("  %-40s %d\n", "std::accumulate(begin, end, 0)",
		std::accumulate(v1.begin(), v1.end(), 0));

	auto it = std::find(v1.begin(), v1.end(), 7);
	std::printf("  %-40s %s\n", "std::find(begin, end, 7)",
		it != v1.end() ? "找到了" : "没找到");

	std::printf("  %-40s %zu\n", "std::max_element(begin, end) - begin",
		cast_<ui64>(std::max_element(v1.begin(), v1.end()) - v1.begin()));

	// 9. 赋值运算符 + swap //
	sub("1.9  赋值运算符 + swap");
	my_vector<i32> i1 = {1, 2}, i2 = {9, 9, 9};
						show("i1", i1);
						show("i2", i2);
	i1 = v1;            show("i1 = v1"      , i1, "拷贝赋值");
	i1 = std::move(i2); show("i1 = move(i2)", i1, "移动赋值");
						show("i2"           , i2, "移动后");
	std::swap(i1, v3);  show("swap(i1, v3)" , i1, "i1和空容器交换");

	// 10. 比较 //
	sub("1.10  比较 —— == != 和 一个 <=> 生成四个");
	my_vector<i32> x = {1, 2, 3}, y = {1, 2, 4}, z = {1, 2, 3};
	p.clear();
	std::printf("  x={1,2,3}  y={1,2,4}  z={1,2,3}  p={}\n");
	std::printf("  %-12s %d        %-12s %d\n", "x == z", cast_<i32>(x == z), "x != y", cast_<i32>(x != y));
	std::printf("  %-12s %d        %-12s %d\n", "x <  y", cast_<i32>(x <  y), "y >  x", cast_<i32>(y >  x));
	std::printf("  %-12s %d        %-12s %d\n", "x <= z", cast_<i32>(x <= z), "x >= z", cast_<i32>(x >= z));
	std::printf("  %-12s %d      (前缀更小, 字典序)\n", "p < x", cast_<i32>(p < x));


	// my_any //
	title("第二章  my_any —— 类型擦除的任意值容器");

	// 1. 构造 //
	sub("2.1  构造：空 / 装值 / 拷贝 / 移动");
	my_any e;                   	 	std::printf("  %-35s has_value=%d\n", "my_any e", 						 cast_<i32>(e.has_value()));
	my_any i = 42;              	 	std::printf("  %-35s has_value=%d\n", "my_any i = 42  [int]",		 	 cast_<i32>(i.has_value()));
	my_any s = std::string("hello"); 	std::printf("  %-35s has_value=%d\n", "my_any s = \"hello\"  [string]",  cast_<i32>(s.has_value()));
	my_any d = 3.14;            	 	std::printf("  %-35s has_value=%d\n", "my_any d = 3.14  [double]", 	  	 cast_<i32>(d.has_value()));
	my_any cp = i;              	 	std::printf("  %-35s has_value=%d\n", "my_any cp = i  拷贝[int]", 		 cast_<i32>(cp.has_value()));
	my_any mv = std::move(cp);       	std::printf("  %-35s has_value=%d\n", "my_any mv = move(cp)  移动[int]", cast_<i32>(mv.has_value()));
									 	std::printf("  被移走的cp  has_value=%d\n", cast_<i32>(cp.has_value()));

	// 2. 装值 //
	sub("2.2  emplace<T>(args...) —— 原地构造，连多参构造都能用");
	struct Pair3 { i32 a, b, c; Pair3(i32 x, i32 y, i32 z) : a(x), b(y), c(z) {} };
	my_any p3;
	Pair3& pr = p3.emplace<Pair3>(1, 2, 3);
	std::printf("  %-45s (%d, %d, %d)\n", "p3.emplace<Pair3>(1,2,3)",
				cast<Pair3>(p3).a, cast<Pair3>(p3).b, cast<Pair3>(p3).c);
	pr.a = 40;
	std::printf("  %-45s (%d, %d, %d)\n", "Pair3& pr = p3.emplace; pr.a = 40; p3:",
				cast<Pair3>(p3).a, cast<Pair3>(p3).b, cast<Pair3>(p3).c);\

	// 3. 装值自由函数 //
	sub("2.3  make_my_any<T>(args...) —— 自由函数版的多参构造");
	my_any mp = make_my_any<Pair3>(4, 5, 6);
	std::printf("  %-30s (%d, %d, %d)\n", "make_my_any<Pair3>(4,5,6)",
				cast<Pair3>(mp).a, cast<Pair3>(mp).b, cast<Pair3>(mp).c);

	// 4. 类型信息 //
	sub("2.4  type() —— 运行时类型信息");
	std::printf("  %-30s %s\n", "i.type()  [int]", i.type().name());
	std::printf("  %-30s %s\n", "s.type()  [string]", s.type().name());
	std::printf("  %-30s %s\n", "  type()  [空]", "(会抛异常, 见 2.9)");

	// 5. 取值 //
	sub("2.5  cast<> —— 四个重载，类型安全取值");
							std::printf("  %-40s %d\n", "cast<int>(i)", 	 cast<i32>(i));
							std::printf("  %-40s %d\n", "cast<int>(i) = 99", cast<i32>(i) = 99);
							std::printf("  %-40s %s\n", "cast<int>(&i)", 	 cast<i32>(&i) ? "非空" : "nullptr");
	const my_any& ci = i;   std::printf("  %-40s %d\n", "const my_any& ci = i; cast<int>(ci)",   cast<i32>(ci));
	my_any* nul = nullptr;  std::printf("  %-40s %s\n", "my_any* nul = nullptr; cast<int>(nul)", cast<i32>(nul) ? "非空" : "nullptr");

	// 6. 赋值运算符 + swap //
	sub("2.6  operator= —— 赋值 / 拷贝 / 移动");
	my_any a1, a2, a3;
	a2 = a1 = 123;						std::printf("  %-30s %d\n", "a2 = a1 = 123", 				cast<i32>(a1));
	a1 = std::string("int->string");	std::printf("  %-30s %s\n", "a1 = string(\"int->string\")", cast<std::string>(a1).c_str());
	a3 = std::move(a2);					std::printf("  %-30s %d\n", "a3 = move(a2)", 				cast<i32>(a3));
										std::printf("  被移走的a2  has_value=%d\n", 				cast_<i32>(a2.has_value()));
	std::swap(a1, a3);					std::printf("  %-30s a1:%d  a3:%s\n", "swap(a1, a3)", 		cast<i32>(a1), cast<std::string>(a3).c_str());
	a1.clear();
	std::printf("  %-30s has_value=%d\n", "a1.clear()", cast_<i32>(a1.has_value()));

	// 7. 异常安全 //
	sub("2.7  异常安全 —— 取错类型抛异常，本体不受影响");
	try { (void)cast<f64>(i); }
	catch (const my_error& ex) { std::printf("  %-30s %s\n", "cast<double>(i)", std::string(ex.what()).c_str()); }
								 std::printf("  %-30s %d   (还活着)\n", "cast<int>(i)", cast<i32>(i));
	try { (void)e.type(); }
	catch (const my_error& ex) { std::printf("  %-30s %s\n", "e.type()  (nullptr)", std::string(ex.what()).c_str()); }

	// 8. 隐式类型转换 //
	sub("2.8  operator T() —— 不用写 cast 也能取");
	i32 ii = i;         	std::printf("  %-30s %d\n", "int ii = i", ii);
	std::string ss = s;		std::printf("  %-30s %s\n", "string ss = s", ss.c_str());

	// 9. 比较 //
	sub("2.9  比较 —— 值比较 (空值最小)");
	my_any n0 = 0, n1 = 1, n1_ = 2, ne;
	std::printf("  %-30s %d\n", "n0 == n1",  cast_<i32>(n0 == n1));
	std::printf("  %-30s %d\n", "n1 == n1_", cast_<i32>(n1 == n1_));
	std::printf("  %-30s %d\n", "n1 < n1_",  cast_<i32>(n1 < n1_));
	std::printf("  %-30s %d\n", "ne < n1",   cast_<i32>(ne < n1));
	std::printf("  %-30s %d\n", "s == d",    cast_<i32>(s == d));
	std::printf("  %-30s %d\n", "(s <=> d) == partial_ordering::unordered",
		cast_<i32>((s <=> d) == std::partial_ordering::unordered));

	// 10. 输出 //
	sub("2.10  输出 —— << 重载");
	std::printf("  %-30s", "cout << i");   std::cout << i << '\n';
	std::printf("  %-30s", "cout << s");   std::cout << s << '\n';

	// 组合使用 //
	title("第三章  组合使用 —— 威力在叠加");

	// 1. my_vector<my_any> //
	sub("3.1  my_vector<my_any> —— 一个容器装不同类型");
	my_vector<my_any> het;
	het.in(my_any(42));
	het.in(my_any(std::string("文本")));
	het.in(my_any(3.14));
	het.in(my_any(true));
	std::printf("  %-30s %zu 个元素:\n", "my_vector<my_any>", het.size());

	for (ui64 i = 0; i < het.size(); ++i)
	{
		std::printf("      [%zu] 类型=%-12s ", i, het[i].type().name());
		if      (het[i].type() == typeid(i32))			{ std::printf("值=%d\n",    cast<i32>(het[i])); }
		else if (het[i].type() == typeid(std::string))	{ std::printf("值=%s\n",    cast<std::string>(het[i]).c_str()); }
		else if (het[i].type() == typeid(f64))			{ std::printf("值=%.2f\n",  cast<f64>(het[i])); }
		else if (het[i].type() == typeid(bool))			{ std::printf("值=%s\n",    cast<bool>(het[i]) ? "true" : "false"); }
	}

	// 2. 排序 //
	sub("3.2  std::sort 直接排 my_vector<my_any>");
	my_vector<my_any> sortable;
	sortable.in(5); sortable.in(1); sortable.in(3);
	sortable.in(2); sortable.in(4); // 构造没加 explicit, 直接用 int 转 my_any
	std::sort(sortable.begin(), sortable.end());	std::printf("  %-30s ", "after std::sort");
	for (ui64 i = 0; i < sortable.size(); ++i) { std::printf("%d ", cast<i32>(sortable[i])); }
	std::printf("\n");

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
	for (i32 i = 0; i < 100000; ++i) { big.in(i); }
	std::printf("  %-30s n=%zu cap=%zu\n", "big", big.size(), big.capacity());
	std::printf("  %-30s %lld\n", "std::accumulate(begin,end,0LL)", std::accumulate(big.begin(), big.end(), 0LL));
	std::printf("  %-30s %d\n", "std::is_sorted", cast_<i32>(std::is_sorted(big.begin(), big.end())));

	std::putchar('\n');
	std::printf("╔══════════════════════════════════════════════════════════╗\n");
	std::printf("║                        演 示 结 束                       ║\n");
	std::printf("╚══════════════════════════════════════════════════════════╝\n");
	system("pause");

	return 0;
}

}	// namespace ui

}	// namespace safe_array
