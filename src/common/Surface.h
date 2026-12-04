#pragma once

#include <cstdint>
#include <algorithm>
#include <vector>

#include "Color.h"
#include "Texture.h"
#include "Face.h"

class CachedSurface
{
public:
    std::string name;
    int32_t startU;
    int32_t startV;
    int32_t widths[4];
    int32_t heights[4];
    uint16_t* pixels[4];
    bool masked;
    bool translucent = false;
    uint8_t alpha = 255;
};

class SurfaceCache
{
public:
    size_t cache(const Face& face, const Texture& tex, uint16_t alpha);
    const CachedSurface& get(size_t idx) const;

    ~SurfaceCache();

private:
    inline uint16_t toRGB565(const Color& c);
    inline uint16_t toRGB565(uint32_t rgba);

    std::vector<uint16_t*> pointers;
    std::vector<CachedSurface> surfaces;

    
};