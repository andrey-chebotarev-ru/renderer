#include "Cell.h"

#include "Label.h"

#include "common/Debug.h"

void Cell::init()
{
	showBackground = false;

	setSizeMode(
		SizeMode::Fill,
		SizeMode::Fill
	);
}