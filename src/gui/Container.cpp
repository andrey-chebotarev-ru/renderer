#include "Container.h"

#include "Cell.h"

#include "common/Debug.h"
#include <algorithm>

void Container::init()
{
	showBackground = false;
	backgroundColor = buttonBackgroundColor;
}

Size2i Container::measureContent()
{
	Size2i size{};

	// Вычисляем размеры прямоугольника, опоясывающего все дочерние виджеты
	// путем сложения ширины и расширения высоты
	for (auto& child : children) {

		child->measure();

		const Size2i childSize = child->calculateRequiredSize();

		size.w += childSize.w;
		size.h = std::max(size.h, childSize.h);
	}

	return size;
}

void Container::arrangeChildren()
{	
	// Общая доступная область куда мы должны вместить ячейки
	const Rect2i contentRect = getContentRect();

	// Доступное место - будем уменьшать по мере создания ячеек
	int availableSize = contentRect.w;
	int totalSize = contentRect.w;

	int fillCount = 0;

	cellRects.clear();
	cellRects.resize(children.size());

	// Первый проход: заполняем ячейки минимальным размером каждого дочернего элемента
	for (int idx = 0; idx < children.size(); idx++) {

		const Cell* cell = static_cast<Cell*>(children[idx]);
		Rect2i& cellRect = cellRects[idx];

		const Size2i requiredSize = cell->calculateRequiredSize();

		cellRect.w = requiredSize.w;
		cellRect.h = requiredSize.h;

		if (cell->getWidthMode() == SizeMode::Fill)
		{
			// Подсчитываем количество виджетов с fill для дальнейшего распределения
			fillCount++;
		}

		// Размер может стать отрицательным!
		availableSize -= cellRect.w;
	}

	availableSize = std::max(0, availableSize);

	

	totalSize = availableSize;

	// Второй проход: распределяем остаток пространства между fill-виджетами с непустой пропорцией
	for (int idx = 0; idx < children.size(); idx++) {

		Cell* cell = static_cast<Cell*>(children[idx]);
		Rect2i& cellRect = cellRects[idx];
		
		if (cell->getWidthMode() == SizeMode::Fill && cell->getWeight() > 0)
		{
			// Высчитываем добавленное пространство исходя из пропорции
			int extraWidth = totalSize * cell->getWeight();

			cellRect.w += extraWidth;
			availableSize -= extraWidth;

			fillCount--;
		}
	}

	int x = contentRect.x;

	// Третий проход: равномерно распределяем остаток пространства между fill-виджетами с пустой пропорцией
	// Вычисляем координаты
	for (int idx = 0; idx < children.size(); idx++) {

		Cell* cell = static_cast<Cell*>(children[idx]);
		Rect2i& cellRect = cellRects[idx];

		if (cell->getWidthMode() == SizeMode::Fill && cell->getWeight() == 0)
		{
			// Для простоты пока что распределим грубо поровну
			int extraWidth = availableSize / fillCount;

			cellRect.w += extraWidth;
			availableSize -= extraWidth; // Можно досрочно завершить цикл если доступный размер уже нулевой

			fillCount--;
		}

		cellRect.x = x;
		cellRect.y = contentRect.y;

		// Высота одна и та же - виджета с максимальной высотой
		cellRect.h = contentRect.h;

		x += cellRect.w;

		cell->arrange(contentRect, contentViewport, cellRect);
	}
}

void Container::drawContent(Canvas& canvas, int width, int height)
{
	/*
	Rect2i contentRect = getContentRect();

	for (auto cellRect : cellRects) {	
		cellRect.x -= contentRect.x;
		cellRect.y -= contentRect.y;

		canvas.drawRect(cellRect, Color::black);
	}
	*/
}

void Container::addCell(Cell* cell)
{
	Widget::addChild(cell);
}