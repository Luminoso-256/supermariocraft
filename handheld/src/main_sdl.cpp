#include <cassert>

#include <unistd.h>

#include <SDL.h>
#include <iostream>

#define check() assert(glGetError() == 0)

#include "App.h"
#include "platform/input/Mouse.h"
#include "platform/input/Multitouch.h"
#include "platform/input/Keyboard.h"

#include "platform/log.h"

#include "NinecraftApp.h"
#define MAIN_CLASS NinecraftApp

#include "main_sdl.h"
#include "AppPlatform_sdl.h"
#include "mario/mariosupport.h"
#include "mario/libsm64.h"
#include "mario/renderer.h"
#include "../project/lib_projects/libsm64/src/decomp/include/sm64.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#include <emscripten/html5.h>
#endif

#define MC_MARIO_SCALE 64

static int width = 848;
static int height = 480;

SDL_Window *window = NULL;
SDL_GLContext context = NULL;
static void teardown() {
	if (window != NULL) {
		SDL_GL_DeleteContext(context);
		SDL_DestroyWindow(window);
		SDL_Quit();
		window = NULL;
	}
}

static unsigned char transformKey(SDL_Keycode key) {
	// Handle ALL keys here. If not handled -> return 0 ("invalid")
	if (key == SDLK_LSHIFT) return Keyboard::KEY_LSHIFT;
	if (key == SDLK_DOWN) return 40;
	if (key == SDLK_UP)   return 38;
	if (key == SDLK_SPACE) return Keyboard::KEY_SPACE;
	if (key == SDLK_RETURN) return 13;//Keyboard::KEY_RETURN;
	if (key == SDLK_ESCAPE || key == SDLK_AC_BACK) return Keyboard::KEY_ESCAPE;
	if (key == SDLK_TAB) return 250;
	if (key == SDLK_F3) return Keyboard::KEY_F3;
	if (key == SDLK_F2) return Keyboard::KEY_F2;
	if (key == SDLK_F11) return Keyboard::KEY_F11;
	if (key == SDLK_BACKSPACE) return Keyboard::KEY_BACKSPACE;
	if (key >= SDLK_a && key <= SDLK_z) return (key - SDLK_a) + 65;
	if (key >= SDLK_0 && key <= SDLK_9) return '0' + (key - SDLK_0);
	return 0;
}

// Last Mouse Location
static double last_mouse_x = 0;
static double last_mouse_y = 0;

// Event Handlers
static void handle_key(SDL_Keycode key, int state) {
	unsigned char transformed = transformKey(key);
	if (transformed) Keyboard::feed(transformed, state == SDL_RELEASED ? 0 : 1);
}
static void handle_click(int button, int state) {
	bool left = SDL_BUTTON_LEFT == button;
	char transformed = left ? 1 : 2;
	Mouse::feed(transformed, state == SDL_RELEASED ? 0 : 1, last_mouse_x, last_mouse_y);
	Multitouch::feed(transformed, state == SDL_RELEASED ? 0 : 1, last_mouse_x, last_mouse_y, 0);
}
static void handle_motion(int x, int y, int xrel, int yrel) {
	Multitouch::feed(0, 0, x, y, 0);
	Mouse::feed(0, 0, x, y, xrel, yrel);
	last_mouse_x = x;
	last_mouse_y = y;
}
static void handle_scroll(int yoffset) {
	if (yoffset != 0) {
		Mouse::feed(3, 0, last_mouse_x, last_mouse_y, 0, yoffset > 0 ? 1 : -1);
	}
}
static void handle_char(char *text) {
	size_t length = strlen(text);
	for (size_t i = 0; i < length; i++) {
		unsigned char codepoint = text[i];
		if (codepoint >= 32 && codepoint <= 126) {
			Keyboard::feedText(codepoint);
		}
	}
}
// Touch
#define TOUCH_IDS_SIZE (Multitouch::MAX_POINTERS - 1)
struct touch_id_data {
	bool active = false;
	int id;
};
static touch_id_data touch_ids[TOUCH_IDS_SIZE];
static char get_touch_id(int device, int finger) {
	int real_id = (device * 100) + finger;
	for (int i = 0; i < TOUCH_IDS_SIZE; i++) {
		touch_id_data &data = touch_ids[i];
		if (data.active && data.id == real_id) {
			return i + 1;
		}
	}
	// Not Found
	for (int i = 0; i < TOUCH_IDS_SIZE; i++) {
		touch_id_data &data = touch_ids[i];
		if (!data.active) {
			data.active = true;
			data.id = real_id;
			return i + 1;
		}
	}
	// Fail
	return 0;
}
static void drop_touch_id(int id) {
	touch_ids[id - 1].active = false;
}
static void handle_touch(int x, int y, int type, char id) {
	if (id == 0) {
		return;
	}
	switch (type) {
		case SDL_FINGERDOWN:
		case SDL_FINGERUP: {
			int data = type == SDL_FINGERUP ? 0 : 1;
			Mouse::feed(1, data, x, y);
			Multitouch::feed(1, data, x, y, id);
			if (type == SDL_FINGERUP) {
				drop_touch_id(id);
			}
			break;
		}
		case SDL_FINGERMOTION: {
			Mouse::feed(0, 0, x, y);
			Multitouch::feed(0, 0, x, y, id);
			break;
		}
	}
}
static bool window_resized = true;

void sdl_swap_buffers() {
	SDL_GL_SwapWindow(window);
}

void sdl_grab_input(int grabbed) {
	SDL_SetWindowGrab(window, grabbed ? SDL_TRUE : SDL_FALSE);
	SDL_SetRelativeMouseMode(grabbed ? SDL_TRUE : SDL_FALSE);
	SDL_ShowCursor(SDL_DISABLE);
}

// Toggle Fullscreen
#ifndef __EMSCRIPTEN__
static int is_fullscreen = 0;
void sdl_toggle_fullscreen() {
	if (!SDL_SetWindowFullscreen(window, is_fullscreen ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP)) {
		is_fullscreen = !is_fullscreen;
	}
}
#else
void sdl_toggle_fullscreen() {
}
#endif

// Text Input
void sdl_start_text_input() {
	SDL_StartTextInput();
}
void sdl_end_text_input() {
	SDL_StopTextInput();
}

// Resize
#ifdef __EMSCRIPTEN__
extern "C" void resize_from_js(int new_width, int new_height) {
	SDL_SetWindowSize(window, new_width, new_height);
}
#endif

// Handle Events
static void handle_events(MAIN_CLASS* app) {
	SDL_Event event;
	while (SDL_PollEvent(&event)) {
		switch (event.type) {
			case SDL_KEYDOWN:
			case SDL_KEYUP: {
				handle_key(event.key.keysym.sym, event.key.state);
				break;
			}
			case SDL_MOUSEBUTTONDOWN:
			case SDL_MOUSEBUTTONUP: {
				if (event.button.which != SDL_TOUCH_MOUSEID) {
					handle_click(event.button.button, event.button.state);
				}
				break;
			}
			case SDL_MOUSEMOTION: {
				if (event.motion.which != SDL_TOUCH_MOUSEID) {
					handle_motion(event.motion.x, event.motion.y, event.motion.xrel, event.motion.yrel);
				}
				break;
			}
			case SDL_MOUSEWHEEL: {
				if (event.wheel.which != SDL_TOUCH_MOUSEID) {
					handle_scroll(event.wheel.y);
				}
				break;
			}
			case SDL_TEXTINPUT: {
				handle_char(event.text.text);
				break;
			}
			case SDL_WINDOWEVENT: {
				if (event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
					window_resized = true;
				}
				break;
			}
			case SDL_FINGERDOWN:
			case SDL_FINGERUP:
			case SDL_FINGERMOTION: {
				handle_touch(event.tfinger.x * width, event.tfinger.y * height, event.type, get_touch_id(event.tfinger.touchId, event.tfinger.fingerId));
				break;
			}
			case SDL_QUIT: {
				app->quit();
				break;
			}
		}
	}
}

// Main Loop
#ifndef __EMSCRIPTEN__
#define EM_BOOL bool
#define EM_TRUE true
#define EM_FALSE false
#endif
struct main_loop_data {
	MAIN_CLASS* app;
	AppContext context;
};
static EM_BOOL main_loop(double time, void* user_data) {
	// Get Data
	main_loop_data* data = static_cast<main_loop_data*>(user_data);

	handle_events(data->app);
	if (window_resized) {
		static bool first_resize = true;
		if (!first_resize) {
			dynamic_cast<App*>(data->app)->onGraphicsReset(data->context);
		} else {
			first_resize = false;
		}
		SDL_GL_GetDrawableSize(window, &width, &height);
		data->app->setSize(width, height);
		window_resized = false;
	}
	data->app->update();

	if (data->app->wantToQuit()) {
		delete data->app;
		data->context.platform->finish();
		delete data->context.platform;
		delete data;
		teardown();
		// Stop Looping
		return EM_FALSE;
	} else {
		// Keep Looping
		return EM_TRUE;
	}
}

uint8_t *utils_read_file_alloc( const char *path, size_t *fileLength )
{
    FILE *f = fopen( path, "rb" );

    if( !f ) return NULL;

    fseek( f, 0, SEEK_END );
    size_t length = (size_t)ftell( f );
    rewind( f );
    uint8_t *buffer = (uint8_t*)malloc( length + 1 );
    fread( buffer, 1, length, f );
    buffer[length] = 0;
    fclose( f );

    if( fileLength ) *fileLength = length;

    return buffer;
}

float lerp(float a, float b, float amount)
{
    return a + (b - a) * amount;
}

// Main
int main(int argc, char** argv) {
	// Init SDL
	if (SDL_Init(SDL_INIT_VIDEO) < 0) {
	   LOGE("Unable To Initialize SDL: %s\n", SDL_GetError());
	   exit(EXIT_FAILURE);
	}

	// Configure OpenGL ES Context
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
#ifdef USE_GLES1_COMPATIBILITY_LAYER
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
#else
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 1);
	SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
#endif
	// Double-Buffering
	SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

	// Create Window
	const char *title =
			"Minecraft"
#ifdef CREATORMODE
			" - Pi edition"
#endif
			;
	window = SDL_CreateWindow(title, SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, width, height, SDL_WINDOW_OPENGL | SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE);
	if (!window) {
	   LOGE("Unable To Create SDL Window\n");
	   exit(EXIT_FAILURE);
	}

	// Create OpenGL ES Context
	context = SDL_GL_CreateContext(window);
	if (!window) {
	   LOGE("Unable To Create OpenGL Context\n");
	   exit(EXIT_FAILURE);
	}

	// Setup Compatibility Layer If Needed
#ifdef USE_GLES1_COMPATIBILITY_LAYER
	init_gles_compatibility_layer();
#endif

	//printf("argv[0]: %s\n", argv[0]);

#if !defined(__EMSCRIPTEN__) && !defined(ANDROID)
	std::string path = argv[0];
	std::string::size_type e = path.rfind('/');
	if (e != std::string::npos) {
		path = path.substr(0, e);
		chdir(path.c_str());
	}

	char buf[1024];
	getcwd(buf, 1000);
	//printf("getcwd: %s\n", buf);
#endif

	//printf("HOME: %s\n", getenv("HOME"));

#ifndef __EMSCRIPTEN__
	atexit(teardown);
#endif
	//setGrabbed(false);;

	MAIN_CLASS* app = new MAIN_CLASS();
#ifdef _WIN32
	std::string storagePath = getenv("APPDATA");
#elif defined(__EMSCRIPTEN__)
	std::string storagePath = "";
#elif defined(ANDROID)
	std::string storagePath = SDL_AndroidGetInternalStoragePath();
#else
	std::string storagePath = getenv("HOME");
#endif
	storagePath += "/.minecraft-";
#ifdef CREATORMODE
	storagePath += "pi";
#else
	storagePath += "pe";
#endif
	storagePath += '/';
	app->externalStoragePath = "./supermariocraft";
	app->externalCacheStoragePath = storagePath;

	int commandPort = 0;
	if (argc > 1) {
		commandPort = atoi(argv[1]);
	}

	if (commandPort != 0)
		app->commandPort = commandPort;

	// Start Audio Engine
	app->audioEngineOn();

    LOGI("====== Letsago! Super Mario Init Start =======");
    size_t romSize;
    uint8_t *rom = utils_read_file_alloc( "baserom.us.z64", &romSize );
    if( rom == NULL )
    {
        LOGI("\nFailed to read ROM file \"baserom.us.z64\"\n\n");
        std::cout << std::endl;
        return 1;
    }

    uint8_t *texture = (uint8_t*)malloc( 4 * SM64_TEXTURE_WIDTH * SM64_TEXTURE_HEIGHT );

    sm64_global_terminate();
    sm64_global_init( rom, texture );
    sm64_audio_init(rom);

    SM64Surface staticSurfaces[1] = {{SURFACE_DEFAULT, 0, TERRAIN_STONE, {{256 * 128, 256 * 16, 256 * 128}, {0, 256 * 16, 0},{0, 256 * 16,256 * 128}}}};
    sm64_static_surfaces_load(staticSurfaces,1);
    int32_t marioId = sm64_mario_create( 64*8, 4096*4, 64*8 );
    free(rom);

    struct SM64MarioState marioState;
    struct SM64MarioInputs marioInputs;
    struct SM64MarioGeometryBuffers marioGeometry;
    marioGeometry.position = (float*)malloc( sizeof(float) * 9 * SM64_GEO_MAX_TRIANGLES );
    marioGeometry.color    = (float*)malloc( sizeof(float) * 9 * SM64_GEO_MAX_TRIANGLES );
    marioGeometry.normal   = (float*)malloc( sizeof(float) * 9 * SM64_GEO_MAX_TRIANGLES );
    marioGeometry.uv       = (float*)malloc( sizeof(float) * 6 * SM64_GEO_MAX_TRIANGLES );
    marioGeometry.numTrianglesUsed = 0;
    app->marioId = marioId;
    app->marioState = marioState;
    app->marioInputs = marioInputs;
    app->marioGeometry = marioGeometry;
    LOGI("====== Super Mario Init End =======");

	//printf("storage: %s\n", app->externalStoragePath.c_str());

	AppContext context;
	AppPlatform_sdl *platform = new AppPlatform_sdl(app->externalStoragePath);
	context.doRender = true;
	context.platform = platform;

	dynamic_cast<App*>(app)->init(context);

	main_loop_data *data = new main_loop_data;
	data->app = app;
	data->context = context;
	void* user_data = static_cast<void*>(data);

    //mario
    float tick = 0;
    uint32_t lastTicks = SDL_GetTicks();
    float lastPos[3], currPos[3];
    float lastGeoPos[9 * SM64_GEO_MAX_TRIANGLES], currGeoPos[9 * SM64_GEO_MAX_TRIANGLES];
    //end mario

#ifndef __EMSCRIPTEN__
	while (true) {
		EM_BOOL result = main_loop(0, user_data);

        /** TEMP: Mario in Main **/
        app->mario_dt = (SDL_GetTicks() - lastTicks) / 1000.f;
        lastTicks = SDL_GetTicks();
        tick += app->mario_dt;

        float x_axis, y_axis, x0_axis;

        const Uint8* state = SDL_GetKeyboardState(NULL);

        float dir;
        float spd = 0;
        if (state[SDL_SCANCODE_UP] && state[SDL_SCANCODE_RIGHT]) { dir = -M_PI * 0.25f; spd = 1; }
        else if (state[SDL_SCANCODE_UP] && state[SDL_SCANCODE_LEFT]) { dir = -M_PI * 0.75f; spd = 1; }
        else if (state[SDL_SCANCODE_DOWN] && state[SDL_SCANCODE_RIGHT]) { dir = M_PI * 0.25f; spd = 1; }
        else if (state[SDL_SCANCODE_DOWN] && state[SDL_SCANCODE_LEFT]) { dir = M_PI * 0.75f; spd = 1; }
        else if (state[SDL_SCANCODE_UP]) { dir = -M_PI * 0.5f; spd = 1; }
        else if (state[SDL_SCANCODE_DOWN]){  dir = M_PI * 0.5f;     spd = 1; }
        else if (state[SDL_SCANCODE_LEFT]){     dir = M_PI;     spd = 1; }
        else if (state[SDL_SCANCODE_RIGHT])  {  dir = 0;     spd = 1; }

        x_axis = cosf(dir) * spd;
        y_axis = sinf(dir) * spd;
        x0_axis = state[SDL_SCANCODE_LSHIFT] ? 1 : state[SDL_SCANCODE_RSHIFT] ? -1 : 0;

        app->marioInputs.buttonA = state[SDL_SCANCODE_X];
        app->marioInputs.buttonB = state[SDL_SCANCODE_C];
        app->marioInputs.buttonZ = state[SDL_SCANCODE_Z];

        app->mario_cameraRot += x0_axis * app->mario_dt * 2;
        app->mario_cameraPos[0] = app->marioState.position[0] + 1000.0f * cosf( app->mario_cameraRot );
        app->mario_cameraPos[1] = app->marioState.position[1] + 200.0f;
        app->mario_cameraPos[2] = app->marioState.position[2] + 1000.0f * sinf( app->mario_cameraRot );

        app->marioInputs.camLookX = app->marioState.position[0] - app->mario_cameraPos[0];
        app->marioInputs.camLookZ = app->marioState.position[2] - app->mario_cameraPos[2];

        app->marioInputs.stickX = x_axis;
        app->marioInputs.stickY = y_axis;

        while (tick >= 1.f/30)
        {
          //  memcpy(lastPos, currPos, sizeof(currPos));
           // memcpy(lastGeoPos, currGeoPos, sizeof(currGeoPos));

            tick -= 1.f/30;
            sm64_mario_tick( app->marioId, &app->marioInputs, &app->marioState, &app->marioGeometry );
            //  printf("mpos: %f,  %f,  %f\n",currPos[0],currPos[1],currPos[2]);
          //  memcpy(currPos, app->marioState.position, sizeof(currPos));
          //  memcpy(currGeoPos, app->marioGeometry.position, sizeof(currGeoPos));
        }

       // for (int i=0; i<3; i++) app->marioState.position[i] = lerp(lastPos[i], currPos[i], tick / (1.f/30));
        //for (int i=0; i<app->marioGeometry.numTrianglesUsed*9; i++) app->marioGeometry.position[i] = lerp(lastGeoPos[i], currGeoPos[i], tick / (1.f/30));
        /** END TEMP**/
		if (result == EM_FALSE) {
			break;
		}
	}
    sm64_global_terminate();
	exit(EXIT_SUCCESS);
#else
	emscripten_request_animation_frame_loop(main_loop, user_data);
#endif

	return 0;
}
