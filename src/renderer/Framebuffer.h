#pragma once

#include "common/Common.h"
#include "common/Rect.h"

struct Framebuffer
{
	int width = 0;
	int height = 0;

	int stride = 0;
	pixel_t* pixels = nullptr;

	int pixelCount = 0;

	explicit Framebuffer(int width, int height);
	~Framebuffer();

	bool setup(int width, int height);
	void free();

	Rect2i getViewport();
};