#pragma once

#include "../../common/console.hpp"

#include <cstdio>


namespace _warehouse_
{

namespace _ui_
{

// 库存数据坏行
inline void bad_data()
{
	_con_::put_line(2, 2, 14, L"库存文件, 你不对劲");
	_con_::put_line(2, 3, 12, L"有坏行!");
	_con_::put_line(2, 4, 15, L"但是我帮你跳过了哈");
	_con_::then();
}


// 库存打不开
inline void bad_load()
{
	_con_::set_color( 0,11);
	std::printf("\n\t我很不幸地告诉你,\n");					_con_::then();
	std::printf("\t仓库打开失败了. \n");					_con_::then();
	std::printf("\t不知道是什么杀毒软件把钥匙夺走了, \n");	_con_::then();
	std::printf("\t还是你没给我钥匙. \n");					_con_::then();
	std::printf("\t建议你把我加入信任名单. \n");			_con_::then();
	std::printf("\t不过如果你连仓库都没有, \n");			_con_::then();
	std::printf("\t别来找我. \n");
}


// 保存失败
inline void bad_save()
{
	_con_::set_color( 0,11);
	std::printf("\n\t要是你看见这句话了, 说明你很幸运, \n");	_con_::then();
	std::printf("\t因为你保存失败了. \n");						_con_::then();
	std::printf("\t你之前的操作全白费了. \n");					_con_::then();
	std::printf("\t这就像你的文档没有保存, 突然就停电了. \n");	_con_::then();
	std::printf("\t当然如果你不是台式机就没有事. \n");			_con_::then();
	std::printf("\t至于为什么不是每次操作完就保存, \n");		_con_::then();
	std::printf("\t你问老师去. \n");
	_con_::set_color( 0, 7);
}


// 重置结果
inline void reset_result(bool ok)
{
	if (ok) { _con_::put_line( 0, 7,11, L"  OK啊, 也是完成了. "); }
	else    { _con_::put_line( 0, 7,11, L"  我去, 居然失败了. "); }
}

}	// namespace _ui_

}	// namespace _warehouse_
