#include "Container.h"

#include "common/Debug.h"
#include <algorithm>

void Container::init()
{
	showBackground = false;
	backgroundColor = buttonBackgroundColor;

	border.setColor(Color::black);
	border.setSize(1);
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

	std::vector<Rect2i> cells(children.size());

	int fillCount = 0;

	// Первый проход: заполняем ячейки минимальным размером каждого дочернего элемента
	for (int idx = 0; idx < children.size(); idx++) {

		const Widget* child = children[idx];
		Rect2i& cell = cells[idx];

		const Size2i requiredSize = child->calculateRequiredSize();

		cell.w = requiredSize.w;
		cell.h = requiredSize.h;

		if (child->getWidthMode() == SizeMode::Fill) {
			// Подсчитываем количество виджетов с fill для дальнейшего распределения
			fillCount++;
		}

		// Размер может стать отрицательным!
		availableSize -= cell.w;
	}

	availableSize = std::max(0, availableSize);

	int x = contentRect.x;

	// Второй проход: распределяем оставшиеся пространству между fill-виджетами, вычисляем координаты каждой ячейки
	for (int idx = 0; idx < children.size(); idx++) {

		Widget* child = children[idx];
		Rect2i& cell = cells[idx];
		
		if (child->getWidthMode() == SizeMode::Fill) {
			// Для простоты пока что распределим грубо поровну
			int extraWidth = availableSize / fillCount;

			cell.w += extraWidth;
			availableSize -= extraWidth; // Можно досрочно завершить цикл если достурный размер уже нулевой

			fillCount--;
		}

		cell.x = x;
		cell.y = contentRect.y;

		// Высота одна и та же - виджета с максимальной высотой
		cell.h = contentRect.h;

		x += cell.w;

		// Теперь нужно передавать ячейку
		child->arrange(contentRect, contentViewport, cell);
	}
}

void Container::drawContent(Canvas& canvas, int width, int height)
{

}