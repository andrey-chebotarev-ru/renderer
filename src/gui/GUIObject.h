#pragma once

#include <cstdint>
#include <string>

class Widget;
class Window;

// Что под курсором?
enum class GUIObjectType
{
	None,			// Пустая область экрана
	Window,			// Пустая область окна
	WindowHeader,	// Заголовок окна
	WindowResize,	// Область изменения размера окна
	Widget			// Виджет
};

// Выбранная для изменения размера окна грань
enum ResizeEdge : uint8_t
{
	None = 0,
	Left = 1,
	Right = 1 << 1,
	Top = 1 << 2,
	Bottom = 1 << 3
};

struct GUIObject
{
	GUIObjectType type = GUIObjectType::None;

	uint8_t resizeEdge = ResizeEdge::None; // Грань или угол для изменения размера окна

	Window* window = nullptr; // Указатель на найденное окно
	Widget* widget = nullptr; // Указатель на найденный виджет

	bool operator == (const GUIObject& hover) {
		return (type == hover.type && resizeEdge == hover.resizeEdge && window == hover.window && widget == hover.widget);
	}

	bool operator != (const GUIObject& hover) {
		return !(*this == hover);
	}

	std::string getEdgeName() const
	{
		if (resizeEdge == ResizeEdge::None) {
			return "None";
		}

		std::string result;

		if (resizeEdge & ResizeEdge::Top) {
			result += " Top";
		}
		if (resizeEdge & ResizeEdge::Bottom) {
			result += " Bottom";
		}

		if (resizeEdge & ResizeEdge::Left) {
			result += " Left";
		}
		if (resizeEdge & ResizeEdge::Right) {
			result += " Right";
		}

		return result;
	}
};