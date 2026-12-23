#pragma once


using i8  = char;
using i16 = short int;
using i32 = int;
using i64 = long long;
using f32 = float;
using f64 = double;
using f80 = long double;

using ci8  = const char;
using ci16 = const short int;
using ci32 = const int;
using ci64 = const long long;
using cf32 = const float;
using cf64 = const double;
using cf80 = const long double;

using ui8  = unsigned char;
using ui16 = unsigned short int;
using ui32 = unsigned int;
using ui64 = unsigned long long;

using cui8  = const unsigned char;
using cui16 = const unsigned short int;
using cui32 = const unsigned int;
using cui64 = const unsigned long long;
using i128   = __int128;
using ui128  = unsigned __int128;
using ci128  = const __int128;
using cui128 = const unsigned __int128;

template <class T, class A>
inline constexpr T cast_(A &v)
{
    return static_cast<T>(v);
}

template <class T, class A>
inline constexpr T cast_(A &&v)
{
    return static_cast<T>(v);
}