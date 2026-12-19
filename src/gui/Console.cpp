#include "Console.h"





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
		drawBackround(canvas, absoluteRect.w, absoluteRect.h);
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

void Widget::drawBackround(Canvas& canvas, int width, int height)
{
	if (showBackground) {
		canvas.drawFillRect(Rect2i(0, 0, width, height), backgroundColor);
	}
}

void Widget::drawContent(Canvas& canvas, int width, int height)
{

}

void Widget::onMousePress(int x, int y, bool down)
{

}

void Widget::addChild(int x, int y, Widget* widget)
{
	widget->parent = this;

	widget->setPos(x, y);

	children.push_back(widget);
}

void Widget::onEvent(int x, int y, bool down)
{
	onMousePress(x, y, down);

	for (auto& child : children)
	{
		int x1 = child->absoluteRect.x;
		int x2 = child->absoluteRect.x + child->absoluteRect.w;

		int y1 = child->absoluteRect.y;
		int y2 = child->absoluteRect.y + child->absoluteRect.h;

		if (x > x1 && x < x2 && x < x2 && y < y2) {
			child->onEvent(x, y, down);
		}
	}
}

/* ************** GUI Manager ************** */

GUIManager::GUIManager()
{
	screen.showBorder = false;
	screen.showBackground = false;
}

void GUIManager::addToScreen(int x, int y, Widget* widget)
{
	screen.addChild(x, y, widget);
}

void GUIManager::update(Canvas& canvas)
{
	Rect2i screenRect = canvas.getVieport();
	
	screen.setRect(screenRect);
	screen.layout(screenRect, screenRect);

	screen.draw(canvas);
}

void GUIManager::mousePress(int x, int y, bool down)
{
	screen.onEvent(x, y, down);
}

/* ************** Button ************** */

void Button::drawContent(Canvas& canvas, int width, int height)
{
	int textWidth = calculateTextWidth(caption, textStyle.font);
	int textHeight = textStyle.font.charHeight;

	int centerX = width / 2;
	int centerY = height / 2;

	canvas.drawText(caption, centerX - textWidth / 2, centerY - textHeight / 2, textStyle);
}

void Button::onMousePress(int x, int y, bool down)
{
	if (down) {
		border.setColor(borderColorDark, borderColorLight);
	}
	else {
		border.setColor(borderColorLight, borderColorDark);
	}
}

/* ************** Console ************** */

int calculateTextWidth(const std::string& text, const Font& font)
{
	char* ptr = const_cast<char*>(text.data());

	int width = 0;

	for (int i = 0; i < text.length(); i++) {
		width += font.chars[*ptr++].width;
	}

	return width + font.chars['|'].width;
}

void Console::input(const std::string& text)
{
	for (unsigned char ch : text) {
		if (ch >= 32 && ch <= 126) {
			inputText.push_back(char(ch));
		}
	}
}

void Console::backspace()
{
	if (!inputText.empty()) {
		inputText.pop_back();
	}
}

void Console::draw(Canvas& canvas)
{
	manager.update(canvas);
}