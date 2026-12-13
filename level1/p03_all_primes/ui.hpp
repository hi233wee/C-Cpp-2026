#pragma once

#include "../common/console.hpp"
#include "all_primes.hpp"

#include <cstdio>
#include <cstring>

#include <windows.h>


namespace all_primes
{

namespace ui
{

// O(n log log n)
inline i32 run()
{
	// 初始化 //
	con::init_cp();

	init_T();	// 打表总不能算我时间吧
	std::memset(o, 0, sizeof(o));	// 每一位填 0, 0 表示是质数
	o[0] |= 1u;	// 去掉第一位

	con::clear_screen();
	std::printf("这一句是没有什么意义的只是为了预热stdout防止fwrite时首次调用导致N较小的时候输出多至少0.1ms然后导致最终时间不好看\n");
	std::printf("顺带一提你的电脑被神秘程序占用内存和CPU时直接跑会慢建议丢给AI做预热加多次去极值取平均值\n");

	// 开始计时 //
	LARGE_INTEGER frequency, start, end;
	QueryPerformanceFrequency(&frequency);
	QueryPerformanceCounter(&start);
	sieve();

	// 一次输出, 其实能省很多时间 //
	std::fwrite(s, 1, t, stdout);

	// 停止计时 //
	QueryPerformanceCounter(&end);
	std::printf("花费时间:%.4lfms\n", cast_<f64>(end.QuadPart - start.QuadPart) / frequency.QuadPart * 1000);

	// system("pause");
	return 0;
}

}	// namespace ui

}	// namespace all_primes
