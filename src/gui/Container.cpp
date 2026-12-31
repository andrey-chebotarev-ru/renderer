#include "Container.h"

#include "Window.h"
#include "Cell.h"

#include "common/Debug.h"
#include <algorithm>

template<ContainerType type>
void Container<type>::init()
{
	showBackground = false;
	backgroundColor = buttonBackgroundColor;
}

template<ContainerType type>
Size2i Container<type>::measureContent()
{
	Size2i size{};

	// Вычисляем размеры прямоугольника, опоясывающего все дочерние виджеты
	// путем сложения ширины и расширения высоты
	for (auto& child : children) {

		child->measure();

		const Size2i childSize = child->calculateRequiredSize();

		axis.getSize(size) += axis.getSize(childSize);
		axis.getCrossSize(size) = std::max(axis.getCrossSize(size), axis.getCrossSize(childSize));
	}

	return size;
}

template<ContainerType type>
void Container<type>::arrangeChildren()
{	
	// Общая доступная область куда мы должны вместить ячейки
	const Rect2i contentRect = getContentRect();

	// Доступное место - будем уменьшать по мере создания ячеек
	int freeSize = axis.getSize(contentRect);
	float totalWeight = 0;

	cellRects.clear();
	cellRects.resize(children.size());

	// Первый проход: заполняем ячейки минимальным размером каждого дочернего элемента, поперечную координату и считаем сумму всех весов
	for (int idx = 0; idx < children.size(); idx++) {

		const Cell* cell = static_cast<Cell*>(children[idx]);
		Rect2i& cellRect = cellRects[idx];

		const Size2i requiredSize = cell->calculateRequiredSize();

		cellRect.w = requiredSize.w;
		cellRect.h = requiredSize.h;

		freeSize -= axis.getSize(cellRect);
		freeSize = std::max(0, freeSize);

		totalWeight += cell->getWeight();
	}

	int pos = axis.getMainPos(contentRect);

	// Второй проход: распределяем остаток пространства пропорционно весам и вычисляем продольную координату
	for (int idx = 0; idx < children.size(); idx++) {

		Cell* cell = static_cast<Cell*>(children[idx]);
		Rect2i& cellRect = cellRects[idx];
		
		const float ratio = totalWeight > 0.0f
			? cell->getWeight() / totalWeight
			: 0.0f;

		// Высчитываем добавленное пространство исходя из пропорции
		int extraSize = ratio * freeSize;

		axis.getSize(cellRect) += extraSize;

		axis.getMainPos(cellRect) = pos;
		axis.getCrossPos(cellRect) = axis.getCrossPos(contentRect);

		// Высота одна и та же - виджета с максимальной высотой
		axis.getCrossSize(cellRect) = axis.getCrossSize(contentRect);

		pos += axis.getSize(cellRect);

		cell->arrange(contentRect, contentViewport, cellRect);
	}
}

template<ContainerType type>
Cell* Container<type>::createCell(Widget* widget)
{
	Cell* cell = window.createWidget<Cell>();

	if (widget) {
		cell->addChild(widget);
	}
	
	addChild(cell);

	return cell;
}

template class Container<ContainerType::Horizontal>;
template class Container<ContainerType::Vertical>;