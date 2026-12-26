#include <kotek.core.defines.static.os/include/kotek_core_defines_static_os.h>
#include "../include/kotek_memory_crt.h"
#include <cstdlib>
#include <cstring>
#include <string>

int main(int argc, char** argv)
{
	const bool leak = argc > 1 && std::strcmp(argv[1], "leak") == 0;
	const bool malloc_leak =
		argc > 1 && std::strcmp(argv[1], "malloc-leak") == 0;

	if (leak)
	{
		int* p_value = new int(42);
		*p_value = 43;
	}
	else if (malloc_leak)
	{
		void* p_value = std::malloc(23);
		std::memset(p_value, 1, 23);
	}
	else
	{
		{
			std::string text("OpenGL ES 3.1");
			std::string moved = std::move(text);
		}
		int* p_value = new int(7);
		delete p_value;
		void* p_memory = std::malloc(16);
		p_memory = std::realloc(p_memory, 1024);
		std::free(p_memory);
	}

	return 0;
}
