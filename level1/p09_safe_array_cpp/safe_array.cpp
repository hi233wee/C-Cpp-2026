#include "show/safe_array_show.hpp"


int main()	// main() 必须放全局命名空间里
{
	return safe_array::show::run();
}

// 把 my_vector 套在 my_any 外面就是 safe_array 了
// 虽然但是 my_vector 本身就是传统 safe_array