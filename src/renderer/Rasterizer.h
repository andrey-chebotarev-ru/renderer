#pragma once

#include "common/Triangle.h"
#include "common/Texture.h"
#include "common/Color.h"
#include "common/Surface.h"
#include "common/ThreadPool.h"
#include "common/Debug.h"

#include "ViewportClipper.h"

constexpr size_t regionCount = 16;
constexpr size_t threadCount = 4;

struct Span
{
    int y;
    int x1, x2;

    float uz1, uz2;
    float vz1, vz2;
    float iz1, iz2;

    float uzStep;
    float vzStep;
    float izStep;
};

struct EdgeStep2D
{
public:

    int y1, y2;

    float x;
    float uz;
    float vz;
    float iz;

    float xStep;
    float uzStep;
    float vzStep;
    float izStep;

    __forceinline void step()
    {
        x += xStep;
        uz += uzStep;
        vz += vzStep;
        iz += izStep;
    }
};

class Rasterizer
{
public:
    
    Rasterizer(size_t screenWidth, size_t screenHeight, const Debug& debug)
        : screenWidth(screenWidth), screenHeight(screenHeight), debug(debug)
    {
        zBuffer = static_cast<float*>(std::malloc(screenWidth * screenHeight * sizeof(float)));
        frameBuffer = static_cast<uint32_t*>(std::malloc(screenWidth * screenHeight * 4));
    }

    ~Rasterizer()
    {
        std::free(zBuffer);
        std::free(frameBuffer);
    }

    void clearBuffers();
    const uint32_t* getFrameBuffer() const;

    void drawLine(const Vec2& vec1, const Vec2& vec2, const Color& color);

    template<bool depthTest>
    bool drawTriangle(Triangle2 tri, const CachedSurface& surf, uint8_t mipLevel);

    template<bool depthTest>
    bool drawColoredTriangle(Triangle2 tri, const Color& fillColor);

    template<bool depthTest, bool masked, bool translucent>
    __forceinline int drawPolygon(const Poly2D& poly, const CachedSurface& surf, uint8_t mipLevel);
    
    template<bool depthTest>
    int drawColoredPolygon(const Poly2D& poly, const Color& fillColor);

    static __forceinline uint32_t blend(uint32_t src, uint32_t dst, uint32_t alpha);
    Color darken(const Color& color);

    void setPixel(uint32_t x, uint32_t y, const Color& color);

    template <bool simd>
    size_t rasterize();
    
private:

    struct SpanCommand
    {
        Span span;
        const CachedSurface* surfPtr;
        uint8_t mipLevel;
    };

    std::vector<SpanCommand> worldRegions[regionCount];
    std::vector<SpanCommand> opaqueRegions[regionCount];
    std::vector<SpanCommand> maskedRegions[regionCount];
    std::vector<SpanCommand> translucentRegions[regionCount];

    ThreadPool pool = ThreadPool(threadCount);

    // TODO: framebuffer struct
    size_t screenWidth, screenHeight;
    
    static const float invTable[16];
    static const float mipScales[4];
    
    uint32_t* frameBuffer = nullptr;
    float* zBuffer = nullptr;
    
    Debug debug;

    __forceinline EdgeStep2D makeEdge(const Vertex2D& a, const Vertex2D& b);
    __forceinline bool makeSpan(Span& span, int y, const EdgeStep2D& a, const EdgeStep2D& b);
    void sortTriangle(Triangle2& triangle);
   

    /*
    * Непрозрачные/masked поверхности
    */

    template<bool depthTest, bool masked, bool simd>
    __forceinline void drawSpan(const Span& span, const CachedSurface& surf, uint8_t mipLevel);
    
    template<bool depthTest, bool masked, bool clamp>
    __forceinline void drawBlock(uint16_t blockLength, uint32_t*& fbPtr, float*& zbPtr, uint32_t* pixPtr, float uStart, float vStart, float izStart, float uStep, float vStep, float izStep, uint16_t width, uint16_t height);

    template<bool depthTest, bool masked, bool clamp, bool simd>
    __forceinline void drawBlock16(uint32_t*& fbPtr, float*& zbPtr, uint32_t* pixPtr, float uStart, float vStart, float izStart, float uStep, float vStep, float izStep, uint16_t width, uint16_t height);

    template<bool depthTest, bool masked, bool clamp, bool simd>
    __forceinline void drawBlock8(uint32_t*& fbPtr, float*& zbPtr, uint32_t* pixPtr, float uStart, float vStart, float izStart, float uStep, float vStep, float izStep, uint16_t width, uint16_t height);

    /*
    * Полупрозрачные поверхности
    */

    template<bool simd>
    __forceinline void drawTranslucentSpan(const Span& span, const CachedSurface& surf, uint8_t mipLevel);

    template<bool clamp>
    __forceinline void drawTranslucentBlock(uint16_t blockLength, uint32_t*& fbPtr, float*& zbPtr, uint32_t* pixPtr, float uStart, float vStart, float izStart, float uStep, float vStep, float izStep, uint16_t width, uint16_t height, uint8_t alpha);

    template<bool clamp, bool simd>
    __forceinline void drawTranslucentBlock16(uint32_t*& fbPtr, float*& zbPtr, uint32_t* pixPtr, float uStart, float vStart, float izStart, float uStep, float vStep, float izStep, uint16_t width, uint16_t height, uint8_t alpha);

    template<bool clamp, bool simd>
    __forceinline void drawTranslucentBlock8(uint32_t*& fbPtr, float*& zbPtr, uint32_t* pixPtr, float uStart, float vStart, float izStart, float uStep, float vStep, float izStep, uint16_t width, uint16_t height, uint8_t alpha);

    /*
    * Одноцветные поверхности/debug-вывод
    */

    template<bool depthTest>
    __forceinline void drawColoredSpan(const Span& span, const Color& fillColor);

};