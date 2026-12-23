#pragma once

#include "../../common/console.hpp"

#include <conio.h>


namespace _push_boxes_
{

namespace _ui_
{

// 成绩读取错误信息 // 传是否是数据问题
inline void bad_load_s(bool is_data)
{
	_con_::clear_screen();
    if (is_data)
    {
		_con_::put_line( 3, 1,12,   L"? 成绩文件里数据不对");
		_con_::put_line( 3, 2,14,   L"不过我跳过了它们");
    }
    else
    {
		_con_::put_line( 3, 1,12,   L"出了点小问题, 成绩读取失败了");
		_con_::put_line( 3, 2,14,   L"但是并不影响你玩, 对吗?");
    }
	_con_::put_line( 0, 3, 7, L"按任意键继续...");
	_getch();
}


// 成绩保存错误信息
inline void bad_save_s()
{
	_con_::clear_screen();
	_con_::put_line( 3, 1,12,   L"emmm, 坏了, 保存失败了");
	_con_::put_line( 3, 2,14,   L"哎呀不管了, 先祝贺你再说");
	_con_::put_line( 0, 3, 7, L"按任意键继续...");
	_getch();
}


// 皮肤错误信息 // 传是否是数据问题
inline void bad_skin(bool is_data)
{
	_con_::clear_screen();
    if (is_data)
    {
		_con_::put_line( 3, 1,12,   L"嘿, 这有皮肤不对劲");
		_con_::put_line( 3, 2,14,   L"虽然但是你应该只有在选皮肤时才能发现");
    }
    else
    {
		_con_::put_line( 3, 1,12,   L"噢, 我的上帝, 皮肤文件开不了");
		_con_::put_line( 3, 2,14,   L"所以, 我将以原始皮肤启动!");
    }
	_con_::put_line( 0, 3, 7, L"按任意键继续...");
	_getch();
}


// 关卡错误信息 // 传是否是数据问题
inline void bad_level(bool is_data)
{
	_con_::clear_screen();
    if (is_data)
    {
		_con_::put_line( 3, 1,12,   L"你这关卡不对吧");
    }
    else
    {
		_con_::put_line( 3, 1,12,   L"呃啊, 关卡文件打不开!");
    }
	_con_::put_line( 0, 2, 7, L"按任意键继续...");
	_getch();
}

}	// namespace _ui_

}	// namespace _push_boxes_
