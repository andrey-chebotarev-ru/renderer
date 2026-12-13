#pragma once

#include "common/Triangle.h"
#include "common/Texture.h"
#include "common/Color.h"
#include "common/Surface.h"
#include "common/ThreadPool.h"
#include "common/Debug.h"
#include "common/Font.h"

#include "ViewportClipper.h"
#include "SpanBuffer.h"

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
        : screenWidth(screenWidth), screenHeight(screenHeight), debug(debug), spanBuffer(screenWidth, screenHeight),
        worldSpans(regionCount, screenHeight),
        opaqueSpans(regionCount, screenHeight),
        maskedSpans(regionCount, screenHeight),
        translucentSpans(regionCount, screenHeight)
    {
        frameBuffer = static_cast<uint16_t*>(std::malloc(screenWidth * screenHeight * sizeof(uint16_t) + sizeof(uint16_t)));
        zBuffer = static_cast<float*>(std::malloc(screenWidth * screenHeight * sizeof(float)));
    }

    ~Rasterizer()
    {
        std::free(zBuffer);
        std::free(frameBuffer);
    }

    size_t getScreenWidth() {
        return screenWidth;
    }

    size_t getScreenHeight() {
        return screenHeight;
    }

    const uint16_t* getFrameBuffer() const;

    void clearBuffers();

    void drawLine(const Vec2& vec1, const Vec2& vec2, const Color& color);

    template<bool depthTest>
    bool drawTriangle(Triangle2 tri, const CachedSurface& surf, uint8_t mipLevel);

    template<bool depthTest>
    bool drawColoredTriangle(Triangle2 tri, const Color& fillColor);

    template<RasterMode mode, bool translucent>
    __forceinline int drawPolygon(const Poly2D& poly, const CachedSurface& surf, uint8_t mipLevel, size_t& clippedSpanCount, bool useSpanBuffer);
    
    template<bool depthTest>
    int drawColoredPolygon(const Poly2D& poly, const Color& fillColor);

    void setPixel(uint32_t x, uint32_t y, const Color& color);

    template <InstructionSet iset>
    size_t rasterize();

    void dimScreen(uint8_t brightness);
   
    void drawColoredRect(const Rect2i& rect, color_t color);

    void drawChar(uint8_t c, int posX, int posY, const ColorLUT& lut, const Font& font, const Rect2i& viewport);

    void drawText(const std::string& text, int x, int y, color_t color, const Font& font, const Rect2i& viewport);
    void drawText(const std::string& text, int x, int y, color_t color, const Font& font);

    bool worldIsRasterized();
    size_t occupiedRowCount();
    
private:

    SpanList worldSpans;
    SpanList opaqueSpans;
    SpanList maskedSpans;
    SpanList translucentSpans;

    ThreadPool pool = ThreadPool(threadCount);

    // TODO: framebuffer struct
    size_t screenWidth, screenHeight;
    
    SpanBuffer spanBuffer;

    static const float invTable[16];
    static const float mipScales[4];
    
    uint16_t* frameBuffer = nullptr;
    float* zBuffer = nullptr;
    
    int pitch;

    Debug debug;

    __forceinline EdgeStep2D makeEdge(const Vertex2D& a, const Vertex2D& b);
    __forceinline bool makeSpan(Span& span, int y, const EdgeStep2D& a, const EdgeStep2D& b);
    void sortTriangle(Triangle2& triangle);
   

    template<RasterMode mode, InstructionSet iset>
    __forceinline void drawSpan(const Span& span, const CachedSurface* surfPtr, uint8_t mipLevel);
    
    struct Scalar {

        static const float ditherOffsets[2][2][2];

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