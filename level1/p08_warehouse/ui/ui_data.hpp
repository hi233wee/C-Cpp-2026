#pragma once

#include "../../common/console.hpp"
#include "../../common/tools.hpp"

#include <string>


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


inline void bad_check(std::string &name)
{
    _con_::put_line(2, 2, 15, L"? 哪来这么多库存?");
    _con_::put_line(2, 3, 15, L"是叫 ");
    _con_::put_line(7, 3, 14, to_wide(name));
    _con_::put_line(2, 4, 15, L"我直接删掉!");
    _con_::then();
}


// 库存打不开
inline void bad_load()
{
    _con_::put_line( 8, 1, 11, L"我很不幸地告诉你,");
    _con_::then( 0, 2, 11);
    _con_::put_line( 8, 2, 11, L"仓库打开失败了. ");
    _con_::then( 0, 3, 11);
    _con_::put_line( 8, 3, 11, L"不知道是什么杀毒软件把钥匙夺走了, ");
    _con_::then( 0, 4, 11);
    _con_::put_line( 8, 4, 11, L"还是你没给我钥匙. ");
    _con_::then( 0, 5, 11);
    _con_::put_line( 8, 5, 11, L"建议你把我加入信任名单. ");
    _con_::then( 0, 6, 11);
    _con_::put_line( 8, 6, 11, L"不过如果你连仓库都没有, ");
    _con_::then( 0, 7, 11);
    _con_::put_line( 8, 7, 11, L"别来找我. ");
    _con_::then( 0, 8, 11);
}


// 保存失败
inline void bad_save()
{
    _con_::put_line( 8, 1, 11, L"要是你看见这句话了, 说明你很幸运, ");
    _con_::then( 0, 2, 11);
    _con_::put_line( 8, 2, 11, L"因为你保存失败了. ");
    _con_::then( 0, 3, 11);
    _con_::put_line( 8, 3, 11, L"你之前的操作全白费了. ");
    _con_::then( 0, 4, 11);
    _con_::put_line( 8, 4, 11, L"这就像你的文档没有保存, 突然就停电了. ");
    _con_::then( 0, 5, 11);
    _con_::put_line( 8, 5, 11, L"当然如果你不是台式机就没有事. ");
    _con_::then( 0, 6, 11);
    _con_::put_line( 8, 6, 11, L"至于为什么不是每次操作完就保存, ");
    _con_::then( 0, 7, 11);
    _con_::put_line( 8, 7, 11, L"你问老师去. ");
    _con_::then( 0, 8, 11);
}


// 重置结果
inline void reset_result(bool ok)
{
    if (ok) { _con_::put_line( 0, 7,11, L"  OK啊, 也是完成了. "); }
    else    { _con_::put_line( 0, 7,11, L"  我去, 居然失败了. "); }
}


// 进仓太多
inline void in_too_much(bool overflow)
{
    if (overflow)
    {
        _con_::put_line(15,17,12, L"爆仓了!"); // 接着确认界面
    }
    else
    {
        _con_::put_line(15,17,12, L"你这天文数字呢?"); // 接着确认界面
    }
    _con_::then( 0, 18, 7);
}


// 出空物品
inline void out_empty()
{
    _con_::put_line(15,17,12, L"东西都没有你出个蛋"); // 接着确认界面
    _con_::then( 0, 18, 7);
}

}   // namespace _ui_

}   // namespace _warehouse_
