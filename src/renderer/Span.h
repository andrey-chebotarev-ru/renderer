#pragma once

#include <vector>

#include "common/Surface.h"

struct Span
{
    int y;
    int x1, x2;

    float uzStart;
    float vzStart;
    float izStart;

    float uzStep;
    float vzStep;
    float izStep;
};

struct SpanCommand
{
    Span span;
    const CachedSurface* surfPtr;
    uint8_t mipLevel;
};

constexpr size_t maxRegionCount = 64;

struct SpanList
{
    const size_t regionCount;
    const size_t screenHeight;

    size_t count = 0;

    std::vector<SpanCommand> commands[maxRegionCount];

    explicit SpanList(size_t regionCount, size_t screenHeight)
        : regionCount(regionCount), screenHeight(screenHeight) {
    }

    void clear()
    {
        for (int i = 0; i < regionCount; i++) {
           commands[i].clear();
        }

        count = 0;
    }

    __forceinline void add(const Span& span, const CachedSurface* surfPtr, uint8_t mipLevel)
    {
        int regionIdx = span.y * regionCount / screenHeight;

        SpanCommand cmd = {
            .span = span,
            .surfPtr = surfPtr,
            .mipLevel = mipLevel
        };

        commands[regionIdx].push_back(cmd);

        count++;
    }

    template<typename Func>
    void iterate(int regionIdx, Func&& func) const
    {
        for (const auto& cmd : commands[regionIdx]) {
            func(cmd.span, cmd.surfPtr, cmd.mipLevel);
        }
    }
};