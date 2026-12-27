#pragma once

#include <SDL3/SDL.h>

#include "common/Debug.h"
#include "common/Timer.h"

#include "renderer/Renderer.h"

class SDLRefresh
{
public:

    bool vidmode16;
    SDL_Window* sdlWindow = nullptr;

    explicit SDLRefresh(Renderer& renderer) :
        renderer(renderer) {
    }

    ~SDLRefresh()
    {
        if (vidmode16) {
            SDL_DestroyTexture(sdlFramebufferTexture);
            SDL_DestroyRenderer(sdlRenderer);
        }

        SDL_DestroyWindow(sdlWindow);
    }

    bool init(int w, int h, bool fullscreen)
    {
        if (!SDL_Init(SDL_INIT_VIDEO)) {
            Debug::printf("Couldn't initialize SDL: {}", SDL_GetError());
            return false;
        }

        sdlWindow = SDL_CreateWindow("Game", w, h, 0);

        //printVideoModes16(sdlWindow);

        if (fullscreen)
        {
            if (setFullScreen16(w, h)) {
                vidmode16 = true;

            }
            else {
                setWindowFullscreen(w, h);
                vidmode16 = false;
            }
        }
        else {
            vidmode16 = false;
        }

        if (!vidmode16)
        {
            sdlRenderer = SDL_CreateRenderer(sdlWindow, nullptr);

            SDL_SetRenderLogicalPresentation(sdlRenderer, w, h, SDL_LOGICAL_PRESENTATION_LETTERBOX);

            sdlFramebufferTexture = SDL_CreateTexture(sdlRenderer, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STREAMING, w, h);

            if (!sdlFramebufferTexture) {
                Debug::printf("Couldn't create streaming texture: {}", SDL_GetError());
                return false;
            }

            SDL_SetTextureBlendMode(sdlFramebufferTexture, SDL_BLENDMODE_NONE);
        }

        hideMouse();

        SDL_SetRenderVSync(sdlRenderer, 0);
        SDL_RaiseWindow(sdlWindow);

        screenWidth = w;
        screenHeight = h;

        this->fullscreen = fullscreen;

        return true;
    }

    void showMouse()
    {
        SDL_SetWindowRelativeMouseMode(sdlWindow, false);
    }

    void hideMouse()
    {
        SDL_SetWindowRelativeMouseMode(sdlWindow, true);
    }

    bool update(const Font& font)
    {
        Timer timer;

        TextStyle style{ Color::white, Color::black };

        if (vidmode16) {
            static float copyBufferTime = 0, updateWindowSurfaceTime = 0;



            auto surface = SDL_GetWindowSurface(sdlWindow);

            const bool mustLock = SDL_MUSTLOCK(surface);

            if (mustLock && !SDL_LockSurface(surface)) {
                return false;
            }

            auto* pixels = static_cast<uint16_t*>(surface->pixels);
            int pitch = surface->pitch;

            const uint16_t* frameBuffer = renderer.getFrameBuffer();

            renderer.getCanvas().printf(10, 300, font, style, "SDL_UpdateWindowSurface: {:.2f}ms", updateWindowSurfaceTime);

            timer.reset();

            if (pitch == screenWidth * sizeof(uint16_t)) {
                memcpy(pixels, frameBuffer, screenWidth * screenHeight * sizeof(uint16_t));
            }
            else {
                for (int y = 0; y < screenHeight; y++) {
                    memcpy(&pixels[y * pitch], &frameBuffer[y * screenWidth], pitch);
                }
            }

            copyBufferTime = timer.lap();

            if (mustLock) {
                SDL_UnlockSurface(surface);
            }

            SDL_UpdateWindowSurface(sdlWindow);

            updateWindowSurfaceTime = timer.lap();

            return true;
        }
        else {

            static float updateTextureTime = 0;
            static float renderTextureTime = 0;
            static float renderPresentTime = 0;

            renderer.getCanvas().printf(10, 300, font, style, "SDL_UpdateTexture: {:.2f}ms\nSDL_RenderTexture: {:.2f}ms\nSDL_RenderPresent: {:.2f}ms", updateTextureTime, renderTextureTime, renderPresentTime);

            SDL_UpdateTexture(sdlFramebufferTexture, nullptr, renderer.getFrameBuffer(), screenWidth * sizeof(uint16_t));

            updateTextureTime = timer.lap();

            SDL_RenderTexture(sdlRenderer, sdlFramebufferTexture, nullptr, nullptr);

            renderTextureTime = timer.lap();

            SDL_RenderPresent(sdlRenderer);

            renderPresentTime = timer.lap();
        }

    }

    bool setFullScreen16(int w, int h)
    {
        auto display = SDL_GetDisplayForWindow(sdlWindow);

        int count = 0;
        auto modes = SDL_GetFullscreenDisplayModes(display, &count);

        bool success = false;

        for (int i = 0; i < count; i++) {

            auto mode = modes[i];

            if (mode->w == w && mode->h == h && mode->format == SDL_PIXELFORMAT_RGB565 && mode->refresh_rate >= 59.0f && mode->refresh_rate <= 60.0f) {
                success =
                    SDL_SetWindowFullscreenMode(sdlWindow, mode) &&
                    SDL_SetWindowFullscreen(sdlWindow, true) &&
                    SDL_SyncWindow(sdlWindow);

                break;
            }
        }

        SDL_free(modes);

        if (success) {
            auto surface = SDL_GetWindowSurface(sdlWindow);

            if (surface && surface->format == SDL_PIXELFORMAT_RGB565) {
                return true;
            }
            else {
                SDL_SetWindowFullscreen(sdlWindow, false);
                SDL_SyncWindow(sdlWindow);
                return false;
            }
        }
        else {
            return false;
        }
    }

    bool setWindowFullscreen(int w, int h)
    {
        auto display = SDL_GetDisplayForWindow(sdlWindow);

        int count = 0;
        auto modes = SDL_GetFullscreenDisplayModes(display, &count);

        bool success = false;

        for (int i = 0; i < count; i++) {

            auto mode = modes[i];

            if (mode->w == w && mode->h == h) {
                success =
                    SDL_SetWindowFullscreenMode(sdlWindow, mode) &&
                    SDL_SetWindowFullscreen(sdlWindow, true) &&
                    SDL_SyncWindow(sdlWindow);

                break;
            }
        }

        SDL_free(modes);

        return success;
    }

    void printVideoModes16(SDL_Window* window)
    {
        auto display = SDL_GetDisplayForWindow(window);

        int count = 0;
        auto modes = SDL_GetFullscreenDisplayModes(display, &count);

        for (int i = 0; i < count; i++) {

            auto mode = modes[i];

            if (mode->format == SDL_PIXELFORMAT_RGB565) {
                Debug::printf("{}x{} {}hz {}", mode->w, mode->h, mode->refresh_rate, SDL_GetPixelFormatName(mode->format));
            }
        }
    }


private:

    bool fullscreen;


    Renderer& renderer;

    
    SDL_Renderer* sdlRenderer = nullptr;
    SDL_Texture* sdlFramebufferTexture = nullptr;
    SDL_Surface* sdlSurface;

    int screenWidth, screenHeight;
};