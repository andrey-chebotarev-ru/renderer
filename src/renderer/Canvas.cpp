#include "Canvas.h"

void Canvas::drawHLine(int posX, int posY, int width, color_t color)
{
    posX += originX;
    posY += originY;

    if (posY < viewport.y || posY >= viewport.y + viewport.h) {
        return;
    }

    const int screenX1 = std::max(posX, viewport.x);
    const int screenX2 = std::min(posX + width, viewport.x + viewport.w);

    const int lineWidth = screenX2 - screenX1;

    if (lineWidth <= 0) {
        return;
    }

    int offset = screenX1 + posY * framebuffer.stride;
    
    for (int x = 0; x < lineWidth; x++) {
        framebuffer.pixels[offset + x] = color;
    }
}

void Canvas::drawHLine(int posX, int posY, int width, int thickness, color_t color)
{
    if (thickness == 1) {
        drawHLine(posX, posY, width, color);
    }
    else {
        drawFillRect(Rect2i(posX, posY, width, thickness), color);
    }
}

void Canvas::drawVLine(int posX, int posY, int height, color_t color)
{
    posX += originX;
    posY += originY;

    if (posX < viewport.x || posX >= viewport.x + viewport.w) {
        return;
    }

    const int screenY1 = std::max(posY, viewport.y);
    const int screenY2 = std::min(posY + height, viewport.y + viewport.h);

    const int lineHeight = screenY2 - screenY1;

    if (lineHeight <= 0) {
        return;
    }

    int offset = posX + screenY1 * framebuffer.stride;

    for (int y = 0; y < lineHeight; y++) {
        framebuffer.pixels[offset] = color;
        offset += framebuffer.stride;
    }
}

void Canvas::drawVLine(int posX, int posY, int height, int thickness, color_t color)
{
    if (thickness == 1) {
        drawVLine(posX, posY, height, color);
    }
    else {
        drawFillRect(Rect2i(posX, posY, thickness, height), color);
    }
}

void Canvas::drawRect(const Rect2i& rect, color_t color)
{
    if (rect.w <= 0 || rect.h <= 0) {
        return;
    }

    drawHLine(rect.x, rect.y, rect.w, color);
    drawHLine(rect.x, rect.y + rect.h - 1, rect.w, color);
    drawVLine(rect.x, rect.y, rect.h, color);
    drawVLine(rect.x + rect.w - 1, rect.y, rect.h, color);
}

void Canvas::drawFillRect(const Rect2i& rect, color_t color)
{
    const int screenX1 = std::max(originX + rect.x, viewport.x);
    const int screenX2 = std::min(originX + rect.x + rect.w, viewport.x + viewport.w);

    const int screenY1 = std::max(originY + rect.y, viewport.y);
    const int screenY2 = std::min(originY + rect.y + rect.h, viewport.y + viewport.h);

    const int rectWidth = screenX2 - screenX1;
    const int rectHeight = screenY2 - screenY1;

    if (rectWidth <= 0 || rectHeight <= 0) {
        return;
    }

    for (int y = 0; y < rectHeight; y++) {

        color_t* fbPtr = framebuffer.pixels + screenX1 + (screenY1 + y) * framebuffer.stride;

        for (int x = 0; x < rectWidth; x++) {
            fbPtr[x] = color;
        }
    }
}

void Canvas::drawGradientRect(const Rect2i& rect, color_t startColor, color_t endColor, GradientDirection direction)
{
    if (direction == GradientDirection::Horizontal) {
        const float step = 1.0f / std::max(1, rect.w - 1);

        for (int x = 0; x < rect.w; x++) {
            drawVLine(rect.x + x, rect.y, rect.h, Color::lerp(startColor, endColor, step * x));
        }
    }
    else {
        const float step = 1.0f / std::max(1, rect.h - 1);

        for (int y = 0; y < rect.h; y++) {
            drawVLine(rect.x, rect.y + y, rect.w, Color::lerp(startColor, endColor, step * y));
        }
    }
}

template<bool drawOutline>
void Canvas::drawChar(uint8_t c, int posX, int posY, const ColorLUT& lut, const Font& font)
{
    posX += originX;
    posY += originY;

    const CharInfo& info = font.chars[c];

    const int screenX1 = std::max(posX, viewport.x);
    const int screenX2 = std::min(posX + info.width, viewport.x + viewport.w);

    const int screenY1 = std::max(posY, viewport.y);
    const int screenY2 = std::min(posY + font.charHeight, viewport.y + viewport.h);

    const int charWidth = screenX2 - screenX1;
    const int charHeight = screenY2 - screenY1;

    if (charWidth <= 0 || charHeight <= 0) {
        return;
    }

    const int charOffset = info.offset + (screenX1 - posX) + (screenY1 - posY) * font.tableWidth;

    for (int y = 0; y < charHeight; y++) {

        const uint8_t* pixPtr = font.table + charOffset + y * font.tableWidth;
        color_t* fbPtr = framebuffer.pixels + screenX1 + (screenY1 + y) * framebuffer.stride;

        for (int x = 0; x < charWidth; x++) {

            uint8_t idx = pixPtr[x];

            if (idx != 255 && (drawOutline || idx != 32)) {
                fbPtr[x] = lut.table[idx];
            }
        }
    }
}

void Canvas::drawText(const std::string& text, int x, int y, const Font& font, const TextStyle& textStyle)
{
    int offsetX = x;
    int offsetY = y;

    ColorLUT lut = Color::generateLut(textStyle.color, textStyle.outline);

    for (uint8_t c : text) {

        if (c == '\n') {
            offsetY += font.charHeight;
            offsetX = x;
            continue;
        }

        if (textStyle.drawOutline) {
            drawChar<true>(c, offsetX, offsetY, lut, font);
        }
        else {
            drawChar<false>(c, offsetX, offsetY, lut, font);
        }
        

        offsetX += font.chars[c].width;
    }
}