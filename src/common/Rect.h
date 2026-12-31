#pragma once

#include "Common.h"

template<typename T, T defaultValue>
struct Rect2
{
	Rect2(T x, T y, T w, T h) :
		x(x), y(y), w(w), h(h) {
	}

	Rect2() {
		x = y = w = h = defaultValue;
	}

	bool pointInside(T x, T y) const
	{
		const T x1 = this->x;
		const T x2 = this->x + this->w;
		const T y1 = this->y;
		const T y2 = this->y + this->h;

		return (x >= x1 && x < x2 && y >= y1 && y < y2);
	}

	bool operator == (const Rect2& rect) {
		return (this->x == rect.x && this->y == rect.y && this->w == rect.w && this->h == rect.h);
	}

	bool operator != (const Rect2& rect) {
		return !(*this == rect);
	}

	T x;
	T y;
	T w;
	T h;
};

using Rect2i = Rect2<int, 0>;
using Rect2f = Rect2<float, 0.0f>;

bool intersect(const Rect2i& a, const Rect2i& b, Rect2i& result);