#include "Widget.h"
#include "Window.h"

#include "common/Debug.h"

Border Border::defaultBorder = Border(1, borderColorLight, borderColorDark);
Border Border::defaultBorderInverted = Border(1, borderColorDark, borderColorLight);

int calculateTextWidth(const std::string& text, const Font& font)
{
	int width = 0;

	for (uint8_t ch : text) {
		width += font.chars[ch].width;
	}

	return width;// +font.chars['|'].width;
}

/*
* Собственные размеры виджета (минимально допустимые)
*/
Size2i Widget::getMeasuredSize() const {
	return measuredSize;
}

/*
* Дополнительное пространства из-за смещения (выравнивания)
*/
Size2i Widget::getAlignmentExtent() const
{
	const Rect2i rect = getSourceRect();
	Size2i extent;

	extent.w =
		hAlign == HAlignment::Center
		? 2 * std::abs(rect.x)
		: rect.x;

	extent.h =
		vAlign == VAlignment::Center
		? 2 * std::abs(rect.y)
		: rect.y;

	return extent;
}

/*
* Вычисление необходимого пространства в родителе с учетом положения
*/
Size2i Widget::calculateRequiredSize() const
{
	Size2i measure = getMeasuredSize();
	const Size2i extent = getAlignmentExtent();

	// Добавляем положение виджета к его исходным размерам
	measure.w += extent.w;
	measure.h += extent.h;

	return measure;
}

/*
* Вычисление итогового размера виджета с учетом доступной области
*/
Size2i Widget::calculateArrangedSize(const Rect2i& parentContentRect) const
{
	const Size2i measure = getMeasuredSize();
	const Size2i extent = getAlignmentExtent();

	Size2i arranged;

	arranged.w =
		wSizeMode == SizeMode::Fill
		? std::max(0, parentContentRect.w - extent.w)
		: measure.w;

	arranged.h =
		hSizeMode == SizeMode::Fill
		? std::max(0, parentContentRect.h - extent.h)
		: measure.h;

	return arranged;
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

void Widget::calculateLocalRect(const Rect2i& parentRect, const Rect2i& cell)
{
	int offsetX = 0;
	int offsetY = 0;

	int x = sourceRect.x;
	int y = sourceRect.y;

	const int extentX =
		hAlign == HAlignment::Center
		? std::abs(x) * 2 : x;

	const int extentY =
		vAlign == VAlignment::Center
		? std::abs(y) * 2 : y;

	const int width =
		wSizeMode == SizeMode::Fill
		? std::max(0, cell.w - extentX)
		: measuredSize.w;

	const int height =
		hSizeMode == SizeMode::Fill
		? std::max(0, cell.h - extentY)
		: measuredSize.h;

	if (hAlign == HAlignment::Center) {
		offsetX = cell.w / 2 - width / 2;
	}
	else if (hAlign == HAlignment::Right) {
		x = -x;
		offsetX = cell.w - width;
	}

	if (vAlign == VAlignment::Center) {
		offsetY = cell.h / 2 - height / 2;
	}
	else if (vAlign == VAlignment::Bottom) {
		y = -y;
		offsetY = cell.h - height;
	}

	localRect.x = cell.x - parentRect.x + x + offsetX;
	localRect.y = cell.y - parentRect.y + y + offsetY;
	localRect.w = width;
	localRect.h = height;
}

/*
* Вычисление минимального размера виджета
*/
void Widget::measure()
{
	const Size2i contentSize = measureContent();

	measuredSize.w = contentSize.w + padding.left + padding.right + border.size.left + border.size.right;
	measuredSize.h = contentSize.h + padding.top + padding.bottom + border.size.top + border.size.bottom;

	if (wSizeMode == SizeMode::Fixed) {
		measuredSize.w = sourceRect.w;
	}

	if (hSizeMode == SizeMode::Fixed) {
		measuredSize.h = sourceRect.h;
	}
}

void Widget::arrange(const Rect2i& parentRect, const Rect2i& parentViewport, const Rect2i& cell)
{
	// Вычисляем область с учетом выравнивания
	calculateLocalRect(parentRect, cell);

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
	arrangeChildren();
}

void Widget::layout()
{
	const Rect2i screenRect = window.getScreenRect();

	measure();

	arrange(screenRect, screenRect, screenRect);
}

void Widget::draw(Canvas canvas, bool debugMode)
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

	if (debugMode) {
		canvas.setOrigin(0, 0);
		canvas.setViewport(canvas.getViewport());
		canvas.drawRect(absoluteRect, Color::red);
	}

	if (!contentVisible) {
		return;
	}

	
	
	canvas.setOrigin(contentRect.x, contentRect.y);
	canvas.setViewport(contentViewport);

	drawContent(canvas, contentRect.w, contentRect.h);

	

	for (auto& child : children) {
		// Передача canvas по значению. Таким образом в текущем методе его параметры останутся неизменными
		child->draw(canvas, debugMode);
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

Size2i Widget::measureContent()
{
	Size2i size{};

	// Вычисляем размеры прямоугольника, опоясывающего все дочерние виджеты
	for (auto& child : children) {
		
		child->measure();
		
		const Size2i childSize = child->calculateRequiredSize();

		size.w = std::max(size.w, childSize.w);
		size.h = std::max(size.h, childSize.h);
	}

	return size;
}

void Widget::arrangeChildren()
{
	for (auto& child : children) {
		//Size2i arranged = child->calculateArrangedSize(contentRect);

		child->arrange(contentRect, contentViewport, contentRect);
	}
}

void Widget::onSetFocus()
{

}

void Widget::onRemoveFocus()
{

}

void Widget::onKeyDown(Key key)
{

}

void Widget::onTextInput(uint8_t ch)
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