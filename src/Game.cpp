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
#include "renderer/Framebuffer.h"
#include "gui/ConsoleWindow.h"
#include "gui/MessageBox.h"

#include "Refresh.h"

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

bool pause = false;

static ConsoleWindow* consoleWindow = nullptr;
static MessageBox* messageBox = nullptr;

static GUIManager guiManager(font);

SDLRefresh refresh(gameRenderer);

static int textOffsetX = 0;
static int textOffsetY = 0;

static bool guiDebugMode = false;

static SDL_SystemCursor getRisizeCursor(uint8_t edge)
{
    using E = ResizeEdge;

    switch (edge) {

    case E::Left:
    case E::Right:
        return SDL_SYSTEM_CURSOR_EW_RESIZE;
        
    case E::Top:
    case E::Bottom:
        return SDL_SYSTEM_CURSOR_NS_RESIZE;

    case E::Left | E::Top:
    case E::Right | E::Bottom:
        return SDL_SYSTEM_CURSOR_NWSE_RESIZE;

    case E::Right | E::Top:
    case E::Left | E::Bottom:
        return SDL_SYSTEM_CURSOR_NESW_RESIZE;

    }

    return SDL_SYSTEM_CURSOR_DEFAULT;
}

static void setCursor(SDL_SystemCursor type)
{
    static SDL_Cursor* cursors[SDL_SYSTEM_CURSOR_COUNT]{};

    if (!cursors[type]) {
        cursors[type] = SDL_CreateSystemCursor(type);
    }

    SDL_SetCursor(cursors[type]);
}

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
    wad.loadFont("font1", font);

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

    guiManager.setScreenRect(Rect2i(0, 0, viewportWidth, viewportHeight));

    consoleWindow = guiManager.createWindow<ConsoleWindow>("test test test test test test test");
    messageBox = guiManager.createWindow<MessageBox>("Message");

    messageBox->setMessage("Message");

    consoleWindow->onButton1Click = [&]() {
        guiManager.showWindow(messageBox);
        };

    consoleWindow->onButton2Click = [&]()
        {
            consoleWindow->setTitle("test test test test test test test");
        };

    messageBox->onButtonClick = [&]() {
        guiManager.hideWindow(messageBox);
        };


    consoleWindow->setAlign(HAlignment::Center, VAlignment::Center);
    messageBox->setAlign(HAlignment::Center, VAlignment::Center);
    messageBox->setResizable(false);

    guiManager.setCursor = [&](uint8_t edge)
        {
            setCursor(getRisizeCursor(edge));
        };

    guiManager.showWindow(consoleWindow);

    

    return SDL_APP_CONTINUE;  /* carry on with the program! */
}

static bool moveForward = false, moveBackward = false, moveLeft = false, moveRight = false;

static bool ctrlPressed = false;

void togglePause()
{
    pause = !pause;

    if (pause) {
        SDL_StartTextInput(refresh.sdlWindow);
        refresh.showMouse();
    }
    else {
        SDL_StopTextInput(refresh.sdlWindow);
        refresh.hideMouse();
    }
}

/* This function runs when a new event (mouse input, keypresses, etc) occurs. */
SDL_AppResult SDL_AppEvent(void* appstate, SDL_Event* event)
{
    switch (event->type) {
    case SDL_EVENT_QUIT:
        return SDL_APP_SUCCESS;
    case SDL_EVENT_TEXT_INPUT:
        guiManager.textInput(event->text.text);
        break;
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
        if (pause && event->button.button == SDL_BUTTON_LEFT) {
            guiManager.mouseEvent(event->button.x, event->button.y, true);
        }
        break;
    case SDL_EVENT_MOUSE_BUTTON_UP:
        if (pause && event->button.button == SDL_BUTTON_LEFT) {
            guiManager.mouseEvent(event->button.x, event->button.y, false);
        }
        break;

    case SDL_EVENT_KEY_DOWN:

        if (pause) {
            if (event->key.key == SDLK_BACKSPACE) {
                guiManager.keyDown(Key::Backspace);
            }

            if (event->key.key == SDLK_ESCAPE || event->key.key == SDLK_TAB) {
                togglePause();
            }

            if (event->key.key == SDLK_8) {
                guiDebugMode = !guiDebugMode;
            }
        }
        else {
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
            if (event->key.key == SDLK_LEFT) {
                textOffsetX--;
            }
            if (event->key.key == SDLK_RIGHT) {
                textOffsetX++;
            }
            if (event->key.key == SDLK_UP) {
                textOffsetY--;
            }
            if (event->key.key == SDLK_DOWN) {
                textOffsetY++;
            }
            if (event->key.key == SDLK_TAB) {
                togglePause();
            }
            if (event->key.key == SDLK_ESCAPE) {
                return SDL_APP_SUCCESS;
            }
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

    if (dx != 0 && !pause) {
        camera.yaw(dx * sensitivity);
    }

    if (dy != 0 && !pause) {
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

        if (pause) {
            float mouseX, mouseY;
            SDL_GetMouseState(&mouseX, &mouseY);
            gameRenderer.dimScreen(128);
            guiManager.update(gameRenderer.getCanvas(), mouseX, mouseY, guiDebugMode);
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

        TextStyle style{ };
        

        gameRenderer.getCanvas().printf(10, 10, font, style, R"(FPS: {:.2f}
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
GUI debug mode: {})",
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
            guiDebugMode ? "On" : "Off"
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