#include "Widget.h"


int calculateTextWidth(const std::string& text, const Font& font)
{
	char* ptr = const_cast<char*>(text.data());

	int width = 0;

	for (int i = 0; i < text.length(); i++) {
		width += font.chars[*ptr++].width;
	}

	return width + font.chars['|'].width;
}

void Widget::layout(Rect2i parentRect, Rect2i parentViewport)
{
	// Вычисляем область в экранных координатах
	absoluteRect.x = parentRect.x + localRect.x;
	absoluteRect.y = parentRect.y + localRect.y;
	absoluteRect.w = localRect.w;
	absoluteRect.h = localRect.h;

	// Вычисляем область внутреннего содержимого с учетом отступов
	contentRect.x = absoluteRect.x + padding.left;
	contentRect.y = absoluteRect.y + padding.top;
	contentRect.w = std::max(0, absoluteRect.w - padding.left - padding.right);
	contentRect.h = std::max(0, absoluteRect.h - padding.top - padding.bottom);

	// Вычисляем область видимость виджета относительно родительской
	visible = intersect(absoluteRect, parentViewport, widgetViewport);

	// Вычисляем видимую область контента относительно области видимости виджете
	contentVisible = visible && intersect(contentRect, widgetViewport, contentViewport);

	// Вычисляем области дочерних элементов
	for (auto& child : children) {
		child->layout(contentRect, contentViewport);
	}
}

void Widget::draw(Canvas canvas)
{
	if (!visible) {
		return;
	}

	canvas.setOrigin(absoluteRect.x, absoluteRect.y);
	canvas.setViewport(widgetViewport);

	if (showBackground) {
		drawBackground(canvas, absoluteRect.w, absoluteRect.h);
	}

	if (showBorder) {
		drawBorder(canvas, absoluteRect.w, absoluteRect.h);
	}

	if (!contentVisible) {
		return;
	}

	canvas.setOrigin(contentRect.x, contentRect.y);
	canvas.setViewport(contentViewport);

	drawContent(canvas, contentRect.w, contentRect.h);

	for (auto& child : children) {
		// Передача canvas по значению. Таким образом в текущем методе его параметры останутся неизменными
		child->draw(canvas);
	}
}

void Widget::drawBorder(Canvas& canvas, int width, int height)
{
	canvas.drawHLine(0, 0, width, border.color.top);
	canvas.drawHLine(0, height - 1, width, border.color.bottom);
	canvas.drawVLine(0, 0, height, border.color.left);
	canvas.drawVLine(width - 1, 0, height, border.color.right);
}

void Widget::drawBackground(Canvas& canvas, int width, int height)
{
	if (showBackground) {
		canvas.drawFillRect(Rect2i(0, 0, width, height), backgroundColor);
	}
}

void Widget::drawContent(Canvas& canvas, int width, int height)
{

}

void Widget::onMouseButtonDown(int x, int y)
{

}

void Widget::onMouseButtonUp(int x, int y)
{

}

void Widget::addChild(int x, int y, Widget* widget)
{
	widget->parent = this;

	widget->setPos(x, y);

	children.push_back(widget);
}

Widget* Widget::get(int x, int y)
{
	// Точка находится за пределами - результат отрицательный
	if (!checkPoint(x, y)) {
		return nullptr;
	}

	// Нет дочерних элементов - возвращаем текущий виджет
	if (children.size() == 0) {
		return this;
	}

	// Рекурсивно проверяем дочерние виджеты и возвращаем первое совпадение
	for (auto child : children) {
		Widget* w = child->get(x, y);

		if (w != nullptr) {
			return w;
		}
	}

	// Ни один из дочерних виджетов не прошел проверку - возвращаем текущий виджет
	return this;
}

bool Widget::checkPoint(int x, int y)
{
	int x1 = absoluteRect.x;
	int x2 = absoluteRect.x + absoluteRect.w;

	int y1 = absoluteRect.y;
	int y2 = absoluteRect.y + absoluteRect.h;

	return (x > x1 && x < x2 && y > y1 && y < y2);
}