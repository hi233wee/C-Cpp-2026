#pragma once

#include "../common/type.hpp"

#include <cstdio>
#include <cstring>


namespace all_primes
{

const ui32 N = 1000;	// 要计算的上界 (最大 10^9)
const ui32 M = N >> 1;

#define TYPE ui32				// 筛的类型
#define BITS 32					// 筛的类型的占用 bit(位)
const ui32 NW = M / BITS + 2;	// 筛数组大小
inline TYPE o[NW];				// 位图筛子
// 每一位对应一个数
// 因为只筛奇数所以再除 2

inline ui8  T1[10];	    //   0-9   //复制表
inline ui16 T2[100];	//  00-99  //复制表
inline ui32 T3[1000];	// 000-999 //复制表
// T4 有 40KB 内存到cpu远

inline i8 s[N * 7];				// 输出缓冲 (反正*7能装)
inline ui32 i, j, w, k, x, t;	// i,k循环变量, x当前数, t缓冲长度

#define W1(x) { std::memcpy(s + t, &T1[x], 1); t += 1; }
#define W2(x) { std::memcpy(s + t, &T2[x], 2); t += 2; }
#define W3(x) { std::memcpy(s + t, &T3[x], 3); t += 3; }


inline void init_T()
{
	i8 tmp[10];	// 临时字符 (存一个数)
	for (i32 i = 0; i <   10; i++) { std::sprintf(tmp, "%01d", i); std::memcpy(T1 + i, tmp, 1); }
	for (i32 i = 0; i <  100; i++) { std::sprintf(tmp, "%02d", i); std::memcpy(T2 + i, tmp, 2); }
	for (i32 i = 0; i < 1000; i++) { std::sprintf(tmp, "%03d", i); std::memcpy(T3 + i, tmp, 3); }
	// sprintf 把""打印到 tmp (类似 printf) // %0nd: n 位, 不足左补 0
	// 为什么补0: 固定位数 (会用到 007)
	// memcpy 就是复制 最后那个是个数
}


inline void put(ui32 x)
{
	if (x > 999999)	// 7
	{
		W3(x / 10000);
		W3(x / 10 % 1000);
		W1(x % 10);
	}
	else if (x > 99999)	// 6
	{
		W3(x / 1000);
		W3(x % 1000);
	}
	else if (x > 9999)	// 5
	{
		W3(x / 100);
		W2(x % 100);
	}
	else if (x > 999)	// 4
	{
		W3(x / 10);
		W1(x % 10);
	}
	else if (x > 99)	// 3
	{
		W3(x);
	}
	else if (x > 9)	// 2
	{
		W2(x);
	}
	else	// 1
	{
		W1(x);
	}
}


// 埃氏筛 // 只筛奇数 x = i*2 +1
inline void sieve()
{
	s[0] = '2';
	s[1] = '\n';
	t = 2;

	for (k = 0; k < NW; ++k)
	{
		// 位运算更快 ( >> << | & ^ ! ~ )//但是优先级低
		w = ~o[k];	// 取反为了方便后面

		while (w)
		{
			// __builtin_ctz(i)返回低位连续0的个数
			i = (k << 5) + __builtin_ctz(w);	// 全局下标
			if (i >= M) { w = 0; break; }	// 后面全越界

			w &= ~(1u << __builtin_ctz(w));	// 标记刚处理完的这一个
			x = (i << 1) | 1;

			put(x);
			s[t++] = '\n';

			for (j = i + x; j < M; j += x) { o[j >> 5] |= 1u << (j & 31); }
			w &= ~o[k];	// 丢掉本组刚被划掉的位
		}
	}
}

}	// namespace all_primes
