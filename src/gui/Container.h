#pragma once

#include "Widget.h"

class Cell;

enum class ContainerType
{
	Horizontal,
	Vertical
};

template<ContainerType type>
class Container : public Widget
{
public:
	using Widget::Widget;

	void init();

	Cell* createCell(Widget* widget);

protected:

	template<ContainerType type>
	struct Axis
	{
		constexpr int& getSize(Rect2i& rect)
		{
			return type == ContainerType::Horizontal
				? rect.w
				: rect.h;
		}

		constexpr int getSize(const Rect2i& rect)
		{
			return type == ContainerType::Horizontal
				? rect.w
				: rect.h;
		}

		constexpr int& getSize(Size2i& size)
		{
			return type == ContainerType::Horizontal
				? size.w
				: size.h;
		}

		constexpr int getSize(const Size2i& size)
		{
			return type == ContainerType::Horizontal
				? size.w
				: size.h;
		}

		constexpr int& getCrossSize(Rect2i& rect)
		{
			return type == ContainerType::Horizontal
				? rect.h
				: rect.w;
		}

		constexpr int getCrossSize(const Rect2i& rect)
		{
			return type == ContainerType::Horizontal
				? rect.h
				: rect.w;
		}

		constexpr int& getCrossSize(Size2i& size)
		{
			return type == ContainerType::Horizontal
				? size.h
				: size.w;
		}

		constexpr int getCrossSize(const Size2i& size)
		{
			return type == ContainerType::Horizontal
				? size.h
				: size.w;
		}

		constexpr int& getMainPos(Rect2i& rect)
		{
			return type == ContainerType::Horizontal
				? rect.x
				: rect.y;
		}

		constexpr int getMainPos(const Rect2i& rect)
		{
			return type == ContainerType::Horizontal
				? rect.x
				: rect.y;
		}

		constexpr int& getCrossPos(Rect2i& rect)
		{
			return type == ContainerType::Horizontal
				? rect.y
				: rect.x;
		}

		constexpr int getCrossPos(const Rect2i& rect)
		{
			return type == ContainerType::Horizontal
				? rect.y
				: rect.x;
		}
	};

	Axis<type> axis;

	Size2i measureContent() override;
	void arrangeChildren() override;

private:

	using Widget::addChild;

	std::vector<Rect2i> cellRects;
};

using HContainer = Container<ContainerType::Horizontal>;
using VContainer = Container<ContainerType::Vertical>;