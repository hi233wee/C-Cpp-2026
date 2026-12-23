#pragma once

#include "../../common/type.hpp"
#include "begin_end.hpp"
#include "part1.hpp"
#include "part2.hpp"
#include "part3.hpp"
#include "part4.hpp"
#include "part5.hpp"


// 这里展示使用
namespace _safe_array_
{

namespace _show_
{


// 演示
inline i32 run()
{
    begin();

    part1();
    part2();
    part3();
    part4();
    part5();

    end();

    return 0;
}

}   // namespace _show_

}   // namespace _safe_array_
