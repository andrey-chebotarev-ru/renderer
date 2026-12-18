#include "Framebuffer.h"

#include <assert.h>

Framebuffer::Framebuffer(int width, int height)
{
	assert(setup(width, height));
}

Framebuffer::~Framebuffer()
{
	free();
}

bool Framebuffer::setup(int width, int height)
{
	assert(width > 0 && height > 0);

	this->width = width;
	this->height = height;

	this->stride = width;

	this->pixels = reinterpret_cast<pixel_t*>(std::malloc(width * height * sizeof(pixel_t) + sizeof(pixel_t)));

	this->pixelCount = width * height;

	return (this->pixels != nullptr);
}

void Framebuffer::free()
{
	if (this->pixels != nullptr) {
		std::free(this->pixels);
		this->pixels = nullptr;
	}
}

Rect2i Framebuffer::getViewport()
{
	return Rect2i(0, 0, width, height);
}
