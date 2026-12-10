#define SDL_MAIN_USE_CALLBACKS 1  /* use the callbacks instead of main() */

#include <iostream>
#include <vector>
#include <stdio.h>
#include <conio.h>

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


constexpr size_t viewportWidth = 1600;
constexpr size_t viewportHeight = 900;

static int windowWidth = 0, windowHeight = 0;

const float fov = 90.0f;

const float nearPlaneDistance = 1.0f;

#ifdef _DEBUG
const float farPlaneDistance = 500.0f;
#else
const float farPlaneDistance = 3000.0f;
#endif

 /* We will use this renderer to draw into this window every frame. */
static SDL_Window* window = NULL;
static SDL_Renderer* sdlRenderer = NULL;
static SDL_Texture* sdlFramebufferTexture = NULL;
static TextureManager textureManager;
static Debug debug(&sdlRenderer);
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

const double targetFrameTime = 1000.0 / 100.0;

static std::string rendererName = "";
static std::string videoDriver = "";

static std::vector<InstructionSet> iset;
static std::vector<std::string> isetName;
static int currentISet = 0;

static Font font;

/* This function runs once at startup. */
SDL_AppResult SDL_AppInit(void** appstate, int argc, char* argv[])
{
    std::string name, path;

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

    
    camera.position = map.playerStart[0];

    IndicesList remap = wadLoader.load(map.textureNames, std::format("maps/{}.wad", name), "common");

    gameRenderer.prepare(map, remap);

  
    std::cout << "Press any key...\n";
    _getch();
    
   

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_Log("Couldn't initialize SDL: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    const SDL_DisplayMode* displayMode;

    if (!(displayMode = SDL_GetCurrentDisplayMode(SDL_GetPrimaryDisplay()))) {
        SDL_Log("Couldn't get currend display mode: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

#ifdef _DEBUG
    fullscreen = false;
#endif

    /*
    if (fullscreen) {
        windowWidth = displayMode->w;
        windowHeight = displayMode->h;
    }
    else {
        windowWidth = viewportWidth;
        windowHeight = viewportHeight;
    }
    */


    windowWidth = viewportWidth;
    windowHeight = viewportHeight;

    //SDL_SetHint(SDL_HINT_RENDER_DRIVER, "opengl");

    if (!SDL_CreateWindowAndRenderer("Game", windowWidth, windowHeight, SDL_WINDOW_RESIZABLE, &window, &sdlRenderer)) {
        SDL_Log("Couldn't create window/renderer: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }
    SDL_SetRenderLogicalPresentation(sdlRenderer, windowWidth, windowHeight, SDL_LOGICAL_PRESENTATION_LETTERBOX);



    sdlFramebufferTexture = SDL_CreateTexture(sdlRenderer, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STREAMING, viewportWidth, viewportHeight);
    if (!sdlFramebufferTexture) {
        SDL_Log("Couldn't create streaming texture: %s", SDL_GetError());
        return SDL_APP_FAILURE;
    }

    SDL_SetTextureBlendMode(sdlFramebufferTexture, SDL_BLENDMODE_NONE);
    SDL_SetRenderVSync(sdlRenderer, 0);

    if (fullscreen) {
        SDL_SetWindowFullscreen(window, true);
    }
    
    SDL_SetWindowRelativeMouseMode(window, true);
    SDL_RaiseWindow(window);

    rendererName.assign(SDL_GetRendererName(sdlRenderer), 256);
    videoDriver.assign(SDL_GetCurrentVideoDriver(), 256);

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
    SDL_FRect dst_rect;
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

    Timer timer;
    static float lockTime, copyFrameTime, unlockTime, renderTexTime;

    static float presentTime = 0;

    //if (SDL_LockTexture(sdlFramebufferTexture, NULL, (void**)&pixels, &pitch))
    {
        lockTime = timer.lap();
        

        renderStat = gameRenderer.drawScene(camera, renderOpts, iset[currentISet % iset.size()]);

        /*
        *  SDL_RenderDebugTextFormat(sdlRenderer, 10, 40, "Leaf: %i (%s) Portals: %i", leafIdx, type.c_str(), leaf.portalIdxs.size());
    SDL_RenderDebugTextFormat(sdlRenderer, 10, 60, "[1] Textures: %s", renderOpts.renderTextures ? "On" : "Off");
    SDL_RenderDebugTextFormat(sdlRenderer, 10, 70, "[2] Entities: %s", renderOpts.renderEnts ? "On" : "Off");
    SDL_RenderDebugTextFormat(sdlRenderer, 10, 80, "[3] Portals: %s", renderOpts.renderPortals ? "On" : "Off");
    SDL_RenderDebugTextFormat(sdlRenderer, 10, 90, "[4] PVS: %s", renderOpts.updatePVS ? "On" : "Off");
    SDL_RenderDebugTextFormat(sdlRenderer, 10, 100, "[5] Limit FPS: %s", limitFps ? "On" : "Off");
    SDL_RenderDebugTextFormat(sdlRenderer, 10, 110, "[6] Instruction set: %s", isetName[currentISet % iset.size()].c_str());
    SDL_RenderDebugTextFormat(sdlRenderer, 10, 120, "[7] Span buffer: %s", renderOpts.useSpanBuffer ? "On" : "Off");
    SDL_RenderDebugTextFormat(sdlRenderer, 10, 130, "Renderer: %s", rendererName.c_str());
    SDL_RenderDebugTextFormat(sdlRenderer, 10, 140, "Video driver: %s", videoDriver.c_str());

    SDL_RenderDebugTextFormat(sdlRenderer, 10, 160, "Clearing time: %.2f", renderStat.clearTime);
    SDL_RenderDebugTextFormat(sdlRenderer, 10, 170, "BSP traversal time: %.2f", renderStat.bspTime);
    SDL_RenderDebugTextFormat(sdlRenderer, 10, 180, "Span preparation time: %.2f", renderStat.spanTime);
    SDL_RenderDebugTextFormat(sdlRenderer, 10, 190, "Rasterization time: %.2f", renderStat.rasterTime);
    //SDL_RenderDebugTextFormat(sdlRenderer, 10, 200, "SDL_LockTexture time: %.2f", lockTime);
    SDL_RenderDebugTextFormat(sdlRenderer, 10, 210, "Update texture time: %.2f", copyFrameTime);
    //SDL_RenderDebugTextFormat(sdlRenderer, 10, 220, "SDL_UnlockTexture time: %.2f", unlockTime);
    SDL_RenderDebugTextFormat(sdlRenderer, 10, 230, "SDL_RenderTexture time: %.2f", renderTexTime);
    SDL_RenderDebugTextFormat(sdlRenderer, 10, 240, "SDL_RenderPresent time: %.2f", presentTime);
        */

        int leafIdx = BSP::getLeafIdx(map.tree, camera.position);
        const BSP::Leaf& leaf = map.tree.getLeaf(leafIdx);

        std::string type = "Unknown";

        if (leaf.contents == Contents::Empty) {
            type = "Empty";
        }
        else if (leaf.contents == Contents::Solid) {
            type = "Solid";
        }

        

        gameRenderer.printf(10, 10, 0xFFFF, font, R"(FPS: {:.2f}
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
Rasterization time: {:.2f}
Update texture time:{:.2f}
SDL_RenderTexture time: {:.2f}
SDL_RenderPresent time: {:.2f})",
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
            renderStat.rasterTime,
            copyFrameTime,
            renderTexTime,
            presentTime
        );

        // SDL_RenderDebugTextFormat(sdlRenderer, 10, 20, "Polys: %i Tris: %i Ents: %i Spans: %i Clipped spans: %i Occupied rows: %i", renderStat.polyCount, renderStat.trisCount, renderStat.entCount, renderStat.spanCount, renderStat.clippedSpanCount, renderStat.occupiedRowCount);

        timer.reset();

        const int rowSize = viewportWidth * sizeof(uint16_t);
        
        uint8_t* dst = static_cast<uint8_t*>(pixels);
        const uint8_t* src = reinterpret_cast<const uint8_t*>(gameRenderer.getFrameBuffer());
        
        /*
        if (pitch == rowSize) {
            std::memcpy(dst, src, rowSize * viewportHeight);
        }
        else {
            for (int y = 0; y < viewportHeight; y++) {
                std::memcpy(dst, src, rowSize);
                dst += pitch;
                src += rowSize;
            }
        }
        */

        SDL_UpdateTexture(sdlFramebufferTexture, nullptr, gameRenderer.getFrameBuffer(), viewportWidth * sizeof(uint16_t));

        copyFrameTime = timer.lap();
        
        
        //SDL_UnlockTexture(sdlFramebufferTexture);  /* upload the changes (and frees the temporary surface)! */

        unlockTime = timer.lap();
    }

    

    /* as you can see from this, rendering draws over whatever was drawn before it. */
    SDL_SetRenderDrawColor(sdlRenderer, 66, 66, 66, SDL_ALPHA_OPAQUE);  /* grey, full alpha */
    //SDL_RenderClear(sdlRenderer);  /* start with a blank canvas. */

    dst_rect.x = dst_rect.y = 0;
    dst_rect.w = windowWidth;
    dst_rect.h = windowHeight;
    SDL_RenderTexture(sdlRenderer, sdlFramebufferTexture, NULL, &dst_rect);

    renderTexTime = timer.lap();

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
    
    
    
    SDL_RenderPresent(sdlRenderer);  /* put it all on the screen! */

    

    presentTime = timer.lap();

    double elapsed = double(SDL_GetTicks() - now);

    if (elapsed < targetFrameTime && limitFps) {
        SDL_Delay(Uint32(targetFrameTime) - elapsed);
    }

    return SDL_APP_CONTINUE;  /* carry on with the program! */
}

/* This function runs once at shutdown. */
void SDL_AppQuit(void* appstate, SDL_AppResult result)
{
    SDL_DestroyTexture(sdlFramebufferTexture);

    /* SDL will clean up the window/renderer for us. */
}