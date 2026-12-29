#include "Cell.h"

#include "Label.h"

#include "common/Debug.h"

void Cell::init()
{
	showBackground = false;

	border.setSize(1);
	border.setColor(Color::black);

	widthMode = SizeMode::Fill;
	heightMode = SizeMode::Fill;
}