#include "Rect.h"

bool intersect(const Rect2i& a, const Rect2i& b, Rect2i& result)
{
	const int x1 = std::max(a.x, b.x);
	const int y1 = std::max(a.y, b.y);

	const int x2 = std::min(a.x + a.w, b.x + b.w);
	const int y2 = std::min(a.y + a.h, b.y + b.h);

	result = Rect2i(
		x1, y1,
		std::max(0, x2 - x1),
		std::max(0, y2 - y1)
	);

	return (result.w > 0 && result.h > 0);
}