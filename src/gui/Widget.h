#pragma once

#include <functional>

#include "common/Common.h"
#include "common/Color.h"
#include "common/Rect.h"


#include "renderer/Canvas.h"

class Window;

constexpr color_t windowBackground = 0xC618;

constexpr color_t borderColorLight = 0xE71C;
constexpr color_t borderColorDark = 0x4208;

constexpr color_t buttonBackgroundColor = 0xAD55;
constexpr color_t buttonPressedBackgroundColor = 0x9492;

constexpr color_t inputBackroundColor = 0xE71C;

int calculateTextWidth(const std::string& text, const Font& font);

enum class Key
{
	Enter,
	Backspace
};

template<typename T, T defaultValue>
struct Size
{
	T w = defaultValue;
	T h = defaultValue;

	Size() {
	}

	Size(T w, T h)
		: w(w), h(h) {
	}
};

using Size2i = Size<int, 0>;

enum class SizeMode
{
	Fixed,
	Auto,
	Fill
};

template <typename T, T defaultValue>
struct Insets
{
	T left = defaultValue;
	T right = defaultValue;
	T top = defaultValue;
	T bottom = defaultValue;

	explicit Insets() {
	}

	explicit Insets(T val)
		: left(val), right(val), top(val), bottom(val) {
	}

	explicit Insets(T left, T right, T top, T bottom)
		: left(left), right(right), top(top), bottom(bottom) {
	}

	void set(T padding)
	{
		left = right = top = bottom = padding;
	}

	void set(T leftRight, T topBottom)
	{
		left = right = leftRight;
		top = bottom = topBottom;
	}
};

struct Border
{
	Insets<int, 0> size; // Пока не используется
	Insets<color_t, 0> color;

	explicit Border()
	{
		setSize(0);
		setColor(Color::black);
	}

	explicit Border(int size, color_t topLeft, color_t bottomRight)
	{
		setSize(size);
		setColor(topLeft, bottomRight);
	}

	void setColor(color_t topLeft, color_t bottomRight)
	{
		this->color.left = topLeft;
		this->color.right = bottomRight;
		this->color.top = topLeft;
		this->color.bottom = bottomRight;
	}

	void setColor(color_t color)
	{
		this->color.left = color;
		this->color.right = color;
		this->color.top = color;
		this->color.bottom = color;
	}

	void setSize(int size)
	{
		this->size.left = size;
		this->size.right = size;
		this->size.top = size;
		this->size.bottom = size;
	}

	static Border defaultBorder;
	static Border defaultBorderInverted;
};

enum class HAlignment
{
	Left,
	Center,
	Right
};

enum class VAlignment
{
	Top,
	Center,
	Bottom
};

class Widget
{
public:

	explicit Widget(Window& window, const Font& font)
		: window(window), font(font), margin(0), padding(0)
	{

	}

	virtual ~Widget() = default;

	void setSourceRect(const Rect2i& rect) {
		sourceRect = rect;
	}

	void setBackgroundEnabled(bool enable) {
		showBackground = enable;
	}

	void setBackgroundColor(color_t color) {
		backgroundColor = color;
	}

	void setPos(int x, int y)
	{
		sourceRect.x = x;
		sourceRect.y = y;
	}

	void  setSize(int width, int height)
	{
		sourceRect.w = width;
		sourceRect.h = height;
	}

	Widget* setWidth(int width)
	{
		sourceRect.w = width;
		return this;
	}

	void setHeight(int height) {
		sourceRect.h = height;
	}

	void setAlign(HAlignment hAlign = HAlignment::Left, VAlignment vAlign = VAlignment::Top)
	{
		this->hAlign = hAlign;
		this->vAlign = vAlign;
	}

	Rect2i getAbsoluteRect() const {
		return absoluteRect;
	}

	Rect2i getSourceRect() const {
		return sourceRect;
	}

	Rect2i getContentRect() const {
		return contentRect;
	}

	void setDefaultBorder() {
		this->border = Border::defaultBorder;
	}

	void setInvertedBorder() {
		this->border = Border::defaultBorderInverted;
	}

	Size2i getMeasuredSize() const;

	void setTextStyle(const TextStyle& color) {
		textStyle = color;
	}

	TextStyle getTextStyle() const {
		return textStyle;
	}

	void setTextColor(color_t color) {
		textStyle.color = color;
	}

	color_t getTextColor() const {
		return textStyle.color;
	}

	void setTextOutlineColor(color_t color) {
		textStyle.outline = color;
	}

	color_t getTextOutlineColor() const {
		return textStyle.outline;
	}

	void setTextOutlineEnabled(bool enabled) {
		textStyle.drawOutline = enabled;
	}

	bool isTextOutlineEnabled() const {
		return textStyle.drawOutline;
	}

	void setHAlign(HAlignment alignment) {
		hAlign = alignment;
	}

	HAlignment getHAlign() const {
		return hAlign;
	}

	void setVAlign(VAlignment alignment) {
		vAlign = alignment;
	}

	VAlignment getVAlign() const {
		return vAlign;
	}

	void setWidthMode(SizeMode sizeMode) {
		wSizeMode = sizeMode;
	}

	SizeMode getWidthMode() const {
		return wSizeMode;
	}

	void setHeightMode(SizeMode sizeMode) {
		hSizeMode = sizeMode;
	}

	SizeMode getHeightMode() const {
		return hSizeMode;
	}

	void setSizeMode(SizeMode wSizeMode, SizeMode hSizeMode)
	{
		this->wSizeMode = wSizeMode;
		this->hSizeMode = hSizeMode;
	}

	Size2i calculateRequiredSize() const;
	Size2i calculateArrangedSize(const Rect2i& contentRect) const;

	void setAbsoluteRect(const Rect2i& rect, const Rect2i& parentRect);

	void init();

	void calculateLocalRect(const Rect2i& parentRect, const Rect2i& cell);
	
	void measure();

	void arrange(const Rect2i& parentRect, const Rect2i& parentViewport, const Rect2i& cell);

	void layout();

	void draw(Canvas canvas, bool debugMode = false);

	void addChild(Widget* widget);

	void onEvent(int x, int y, bool down);

	Widget* find(int x, int y);

	bool pointInside(int x, int y);

	virtual void onSetFocus();
	virtual void onRemoveFocus();
	virtual void onKeyDown(Key key);
	virtual void onTextInput(uint8_t ch);
	virtual void onMouseButtonDown(int x, int y);
	virtual void onMouseButtonUp(int x, int y);
	virtual void onMouseEnter();
	virtual void onMouseLeave();

	Insets<int, 0> margin;
	Insets<int, 0> padding;

	Border border;

	SizeMode wSizeMode = SizeMode::Auto;
	SizeMode hSizeMode = SizeMode::Auto;

	Size2i measuredSize;


	color_t backgroundColor = Color::white;

	bool showBackground = true;
	bool mouseTransparent = false;

protected:

	std::vector<Widget*> children;

	Window& window;
	const Font& font;

	TextStyle textStyle;

	HAlignment hAlign = HAlignment::Left;
	VAlignment vAlign = VAlignment::Top;

	Rect2i widgetViewport;
	Rect2i contentViewport;

	virtual void drawBackground(Canvas& canvas, int width, int height);
	virtual void drawBorder(Canvas& canvas, int width, int height);
	virtual void drawContent(Canvas& canvas, int width, int height);
	
	virtual Size2i measureContent();
	virtual void arrangeChildren();
	
private:

	Rect2i sourceRect{}; // Исходная область (координаты относительно родителя)

	Rect2i localRect; // Область после выравнивания (координаты относительно родителя)

	Rect2i absoluteRect; // Область в абсолютных координатах
	Rect2i clientRect; // Область с учетом толщины рамки (абсолютные координаты)
	Rect2i contentRect; // Область содержимого с учетом отступов (абсолютные координаты)



	Widget* parent = nullptr;

	bool visible = true;
	bool contentVisible = true;

	Size2i getAlignmentExtent() const;

	
};