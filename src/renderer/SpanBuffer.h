#pragma once

#include <cstdint>
#include <vector>
#include <algorithm>

#include "Span.h"

constexpr uint32_t invalidIdx = UINT32_MAX;

struct EmptyInterval
{
	int x1, x2;
	size_t nextIdx;
};

class SpanBuffer
{
public:

	explicit SpanBuffer(size_t screenWidth, size_t screenHeight)
		: screenWidth(screenWidth), screenHeight(screenHeight) {
		rowHeads = reinterpret_cast<size_t*>(std::malloc(screenHeight * sizeof(size_t)));
	}

	~SpanBuffer() {
		free(rowHeads);
	}

	void clear()
	{
		intervals.clear();
		
		for (int rowIdx = 0; rowIdx < screenHeight; rowIdx++) {
			rowHeads[rowIdx] = addInterval({ .x1 = 0, .x2 = (int)screenWidth,  .nextIdx = invalidIdx});
		}
	}

	/*
	* Прогоняет спан через соответствующую строку и, если надо, сразу обрезает
	* Возвращает false если нет свободного интервала
	*/
	template<typename EmitFunc>
	bool processSpan(const Span& span, EmitFunc&& emit)
	{
		const int y = span.y;

		uint32_t prevIdx = invalidIdx;
		uint32_t curIdx = rowHeads[y];

		bool visible = false;

		while (curIdx != invalidIdx) {

			EmptyInterval& eint = intervals[curIdx];

			const uint32_t nextIdx = eint.nextIdx;

			// Все последующие интервалы правее спана
			if (eint.x1 >= span.x2) {
				break;
			}

			// Интервал находится левее спана
			if (eint.x2 <= span.x1) {
				prevIdx = curIdx;
				curIdx = nextIdx;
				continue;
			}

			int x1 = std::max(span.x1, eint.x1);
			int x2 = std::min(span.x2, eint.x2);

			Span clipped = span;

			int offset = x1 - span.x1;

			// Корректируем текстурные координаты
			clipped.uzStart += span.uzStep * offset;
			clipped.vzStart += span.vzStep * offset;
			clipped.izStart += span.izStep * offset;

			// Обновляем размеры спана
			clipped.x1 = x1;
			clipped.x2 = x2;

			emit(clipped);
			visible = true;

			EmptyInterval eint2;

			SubResult res = subtract(span, eint, eint2);

			// Интервал полностью поглащен - предыдущий интервал должен ссылаться на следующий
			if (res == SubResult::Absorbed) {

				// Поглащен единственный интервал
				if (prevIdx == invalidIdx) {
					rowHeads[y] = nextIdx;
				}
				else {
					intervals[prevIdx].nextIdx = nextIdx;
				}

				curIdx = nextIdx;
			}
			// Интервал разделен надвое - добавляем новый, текущий будет ссылаться на него, а новый - на следующий
			else if (res == SubResult::Divided) {

				eint2.nextIdx = nextIdx;
				intervals[curIdx].nextIdx = addInterval(eint2);

				// В этом случае можно сразу завершить дальнейший перебор
				return true;
			}
			// Обрезан слева - можно завершать обход
			else if (res == SubResult::ClipLeft) {
				return true;
			}
			else if (res == SubResult::ClipRight) {
				prevIdx = curIdx;
				curIdx = nextIdx;
			}
		}

		return visible;
	}

	void debugDraw(uint16_t* fb)
	{
		for (size_t y = 0; y < screenHeight; y++)
		{
			size_t idx = rowHeads[y];

			while (idx != invalidIdx) {
				const auto& e = intervals[idx];

				for (int x = e.x1; x < e.x2; x++) {
					fb[y * screenWidth + x] = 0xF81F;
				}

				idx = e.nextIdx;
			}
		}
	}

private:

	enum class SubResult
	{
		Absorbed, // Полностью поглащен
		ClipLeft, // Обрезан слева
		ClipRight, // Обрезан справа
		Divided // Разделен на два
	};

	size_t addInterval(const EmptyInterval& eint)
	{
		size_t idx = intervals.size();

		intervals.push_back(eint);

		return idx;
	}

	/*
	* Вычитает span из интервала first
	* При разделении сохраняет в second новый интервал, в противном случае обрезает first
	* При полощении first не меняется 
	*/
	SubResult subtract(const Span& span, EmptyInterval& first, EmptyInterval& second)
	{
		// Сначала проверим факт полного поглащения
		if (span.x1 <= first.x1 && span.x2 >= first.x2) {
			return SubResult::Absorbed;
		}

		if (span.x1 > first.x1 && span.x2 >= first.x2) {
			
			first.x2 = span.x1;
			
			return SubResult::ClipRight;
		}

		if (span.x2 < first.x2 && span.x1 <= first.x1) {
			
			first.x1 = span.x2;

			return SubResult::ClipLeft;
		}

		second.x1 = span.x2;
		second.x2 = first.x2;

		first.x2 = span.x1;

		return SubResult::Divided;
	}

	size_t screenWidth;
	size_t screenHeight;

	std::vector<EmptyInterval> intervals;
	size_t* rowHeads;
};