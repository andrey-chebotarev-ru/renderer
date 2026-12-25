#pragma once

#include "Button.h"
#include "Label.h"

class WindowManager;

class WindowHeader : public Widget
{
public:
	using Widget::Widget;

	void init(const std::string& title);
	
	bool active = true;
	std::string title;

protected:

	void drawBackground(Canvas& canvas, int width, int height) override;
	void drawContent(Canvas& canvas, int width, int height) override;

private:

};

class WindowContent : public Widget
{
public:
	using Widget::Widget;

	void init(int dummy);
};

class WindowRoot : public Widget
{
public:
	using Widget::Widget;

	void init(int dummy);
};

class Window
{
public:

	explicit Window(WindowManager& windowManager, const Rect2i& rect, const std::string& title, const Font& font);

	virtual ~Window() = default;

	void setTitle(const std::string& title) {
		header->title = title;
	}

	void setActive(bool active) {
		header->active = active;
	}

	void setPos(int x, int y, HAlignment hAlign = HAlignment::Left, VAlignment vAlign = VAlignment::Top) {
		root->setPos(x, y, hAlign, vAlign);
	}

	void setRelativePos(int x, int y) {
		root->setRelativePos(x, y);
	}

	void setRect(const Rect2i& rect) {
		root->setRect(rect);
	}

	std::string getTitle() const {
		return header->title;
	}

	Rect2i getScreenRect() const;

	Rect2i getAbsoluteRect() const {
		return root->getAbsoluteRect();
	}

	Rect2i getLocalRect() const {
		return root->getLocalRect();
	}

	Rect2i getContentRect() const {
		return root->getContentRect();
	}

	template<typename T, typename... Args>
	T* createWidget(const Rect2i& rect, WidgetType type, Args&&... args)
	{
		static_assert(std::is_base_of_v<Widget, T>);

		auto widget = std::make_unique<T>(
			*this,
			rect,
			font,
			type
		);

		
		T* ptr = widget.get();

		ptr->init(std::forward<Args>(args)...);

		widgets.push_back(std::move(widget));

		return ptr;
	}

	Button* createButton(const Rect2i& rect, const std::string& caption)
	{
		return createWidget<Button>(rect, WidgetType::Button, caption);
	}

	Label* createLabel(const Rect2i& rect, const std::string& text)
	{
		return createWidget<Label>(rect, WidgetType::Label, text);
	}

	void init();
	
	void layout();
	void draw(Canvas& canvas);

	Widget* hitTest(int x, int y);

	void addWidget(int x, int y, Widget* widget, HAlignment hAlign = HAlignment::Left, VAlignment vAlign = VAlignment::Top);

	bool close();

	virtual void onShow();
	virtual void onHide();
	virtual void onClose();
	virtual bool onResize(const Rect2i& rect, uint8_t edge);

	std::function<void()> updateLayout;

protected:

	WindowManager& windowManager;
	const Font& font;

	std::vector<std::unique_ptr<Widget>> widgets;

private:

	Rect2i screenRect;

	WindowRoot* root;

	Button* closeButton;
	

	WindowHeader* header;
	WindowContent* content;	
};