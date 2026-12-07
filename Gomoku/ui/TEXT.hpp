#pragma once

#include <SFML/Graphics.hpp>
#include <cstddef>
#include <iostream>

#include "ui/WINDOW.hpp"


inline sf::Font FONT;
inline constexpr char PATH[] = "simkai.ttf";

// 单文件版会把字体塞进 exe 资源，这里留一个内存入口
inline const void* g_font_mem = nullptr;
inline std::size_t g_font_mem_size = 0;

// 加载字体：优先用内嵌数据，没有就退回同目录文件
inline void load_font()
{
	bool ok = false;

	if (g_font_mem && g_font_mem_size > 0)
	{
		ok = FONT.openFromMemory(g_font_mem, g_font_mem_size);
	}
	if (!ok)
	{
		ok = FONT.openFromFile(PATH);
	}
	if (!ok)
	{
		std::cerr << "Failed to load font (embedded / " << PATH << ")" << std::endl;
	}
}

// 终局提示：棋盘中央的卡片
inline void draw_text(const char* text)
{
	constexpr float SIDE_F = 602.f;      // 与 GUI.hpp 的 SIDE 一致
	constexpr float CX = SIDE_F / 2.f;
	constexpr float CY = SIDE_F / 2.f;

	// 压暗整个棋盘
	static sf::RectangleShape mask{ sf::Vector2f(SIDE_F, SIDE_F) };
	mask.setPosition(sf::Vector2f(0.f, 0.f));
	mask.setFillColor(sf::Color(6, 14, 10, 150));
	g_window.draw(mask);

	sf::Text title(FONT, text, 40);
	sf::FloatRect box = title.getLocalBounds();

	const float pad_x = 42.f;
	const float card_w = box.size.x + pad_x * 2.f;
	const float card_h = 96.f;

	static sf::RectangleShape card{ sf::Vector2f(1.f, 1.f) };
	card.setSize(sf::Vector2f(card_w, card_h));
	card.setPosition(sf::Vector2f(CX - card_w / 2.f, CY - card_h / 2.f));
	card.setFillColor(sf::Color(12, 26, 19, 245));
	card.setOutlineColor(sf::Color(79, 208, 138, 200));
	card.setOutlineThickness(2.f);
	g_window.draw(card);

	title.setFillColor(sf::Color(79, 208, 138));
	title.setPosition(sf::Vector2f(
		CX - box.size.x / 2.f - box.position.x,
		CY - box.size.y / 2.f - box.position.y - 6.f));
	g_window.draw(title);

	// 下面一条细进度线，作为视觉收尾
	static sf::RectangleShape rule{ sf::Vector2f(1.f, 2.f) };
	rule.setSize(sf::Vector2f(card_w * 0.55f, 2.f));
	rule.setPosition(sf::Vector2f(CX - card_w * 0.275f, CY + card_h / 2.f - 18.f));
	rule.setFillColor(sf::Color(79, 208, 138, 120));
	g_window.draw(rule);
}
