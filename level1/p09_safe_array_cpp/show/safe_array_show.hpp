#pragma once

#include "begin_end.hpp"
#include "part1.hpp"
#include "part2.hpp"
#include "part3.hpp"
#include "part4.hpp"
#include "part5.hpp"


// 这里展示使用
namespace safe_array
{

namespace show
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

}	// namespace show

}	// namespace safe_array
