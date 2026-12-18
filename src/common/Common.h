#pragma once

#include <vector>
#include <string>
#include <assert.h>

using BoolList = std::vector<bool>;
using MightSeeTable = std::vector<BoolList>;
using VisBitsTable = std::vector<BoolList>;
using PVSTable = std::vector<BoolList>;
using StringList = std::vector<std::string>;
using IndicesList = std::vector<uint32_t>;

constexpr uint32_t invalidIdx = UINT32_MAX;

using pixel_t = uint16_t;
using color_t = uint16_t;

using pixel32_t = uint32_t;
using color32_t = uint32_t;

template<typename T>
struct Rect2
{
	Rect2(T x, T y, T w, T h) :
		x(x), y(y), w(w), h(h) {
	}

	Rect2() {
		x = y = w = h = 0;
	}

	T x;
	T y;
	T w;
	T h;

	
};

using Rect2i = Rect2<int>;
using Rect2f = Rect2<float>;