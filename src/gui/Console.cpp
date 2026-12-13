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
	inputText += text;
}

void Console::backspace()
{
	if (!inputText.empty()) {
		inputText.pop_back();
	}
}

void Console::draw()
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
	const int inputHeight = font.charHeight + inputPaddingTop + inputPaddingBottom;

	int screenWidth = rasterizer.getScreenWidth();
	int screenHeight = rasterizer.getScreenHeight();

	int centerX = screenWidth / 2;
	int centerY = screenHeight / 2;

	int windowX = centerX - windowWidth / 2;
	int windowY = centerY - windowHeight / 2;

	Rect2i windowRect(windowX, windowY, windowWidth, windowHeight);

	int inputX = windowX + inputMarginLeft;
	int inputY = windowY + windowHeight - (inputMarginBottom + inputHeight);

	rasterizer.drawColoredRect(windowRect, Color::gray);

	Rect2i inputRect(inputX, inputY, inputWidth, inputHeight);

	rasterizer.drawColoredRect(inputRect, Color::white);

	int textWidth = calculateTextWidth(inputText, font);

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

	rasterizer.drawText(showCaret ? inputText + '|' : inputText, textX, textY, Color::white, font, clipRect);
}