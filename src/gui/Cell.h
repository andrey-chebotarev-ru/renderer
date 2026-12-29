#pragma once

#include "Widget.h"

class Cell : public Widget
{
public:
	using Widget::Widget;

	void init();

	void setWeight(float weight) {
		this->weight = weight;
	}

	float getWeight() const {
		return weight;
	}

protected:

private:

	float weight = 0;
};