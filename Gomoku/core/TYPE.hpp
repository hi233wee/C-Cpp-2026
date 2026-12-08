#pragma once


using i8  = char;
using i16 = short int;						// 棋盘坐标 / 深度
using i32 = int;
using i64 = long long;						// 分数
using f32 = float;
using f64 = double;

using ci8  = const char;
using ci16 = const short int;
using ci32 = const int;
using ci64 = const long long;
using cf32 = const float;
using cf64 = const double;

using ui8  = unsigned char;					// 棋子颜色
using ui16 = unsigned short int;			// 时间(毫秒)
using ui32 = unsigned int;
using ui64 = unsigned long long;			// 哈希 / 位图

using cui8  = const unsigned char;
using cui16 = const unsigned short int;
using cui32 = const unsigned int;
using cui64 = const unsigned long long;

template <class T, class A>
inline constexpr T cast_(A v)
{ 
	return static_cast<T>(v);
}