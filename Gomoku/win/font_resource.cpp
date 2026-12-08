// 单文件版专用：把字体作为 RCDATA 资源嵌进 exe，运行时取指针交给 sf::Font。
// DPI 两个构建都要；字体资源那段只在 -DGOMOKU_SINGLE_FILE 时有调用者。
#include <windows.h>

#include <cstddef>

#include "core/TYPE.hpp"

// 只声明这两个变量，不引 ui/font.hpp（它会带进 SIZE / Rectangle / min，和 windows.h 撞名）
namespace ui
{
    extern const void* g_font_mem;
    extern std::size_t g_font_mem_size;
}

extern "C" void gomoku_make_dpi_aware()
{
    // 高 DPI 下让窗口按真实像素创建, 配合逻辑视图保证内容不被裁掉
    SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
}

extern "C" float gomoku_dpi_scale()
{
    const UINT dpi = GetDpiForSystem();
    return dpi ? cast_<f32>(dpi) / 96.f : 1.f;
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

    ui::g_font_mem = data;
    ui::g_font_mem_size = cast_<std::size_t>(size);
}
