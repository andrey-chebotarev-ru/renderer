#include "Widget.h"
#include "Window.h"

#include "common/Debug.h"

int calculateTextWidth(const std::string& text, const Font& font)
{
	int width = 0;

	for (uint8_t ch : text) {
		width += font.chars[ch].width;
	}

	return width;// +font.chars['|'].width;
}

void Widget::setAbsoluteRect(const Rect2i& rect, const Rect2i& parentRect)
{
	sourceRect = rect;

	// Обратное преобразование из абсолютных координат в локальные
	sourceRect.x -= parentRect.x;
	sourceRect.y -= parentRect.y;

	if (hAlign == HAlignment::Center) {
		sourceRect.x -= parentRect.w / 2 - rect.w / 2;
	}
	else if (hAlign == HAlignment::Right) {
		sourceRect.x = parentRect.w - rect.w - sourceRect.x;
	}

	if (vAlign == VAlignment::Center) {
		sourceRect.y -= parentRect.h / 2 - rect.h / 2;
	}
	else if (vAlign == VAlignment::Bottom) {
		sourceRect.y = parentRect.h - rect.h - sourceRect.y;
	}
}

void Widget::init()
{

}

void Widget::align(const Rect2i& parentRect)
{
	int offsetX = 0;
	int offsetY = 0;

	int x = sourceRect.x;
	int y = sourceRect.y;

	if (hAlign == HAlignment::Center) {
		offsetX = parentRect.w / 2 - sourceRect.w / 2;
	}
	else if (hAlign == HAlignment::Right) {
		x = -x;
		offsetX = parentRect.w - sourceRect.w;
	}

	if (vAlign == VAlignment::Center) {
		offsetY = parentRect.h / 2 - sourceRect.h / 2;
	}
	else if (vAlign == VAlignment::Bottom) {
		y = -y;
		offsetY = parentRect.h - sourceRect.h;
	}

	localRect.x = x + offsetX;
	localRect.y = y + offsetY;
	localRect.w = sourceRect.w;
	localRect.h = sourceRect.h;
}

void Widget::layout()
{
	layout(window.getScreenRect(), window.getScreenRect());
}

void Widget::layout(Rect2i parentRect, Rect2i parentViewport)
{
	// Вычисляем область с учетом выравнивания
	align(parentRect);

	// Вычисляем область в экранных координатах
	absoluteRect.x = parentRect.x + localRect.x;
	absoluteRect.y = parentRect.y + localRect.y;
	absoluteRect.w = localRect.w;
	absoluteRect.h = localRect.h;

	// Вычисляем область внутреннего содержимого с учетом рамки
	clientRect.x = absoluteRect.x + border.size.left;
	clientRect.y = absoluteRect.y + border.size.top;
	clientRect.w = std::max(0, absoluteRect.w - border.size.left - border.size.right);
	clientRect.h = std::max(0, absoluteRect.h - border.size.top - border.size.bottom);

	// Вычисляем область внутреннего содержимого с учетом отступов
	contentRect.x = clientRect.x + padding.left;
	contentRect.y = clientRect.y + padding.top;
	contentRect.w = std::max(0, clientRect.w - padding.left - padding.right);
	contentRect.h = std::max(0, clientRect.h - padding.top - padding.bottom);

	// Вычисляем область видимость виджета относительно родительской
	visible = intersect(absoluteRect, parentViewport, widgetViewport);

	// Вычисляем видимую область контента относительно области видимости виджете
	contentVisible = visible && intersect(contentRect, widgetViewport, contentViewport);

	if (!contentVisible) {
		contentViewport = Rect2i(0, 0, 0, 0);
	}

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

	drawBorder(canvas, absoluteRect.w, absoluteRect.h);

	if (showBackground) {
		
		canvas.setOrigin(clientRect.x, clientRect.y);
		canvas.setViewport(widgetViewport);

		drawBackground(canvas, clientRect.w, clientRect.h);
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
	if (border.size.top > 0) {
		canvas.drawHLine(0, 0, width, border.size.top, border.color.top);
	}

	if (border.size.bottom > 0) {
		canvas.drawHLine(0, height - border.size.bottom, width, border.size.bottom, border.color.bottom);
	}
	
	if (border.size.left > 0) {
		canvas.drawVLine(0, 0, height, border.size.left, border.color.left);
	}
	
	if (border.size.right > 0) {
		canvas.drawVLine(width - border.size.right, 0, height, border.size.right, border.color.right);
	}
}

void Widget::drawBackground(Canvas& canvas, int width, int height)
{
	canvas.drawFillRect(Rect2i(0, 0, width, height), backgroundColor);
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

void Widget::onMouseEnter()
{

}

void Widget::onMouseLeave()
{

}

void Widget::addChild(Widget* widget)
{
	widget->parent = this;

	children.push_back(widget);
}

Widget* Widget::find(int x, int y)
{
	// Точка находится за пределами - результат отрицательный
	if (!widgetViewport.pointInside(x, y)) {
		return nullptr;
	}

	// Рекурсивно проверяем дочерние виджеты и возвращаем первое совпадение
	for (auto child : children) {
		Widget* w = child->find(x, y);

		if (w != nullptr) {
			return w;
		}
	}

	// Ни один из дочерних виджетов не прошел проверку - возвращаем текущий виджет
	return (mouseTransparent ? nullptr : this);
}

bool Widget::pointInside(int x, int y)
{
	return absoluteRect.pointInside(x, y);
}