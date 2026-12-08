#pragma once

#include <cstdint>
#include <vector>
#include <algorithm>

#include "Span.h"

#include "common/Common.h"
#include "common/Surface.h"

class SpanBuffer
{
public:

	explicit SpanBuffer(size_t screenWidth, size_t screenHeight);

	~SpanBuffer();

	void clear();
	
	bool processSpan(const Span& span, const CachedSurface* surfPtr, uint8_t mipLevel, SpanList& spans);

	bool isDone();

	// Количество занятых строк
	size_t occupiedRowCount = 0;

private:

	struct EmptyInterval
	{
		int x1, x2;
		uint32_t nextIdx = invalidIdx;
	};

	enum class SubResult
	{
		Absorbed, // Полностью поглащен
		ClipLeft, // Обрезан слева
		ClipRight, // Обрезан справа
		Divided // Разделен на два
	};

	size_t addInterval(const EmptyInterval& eint);

	SubResult subtract(const Span& span, EmptyInterval& first, EmptyInterval& second);

	size_t screenWidth;
	size_t screenHeight;

	std::vector<EmptyInterval> intervals;
	size_t* rowHeads;

	
};