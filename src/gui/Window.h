#pragma once

#include "Button.h"
#include "Label.h"
#include "GUIObject.h"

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

	void init();
};

class WindowRoot : public Widget
{
public:
	using Widget::Widget;

	void init();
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
		return header->title;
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

		ptr->init(
			std::forward<Args>(args)...
		);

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

	Widget* findWidget(int x, int y);
	static uint8_t findResizeAreas(const Rect2i& windowRect, int x, int y);
	GUIObject findObject(int x, int y);
	
	void addWidget(Widget* widget);

	bool close();

	virtual void onShow();
	virtual void onHide();
	virtual void onClose();
	virtual bool canResize(const Rect2i& rect, uint8_t edge);
	virtual void onResize();
	virtual void onMouseEnter(GUIObject object);
	virtual void onMouseLeave(GUIObject object);

	std::function<void()> updateLayout;

protected:

	WindowManager& windowManager;
	const Font& font;

	std::vector<std::unique_ptr<Widget>> widgets;

	bool resizable = true;

private:

	Rect2i screenRect;

	WindowRoot* root = nullptr;

	Button* closeButton = nullptr;

	WindowHeader* header = nullptr;
	WindowContent* content = nullptr;	
};