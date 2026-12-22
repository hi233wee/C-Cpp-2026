#pragma once // 头文件包含保护

#include "../../common/type.hpp"

#include <exception>
#include <iterator>
#include <iostream>
#include <stdexcept>
#include <string>
#include <typeinfo>
#include <source_location>


namespace _my_
{

// 错误信息
class my_error : public std::exception	// 继承 std::exception
{
private:
	std::string msg_;
public:
	explicit my_error(const std::string& msg,
		std::source_location l = std::source_location::current()) : msg_(msg
			+ "\n" + l.file_name() + " : " + std::to_string(l.line())) {}
	virtual ~my_error() noexcept = default;
	const char* what() const noexcept override	// 不能返回引用
	{
		return msg_.c_str();
	} // 签名不一致就偷偷生成新函数
};


// 类型取错
class my_bad_cast : public my_error
{
public:
	explicit my_bad_cast(const std::string& words, const std::string& type) : my_error(words + type) {}
}; // 初始化写 正确的类型名


// 下标越界
class my_out_of_range : public my_error
{
public:
	explicit my_out_of_range(const std::string& words, const ui64 size) : my_error(words + "我的大小: " + std::to_string(size)) {}
}; // 初始化写 正确的大小

}	// namespace _my_
