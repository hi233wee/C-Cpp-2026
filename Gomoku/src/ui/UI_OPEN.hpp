#pragma once


#include "core/DEF.hpp"
#include "core/TYPE.hpp"
#include "ui/ui.hpp"
#include "ui/event.hpp"
#include "ui/font.hpp"
#include "ui/icon.hpp"

#include <SFML/Graphics.hpp>
#include <cmath>
#include <cstdint>


// windows.h 会在全局定义 SIZE / Rectangle, 和 core/DEF , ui_type 撞名
// 只声明用到的 Win10+ API, 调用约定按 __stdcall, x86/x64 都链接 user32.lib
#ifdef _WIN32
extern "C" __declspec(dllimport)  i32 __stdcall SetProcessDpiAwarenessContext(void* ctx);
extern "C" __declspec(dllimport) ui32 __stdcall GetDpiForSystem();
extern "C" __declspec(dllimport) ui32 __stdcall GetDpiForWindow(void* hwnd);

// 窗口子类化用 user32 的两个导出 (32 位没有 SetWindowLongPtrW, 它只是宏, 这里照做)
// WNDPROC 的返回值 / 两个消息参数在 Win32 里都是指针宽度, 所以统一用 intptr 家族
using WndProcPtr = std::intptr_t;
extern "C" __declspec(dllimport) WndProcPtr __stdcall CallWindowProcW(
	WndProcPtr prev, void* hwnd, ui32 msg, std::uintptr_t wparam, std::intptr_t lparam);
extern "C" __declspec(dllimport) i32 __stdcall SetWindowPos(
	void* hwnd, void* insert_after, i32 x, i32 y, i32 cx, i32 cy, ui32 flags);
#ifdef _WIN64
extern "C" __declspec(dllimport) WndProcPtr __stdcall SetWindowLongPtrW(
	void* hwnd, i32 index, WndProcPtr proc);
#else
extern "C" __declspec(dllimport) i32 __stdcall SetWindowLongW(void* hwnd, i32 index, i32 proc);
#endif
#endif

#ifdef GOMOKU_FONT_EMBED
#include "ui/font_data.hpp"	// 由 tools/asset/make_font_header.cpp 生成
#endif


namespace _app_
{

#ifdef _WIN32
// 只用到这几个数值, 避免 include windows.h (它的 SIZE / Rectangle 会和 ui_type 撞名)
inline constexpr ui32 WM_DPICHANGED  = 0x02E0u;
inline constexpr i32  GWLP_WNDPROC   = -4;
inline constexpr ui32 SWP_NOZORDER   = 0x0004u;
inline constexpr ui32 SWP_NOACTIVATE = 0x0010u;


struct WinRect
{
	i32 left;
	i32 top;
	i32 right;
	i32 bottom;
};

inline WndProcPtr g_prev_wndproc = 0;	// SFML 的原始 WndProc

inline constexpr f32 clamp_scale(f32 s) { return s < 1.f ? 1.f : (s > 3.f ? 3.f : s); }

inline void make_dpi_aware()
{
	SetProcessDpiAwarenessContext(
		reinterpret_cast<void*>(cast_<std::intptr_t>(-4)));	// PER_MONITOR_AWARE_V2
}

inline f32 system_dpi_scale()
{
	cui32 dpi = GetDpiForSystem();
	return dpi ? cast_<f32>(dpi) / 96.f : 1.f;
}

// 窗口实际所在显示器的缩放 (Win10 1607+), 取不到就退回传进来的系统值
inline f32 window_dpi_scale(void* hwnd, cf32 fallback)
{
	cui32 dpi = hwnd ? GetDpiForWindow(hwnd) : 0u;
	return dpi ? cast_<f32>(dpi) / 96.f : fallback;
}


inline WndProcPtr set_wndproc(void* hwnd, WndProcPtr proc)
{
#ifdef _WIN64
	return SetWindowLongPtrW(hwnd, GWLP_WNDPROC, proc);
#else
	return cast_<WndProcPtr>(SetWindowLongW(hwnd, GWLP_WNDPROC, cast_<i32>(proc)));
#endif
}


// WM_DPICHANGED 处理: 先写 _ui_::g_dpi, 再按 Windows 建议的 rect 挪窗口
// 顺序不能反, SetWindowPos 会立刻产生 WM_SIZE → SFML Resized 事件,
// 那条通路 (_ui_::resize) 必须已经用上新比例, 版面才不会按旧比例算错
// 全程不碰 SFML 的事件队列, 也不新增第二条重排路径
inline void on_dpi_changed(void* hwnd, std::uintptr_t wparam, std::intptr_t lparam)
{
	// wParam 低 16 位 = 新 DPI x, 高 16 位 = 新 DPI y
	cf32 sx = clamp_scale(cast_<f32>(wparam & 0xFFFFu) / 96.f);
	cf32 sy = clamp_scale(cast_<f32>((wparam >> 16) & 0xFFFFu) / 96.f);
	_ui_::g_dpi = Vec2f(sx, sy);

	// 换了比例要重算, 必须先于下面的 SetWindowPos
	_ui_::apply_min_size(_ui_::g_window, sx > sy ? sx : sy);

	// lParam 是 Win32 RECT* (建议的窗口位置 + 物理尺寸, 含非客户区)
	if (lparam != 0)
	{
		WinRect const* r = reinterpret_cast<WinRect const*>(lparam);
		ci32 w = r->right - r->left;
		ci32 h = r->bottom - r->top;
		if (w > 0 && h > 0)
		{
			SetWindowPos(hwnd, nullptr, r->left, r->top, w, h,
				SWP_NOZORDER | SWP_NOACTIVATE);
			return;
		}
	}

	// 防御: lParam 为空 / 建议尺寸为 0 —— 不挪窗, 用 SFML 自己的客户区尺寸按新比例重排
	// 用 g_window.getSize() 而不是 GetWindowRect: SFML 的尺寸就是客户区
	// GetWindowRect 含边框, 换算出的逻辑尺寸会偏大
	_ui_::resize(_ui_::g_window.getSize());
}


inline std::intptr_t __stdcall dpi_wnd_proc(
	void* hwnd, cui32 msg, std::uintptr_t wparam, std::intptr_t lparam)
{
	if (msg == WM_DPICHANGED) { on_dpi_changed(hwnd, wparam, lparam); }

	// 其余消息 (包括 WM_DPICHANGED 本身) 原样交给 SFML 的原始 WndProc
	// 转交是安全的: SFML 3.1 的 WndProc 没有 WM_DPICHANGED 分支
	// 最终落到 DefWindowProc, 而 DefWindowProc 对该消息是空操作, 不会重复 SetWindowPos
	return CallWindowProcW(g_prev_wndproc, hwnd, msg, wparam, lparam);
}


// 建窗后装一次, 进程生命周期内不再拆
// 选 GWLP_WNDPROC + CallWindowProcW 而不是 comctl32 的 SetWindowSubclass, 理由:
// 1. user32 本来就在链接行里 (这个文件已经用了它的 DPI API), comctl32 要多改
//      vcxproj / CMakeLists / build_single.ps1 三处构建配置, 收益不值这个风险
// 2. SFML 不做子类化, 我们是这个 HWND 唯一的子类化者, 且装完不拆,
//      「保存的原始 proc 被第三方覆盖」这条经典风险在这里不成立
// 3. CallWindowProcW 把未处理的消息原样送回原始 WndProc, 语义完全不变
inline bool install_dpi_hook(void* hwnd)
{
	if (g_prev_wndproc != 0) { return true; }
	if (!hwnd) { return false; }

	g_prev_wndproc = set_wndproc(hwnd, reinterpret_cast<WndProcPtr>(&dpi_wnd_proc));
	return g_prev_wndproc != 0;
}
#endif	// _WIN32


inline void init()
{
	f32 dpi_scale = 1.f;

#ifdef _WIN32
	make_dpi_aware();
	dpi_scale = clamp_scale(system_dpi_scale());	// 先用系统值猜一个, 建窗后按窗口所在屏校正
#endif

	_ui_::g_dpi = Vec2f(dpi_scale, dpi_scale);
	_ui_::g_window = _ui_::get_window(dpi_scale);

#ifdef _WIN32
	// 建窗后按「窗口实际所在显示器」的 DPI 定尺寸
	// 混合 DPI 多显示器下 GetDpiForSystem 给的是系统/主屏值
	// 窗口落到别的屏上首次启动就会错
	void* const hwnd = _ui_::g_window.getNativeHandle();
	install_dpi_hook(hwnd);

	cf32 win_scale = clamp_scale(window_dpi_scale(hwnd, dpi_scale));
	if (win_scale != dpi_scale)
	{
		_ui_::g_dpi = Vec2f(win_scale, win_scale);

		_ui_::g_window.setSize(Vec2u(cast_<ui32>(std::lround(_ui_::WINDOW_W * win_scale)),
			cast_<ui32>(std::lround(_ui_::WINDOW_H * win_scale))));
		_ui_::apply_min_size(_ui_::g_window, win_scale);
	}
#endif

	_ui_::resize(_ui_::g_window.getSize());
	_ui_::apply_icon();

	// 居中
	const Vec2u screen = sf::VideoMode::getDesktopMode().size;
	const Vec2u size = _ui_::g_window.getSize();
	ci32 x = (cast_<i32>(screen.x) - cast_<i32>(size.x)) / 2;
	ci32 y = (cast_<i32>(screen.y) - cast_<i32>(size.y)) / 2;
	_ui_::g_window.setPosition(Vec2i(x < 0 ? 0 : x, y < 0 ? 0 : y));

#ifdef GOMOKU_FONT_EMBED
	_ui_::g_font_mem = _ui_::_font_data_::DATA;
	_ui_::g_font_mem_size = _ui_::_font_data_::SIZE;
#endif
	_ui_::load_font();
}


inline bool window_open()
{
	return _ui_::g_window.isOpen();
}

inline void close()
{
	_ui_::g_window.close();
}

inline Event poll()
{
	return _ui_::poll_ui();
}

inline Event hover()
{
	return _ui_::poll_hover();
}

// AI 思考期间用户可能会乱点
// 关窗和缩放保留
inline void discard_events()
{
	while (auto event = _ui_::g_window.pollEvent())
	{
		if (event->is<sf::Event::Closed>()) { _ui_::g_window.close(); }
		else if (auto* resized = event->getIf<sf::Event::Resized>())
		{
			_ui_::resize(resized->size);
		}
	}
}

inline void draw()
{
	_ui_::draw_screen();
}

inline void draw_hover(i16 x, i16 y, ui8 color)
{
	_ui_::draw_hover_stone(x, y, color);
}

inline void draw_result(ui8 winner)
{
	_ui_::draw_text(winner == 3 ? "平局" : (winner == 1 ? "黑棋胜" : "白棋胜"));
}

inline void present()
{
	_ui_::g_window.display();
}

}	// namespace _app_
