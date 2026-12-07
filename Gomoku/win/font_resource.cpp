// 单文件版专用：把字体作为 RCDATA 资源嵌进 exe，运行时取指针交给 sf::Font。
// 只在 -DGOMOKU_SINGLE_FILE 时参与编译，普通构建不需要这个文件。
#include <windows.h>

#include "ui/FONT_DATA.hpp"

extern "C" void gomoku_make_dpi_aware()
{
    // 高 DPI 下让窗口按真实像素创建, 配合逻辑视图保证内容不被裁掉
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
}

extern "C" float gomoku_dpi_scale()
{
    const UINT dpi = GetDpiForSystem();
    return dpi ? float(dpi) / 96.f : 1.f;
}

extern "C" void gomoku_load_embedded_font()
{
    HMODULE mod = GetModuleHandleW(nullptr);
    HRSRC res = FindResourceW(mod, MAKEINTRESOURCEW(1), MAKEINTRESOURCEW(10));
    if (!res) { return; }

    HGLOBAL mem = LoadResource(mod, res);
    if (!mem) { return; }

    void* data = LockResource(mem);
    DWORD size = SizeofResource(mod, res);
    if (!data || size == 0) { return; }

    g_font_mem = data;
    g_font_mem_size = static_cast<std::size_t>(size);
}
