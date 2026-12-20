#pragma once

#include "Widget.h"

class GUIManager
{
public:

	// Выбранный мышью виджет
	struct SelectedWidget
	{
		Widget* widget = nullptr;

		// Чтобы отправить событие только один раз
		enum State {
			UP,
			DOWN
		};

		State state = UP;
	};

	explicit GUIManager();

	void addToScreen(int x, int y, Widget* widget);

	void mouseEvent(int x, int y, bool down);

	void update(Canvas& canvas, int mouseX, int mouseY);

private:

	SelectedWidget selectedWidget;

	Widget screen;
};