#pragma once

#include "Button.h"
#include "Label.h"
#include "TextInput.h"
#include "Cell.h" // Убрать?
#include "Container.h"

#include "GUIObject.h"

class WindowManager;

constexpr int headerHeight = 30;

class WindowHeader : public HContainer
{
public:
	using HContainer::HContainer;

	void init();

	void setTitle(const std::string& title) {
		titleLabel->setText(title);
	}

	std::string getTitle() const {
		return titleLabel->getText();
	}

protected:

	void drawBackground(Canvas& canvas, int width, int height) override;
	void drawContent(Canvas& canvas, int width, int height) override;

private:

	Label* titleLabel = nullptr;
	Button* closeButton = nullptr;
};

class WindowContent : public Widget
{
public:
	using Widget::Widget;

	void init();
};

class WindowRoot : public VContainer
{
public:
	using VContainer::VContainer;

	//void init(WindowContent* content, WindowHeader* header);
	void init();
	//Size2i measureContent() override;

private:
	
	//WindowContent* content;
	//WindowHeader* header;
};

class Window
{
public:

	explicit Window(WindowManager& windowManager, const Font& font);

	virtual ~Window() = default;

	void setTitle(const std::string& title) {
		header->setTitle(title);
	}

	void setActive(bool active) {
		this->active = active;
	}

	void setPos(int x, int y) {
		root->setPos(x, y);
	}

	void setAlign(HAlignment hAlign = HAlignment::Left, VAlignment vAlign = VAlignment::Top) {
		root->setAlign(hAlign, vAlign);
	}

	void setSourceRect(const Rect2i& rect) {
		root->setSourceRect(rect);
	}

	void setAbsoluteRect(const Rect2i& rect) {
		root->setAbsoluteRect(rect, getScreenRect());
	}

	std::string getTitle() const {
		return header->getTitle();
	}

	Rect2i getScreenRect() const;

	Rect2i getAbsoluteRect() const {
		return root->getAbsoluteRect();
	}

	Rect2i getSourceRect() const {
		return root->getSourceRect();
	}

	Rect2i getContentRect() const {
		return root->getContentRect();
	}

	void setResizable(bool resizable) {
		this->resizable = resizable;
	}

	bool isActive() const {
		return active;
	}

	void setSize(const Size2i& size) {
		root->setSize(size.w, size.h);
	}

	void setSize(int w, int h) {
		root->setSize(w, h);
	}

	int getMinWidth() const {
		return minWidth;
	}

	int getMinHeight() const {
		return minHeight;
	}

	Rect2i getHeaderAbsoluteRect() const {
		return header->getAbsoluteRect();
	}

	Rect2i getContentAbsoluteRect() const {
		return content->getAbsoluteRect();
	}

	template<typename T, typename... Args>
	T* createWidget(Args&&... args)
	{
		static_assert(std::is_base_of_v<Widget, T>);

		auto widget = std::make_unique<T>(
			*this,
			font
		);
		
		T* ptr = widget.get();

		ptr->init(
			std::forward<Args>(args)...
		);

		widgets.push_back(std::move(widget));

		return ptr;
	}

	Button* createButton(const std::string& text = "")
	{
		Button* button = createWidget<Button>();
		button->setText(text);
		return button;
	}

	Label* createLabel(const std::string& text = "")
	{
		Label* label = createWidget<Label>();
		label->setText(text);
		return label;
	}

	TextInput* createTextInput(const std::string& text = "")
	{
		TextInput* textInput = createWidget<TextInput>();
		textInput->setText(text);
		return textInput;
	}

	Cell* createCell(Widget* widget)
	{
		Cell* cell = createWidget<Cell>();
		cell->addChild(widget);
		return cell;
	}

	void init();
	void adjustSize();
	
	void layout();
	void draw(Canvas& canvas);

	Widget* findWidget(int x, int y);
	static uint8_t findResizeAreas(const Rect2i& windowRect, int x, int y);
	GUIObject findObject(int x, int y);
	
	void addWidget(Widget* widget);

	bool close();

	virtual void onShow();
	virtual void onHide();
	virtual void onClose();
	virtual void onResize();
	virtual void onMouseEnter(GUIObject object);
	virtual void onMouseLeave(GUIObject object);

	std::function<void()> updateLayout;

protected:

	int minWidth = 50;
	int minHeight = 50;

	WindowManager& windowManager;
	const Font& font;

	std::vector<std::unique_ptr<Widget>> widgets;
	
	bool resizable = true;
	bool active = true;

private:

	Rect2i screenRect;

	WindowRoot* root = nullptr;

	WindowHeader* header = nullptr;
	WindowContent* content = nullptr;

	Cell* headerCell = nullptr;
	Cell* contentCell = nullptr;
};