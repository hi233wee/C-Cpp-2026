#pragma once

#include "../common/console.hpp"

#include <cstdio>


namespace _all_primes_
{

namespace _ui_
{

// 中文
inline void init_cp()
{
	_con_::init_cp();
}


// 暖机
inline void warmer()
{
	_con_::clear_screen();
	std::printf("这一句是没有什么意义的只是为了预热stdout防止fwrite时首次调用导致N较小的时候输出多至少0.1ms然后导致最终时间不好看\n");
	std::printf("顺带一提你的电脑被神秘程序占用内存和CPU时直接跑会慢建议丢给AI做预热加多次去极值取平均值\n");
}


// 时间
inline void report(f64 time)
{
	std::printf("花费时间:%.4lfms\n", time);
	_con_::then();
}

}	// namespace _ui_

}	// namespace _all_primes_
