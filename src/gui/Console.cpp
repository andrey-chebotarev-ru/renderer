#include "Console.h"

static int calculateTextWidth(const std::string& text, const Font& font)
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

// Старый код - будет удален
/*
void Console::draw(Canvas& canvas)
{
	const int windowWidth = 600;
	const int windowHeight = 600;

	const int inputMarginLeft = 25;
	const int inputMarginRight = 25;
	const int inputMarginBottom = 20;

	const int inputWidth = windowWidth - (inputMarginLeft + inputMarginRight);
	const int inputPaddingTop = 2;
	const int inputPaddingBottom = 2;
	const int inputPaddingLeft = 2;
	const int inputPaddingRight = 2;
	const int inputHeight = style.font.charHeight + inputPaddingTop + inputPaddingBottom;

	int screenWidth = canvas.getWidth();
	int screenHeight = canvas.getHeight();

	int centerX = screenWidth / 2;
	int centerY = screenHeight / 2;

	int windowX = centerX - windowWidth / 2;
	int windowY = centerY - windowHeight / 2;

	Rect2i windowRect(windowX, windowY, windowWidth, windowHeight);

	int inputX = windowX + inputMarginLeft;
	int inputY = windowY + windowHeight - (inputMarginBottom + inputHeight);

	canvas.drawFillRect(windowRect, Color::gray);

	Rect2i inputRect(inputX, inputY, inputWidth, inputHeight);

	canvas.drawFillRect(inputRect, Color::white);

	int textWidth = calculateTextWidth(inputText, style.font);

	int textX = inputX + inputPaddingLeft;
	int textY = inputY + inputPaddingBottom;

	if (textWidth > inputWidth - (inputPaddingLeft + inputPaddingRight)) {
		int offset = textWidth - inputWidth;
		textX -= offset + inputPaddingLeft + inputPaddingRight;
	}

	Rect2i clipRect = inputRect;

	clipRect.x += inputPaddingLeft;
	clipRect.w -= (inputPaddingLeft + inputPaddingRight);

	bool showCaret = (Time::now() / 500) % 2 == 1;

	canvas.drawRect(windowRect, Color::black);
	canvas.drawRect(inputRect, Color::black);

	canvas.drawText(showCaret ? inputText + '|' : inputText, textX, textY, style, clipRect);
}
*/

// Перенести отсюда в более подходящее место
bool intersect(Rect2i& rect1, Rect2i& rect2, Rect2i& intersection)
{
	struct {
		int x1, y1;
		int x2, y2;
	} a, b;

	a.x1 = rect1.x;
	a.y1 = rect1.y;
	a.x2 = rect1.x + rect1.w;
	a.y2 = rect1.y + rect1.h;

	b.x1 = rect2.x;
	b.y1 = rect2.y;
	b.x2 = rect2.x + rect2.w;
	b.y2 = rect2.y + rect2.h;

	if (a.x1 >= b.x2 || a.x2 <= b.x1 || a.y1 >= b.y2 || a.y2 <= b.y1) {
		return false;
	}

	int x1 = std::max(a.x1, b.x1);
	int x2 = std::min(a.x2, b.x2);

	int y1 = std::max(a.y1, b.y1);
	int y2 = std::min(a.y2, b.y2);

	intersection.x = x1;
	intersection.y = y1;
	intersection.w = x2 - x1;
	intersection.h = y2 - y1;

	return true;
}

void Widget::layout(Rect2i parentRect, Rect2i parentViewport)
{
	contentVisible = true;

	// Вычисляем область в экранных координатах
	absoluteRect.x = parentRect.x + localRect.x;
	absoluteRect.y = parentRect.y + localRect.y;
	absoluteRect.w = localRect.w;
	absoluteRect.h = localRect.h;

	// Вычисляем область внутреннего содержимого с учетом отступов
	contentRect.x = absoluteRect.x + padding.left;
	contentRect.y = absoluteRect.y + padding.top;
	contentRect.w = absoluteRect.w - padding.left - padding.right;
	contentRect.h = absoluteRect.h - padding.top - padding.bottom;

	// Вычисляем видимую область - пересечение области содержимого с родительской областью видимости
	if (!intersect(contentRect, parentViewport, viewport)) {
		contentVisible = false; // Содержимое не видно
		return;
	}

	// Вычисляем области дочерних элементов
	for (auto& child : children) {
		child->layout(contentRect, viewport);
	}
}

void Widget::draw(Canvas canvas)
{
	if (!contentVisible) {
		return;
	}

	canvas.setOrigin(contentRect.x, contentRect.y);
	canvas.setViewport(viewport);

	drawContent(canvas);

	for (auto& child : children) {
		// Передача canvas по значению. Таким образом в текущем методе его параметры останутся неизменными
		child->draw(canvas);
	}
}

void Widget::addChild(Widget* widget)
{
	widget->parent = this;

	children.push_back(widget);
}