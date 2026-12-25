#include "Widget.h"
#include "Window.h"

int calculateTextWidth(const std::string& text, const Font& font)
{
	int width = 0;

	for (uint8_t ch : text) {
		width += font.chars[ch].width;
	}

	return width;// +font.chars['|'].width;
}

void Widget::init()
{

}

void Widget::setPos(int x, int y, HAlignment hAlign, VAlignment vAlign)
{
	int offsetX = 0;
	int offsetY = 0;

	Rect2i parentContentRect = (parent ? parent->contentRect : window.getScreenRect());

	if (hAlign == HAlignment::Center) {
		offsetX = parentContentRect.w / 2 - localRect.w / 2;
	}
	else if (hAlign == HAlignment::Right) {
		x = -x;
		offsetX = parentContentRect.w - localRect.w;
	}

	if (vAlign == VAlignment::Center) {
		offsetY = parentContentRect.h / 2 - localRect.h / 2;
	}
	else if (vAlign == VAlignment::Bottom) {
		y = -y;
		offsetY = parentContentRect.h - localRect.h;
	}

	localRect.x = x + offsetX;
	localRect.y = y + offsetY;
}

void Widget::layout()
{
	layout(window.getScreenRect(), window.getScreenRect());
}

void Widget::layout(Rect2i parentRect, Rect2i parentViewport)
{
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
	
	if (border.size.right > 0) {
		canvas.drawVLine(0, 0, height, border.size.left, border.color.left);
	}
	
	if (border.size.left > 0) {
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

void Widget::addChild(int x, int y, Widget* widget, HAlignment hAlign, VAlignment vAlign)
{
	widget->parent = this;

	widget->setPos(x, y, hAlign, vAlign);

	children.push_back(widget);

	layout(window.getScreenRect(), window.getScreenRect());
}

Widget* Widget::hitTest(int x, int y)
{
	// Точка находится за пределами - результат отрицательный
	if (!widgetViewport.pointInside(x, y)) {
		return nullptr;
	}

	// Рекурсивно проверяем дочерние виджеты и возвращаем первое совпадение
	for (auto child : children) {
		Widget* w = child->hitTest(x, y);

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