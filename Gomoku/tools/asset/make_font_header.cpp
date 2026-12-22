// 工具: 把 TTF 写成 C++ 头文件, 供字体内嵌版把字体编进程序.
//
//   make_font_header [字体. ttf] [输出. hpp]
//   默认: tools\asset\msyh.ttf -> ui/font_data.hpp
//
// 生成的是 _ui_::_font_data_::DATA / SIZE,UI_OPEN.hpp 在 GOMOKU_FONT_EMBED 下直接用.

#include <cstddef>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>


int main(int argc, char** argv)
{
	std::string input = argc > 1 ? argv[1] : "tools\\asset\\msyh.ttf";
	std::string output = argc > 2 ? argv[2] : "ui/font_data.hpp";

	std::ifstream in(input, std::ios::binary);
	if (!in)
	{
		std::fprintf(stderr, "open failed: %s\n", input.c_str());
		return 1;
	}

	std::vector<unsigned char> data(
		(std::istreambuf_iterator<char>(in)),
		std::istreambuf_iterator<char>());
	if (data.empty())
	{
		std::fprintf(stderr, "empty file: %s\n", input.c_str());
		return 1;
	}

	std::ofstream out(output, std::ios::binary);
	if (!out)
	{
		std::fprintf(stderr, "write failed: %s\n", output.c_str());
		return 1;
	}

	out << "#pragma once\n\n"
		<< "// 由 win/make_font_header.cpp 生成，不要手改。\n"
		<< "#include <cstddef>\n\n"
		<< "namespace _ui_::_font_data_\n{\n"
		<< "\tinline const unsigned char DATA[] = {\n";

	constexpr std::size_t PER_LINE = 16;
	for (std::size_t i = 0; i < data.size(); ++i)
	{
		if (i % PER_LINE == 0) { out << "\t\t"; }
		char buf[8];
		std::snprintf(buf, sizeof(buf), "0x%02x", data[i]);
		out << buf;
		if (i + 1 != data.size()) { out << ','; }
		if (i % PER_LINE == PER_LINE - 1 || i + 1 == data.size()) { out << '\n'; }
		else { out << ' '; }
	}

	out << "\t};\n\n"
		<< "\tinline constexpr std::size_t SIZE = sizeof(DATA);\n"
		<< "}\n";

	std::printf("wrote %s (%zu bytes)\n", output.c_str(), data.size());
	return 0;
}
