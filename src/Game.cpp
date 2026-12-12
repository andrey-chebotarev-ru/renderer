#define SDL_MAIN_USE_CALLBACKS 1  /* use the callbacks instead of main() */

#include <iostream>
#include <vector>
#include <stdio.h>
#include <conio.h>

#include <windows.h>

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_image/SDL_image.h>

#include "common/Common.h"
#include "map_builder/MapBuilder.h"
#include "common/Vector.h"
#include "common/Camera.h"
#include "common/Model.h"
#include "renderer/BSP.h"
#include "common/Debug.h"
#include "common/Math.h"
#include "renderer/Renderer.h"
#include "loaders/ResourceLoader.h"
#include "renderer/PVS.h"
#include "loaders/WadLoader.h"
#include "common/Triangle.h"
#include "common/Surface.h"
#include "common/Geometry.h"
#include "renderer/RenderEntity.h"
#include "common/Timer.h"


constexpr size_t viewportWidth = 1280;
constexpr size_t viewportHeight = 800;

static int windowWidth = 0, windowHeight = 0;

const float fov = 90.0f;

const float nearPlaneDistance = 1.0f;

#ifdef _DEBUG
const float farPlaneDistance = 500.0f;
#else
const float farPlaneDistance = 3000.0f;
#endif

 /* We will use this renderer to draw into this window every frame. */

static TextureManager textureManager;
static Debug debug;
static SurfaceCache surfaceCache;
static Renderer gameRenderer(viewportWidth, viewportHeight, fov, nearPlaneDistance, farPlaneDistance, textureManager, surfaceCache, debug);
static Camera camera = Camera(fov, nearPlaneDistance, farPlaneDistance);
static Map map;
static ResourceLoader loader;
static WadLoader wadLoader(textureManager);


static bool limitFps = true;
static RenderOptions renderOpts;


static MapBuilder mapBuilder;

static bool fullscreen = true;

double targetFrameTime = 1000.0 / 100.0;

static std::string rendererName = "";
static std::string videoDriver = "";

static std::vector<InstructionSet> iset;
static std::vector<std::string> isetName;
static int currentISet = 0;

static Font font;


class SDLRefresh
{
public:

    bool vidmode16;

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
                setWindowFullscreen();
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

        SDL_SetRenderVSync(sdlRenderer, 0);
        SDL_SetWindowRelativeMouseMode(sdlWindow, true);
        SDL_RaiseWindow(sdlWindow);

       
        screenWidth = w;
        screenHeight = h;
       
        return true;
    }

    bool update(const Font& font)
    {
        Timer timer;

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

            renderer.printf(10, 300, 0xFFFF, font, "SDL_UpdateWindowSurface: {:.2f}ms", updateWindowSurfaceTime);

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

            renderer.printf(10, 300, 0xFFFF, font, "SDL_UpdateTexture: {:.2f}ms\nSDL_RenderTexture: {:.2f}ms\nSDL_RenderPresent: {:.2f}ms", updateTextureTime, renderTextureTime, renderPresentTime);

            SDL_UpdateTexture(sdlFramebufferTexture, nullptr, gameRenderer.getFrameBuffer(), viewportWidth * sizeof(uint16_t));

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

    bool setWindowFullscreen()
    {
        return SDL_SetWindowFullscreen(sdlWindow, true);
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

    SDL_Window* sdlWindow = nullptr;
    SDL_Renderer* sdlRenderer = nullptr;
    SDL_Texture* sdlFramebufferTexture = nullptr;
    SDL_Surface* sdlSurface;

    int screenWidth, screenHeight;
};


SDLRefresh refresh(gameRenderer);

/* This function runs once at startup. */
SDL_AppResult SDL_AppInit(void** appstate, int argc, char* argv[])
{
    std::string name, path;
    
    std::cout << "Fullscreen mode? (y/n)";

    if (_getch() == 'y') {
        fullscreen = true;
    }
    else {
        fullscreen = false;
    }

    std::cout << "\n";

    WadFile wad;
    
    wad.preload("common/fonts.wad");
    wad.loadFont("font0", font);

    std::cout << "Map name: ";
    std::cin >> name;


    if (!loader.load(std::format("maps/{}.bin", name), map)) {
      
        if (!mapBuilder.buildMap(map, std::format("sources/{}.map", name))) {
            std::cerr << std::format("Could not open 'sources/{}.map'", name);
            _getch();
            return SDL_APP_FAILURE;
        }
      

        loader.save(std::format("maps/{}.bin", name), map);
        
      

        //return SDL_APP_FAILURE;
    }



    refresh.init(viewportWidth, viewportHeight, fullscreen);

    if (refresh.vidmode16) {
        targetFrameTime = 1000.0 / 50.0;
    }
    else {
        targetFrameTime = 1000.0 / 100.0;
    }
    
    camera.position = map.playerStart[0];

    IndicesList remap = wadLoader.load(map.textureNames, std::format("maps/{}.wad", name), "common");

    gameRenderer.prepare(map, remap);
    

    iset.push_back(InstructionSet::Scalar);
    isetName.push_back("Scalar");

    if (SDL_HasSSE41()) {
        iset.push_back(InstructionSet::SSE41);
        isetName.push_back("SSE 4.1");
    }

    if (SDL_HasAVX2()) {
        iset.push_back(InstructionSet::AVX2);
        isetName.push_back("AVX2");
    }

    return SDL_APP_CONTINUE;  /* carry on with the program! */
}

static bool moveForward = false, moveBackward = false, moveLeft = false, moveRight = false;

static bool ctrlPressed = false;
/* This function runs when a new event (mouse input, keypresses, etc) occurs. */
SDL_AppResult SDL_AppEvent(void* appstate, SDL_Event* event)
{
    switch (event->type) {
    case SDL_EVENT_QUIT:
        return SDL_APP_SUCCESS;
    case SDL_EVENT_KEY_DOWN:
        if (event->key.key == SDLK_LCTRL) {
            ctrlPressed = true;
        }
        if (event->key.key == SDLK_1) {
            renderOpts.renderTextures = !renderOpts.renderTextures;
        }
        if (event->key.key == SDLK_2) {
            renderOpts.renderEnts = !renderOpts.renderEnts;
        }
        if (event->key.key == SDLK_3) {
            renderOpts.renderPortals = !renderOpts.renderPortals;
        }
        if (event->key.key == SDLK_4) {
            renderOpts.updatePVS = !renderOpts.updatePVS;
        }
        if (event->key.key == SDLK_5) {
            limitFps = !limitFps;
        }
        if (event->key.key == SDLK_6) {
            currentISet++;
        }
        if (event->key.key == SDLK_7) {
            renderOpts.useSpanBuffer = !renderOpts.useSpanBuffer;
        }
        if (event->key.key == SDLK_W) {
            moveForward = true;
        }
        if (event->key.key == SDLK_S) {
            moveBackward = true;
        }
        if (event->key.key == SDLK_D) {
            moveRight = true;
        }
        if (event->key.key == SDLK_A) {
            moveLeft = true;
        }
        if (event->key.key == SDLK_ESCAPE) {
            return SDL_APP_SUCCESS;
        }
        break;
    case SDL_EVENT_KEY_UP:
        if (event->key.key == SDLK_LCTRL) {
            ctrlPressed = false;
        }
        if (event->key.key == SDLK_W) {
            moveForward = false;
        }
        if (event->key.key == SDLK_S) {
            moveBackward = false;
        }
        if (event->key.key == SDLK_D) {
            moveRight = false;
        }
        if (event->key.key == SDLK_A) {
            moveLeft = false;
        }
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        if (event->button.button == SDL_BUTTON_RIGHT) {
        }
        if (event->button.button == SDL_BUTTON_LEFT) {
        }
        break;
    case SDL_EVENT_MOUSE_BUTTON_UP:
        break;
        
    case SDL_EVENT_MOUSE_MOTION:
        break;
    case SDL_EVENT_MOUSE_WHEEL:
        break;
    }
    return SDL_APP_CONTINUE;  /* carry on with the program! */
}

/* This function runs once per frame, and is the heart of the program. */
SDL_AppResult SDL_AppIterate(void* appstate)
{
    
    const Uint64 now = SDL_GetTicks();

    int pitch;

    static float moveSpeed = 90.0f;

    float dx, dy;
    float sensitivity = 0.1;
    SDL_GetRelativeMouseState(&dx, &dy);
    


    static int frames = 0;
    static double fpsTimer = 0.0;
    static double fps = 0.0;
    static Uint64 previousCounter = SDL_GetPerformanceCounter();
    Uint64 currentCounter = SDL_GetPerformanceCounter();
    double deltaTime = (double)(currentCounter - previousCounter) / SDL_GetPerformanceFrequency();

    previousCounter = currentCounter;

    fpsTimer += deltaTime;
    frames++;

    if (fpsTimer >= 1.0) {
        fps = frames / fpsTimer;

        frames = 0;
        fpsTimer = 0.0;
    }

    if (dx != 0) {
        camera.yaw(dx * sensitivity);
    }

    if (dy != 0) {
        camera.pitch(-dy * sensitivity);
    }

    Vec3 move = Vec3(0, 0, 0);
    if (moveForward) {
        move += camera.getForwardVector();
    }
    if (moveBackward) {
        move -= camera.getForwardVector();
    }
    if (moveRight) {
        move += camera.getRightVector();
    }
    if (moveLeft) {
        move -= camera.getRightVector();
    }

    if (move.length() > 0.0f) {
        camera.move(move * moveSpeed * deltaTime);
    }
  
    RenderStat renderStat;
    uint8_t* pixels = nullptr;

    {        
        renderStat = gameRenderer.drawScene(camera, renderOpts, iset[currentISet % iset.size()]);


        int leafIdx = BSP::getLeafIdx(map.tree, camera.position);
        const BSP::Leaf& leaf = map.tree.getLeaf(leafIdx);

        std::string type = "Unknown";

        if (leaf.contents == Contents::Empty) {
            type = "Empty";
        }
        else if (leaf.contents == Contents::Solid) {
            type = "Solid";
        }

        

        gameRenderer.printf(10, 10, 0x07E0, font, R"(FPS: {:.2f}
Polys: {} Tris : {} Ents : {} Spans : {} Clipped spans : {} Occupied rows : {}
Leaf: {} ({}) Portals: {}

[1] Textures: {}
[2] Entities: {}
[3] Portals: {}
[4] PVS: {}
[5] Limit FPS: {}
[6] Instruction set: {}

Clearing time: {:.2f}
BSP traversal time: {:.2f}
Span preparation time: {:.2f}
Rasterization time: {:.2f})",
            fps,
            renderStat.polyCount, renderStat.trisCount, renderStat.entCount, renderStat.spanCount, renderStat.clippedSpanCount, renderStat.occupiedRowCount,
            leafIdx, type, leaf.portalIdxs.size(),
            renderOpts.renderTextures ? "On" : "Off",
            renderOpts.renderEnts ? "On" : "Off",
            renderOpts.renderPortals ? "On" : "Off",
            renderOpts.updatePVS ? "On" : "Off",
            limitFps ? "On" : "Off",
            isetName[currentISet % iset.size()],
            renderStat.clearTime,
            renderStat.bspTime,
            renderStat.spanTime,
            renderStat.rasterTime
        );
    }

    

    

    
    refresh.update(font);

    

    if (renderOpts.renderPortals) {
        gameRenderer.drawPortalLabels(camera);
    }
    
    int leafIdx = BSP::getLeafIdx(map.tree, camera.position);
    const BSP::Leaf& leaf = map.tree.getLeaf(leafIdx);

    std::string type = "Unknown";

    if (leaf.contents == Contents::Empty) {
        type = "Empty";
    }
    else if (leaf.contents == Contents::Solid) {
        type = "Solid";
    }

   

    double elapsed = double(SDL_GetTicks() - now);

    if (elapsed < targetFrameTime && limitFps) {
        SDL_Delay(Uint32(targetFrameTime) - elapsed);
    }

    return SDL_APP_CONTINUE;  /* carry on with the program! */
}

/* This function runs once at shutdown. */
void SDL_AppQuit(void* appstate, SDL_AppResult result)
{
    

    /* SDL will clean up the window/renderer for us. */
}