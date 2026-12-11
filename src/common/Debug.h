#pragma once

#include <string>
#include <format>
#include <iostream>

#include <SDL3/SDL.h>

#include "Color.h"

class Debug
{
public:

	template<typename... Args>
	static void printf(std::format_string<Args...> format, Args&&... args)
	{
		std::string text = std::format(format, std::forward<Args>(args)...);
		std::cout << text << "\n";
	}

	static void print(const std::string& text)
	{
		std::cout << text << "\n";
	}
};