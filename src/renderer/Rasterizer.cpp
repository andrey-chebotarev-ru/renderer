#include "Rasterizer.h"

#include <cmath>
#include <immintrin.h>

const float Rasterizer::invTable[16] = { 1.0f, 1.0f / 2, 1.0f / 3, 1.0f / 4, 1.0f / 5, 1.0f / 6, 1.0f / 7, 1.0f / 8, 1.0f / 9, 1.0f / 10, 1.0f / 11, 1.0f / 12, 1.0f / 13, 1.0f / 14, 1.0f / 15, 1.0f / 16 };
const float Rasterizer::mipScales[4] = { 1.0f, 0.5f, 0.25f, 0.125f };

const uint16_t* Rasterizer::getFrameBuffer() const
{
    return frameBuffer;
}

void Rasterizer::clearBuffers()
{
    memset(frameBuffer, 0, screenWidth * screenHeight * sizeof(uint16_t));
    memset(zBuffer, 0, screenWidth * screenHeight * sizeof(float));

    /*
    for (int i = 0; i < regionCount; i++) {
        worldSpans[i].clear();
        opaqueSpans[i].clear();
        maskedSpans[i].clear();
        translucentSpans[i].clear();
    }
    */

    for (int i = 0; i < regionCount; i++) {
        worldSpanCounts[i] = 0;
        opaqueSpanCounts[i] = 0;
        maskedSpanCounts[i] = 0;
        translucentSpanCounts[i] = 0;
    }
}

void Rasterizer::sortTriangle(Triangle2& triangle)
{
    if (triangle.v0.pos.y > triangle.v1.pos.y) {
        std::swap(triangle.v0, triangle.v1);
    }

    if (triangle.v0.pos.y > triangle.v2.pos.y) {
        std::swap(triangle.v0, triangle.v2);
    }

    if (triangle.v1.pos.y > triangle.v2.pos.y) {
        std::swap(triangle.v1, triangle.v2);
    }
}

__forceinline EdgeStep2D Rasterizer::makeEdge(const Vertex2D& a, const Vertex2D& b)
{
    EdgeStep2D edge;

    edge.y1 = std::ceilf(a.pos.y);
    edge.y2 = std::ceilf(b.pos.y);

    float prestep = edge.y1 - a.pos.y;
    float idy = 1.0f / (b.pos.y - a.pos.y);

    edge.xStep = (b.pos.x - a.pos.x) * idy;
    edge.uzStep = (b.uz - a.uz) * idy;
    edge.vzStep = (b.vz - a.vz) * idy;
    edge.izStep = (b.iz - a.iz) * idy;

    edge.x = a.pos.x + prestep * edge.xStep;
    edge.uz = a.uz + prestep * edge.uzStep;
    edge.vz = a.vz + prestep * edge.vzStep;
    edge.iz = a.iz + prestep * edge.izStep;

    return edge;
}

__forceinline bool Rasterizer::makeSpan(Span& span, int y, const EdgeStep2D& a, const EdgeStep2D& b)
{
    const EdgeStep2D* left = &a;
    const EdgeStep2D* right = &b;

    if (left->x > right->x) {
        std::swap(left, right);
    }

    span.y = y;

    span.x1 = std::ceilf(left->x);
    span.x2 = std::ceilf(right->x);

    if (span.x1 >= span.x2) {
        return false;
    }

    float prestep = span.x1 - left->x;
    float invDx = 1.0f / (right->x - left->x);

    span.uzStep = (right->uz - left->uz) * invDx;
    span.vzStep = (right->vz - left->vz) * invDx;
    span.izStep = (right->iz - left->iz) * invDx;

    span.uz1 = left->uz + prestep * span.uzStep;
    span.vz1 = left->vz + prestep * span.vzStep;
    span.iz1 = left->iz + prestep * span.izStep;

    span.uz2 = right->uz;
    span.vz2 = right->vz;
    span.iz2 = right->iz;

    return true;
}

void Rasterizer::setPixel(uint32_t x, uint32_t y, const Color& color)
{
    if (x < 0 || x >= screenWidth || y < 0 || y >= screenHeight) {
        return;
    }

    size_t offset = x + y * screenWidth;

    *(Color*)(frameBuffer + offset) = color;
}

template<bool depthTest, bool masked, bool simd>
__forceinline void Rasterizer::drawSpan(const Span& span, const CachedSurface& surf, uint8_t mipLevel)
{
    const float scale = mipScales[mipLevel];

    if (span.y < 0 || span.y >= screenHeight) {
        return;
    }

    const int x1 = std::max(span.x1, 0);
    const int x2 = std::min(span.x2, static_cast<int>(screenWidth));
    const int spanLength = x2 - x1;

    if (spanLength <= 0) {
        return;
    }

    float uzStart = span.uz1;
    float vzStart = span.vz1;
    float izStart = span.iz1;

    if (span.x1 < 0)
    {
        const float offset = -span.x1;

        uzStart += offset * span.uzStep;
        vzStart += offset * span.vzStep;
        izStart += offset * span.izStep;
    }

    const uint16_t width = surf.widths[mipLevel];
    const uint16_t height = surf.heights[mipLevel];

    uint16_t* fbPtr = &frameBuffer[x1 + span.y * screenWidth];
    float* zbPtr = &zBuffer[x1 + span.y * screenWidth];
    uint16_t* pixPtr = surf.pixels[mipLevel];

    const uint16_t blockCount = spanLength >> 4; // spanLength / 16
    uint16_t tailLength = spanLength & 15; // spanLength % 16

    float izStep = span.izStep;

    float zStart = 1.0f / izStart;
    float uStart = (uzStart * zStart - surf.startU) * scale;
    float vStart = (vzStart * zStart - surf.startV) * scale;

    if (blockCount > 0) {

        const float izBlockStep = izStep * 16;
        const float uzBlockStep = span.uzStep * 16;
        const float vzBlockStep = span.vzStep * 16;

        for (int i = 0; i < blockCount; i++) {

            const float izEnd = izStart + izBlockStep;
            const float uzEnd = uzStart + uzBlockStep;
            const float vzEnd = vzStart + vzBlockStep;

            const float zEnd = 1.0f / izEnd;
            const float uEnd = (uzEnd * zEnd - surf.startU) * scale;
            const float vEnd = (vzEnd * zEnd - surf.startV) * scale;

            const float uStep = (uEnd - uStart) * invTable[15];
            const float vStep = (vEnd - vStart) * invTable[15];

            const float uMin = std::min(uStart, uEnd);
            const float uMax = std::max(uStart, uEnd);

            const float vMin = std::min(vStart, vEnd);
            const float vMax = std::max(vStart, vEnd);

            const bool clamp = (uMin < 0.0f || uMax >= width || vMin < 0.0f || vMax >= height);

            if (clamp) {
                drawBlock16<depthTest, masked, true, simd>(fbPtr, zbPtr, pixPtr, uStart, vStart, izStart, uStep, vStep, izStep, width, height);
            }
            else {
                drawBlock16<depthTest, masked, false, simd>(fbPtr, zbPtr, pixPtr, uStart, vStart, izStart, uStep, vStep, izStep, width, height);
            }

            uStart = uEnd;
            vStart = vEnd;

            uzStart = uzEnd;
            vzStart = vzEnd;
            izStart = izEnd;
        }

    }

    if (tailLength > 0) {

        const float izEnd = izStart + span.izStep * tailLength;
        const float uzEnd = uzStart + span.uzStep * tailLength;
        const float vzEnd = vzStart + span.vzStep * tailLength;

        const float zEnd = 1.0f / izEnd;
        const float uEnd = (uzEnd * zEnd - surf.startU) * scale;
        const float vEnd = (vzEnd * zEnd - surf.startV) * scale;

        const float uStep = (uEnd - uStart) * invTable[tailLength - 1];
        const float vStep = (vEnd - vStart) * invTable[tailLength - 1];

        const float uMin = std::min(uStart, uEnd);
        const float uMax = std::max(uStart, uEnd);

        const float vMin = std::min(vStart, vEnd);
        const float vMax = std::max(vStart, vEnd);

        const bool clamp = (uMin < 0.0f || uMax >= width || vMin < 0.0f || vMax >= height);

        if (tailLength >= 8) {

            if (clamp) {
                drawBlock8<depthTest, masked, true, simd>(fbPtr, zbPtr, pixPtr, uStart, vStart, izStart, uStep, vStep, izStep, width, height);
            }
            else {
                drawBlock8<depthTest, masked, false, simd>(fbPtr, zbPtr, pixPtr, uStart, vStart, izStart, uStep, vStep, izStep, width, height);
            }

            uStart += (uStep * 8);
            vStart += (vStep * 8);
            izStart += (izStep * 8);

            tailLength -= 8;
        }

        if (tailLength > 0) {
            
            if (clamp) {
                drawBlock<depthTest, masked, true>(tailLength, fbPtr, zbPtr, pixPtr, uStart, vStart, izStart, uStep, vStep, izStep, width, height);
            }
            else {
                drawBlock<depthTest, masked, false>(tailLength, fbPtr, zbPtr, pixPtr, uStart, vStart, izStart, uStep, vStep, izStep, width, height);
            }

        }
    }
}

template<bool depthTest, bool masked, bool clamp>
__forceinline void Rasterizer::drawBlock(uint16_t blockLength, uint16_t*& fbPtr, float*& zbPtr, uint16_t* pixPtr, float uStart, float vStart, float izStart, float uStep, float vStep, float izStep, uint16_t width, uint16_t height)
{
    float u = uStart;
    float v = vStart;
    float iz = izStart;

    for (uint16_t i = 0; i < blockLength; i++) {

        if (!depthTest || *zbPtr < iz) {

            int s = static_cast<int>(u);
            int t = static_cast<int>(v);

            if constexpr (clamp) {
                s = std::clamp(s, 0, width - 1);
                t = std::clamp(t, 0, height - 1);
            }

            const uint16_t c = pixPtr[t * width + s];

            if (!masked || (c != 0x001F)) {
                *fbPtr = c;
                *zbPtr = iz;
            }
        }

        u += uStep;
        v += vStep;
        iz += izStep;

        fbPtr++;
        zbPtr++;
    }
}

template<bool depthTest, bool masked, bool clamp, bool simd>
__forceinline void Rasterizer::drawBlock16(uint16_t*& fbPtr, float*& zbPtr, uint16_t* pixPtr, float uStart, float vStart, float izStart, float uStep, float vStep, float izStep, uint16_t width, uint16_t height)
{
    drawBlock8<depthTest, masked, clamp, simd>(fbPtr, zbPtr, pixPtr, uStart, vStart, izStart, uStep, vStep, izStep, width, height);

    uStart += (uStep * 8);
    vStart += (vStep * 8);
    izStart += (izStep * 8);

    drawBlock8<depthTest, masked, clamp, simd>(fbPtr, zbPtr, pixPtr, uStart, vStart, izStart, uStep, vStep, izStep, width, height);
}

template<bool depthTest, bool masked, bool clamp, bool simd>
__forceinline void Rasterizer::drawBlock8(uint16_t*& fbPtr, float*& zbPtr, uint16_t* pixPtr, float uStart, float vStart, float izStart, float uStep, float vStep, float izStep, uint16_t width, uint16_t height)
{
    if constexpr (simd) {

        __m256 steps = _mm256_setr_ps(0, 1, 2, 3, 4, 5, 6, 7);

        // iz = izStart + izStep * [0, 1, 2, 3, 4, 5, 6 , 7]
        __m256 iz = _mm256_fmadd_ps(_mm256_set1_ps(izStep), steps, _mm256_set1_ps(izStart));

        __m256i writeMask = _mm256_set1_epi32(0xFFFFFFFF);

        if constexpr (depthTest) {

            __m256 oldZ = _mm256_loadu_ps(zbPtr);
            writeMask = _mm256_castps_si256(_mm256_cmp_ps(oldZ, iz, _CMP_LT_OQ));

            if (_mm256_testz_si256(writeMask, writeMask)) {
                fbPtr += 8;
                zbPtr += 8;
                return;
            }
        }

        // u = uStart + uStep * [0, 1, 2, 3, 4, 5, 6 , 7]
        __m256 u = _mm256_fmadd_ps(_mm256_set1_ps(uStep), steps, _mm256_set1_ps(uStart));

        // v = vStart + vStep * [0, 1, 2, 3, 4, 5, 6 , 7]
        __m256 v = _mm256_fmadd_ps(_mm256_set1_ps(vStep), steps, _mm256_set1_ps(vStart));

        if constexpr (clamp) {

            // u = max(u, 0)
            u = _mm256_max_ps(u, _mm256_setzero_ps());

            // u = min(u, width - 1)
            u = _mm256_min_ps(u, _mm256_set1_ps(width - 1));

            // v = max(v, 0)
            v = _mm256_max_ps(v, _mm256_setzero_ps());

            // v = min(v, height - 1)
            v = _mm256_min_ps(v, _mm256_set1_ps(height - 1));
        }

        // s = int(u)
        __m256i s = _mm256_cvttps_epi32(u);

        // t = int(v)
        __m256i t = _mm256_cvttps_epi32(v);

        // s + t * width
        __m256i indices = _mm256_add_epi32(s, _mm256_mullo_epi32(t, _mm256_set1_epi32(width)));

        const __m256i pixelMask = _mm256_set1_epi32(0xFFFF);

        __m256i src;

        // Загрузка текселей src по вычисленным индексам
        if constexpr (depthTest) {
            src = _mm256_mask_i32gather_epi32(
                _mm256_setzero_si256(),
                reinterpret_cast<const int*>(pixPtr),
                indices,
                writeMask,
                2
            );
        }
        else {
            src = _mm256_i32gather_epi32(
                reinterpret_cast<const int*>(pixPtr),
                indices,
                2
            );
        }

        // Нужно отбросить старшую половину каждого элемента
        src = _mm256_and_si256(src, pixelMask);

        if constexpr (masked)
        {
            __m256i transparentMask = _mm256_cmpeq_epi32(
                src, _mm256_set1_epi32(0x001F)
            );

            writeMask = _mm256_andnot_si256(transparentMask, writeMask);
        }

        {
            // Упаковываем src 32 -> 16 бит
            __m128i src16 = _mm_packus_epi32(
                _mm256_castsi256_si128(src),
                _mm256_extracti128_si256(src, 1)
            );

            if constexpr (!depthTest && !masked) {

                _mm_storeu_si128(
                    reinterpret_cast<__m128i*>(fbPtr),
                    src16
                );

                _mm256_storeu_ps(zbPtr, iz);
            }
            else {
                
                // Загрузка пикселей из framebuffer
                __m128i dst16 = _mm_loadu_si128(
                    reinterpret_cast<const __m128i*>(fbPtr)
                );

                // Упаковываем writeMask 32 -> 16 бит
                __m128i writeMask16 = _mm_packs_epi32(
                    _mm256_castsi256_si128(writeMask),
                    _mm256_extracti128_si256(writeMask, 1)
                );

                // Записываем результат выборки из dst и src по маске writeMask
                _mm_storeu_si128(
                    reinterpret_cast<__m128i*>(fbPtr),
                    _mm_blendv_epi8(dst16, src16, writeMask16)
                );

                _mm256_maskstore_ps(zbPtr, writeMask, iz);
            }
        }

        fbPtr += 8;
        zbPtr += 8;
    }
    else {
        drawBlock<depthTest, masked, clamp>(8, fbPtr, zbPtr, pixPtr, uStart, vStart, izStart, uStep, vStep, izStep, width, height);
    }
}

template<bool simd>
__forceinline void Rasterizer::drawTranslucentSpan(const Span& span, const CachedSurface& surf, uint8_t mipLevel)
{
    const float scale = mipScales[mipLevel];

    if (span.y < 0 || span.y >= screenHeight) {
        return;
    }

    const int x1 = std::max(span.x1, 0);
    const int x2 = std::min(span.x2, static_cast<int>(screenWidth));
    const int spanLength = x2 - x1;

    if (spanLength <= 0) {
        return;
    }

    float uzStart = span.uz1;
    float vzStart = span.vz1;
    float izStart = span.iz1;

    if (span.x1 < 0)
    {
        const float offset = -span.x1;

        uzStart += offset * span.uzStep;
        vzStart += offset * span.vzStep;
        izStart += offset * span.izStep;
    }

    const uint16_t width = surf.widths[mipLevel];
    const uint16_t height = surf.heights[mipLevel];

    const uint8_t alpha = surf.alpha;

    uint16_t* fbPtr = &frameBuffer[x1 + span.y * screenWidth];
    float* zbPtr = &zBuffer[x1 + span.y * screenWidth];
    uint16_t* pixPtr = surf.pixels[mipLevel];

    const uint16_t blockCount = spanLength >> 4; // spanLength / 16
    uint16_t tailLength = spanLength & 15; // spanLength % 16

    float izStep = span.izStep;

    float zStart = 1.0f / izStart;
    float uStart = (uzStart * zStart - surf.startU) * scale;
    float vStart = (vzStart * zStart - surf.startV) * scale;

    if (blockCount > 0) {

        const float izBlockStep = izStep * 16;
        const float uzBlockStep = span.uzStep * 16;
        const float vzBlockStep = span.vzStep * 16;

        for (int i = 0; i < blockCount; i++) {

            const float izEnd = izStart + izBlockStep;
            const float uzEnd = uzStart + uzBlockStep;
            const float vzEnd = vzStart + vzBlockStep;

            const float zEnd = 1.0f / izEnd;
            const float uEnd = (uzEnd * zEnd - surf.startU) * scale;
            const float vEnd = (vzEnd * zEnd - surf.startV) * scale;

            const float uStep = (uEnd - uStart) * invTable[15];
            const float vStep = (vEnd - vStart) * invTable[15];

            const float uMin = std::min(uStart, uEnd);
            const float uMax = std::max(uStart, uEnd);

            const float vMin = std::min(vStart, vEnd);
            const float vMax = std::max(vStart, vEnd);

            const bool clamp = (uMin < 0.0f || uMax >= width || vMin < 0.0f || vMax >= height);

            if (clamp) {
                drawTranslucentBlock16<true, simd>(fbPtr, zbPtr, pixPtr, uStart, vStart, izStart, uStep, vStep, izStep, width, height, alpha);
            }
            else {
                drawTranslucentBlock16<false, simd>(fbPtr, zbPtr, pixPtr, uStart, vStart, izStart, uStep, vStep, izStep, width, height, alpha);
            }

            uStart = uEnd;
            vStart = vEnd;

            uzStart = uzEnd;
            vzStart = vzEnd;
            izStart = izEnd;
        }

    }

    if (tailLength > 0) {

        const float izEnd = izStart + span.izStep * tailLength;
        const float uzEnd = uzStart + span.uzStep * tailLength;
        const float vzEnd = vzStart + span.vzStep * tailLength;

        const float zEnd = 1.0f / izEnd;
        const float uEnd = (uzEnd * zEnd - surf.startU) * scale;
        const float vEnd = (vzEnd * zEnd - surf.startV) * scale;

        const float uStep = (uEnd - uStart) * invTable[tailLength - 1];
        const float vStep = (vEnd - vStart) * invTable[tailLength - 1];

        const float uMin = std::min(uStart, uEnd);
        const float uMax = std::max(uStart, uEnd);

        const float vMin = std::min(vStart, vEnd);
        const float vMax = std::max(vStart, vEnd);

        const bool clamp = (uMin < 0.0f || uMax >= width || vMin < 0.0f || vMax >= height);

        if (tailLength >= 8) {

            if (clamp) {
                drawTranslucentBlock8<true, simd>(fbPtr, zbPtr, pixPtr, uStart, vStart, izStart, uStep, vStep, izStep, width, height, alpha);
            }
            else {
                drawTranslucentBlock8<false, simd>(fbPtr, zbPtr, pixPtr, uStart, vStart, izStart, uStep, vStep, izStep, width, height, alpha);
            }

            uStart += (uStep * 8);
            vStart += (vStep * 8);
            izStart += (izStep * 8);

            tailLength -= 8;
        }

        if (tailLength > 0) {

            if (clamp) {
                drawTranslucentBlock<true>(tailLength, fbPtr, zbPtr, pixPtr, uStart, vStart, izStart, uStep, vStep, izStep, width, height, alpha);
            }
            else {
                drawTranslucentBlock<false>(tailLength, fbPtr, zbPtr, pixPtr, uStart, vStart, izStart, uStep, vStep, izStep, width, height, alpha);
            }

        }
    }
}

template<bool clamp>
__forceinline void Rasterizer::drawTranslucentBlock(uint16_t blockLength, uint16_t*& fbPtr, float*& zbPtr, uint16_t* pixPtr, float uStart, float vStart, float izStart, float uStep, float vStep, float izStep, uint16_t width, uint16_t height, uint8_t alpha)
{
    float u = uStart;
    float v = vStart;
    float iz = izStart;

    for (int i = 0; i < blockLength; i++) {

        if (*zbPtr < iz) {

            int s = static_cast<int>(u);
            int t = static_cast<int>(v);

            if constexpr (clamp) {
                s = std::clamp(s, 0, width - 1);
                t = std::clamp(t, 0, height - 1);
            }

            *fbPtr = blend(pixPtr[t * width + s], *fbPtr, alpha);
        }

        u += uStep;
        v += vStep;
        iz += izStep;

        fbPtr++;
        zbPtr++;
    }
}

template<bool clamp, bool simd>
__forceinline void Rasterizer::drawTranslucentBlock16(uint16_t*& fbPtr, float*& zbPtr, uint16_t* pixPtr, float uStart, float vStart, float izStart, float uStep, float vStep, float izStep, uint16_t width, uint16_t height, uint8_t alpha)
{
    drawTranslucentBlock8<clamp, simd>(fbPtr, zbPtr, pixPtr, uStart, vStart, izStart, uStep, vStep, izStep, width, height, alpha);

    uStart += (uStep * 8);
    vStart += (vStep * 8);
    izStart += (izStep * 8);

    drawTranslucentBlock8<clamp, simd>(fbPtr, zbPtr, pixPtr, uStart, vStart, izStart, uStep, vStep, izStep, width, height, alpha);
}

template<bool clamp, bool simd>
__forceinline void Rasterizer::drawTranslucentBlock8(uint16_t*& fbPtr, float*& zbPtr, uint16_t* pixPtr, float uStart, float vStart, float izStart, float uStep, float vStep, float izStep, uint16_t width, uint16_t height, uint8_t alpha)
{
    if constexpr (simd) {

        __m256 steps = _mm256_setr_ps(0, 1, 2, 3, 4, 5, 6, 7);

        // iz = izStart + izStep * [0, 1, 2, 3, 4, 5, 6 , 7]
        __m256 iz = _mm256_fmadd_ps(_mm256_set1_ps(izStep), steps, _mm256_set1_ps(izStart));

        __m256 oldZ = _mm256_loadu_ps(zbPtr);
        __m256i writeMask = _mm256_castps_si256(_mm256_cmp_ps(oldZ, iz, _CMP_LT_OQ));

        if (_mm256_testz_si256(writeMask, writeMask)) {
            fbPtr += 8;
            zbPtr += 8;
            return;
        }

        // u = uStart + uStep * [0, 1, 2, 3, 4, 5, 6 , 7]
        __m256 u = _mm256_fmadd_ps(_mm256_set1_ps(uStep), steps, _mm256_set1_ps(uStart));

        // v = vStart + vStep * [0, 1, 2, 3, 4, 5, 6 , 7]
        __m256 v = _mm256_fmadd_ps(_mm256_set1_ps(vStep), steps, _mm256_set1_ps(vStart));

        if constexpr (clamp) {

            // u = max(u, 0)
            u = _mm256_max_ps(u, _mm256_setzero_ps());

            // u = min(u, width - 1)
            u = _mm256_min_ps(u, _mm256_set1_ps(width - 1));

            // v = max(v, 0)
            v = _mm256_max_ps(v, _mm256_setzero_ps());

            // v = min(v, height - 1)
            v = _mm256_min_ps(v, _mm256_set1_ps(height - 1));
        }

        // s = int(u)
        __m256i s = _mm256_cvttps_epi32(u);

        // t = int(v)
        __m256i t = _mm256_cvttps_epi32(v);

        // s + t * width
        __m256i indices = _mm256_add_epi32(s, _mm256_mullo_epi32(t, _mm256_set1_epi32(width)));

        const __m256i pixelMask = _mm256_set1_epi32(0xFFFF);
        const __m256i colorMask = _mm256_set1_epi32(0x07E0F81F);

        // Загрузка текселей src по вычисленным индексам
        __m256i src = _mm256_mask_i32gather_epi32(
            _mm256_setzero_si256(),
            reinterpret_cast<const int*>(pixPtr),
            indices,
            writeMask,
            2
        );

        // Нужно отбросить старшую половину каждого элемента
        src = _mm256_and_si256(src, pixelMask);

        // Загрузка пикселей из framebuffer
        __m128i dst16 = _mm_loadu_si128(
            reinterpret_cast<const __m128i*>(fbPtr)
        );

        __m256i dst = _mm256_cvtepu16_epi32(dst16);

        __m256i c;

        // Смешивание
        {
            __m256i a = _mm256_set1_epi32(alpha);

            // s = (src | (uint32_t(src) << 16)) & mask
            __m256i s = _mm256_and_si256(
                _mm256_or_si256(
                    src,
                    _mm256_slli_epi32(src, 16)
                ), colorMask
            );

            // d = (dst | (uint32_t(dst) << 16)) & 0x07E0F81F
            __m256i d = _mm256_and_si256(
                _mm256_or_si256(
                    dst,
                    _mm256_slli_epi32(dst, 16)
                ), colorMask
            );

            // c = ((((s - d) * alpha) >> 5) + d) & 0x07E0F81F
            c = _mm256_sub_epi32(s, d);
            c = _mm256_mullo_epi32(c, a);
            c = _mm256_srli_epi32(c, 5);
            c = _mm256_add_epi32(c, d);
            c = _mm256_and_si256(c, colorMask);

            // Возвращаем компоненты на свои места
            c = _mm256_or_si256(c, _mm256_srli_epi32(c, 16));
            c = _mm256_and_si256(c, pixelMask);
        }
        
        {
            // Упаковываем src 32 -> 16 бит
            __m128i src16 = _mm_packus_epi32(
                _mm256_castsi256_si128(c),
                _mm256_extracti128_si256(c, 1)
            );

            // Упаковываем writeMask 32 -> 16 бит
            __m128i writeMask16 = _mm_packs_epi32(
                _mm256_castsi256_si128(writeMask),
                _mm256_extracti128_si256(writeMask, 1)
            );
           
            // Записываем результат выборки из dst и src по маске writeMask
            _mm_storeu_si128(
                reinterpret_cast<__m128i*>(fbPtr),
                _mm_blendv_epi8(dst16, src16, writeMask16)
            );
        }
       
        fbPtr += 8;
        zbPtr += 8;
    }
    else {
        drawTranslucentBlock<clamp>(8, fbPtr, zbPtr, pixPtr, uStart, vStart, izStart, uStep, vStep, izStep, width, height, alpha);
    }
}

template<bool depthTest>
__forceinline void Rasterizer::drawColoredSpan(const Span& span, const Color& fill)
{
    if (span.y < 0 || span.y >= screenHeight) {
        return;
    }

    if ((span.x1 < 0 && span.x2 < 0) || (span.x1 >= screenWidth && span.x2 >= screenWidth)) {
        return;
    }

    if (span.x1 == span.x2 || span.x2 <= span.x1) {
        return;
    }

    int x1 = span.x1;
    int x2 = span.x2;

    float iz = span.iz1;

    if (x1 < 0)
    {
        iz = span.iz1 - x1 * span.izStep;

        x1 = 0;
    }

    if (x2 >= screenWidth) {
        x2 = screenWidth - 1;
    }

    uint16_t* fbPtr = &frameBuffer[x1 + span.y * screenWidth];
    float* zbPtr = &zBuffer[x1 + span.y * screenWidth];

    int x = x1;

    while (x < x2)
    {
        if (!depthTest || *zbPtr > iz) {
            *fbPtr = fill.val;
            *zbPtr = iz;
        }
        
        x++;
        iz += span.izStep;

        fbPtr++;
        zbPtr++;
    }
}

void Rasterizer::drawLine(const Vec2& vec1, const Vec2& vec2, const Color& color)
{
    int x1 = ceilf(vec1.x);
    int y1 = ceilf(vec1.y);

    int x2 = ceilf(vec2.x);
    int y2 = ceilf(vec2.y);

    int dx = std::abs(x2 - x1);
    int dy = std::abs(y2 - y1);

    int sx = x1 < x2 ? 1 : -1;
    int sy = y1 < y2 ? 1 : -1;

    int err = dx - dy;

    while (true) {
        setPixel(x1, y1, color);

        if (x1 == x2 && y1 == y2) {
            break;
        }

        int e2 = 2 * err;

        if (e2 > -dy) {
            err -= dy;
            x1 += sx;
        }

        if (e2 < dx) {
            err += dx;
            y1 += sy;
        }
    }
}

template<bool depthTest>
bool Rasterizer::drawTriangle(Triangle2 tri, const CachedSurface& surf, uint8_t mipLevel)
{
    sortTriangle(tri);

    if (tri.v0.pos.y == tri.v2.pos.y) {
        return false;
    }

    const Vertex2D& top = tri.v0;
    const Vertex2D& middle = tri.v1;
    const Vertex2D& bottom = tri.v2;

    Span span;

    EdgeStep2D longEdge = makeEdge(top, bottom);

    if (middle.pos.y != top.pos.y) {
        EdgeStep2D topEdge = makeEdge(top, middle);

        for (int y = topEdge.y1; y < topEdge.y2; y++) {
            
            if (makeSpan(span, y, longEdge, topEdge)) {
                drawSpan<depthTest>(span, surf, mipLevel);
            }

            longEdge.step();
            topEdge.step();
        }
    }

    if (middle.pos.y != bottom.pos.y) {
        EdgeStep2D bottomEdge = makeEdge(middle, bottom);

        for (int y = bottomEdge.y1; y < bottomEdge.y2; y++) {

            if (makeSpan(span, y, longEdge, bottomEdge)) {
                drawSpan<depthTest>(span, surf, mipLevel);
            }
            
            longEdge.step();
            bottomEdge.step();
        }
    }

 
    return true;
}

template bool Rasterizer::drawColoredTriangle<false>(Triangle2 tri, const Color& fillColor);
template bool Rasterizer::drawColoredTriangle<true>(Triangle2 tri, const Color& fillColor);

template<bool depthTest>
bool Rasterizer::drawColoredTriangle(Triangle2 tri, const Color& fillColor)
{
    sortTriangle(tri);

    if (tri.v0.pos.y == tri.v2.pos.y) {
        return false;
    }

    const Vertex2D& top = tri.v0;
    const Vertex2D& middle = tri.v1;
    const Vertex2D& bottom = tri.v2;

    Span span;

    EdgeStep2D longEdge = makeEdge(top, bottom);

    if (middle.pos.y != top.pos.y) {
        EdgeStep2D topEdge = makeEdge(top, middle);

        for (int y = topEdge.y1; y < topEdge.y2; y++) {

            if (makeSpan(span, y, longEdge, topEdge)) {
                drawColoredSpan<depthTest>(span, fillColor);
            }
            
            longEdge.step();
            topEdge.step();
        }
    }

    if (middle.pos.y != bottom.pos.y) {
        EdgeStep2D bottomEdge = makeEdge(middle, bottom);

        for (int y = bottomEdge.y1; y < bottomEdge.y2; y++) {

            if (makeSpan(span, y, longEdge, bottomEdge)) {
                drawColoredSpan<depthTest>(span, fillColor);
            }

            longEdge.step();
            bottomEdge.step();
        }
    }

    return true;
}

// World
template int Rasterizer::drawPolygon<false, false, false>(const Poly2D& poly, const CachedSurface& surf, uint8_t mipLevel);

// Opaque
template int Rasterizer::drawPolygon<true, false, false>(const Poly2D& poly, const CachedSurface& surf, uint8_t mipLevel);

// Masked
template int Rasterizer::drawPolygon<true, true, false>(const Poly2D& poly, const CachedSurface& surf, uint8_t mipLevel);

// Translucent
template int Rasterizer::drawPolygon<true, false, true>(const Poly2D& poly, const CachedSurface& surf, uint8_t mipLevel);

/*
* Отрисовка выпуклого многоугольника
* 
* Находим верхнюю и нижнюю точки многоугольниа,
* затем берм два ребра которые соединяются с верхней вершиной.
* Определяем и отрисовываем диапазон до окончания ближ. ребра
* и обновляем его. Повторяем до достижении нижней вершины. 
*/
template<bool depthTest, bool masked, bool translucent>
int Rasterizer::drawPolygon(const Poly2D& poly, const CachedSurface& surf, uint8_t mipLevel)
{
    const auto& verts = poly.verts;
    const int count = verts.size();

    if (count < 3) {
        return 0;
    }

    int topVertIdx = 0;
    int bottomVertIdx = 0;

    // Находим индекс самой верхней и самой нижней вершины
    for (int i = 1; i < count; i++) {

        if (verts[i].pos.y < verts[topVertIdx].pos.y) {
            topVertIdx = i;
        }

        if (verts[i].pos.y > verts[bottomVertIdx].pos.y) {
            bottomVertIdx = i;
        }
    }

    int y = std::ceilf(verts[topVertIdx].pos.y);
    const int maxY = std::ceilf(verts[bottomVertIdx].pos.y);

    if (y >= maxY) {
        return 0;
    }

    // Начинаем от самой верхней вершины,
    // двигаясь по ребрам в противоположные стороны
    int vert1Idx = topVertIdx;
    int vert2Idx = topVertIdx;

    EdgeStep2D edge1, edge2;

    edge1.y2 = y;
    edge2.y2 = y;

    Span span;

    while (y < maxY) {

        // Обход первой стороны
        while (y >= edge1.y2) {
            int nextVertIdx = vert1Idx + 1;

            if (nextVertIdx == count) {
                nextVertIdx = 0;
            }

            if (std::ceilf(verts[nextVertIdx].pos.y) > y) {
                edge1 = makeEdge(verts[vert1Idx], verts[nextVertIdx]);
            }

            vert1Idx = nextVertIdx;
        }

        // Обход противополодной стороны
        while (y >= edge2.y2) {
            int nextVertIdx = vert2Idx - 1;

            if (nextVertIdx < 0) {
                nextVertIdx = count - 1;
            }

            if (std::ceilf(verts[nextVertIdx].pos.y) > y) {
                edge2 = makeEdge(verts[vert2Idx], verts[nextVertIdx]);
            }

            vert2Idx = nextVertIdx;
        }

        const int endY = std::min(edge1.y2, edge2.y2);

        // Отрисовка диапазона
        while (y < endY) {

            if (makeSpan(span, y, edge1, edge2)) {
                int regionIdx = y * regionCount / screenHeight;

                SpanCommand cmd = {
                    .span = span,
                    .surfPtr = &surf,
                    .mipLevel = mipLevel
                };

                if constexpr (!depthTest && !masked && !translucent) {
                    addWorldSpan(regionIdx, cmd);
                }
                else if constexpr (depthTest && !masked && !translucent) {
                    addOpaqueSpan(regionIdx, cmd);
                }
                else if constexpr (depthTest && masked && !translucent) {
                    addMaskedSpan(regionIdx, cmd);
                }
                else if constexpr (depthTest && !masked && translucent) {
                    addTranslucentSpan(regionIdx, cmd);
                }
            }

            edge1.step();
            edge2.step();

            y++;
        }
    }

    return 1;
}

template int Rasterizer::drawColoredPolygon<false>(const Poly2D& poly, const Color& fillColor);
template int Rasterizer::drawColoredPolygon<true>(const Poly2D& poly, const Color& fillColor);

template<bool depthTest>
int Rasterizer::drawColoredPolygon(const Poly2D& poly, const Color& fillColor)
{
    Triangle2DList tris = poly.triangulate();
    int count = 0;
    
    for (int i = 0; i < tris.size(); i++) {
        if (drawColoredTriangle<depthTest>(tris[i], fillColor)) {
            count++;
        }
    }

    return count;
}

__forceinline uint16_t Rasterizer::blend(uint16_t src, uint16_t dst, uint8_t alpha)
{
    uint32_t s = (src | (uint32_t(src) << 16)) & 0x07E0F81F;
    uint32_t d = (dst | (uint32_t(dst) << 16)) & 0x07E0F81F;

    uint32_t c = (((s - d) * alpha) >> 5) + d;

    c &= 0x07E0F81F;

    return uint16_t(c | (c >> 16));
}

Color Rasterizer::darken(const Color& color)
{
    Color c;
    c.val = (color.val >> 2) & 0x003F3F3F;
    c.a = 255;

    return c;
}

template size_t Rasterizer::rasterize<false>();
template size_t Rasterizer::rasterize<true>();

template <bool simd>
size_t Rasterizer::rasterize()
{
    size_t spanCount = 0;

    /*
    for (int regionIdx = 0; regionIdx < regionCount; regionIdx++) {
        spanCount += worldSpans[regionIdx].size();
        spanCount += opaqueSpans[regionIdx].size();
        spanCount += maskedSpans[regionIdx].size();
        spanCount += translucentSpans[regionIdx].size();
    }
    */

    for (int regionIdx = 0; regionIdx < regionCount; regionIdx++) {
        spanCount += worldSpanCounts[regionIdx];
        spanCount += opaqueSpanCounts[regionIdx];
        spanCount += maskedSpanCounts[regionIdx];
        spanCount += translucentSpanCounts[regionIdx];
    }

    for (int regionIdx = 0; regionIdx < regionCount; regionIdx++) {

        pool.submit([this, regionIdx]()
        {
                const CachedSurface* surfPtr = nullptr;

                for (int i = 0; i < worldSpanCounts[regionIdx]; i++) {

                    const SpanCommand& cmd = worldSpans[regionIdx][i];

                    if (surfPtr != cmd.surfPtr) {
                        surfPtr = cmd.surfPtr;
                    }

                    drawSpan<false, false, simd>(cmd.span, *surfPtr, cmd.mipLevel);
                }

                for (int i = 0; i < opaqueSpanCounts[regionIdx]; i++) {

                    const SpanCommand& cmd = opaqueSpans[regionIdx][i];

                    if (surfPtr != cmd.surfPtr) {
                        surfPtr = cmd.surfPtr;
                    }

                    drawSpan<true, false, simd>(cmd.span, *surfPtr, cmd.mipLevel);
                }

                for (int i = 0; i < maskedSpanCounts[regionIdx]; i++) {

                    const SpanCommand& cmd = maskedSpans[regionIdx][i];

                    if (surfPtr != cmd.surfPtr) {
                        surfPtr = cmd.surfPtr;
                    }

                    drawSpan<true, true, simd>(cmd.span, *surfPtr, cmd.mipLevel);
                }

                for (int i = 0; i < translucentSpanCounts[regionIdx]; i++) {

                    const SpanCommand& cmd = translucentSpans[regionIdx][i];

                    if (surfPtr != cmd.surfPtr) {
                        surfPtr = cmd.surfPtr;
                    }

                    drawTranslucentSpan<simd>(cmd.span, *surfPtr, cmd.mipLevel);
                }

                /*
                for (const auto& cmd : worldSpans[regionIdx]) {

                    if (surfPtr != cmd.surfPtr) {
                        surfPtr = cmd.surfPtr;
                    }

                    drawSpan<false, false, simd>(cmd.span, *surfPtr, cmd.mipLevel);
                }

                for (const auto& cmd : opaqueSpans[regionIdx]) {

                    if (surfPtr != cmd.surfPtr) {
                        surfPtr = cmd.surfPtr;
                    }

                    drawSpan<true, false, simd>(cmd.span, *surfPtr, cmd.mipLevel);
                }

                for (const auto& cmd : maskedSpans[regionIdx]) {

                    if (surfPtr != cmd.surfPtr) {
                        surfPtr = cmd.surfPtr;
                    }

                    drawSpan<true, true, simd>(cmd.span, *surfPtr, cmd.mipLevel);
                }

                for (const auto& cmd : translucentSpans[regionIdx]) {

                    if (surfPtr != cmd.surfPtr) {
                        surfPtr = cmd.surfPtr;
                    }

                    drawTranslucentSpan<simd>(cmd.span, *surfPtr, cmd.mipLevel);
                }
                */
        });
    }

    pool.wait();

    return spanCount;
}
