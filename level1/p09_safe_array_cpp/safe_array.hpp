#pragma once // 头文件包含保护

#include "../common/type.hpp"

#include <compare>
#include <concepts>
#include <cstring>
#include <exception>
#include <initializer_list>
#include <iterator>
#include <iostream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <typeinfo>
#include <utility>
#include <source_location>


namespace safe_array
{

// 错误信息 //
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

class my_bad_cast : public my_error	// 类型取错
{
public:
	explicit my_bad_cast(const std::string& words, const std::string& type) : my_error(words + type) {}
}; // 初始化写 正确的类型名

class my_out_of_range : public my_error	// 下标越界
{
public:
	explicit my_out_of_range(const std::string& words, const ui64 size) : my_error(words + "我的大小: " + std::to_string(size)) {}
}; // 初始化写 正确的大小


// my_any //
class my_any
{
private:

	// 抽象接口 //
	class Base
	{
	public:
		virtual ~Base() noexcept = default;

		virtual Base* clone() const = 0; // 复制一份

		virtual const std::type_info& type() const = 0; // 取类型

		virtual       void* addr()       noexcept = 0;
		virtual const void* addr() const noexcept = 0; // 取地址

		virtual bool operator == (const Base& other) const = 0;
		virtual std::partial_ordering operator <=> (const Base& other) const = 0;

		virtual std::ostream& operator << (std::ostream& os) const = 0;
	};

	// 具体存储 //
	template<class T> class Holder : public Base
	{
	private:
		T val_; // 不需要手动释放空间
	public:
		template<class... A> Holder(A&&... a) : val_(std::forward<A>(a)...) {} // 多种构造

		Holder* clone() const override { return new Holder(val_); }

		const std::type_info& type() const noexcept override { return typeid(T); }

			  void* addr()       noexcept override { return &val_; }
		const void* addr() const noexcept override { return &val_; }

		bool operator == (const Base& other) const override
		{
			if (type() != other.type()) { return 0; }

			if constexpr (std::equality_comparable<std::remove_cvref_t<T>>)
			{
				return val_ == cast_<const Holder&>(other).val_;
			}
			else if constexpr (std::is_trivially_copyable_v<T>)
			{
				return std::memcmp(&val_, &cast_<const Holder&>(other).val_, sizeof(T)) == 0;
			}
			return false;
		}

		std::partial_ordering operator <=> (const Base& other) const override
		{
			if (type() != other.type()) { return std::partial_ordering::unordered; }

			if constexpr (requires { val_ <=> val_; } )
			{
				return val_ <=> cast_<const Holder&>(other).val_;
			}
			else { return std::partial_ordering::unordered; }
		}

		std::ostream& operator << (std::ostream& os) const override
		{
			if constexpr (requires { os << val_; } ) { os << val_; }
			else { throw my_error(std::string(type().name()) + " 不支持 << 输出"); }

			return os;
		}
	};


	Base* p_ = nullptr; // 实际指向Holder

	template<class T, class... A> Base* make(A&&... a)
	{
		return new Holder<T>(std::forward<A>(a)...); // 造一个 Base*
	}

public:

	// 构造 //
	my_any(                   ) noexcept = default;                                    		// 空
	my_any(const my_any& other)          : p_(other.p_ ? other.p_->clone() : nullptr) {}	// 拷贝
	my_any(     my_any&& other) noexcept : p_(other.p_) { other.p_ = nullptr; }        		// 移动
	template<class T> requires (!std::is_same_v<std::decay_t<T>, my_any>)	// 防止 Holder<my_any> 无限递归
	my_any(T&& val) : p_(make<std::decay_t<T>>(std::forward<T>(val))) {}  // 自动匹配左右值 (不能多参)

	template<class T> my_any(std::initializer_list<T>) = delete; // 防止传入多参时隐式转换到这个, 可能出事

	template<class T, class... A> std::decay_t<T>& emplace(A&&... val)	// 多参构造, 直接返回引用, 方便外面操作
	{
		using TT = std::decay_t<T>;
		static_assert(!std::is_same_v<TT, my_any>, "把 any 存到 any 很好玩吗?"); // 防止出事

		Base* tmp = make<TT>(std::forward<A>(val)...);
		std::swap(p_, tmp);
		delete tmp;

		return *cast_<TT*>(p_->addr());
	}

	// 清空 //
	~my_any()    noexcept { delete p_; p_ = nullptr; }
	void clear() noexcept { delete p_; p_ = nullptr; }

	// 空否 //
	bool has_value() const noexcept { return p_ != nullptr; }

	// 交换 //
	friend void swap(my_any& a, my_any& b) noexcept { std::swap(a.p_, b.p_); } // 就只有指针

	// 类型 //
	const std::type_info& type() const
	{
		if(p_ == nullptr) { throw my_bad_cast("这是空的! ", "没有类型"); }

		return p_->type();
	}

	// 取值 //
	template<class T> friend const T& cast(const my_any& any)
	{
		if (typeid(T) != any.type()) { throw my_bad_cast("我的类型: ", any.type().name()); } // type() 里判空了

		return *cast_<const T*>(any.p_->addr());
	}

	template<class T> friend       T& cast(      my_any& any)
	{
		return const_cast<T&>( cast<T>( cast_<const my_any&>(any) ) );
	}

	template<class T> friend const T* cast(const my_any* any)
	{
		if (!any    ) { return nullptr; }
		if (!any->p_) { return nullptr; }
		if (typeid(T) != any->p_->type()) { return nullptr; }

		return cast_<const T*>(any->p_->addr());
	}

	template<class T> friend       T* cast(      my_any* any)
	{
		return const_cast<T*>( cast<T>( cast_<const my_any*>(any) ) );
	}

	template<class T> operator T() const { return cast<T>(*this); } // 类型转换, 在这相当于取值, 还有我把隐式转换开了

	// 赋值 //
	my_any& operator = (const my_any& other)	// 拷贝
	{
		if (this != &other)
		{
			my_any tmp(other); // tmp 离开后调 ~my_any()
			swap(*this, tmp); // 把原本的指针丢给 tmp 析构
		}
		return *this;
	}

	my_any& operator = (     my_any&& other) noexcept	// 移动
	{
		if (this != &other) { swap(*this, other); } // 同上

		return *this;
	}

	template<class T> requires (!std::is_same_v<std::decay_t<T>, my_any>)	// 防止 emplace<my_any>
	my_any& operator = (T&& val)	// 多种赋值 (除了多参)
	{
		emplace<std::decay_t<T>>(std::forward<T>(val));
		return *this;
	}

	// 判等 //
	friend bool operator == (const my_any& a, const my_any& b)
	{
		if ( a.p_ ==  b.p_) { return true; }
		if (!a.p_ || !b.p_) { return false; }
		return *a.p_ == *b.p_; // 因为这里拿不到类型
	}

	friend bool operator != (const my_any& a, const my_any& b) { return !(a == b); }

	// 比较 //
	friend std::partial_ordering operator <=> (const my_any& a, const my_any& b)
	{
		if (a.p_ == b.p_) { return std::partial_ordering::equivalent; }
		if (!a.p_) { return std::partial_ordering::less;    }
		if (!b.p_) { return std::partial_ordering::greater; }
		return *a.p_ <=> *b.p_; // 因为这里拿不到类型
	}

	// 输出 //
	friend std::ostream& operator << (std::ostream& os, const my_any& a)
	{
		if (!a.p_) { return os; }
		return *a.p_ << os; // 为什么要求成员函数的左操作数是本类对象
	}

	// 很多标准函数用这些就能带替, 只是麻烦点
	// 更多运算符不想加了, 老老实实 cast 吧
	// 没写小对象优化
};

template<class T, class... A>
	requires (!std::is_same_v<std::decay_t<T>, my_any> &&	// 不允许套 any
		(!std::is_same_v<std::decay_t<A>, my_any> && ...))
my_any make_my_any(A&&... a)	// 构造临时
{
	my_any tmp;
	tmp.emplace<std::decay_t<T>>(std::forward<A>(a)...);

	return tmp;
} // 呜呜呜, 放不进去


// my_vector //
template<class T> class my_vector
{
private:
	template<class It>
	static inline constexpr bool ValidIt = requires(It it)	// 模版约束
	{
		requires std::contiguous_iterator<It>; 					// 连续
		// 它同时也要满足下面注释掉的三个

		requires std::same_as<std::iter_value_t<It>, T>; 		// 类型同 T

		{ std::to_address(it) } -> std::convertible_to<const T*>;
		// 能还原成 const T* 地址

		// requires !std::is_integral_v<std::remove_cvref_t<It>>;	// 非整形

		// requires std::convertible_to<std::iter_reference_t<It>, const T&>;
		// 解引用 (*it) 能转成 const T&

		// requires std::same_as<std::remove_cvref_t<std::iter_reference_t<It>>, T>;
		// 非代理迭代器, 挡掉例如 *it 是 std::vector<bool>::reference 的
	};


	T* buf_ = nullptr;
	ui64 n_ = 0, cap_ = 0;

	void new_move(cui64 size, cui64 pos = 0, cui64 place = 0)	// 外面自己判断越界等等
	{
		T* tmp = new T[size]{};

		if (n_ > size) { n_ = size; }

		std::swap(buf_, tmp);
		for (ui64 i = pos; i < n_; ++i) { buf_[i + place] = std::move(tmp[i]); }
		for (ui64 i = 0; i < pos; ++i) { buf_[i] = std::move(tmp[i]); }
		delete[] tmp;

		cap_ = size;
	}

	// 将 pos 以后的右移 place, 新内存 // 千万别在调用前改 n_
	void grow(ui64 pos = 0, ui64 place = 0)
	{
		cui64 size = n_ + place;
		ui64 size_ = cap_ ? cap_ << 1 : 7;
		while (size_ < size) { size_ <<= 1; }
		new_move(size_, pos, place);
	}

public:

	// 构造 //
	my_vector(                      ) noexcept = default;
	my_vector(const my_vector& other)          : n_(other.n_), cap_(other.cap_)	// 拷贝
	{
		if(!cap_) { return; }

		buf_ = new T[cap_]{};
		for (ui64 i = 0; i < n_; ++i) { buf_[i] = other.buf_[i]; }
	}

	my_vector(     my_vector&& other) noexcept : n_(other.n_), cap_(other.cap_)	// 移动
	{
		buf_ = std::move(other.buf_);
		other.buf_ = nullptr;
		other.n_ = other.cap_ = 0; // 防止你作死传变量右值
	}

	my_vector(std::initializer_list<T> il) : cap_(il.size())	// {} 构造 (只能拷贝)
	{
		if (!cap_) { return; }

		buf_ = new T[cap_]{};
		for (const T& x : il) { buf_[n_++] = x; } // 这个语法真是太好用了
	}

	// 清空 //
	~my_vector() noexcept { delete[] buf_; buf_ = nullptr; }
	void clear() noexcept
	{
		delete[] buf_;
		buf_ = nullptr;
		n_ = cap_ = 0;
	}

	// 空否 //
	bool empty() const noexcept { return n_ == 0; }

	// 交换 //
	friend void swap(my_vector& a, my_vector& b) noexcept
	{
		std::swap(a.buf_, b.buf_);
		std::swap(a.n_  , b.n_  );
		std::swap(a.cap_, b.cap_);
	}

	// 大小 //
	ui64 size() const noexcept { return n_; }

	void resize(ci64 size)
	{
		if (size < 0) { throw my_error("改大小也不能为负啊"); }
		
		if (cast_<ui64>(size) != cap_) { new_move(size); } // 标准不改cap_
		n_ = size;
	}
	void resize(ci64 size, const T val)	// 填满 val
	{
		if (size < 0) { throw my_error("改大小也不能为负啊"); }

		if (cast_<ui64>(size) != cap_) { new_move(size); } // 标准不改cap_
		while (n_ < cast_<ui64>(size)) { buf_[n_++] = val; }
		n_ = size;
	}

	ui64 capacity() const noexcept { return cap_; }

	void reserve(ci64 size)
	{
		if (size < 0) { throw my_error("改大小也不能为负啊"); }

		if (cast_<ui64>(size) > cap_) { new_move(size); }
		if (cast_<ui64>(size) <=  n_) { new_move(n_  ); } // 标准 <n_ 不干
	}

	// 插入 //
	void in() { in(T{}); }

	void in(const T& val)
	{
		if (n_ == cap_) { grow(); }
		buf_[n_++] = val;
	}

	void in(     T&& val)
	{
		if (n_ == cap_) { grow(); }
		buf_[n_++] = std::move(val);
	}

	void in(ci64 pos, const T& val)
	{
		if (pos < 0 || cast_<ui64>(pos) > n_) { throw my_out_of_range("往哪插呢? ", n_); }

		T keep = val;	// 鬼知道你这值从哪来

		if (n_ == cap_) { grow(pos, 1); }
		else
		{
			for (ui64 i = n_; i > cast_<ui64>(pos); --i) { buf_[i] = std::move(buf_[i - 1]); }
		}
		++n_;
		buf_[pos] = std::move(keep);
	}

	void in(ci64 pos,      T&& val)
	{
		if (pos < 0 || cast_<ui64>(pos) > n_) { throw my_out_of_range("往哪插呢? ", n_); }

		T keep = std::move(val);

		if (n_ == cap_) { grow(pos, 1); }
		else
		{
			for (ui64 i = n_; i > cast_<ui64>(pos); --i) { buf_[i] = std::move(buf_[i - 1]); }
		}
		++n_;
		buf_[pos] = std::move(keep);
	}

	void in(ci64 pos, ci64 count, const T val)	// 反正拷贝这么多次就不引用了
	{
		if (count <= 0) { return; } // 我觉得还是静默好
		if (pos < 0 || cast_<ui64>(pos) > n_) { throw my_out_of_range("往哪插呢? ", n_); }

		cui64 to = pos + count;

		if (n_ + count > cap_) { grow(pos, count); }
		else
		{
			for (ui64 i = n_ + count - 1; i >= to; --i) { buf_[i] = std::move(buf_[i - count]); } // pos + count > 0
		}
		n_ += count;
		for (ui64 i = pos; i < to; ++i) { buf_[i] = val ; }
	}

	void in(std::initializer_list<T> il) { in(n_, il.begin(), il.end()); }

	void in(ci64 pos, std::initializer_list<T> il) { in(pos, il.begin(), il.end()); }


	template<class It1, class It2>	// 你要是敢传跨内存分配的你就敢 UB // 我默认你不是在内就是在外了
		requires ValidIt<It1> && ValidIt<It2>
	void in (ci64 pos, It1 begin, It2 end)	// end 是末尾 + 1
	{
		const T* src_b = std::to_address(begin);
		const T* src_e = std::to_address(end);

		if (src_e <= src_b) { return; } // 我觉得还是静默好
		if (pos < 0 || cast_<ui64>(pos) > n_) { throw my_out_of_range("往哪插呢? ", n_); }

		cui64 place = src_e - src_b;
		cui64 to = pos + place;

		const T* first = std::max(cast_<const T*>(buf_), src_b);	// 插入元素区间与容器元素区间交集
		const T*  last = std::min(cast_<const T*>(buf_ + n_), src_e);

		if (n_ + place > cap_)
		{
			if (first >= last)	// 没有交集
			{
				grow(pos, place);

				for (const T* i = src_b; i < src_e; ++i) { buf_[i - src_b + pos] = *i ; }

				n_ += place;
				return;
			}
			
			T* keep = new T[place]{};
			for (ui64 i = 0; i < place; ++i) { keep[i] = first[i]; }
			grow(pos, place);

			for (ui64 i = 0; i < place; ++i) { buf_[i + pos] = std::move(keep[i]); }

			n_ += place;
			delete[] keep;
			return;
		}

		first = std::max(cast_<const T*>(buf_ + pos), first);	// 插入元素区间与被影响区间交集

		if (first >= last)	// 没有交集
		{
			n_ += place;
			for (ui64 i = n_ - 1; i >= to; --i) { buf_[i] = std::move(buf_[i - place]); }

			for (const T* i = src_b; i < src_e; ++i) { buf_[i - src_b + pos] = *i ; }
			return;
		}

		cui64 kl = last - first;
		T* keep = new T[kl]{};
		for (ui64 i = 0; i < kl; ++i) { keep[i] = first[i]; }

		n_ += place;
		for (ui64 i = n_ - 1; i >= to; --i) { buf_[i] = std::move(buf_[i - place]); }

		for (const T* i = src_b; i < first; ++i) { buf_[i - src_b + pos] = *i ; }
		for (const T* i = first; i < last; ++i) { buf_[i - src_b + pos] = std::move(keep[i - first]); }

		delete[] keep;
	}

	// 清除 //
	void out()	// 末尾
	{
		if (!n_) { throw my_error("空的你还删"); }

		buf_[--n_] = T{};
	}

	void out(ci64 pos)	// 位置
	{
		if (pos < 0 || cast_<ui64>(pos) >= n_) { throw my_out_of_range("想删哪呢? ", n_); }

		--n_;
		for (ui64 i = pos; i < n_; ++i) { buf_[i] = std::move(buf_[i + 1]); }
		buf_[n_] = T{};
	}

	void out(ci64 left, ci64 right)	// 区间
	{
		if (right < left) { return; } // 我觉得还是静默好
		if (left < 0 || cast_<ui64>(right) >= n_) { throw my_out_of_range("想删哪呢? ", n_); }

		const ui64 empty = right - left + 1;

		n_ -= empty;
		for (ui64 i = left; i < n_; ++i) { buf_[i] = std::move(buf_[i + empty]); }
		for (ui64 i = 0; i < empty; ++i) { buf_[n_ + i] = T{} ; }
	}

	// 指针 //
	T*       begin()       noexcept { return buf_;      }
	const T* begin() const noexcept { return buf_;      }
	T*         end()       noexcept
	{
		if (buf_ == nullptr) { return nullptr; }
		return buf_ + n_;
	}
	const T*   end() const noexcept
	{
		if (buf_ == nullptr) { return nullptr; }
		return buf_ + n_;
	}

	// 下标 //
	T& operator [] (ci64 pos)	// 不写 at() 了
	{
		if (pos < 0 || cast_<ui64>(pos) >= n_) { throw my_out_of_range("下标越界 ", n_); }
		return buf_[pos];
	}

	const T& operator [] (ci64 pos) const
	{
		if (pos < 0 || cast_<ui64>(pos) >= n_) { throw my_out_of_range("下标越界 ", n_); }
		return buf_[pos];
	}

	// 赋值 //
	my_vector& operator = (const my_vector& other)
	{
		if (this != &other)
		{
			my_vector tmp(other);
			swap(*this, tmp); // 同 my_any
		}
		return *this;
	}

	my_vector& operator = (     my_vector&& other) noexcept
	{
		if (this != &other) { swap(*this, other); } // 我去, 你传变量右值有惊喜
		return *this;
	}

	// 判等 //
	friend bool operator == (const my_vector& a, const my_vector& b)
	{
		if (a.n_ != b.n_) { return false; }
		if (a.n_ == 0) { return true; }

		if constexpr (std::equality_comparable<T>)	// 有 == 就逐项比
		{
			for (ui64 i = 0; i < a.n_; ++i) { if (!(a[i] == b[i])) { return false; } }
			return true;
		}
		else if constexpr (std::is_trivially_copyable_v<T>)	// 无 == 但可按字节比
		{
			return std::memcmp(a.buf_, b.buf_, static_cast<size_t>(a.n_) * sizeof(T)) == 0;
		}
		else
		{
			return false;
		}
	}

	friend bool operator != (const my_vector& a, const my_vector& b) { return !(a == b); }

	// 比较 //
	friend std::partial_ordering operator <=> (const my_vector& a, const my_vector& b)
	{
		const ui64 mn = (a.n_ < b.n_) ? a.n_ : b.n_;
		if (!mn) { return a.n_ <=> b.n_; }

		if constexpr (requires { a[0] <=> a[0]; } )	// 尝试有没有比较
		{
			for (ui64 i = 0; i < mn; ++i)
			{
				if (auto o = (a[i] <=> b[i]); o != 0) { return o; } // 这里隐式转换了
			}
		}
		else { return std::partial_ordering::unordered; }
		return a.n_ <=> b.n_; // 这里隐式转换了
	}

	// 输出 //
	friend std::ostream& operator << (std::ostream& os, const my_vector& v)
	{
		os << "{ ";
		if(v.n_) { os << v.buf_[0]; }
		for (ui64 i = 1; i < v.n_; ++i) { os << " , " << v.buf_[i]; }
		os << " }";

		return os;
	}

	// 下标, 大小传入都不能用 unsigned
	// 一堆无符号比较已经拦了 <0 的情况, 但是没转类型
	// 定义时实例化天然挡不同类型操作
	// out 内存释放晚
	// 很多标准函数用这些就能带替, 只是麻烦点
	// 把指针当迭代器应该没问题
};
// 把 my_vector 套在 my_any 外面就是 safe_array 了
// 虽然但是 my_vector 本身就是传统 safe_array
}	// namespace safe_array
