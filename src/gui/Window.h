#pragma once

#include "Button.h"

class GUIManager;

class WindowHeader : public Widget
{
public:

	explicit WindowHeader(const Font& font);
	
	bool active = true;
	std::string title = "";

protected:

	void drawContent(Canvas& canvas, int width, int height) override;

private:

	const Font& font;
};

class WindowContent : public Widget
{
public:

	explicit WindowContent();
};

class WindowRoot : public Widget
{
public:

	explicit WindowRoot(int width, int height);
};

class Window
{
public:

	explicit Window(int width, int height, GUIManager& guiManager, const Font& font);

	virtual ~Window() = default;

	void setTitle(const std::string& title) {
		header.title = title;
	}

	void setActive(bool active) {
		header.active = active;
	}

	void setPos(int x, int y) {
		root.setPos(x, y);
	}

	void setRelativePos(int x, int y) {
		root.setRelativePos(x, y);
	}

	std::string getTitle() const {
		return header.title;
	}

	Rect2i getLocalRect() const {
		return root.getRect();
	}

	void layout(const Rect2i& screenRect);
	void draw(Canvas& canvas);

	Widget* hitTest(int x, int y);

	void addWidget(int x, int y, Widget* widget, HAlignment hAlign = HAlignment::Left, VAlignment vAlign = VAlignment::Top);

	bool close();

	virtual void onShow();
	virtual void onHide();
	virtual void onClose();

protected:

	GUIManager& guiManager;
	const Font& font;

private:

	WindowRoot root;

	Button closeButton;
	

	WindowHeader header;
	WindowContent content;	
};