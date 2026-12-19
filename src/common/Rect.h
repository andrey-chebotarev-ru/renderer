#pragma once

#include "Common.h"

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

bool intersect(const Rect2i& a, const Rect2i& b, Rect2i& result);