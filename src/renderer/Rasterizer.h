#pragma once

#include "common/Triangle.h"
#include "common/Texture.h"
#include "common/Color.h"
#include "common/Surface.h"
#include "common/ThreadPool.h"
#include "common/Debug.h"

#include "ViewportClipper.h"

constexpr size_t maxSpans = 200000;
constexpr size_t regionCount = 16;
constexpr size_t threadCount = 4;

enum class RasterMode
{
    World,
    Opaque,
    Masked,
    Translucent
};

enum class InstructionSet
{
    Scalar,
    SSE41,
    AVX2
};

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
        frameBuffer = static_cast<uint16_t*>(std::malloc(screenWidth * screenHeight * sizeof(uint16_t) + sizeof(uint16_t)));
    }

    ~Rasterizer()
    {
        std::free(zBuffer);
        std::free(frameBuffer);
    }

    void clearBuffers();
    const uint16_t* getFrameBuffer() const;

    void drawLine(const Vec2& vec1, const Vec2& vec2, const Color& color);

    template<bool depthTest>
    bool drawTriangle(Triangle2 tri, const CachedSurface& surf, uint8_t mipLevel);

    template<bool depthTest>
    bool drawColoredTriangle(Triangle2 tri, const Color& fillColor);

    template<RasterMode mode, bool translucent>
    __forceinline int drawPolygon(const Poly2D& poly, const CachedSurface& surf, uint8_t mipLevel);
    
    template<bool depthTest>
    int drawColoredPolygon(const Poly2D& poly, const Color& fillColor);

    
    Color darken(const Color& color);

    void setPixel(uint32_t x, uint32_t y, const Color& color);

    template <InstructionSet iset>
    size_t rasterize();
    
private:

    struct SpanCommand
    {
        Span span;
        const CachedSurface* surfPtr;
        uint8_t mipLevel;
    };

    size_t worldSpanCounts[regionCount];
    size_t opaqueSpanCounts[regionCount];
    size_t maskedSpanCounts[regionCount];
    size_t translucentSpanCounts[regionCount];

    SpanCommand worldSpans[regionCount][maxSpans];
    SpanCommand opaqueSpans[regionCount][maxSpans];
    SpanCommand maskedSpans[regionCount][maxSpans];
    SpanCommand translucentSpans[regionCount][maxSpans];

    inline void addWorldSpan(size_t regionIdx, const SpanCommand& cmd) {
        worldSpans[regionIdx][worldSpanCounts[regionIdx]++] = cmd;
    }

    inline void addOpaqueSpan(size_t regionIdx, const SpanCommand& cmd) {
        opaqueSpans[regionIdx][opaqueSpanCounts[regionIdx]++] = cmd;
    }

    inline void addMaskedSpan(size_t regionIdx, const SpanCommand& cmd) {
        maskedSpans[regionIdx][maskedSpanCounts[regionIdx]++] = cmd;
    }

    inline void addTranslucentSpan(size_t regionIdx, const SpanCommand& cmd) {
        translucentSpans[regionIdx][translucentSpanCounts[regionIdx]++] = cmd;
    }

    ThreadPool pool = ThreadPool(threadCount);

    // TODO: framebuffer struct
    size_t screenWidth, screenHeight;
    
    static const float invTable[16];
    static const float mipScales[4];
    
    uint16_t* frameBuffer = nullptr;
    float* zBuffer = nullptr;
    
    Debug debug;

    __forceinline EdgeStep2D makeEdge(const Vertex2D& a, const Vertex2D& b);
    __forceinline bool makeSpan(Span& span, int y, const EdgeStep2D& a, const EdgeStep2D& b);
    void sortTriangle(Triangle2& triangle);
   

    template<RasterMode mode, InstructionSet iset>
    __forceinline void drawSpan(const Span& span, const CachedSurface& surf, uint8_t mipLevel);
    
    struct Scalar {
        template<RasterMode mode, bool clamp>
        static __forceinline void drawBlock(uint16_t blockLength, uint16_t*& fbPtr, float*& zbPtr, uint16_t* pixPtr, float uStart, float vStart, float izStart, float uStep, float vStep, float izStep, uint16_t width, uint16_t height, uint8_t alpha);

        static __forceinline uint16_t blend(uint16_t src, uint16_t dst, uint8_t alpha);
    };

    struct SSE41 {

        template<RasterMode mode, bool clamp>
        static __forceinline void drawBlock16(uint16_t*& fbPtr, float*& zbPtr, uint16_t* pixPtr, float uStart, float vStart, float izStart, float uStep, float vStep, float izStep, uint16_t width, uint16_t height, uint8_t alpha);

        template<RasterMode mode, bool clamp>
        static __forceinline void drawBlock8(uint16_t*& fbPtr, float*& zbPtr, uint16_t* pixPtr, float uStart, float vStart, float izStart, float uStep, float vStep, float izStep, uint16_t width, uint16_t height, uint8_t alpha);

        template<RasterMode mode, bool clamp>
        static __forceinline void drawBlock4(uint16_t*& fbPtr, float*& zbPtr, uint16_t* pixPtr, float uStart, float vStart, float izStart, float uStep, float vStep, float izStep, uint16_t width, uint16_t height, uint8_t alpha);

        static __forceinline __m128i blend(const __m128i& src, const __m128i& dst, uint8_t alpha);
    };
    
    struct AVX2 {

        template<RasterMode mode, bool clamp>
        static __forceinline void drawBlock16(uint16_t*& fbPtr, float*& zbPtr, uint16_t* pixPtr, float uStart, float vStart, float izStart, float uStep, float vStep, float izStep, uint16_t width, uint16_t height, uint8_t alpha);

        template<RasterMode mode, bool clamp>
        static __forceinline void drawBlock8(uint16_t*& fbPtr, float*& zbPtr, uint16_t* pixPtr, float uStart, float vStart, float izStart, float uStep, float vStep, float izStep, uint16_t width, uint16_t height, uint8_t alpha);

        static __forceinline __m256i blend(const __m256i& src, const __m256i& dst, uint8_t alpha);
    };

    /*
    * Одноцветные поверхности/debug-вывод
    */

    template<bool depthTest>
    __forceinline void drawColoredSpan(const Span& span, const Color& fillColor);

};