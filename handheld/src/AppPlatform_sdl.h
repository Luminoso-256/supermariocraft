#pragma once

#include <fstream>
#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#else
#include <png.h>
#include <SDL.h>
#endif
#include <sys/stat.h>

#include <GLES/gl.h>

#include "App.h"
#include "platform/log.h"

#ifndef __EMSCRIPTEN__
static void png_funcReadFile(png_structp pngPtr, png_bytep data, png_size_t length) {
	SDL_RWread((SDL_RWops*)png_get_io_ptr(pngPtr), (char*)data, length, 1);
}
#endif

class AppPlatform_sdl: public AppPlatform
{
public:
	AppPlatform_sdl(std::string storageDir)
	{
		_storageDir = storageDir;
	}

	virtual bool supportsTouchscreen() { return false; }

	TextureData loadTexture(const std::string& filename_, bool textureFolder)
	{
		TextureData out;

		std::string filename = textureFolder ? "data/images/" + filename_ : filename_;

#ifndef __EMSCRIPTEN__
		SDL_RWops *io = SDL_RWFromFile(filename.c_str(), "rb");

		if (io != NULL) {
			png_structp pngPtr = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);

			if (!pngPtr)
				return out;

			png_infop infoPtr = png_create_info_struct(pngPtr);

			if (!infoPtr) {
				png_destroy_read_struct(&pngPtr, NULL, NULL);
				return out;
			}

			// Hack to get around the broken libpng for windows
			png_set_read_fn(pngPtr,(png_voidp)io, png_funcReadFile);

			png_read_info(pngPtr, infoPtr);

			// Set up the texdata properties
			out.w = png_get_image_width(pngPtr, infoPtr);
			out.h = png_get_image_height(pngPtr, infoPtr);

			png_bytep* rowPtrs = new png_bytep[out.h];
			out.data = new unsigned char[4 * out.w * out.h];
			out.memoryHandledExternally = false;

			int rowStrideBytes = 4 * out.w;
			for (int i = 0; i < out.h; i++) {
				rowPtrs[i] = (png_bytep)&out.data[i*rowStrideBytes];
			}
			png_read_image(pngPtr, rowPtrs);

			// Teardown and return
			png_destroy_read_struct(&pngPtr, &infoPtr,(png_infopp)0);
			delete[] (png_bytep)rowPtrs;
			SDL_RWclose(io);

			return out;
		}
#else
		char *data = emscripten_get_preloaded_image_data(("/" + filename).c_str(), &out.w, &out.h);
		if (data != NULL) {
			size_t data_size = out.w * out.h * 4;
			out.data = new unsigned char[data_size];
			memcpy(out.data, data, data_size);
			free(data);
			return out;
		}
#endif
		LOGI("Couldn't find file: %s\n", filename.c_str());
		return out;
	}

	BinaryBlob readAssetFile(const std::string& filename_) {
		// Open
		std::string filename = "data/" + filename_;
		SDL_RWops *io = SDL_RWFromFile(filename.c_str(), "rb");
		if (io != NULL) {
			// Get Size
			Sint64 file_size = SDL_RWseek(io, 0, RW_SEEK_END);
			SDL_RWseek(io, 0, RW_SEEK_SET);
			// Read
			unsigned char *data = (unsigned char *) malloc(file_size);
			SDL_RWread(io, data, file_size, 1);
			BinaryBlob blob;
			blob.size = file_size;
			blob.data = data;
			// Close
			SDL_RWclose(io);
			return blob;
		} else {
			return BinaryBlob();
		}
	}

#ifndef __EMSCRIPTEN__
	// Ensure Screenshots Folder Exists
	static void ensure_screenshots_folder(const char *screenshots) {
		// Check Screenshots Folder
		struct stat obj;
		if (stat(screenshots, &obj) != 0 || !S_ISDIR(obj.st_mode)) {
			// Create Screenshots Folder
#ifdef _WIN32
			int ret = mkdir(screenshots);
#else
			int ret = mkdir(screenshots, S_IRWXU | S_IRWXG | S_IROTH | S_IXOTH);
#endif
			if (ret != 0) {
				// Unable To Create Folder
				LOGE("Error Creating Directory: %s: %s\n", screenshots, strerror(errno));
				exit(EXIT_FAILURE);
			}
		}
	}
	// 4 (Year) + 1 (Hyphen) + 2 (Month) + 1 (Hyphen) + 2 (Day) + 1 (Underscore) + 2 (Hour) + 1 (Period) + 2 (Minute) + 1 (Period) + 2 (Second) + 1 (Null Terminator)
	#define TIME_SIZE 20
	// Take Screenshot
	static int save_png(const char *filename, unsigned char *pixels, int line_size, int width, int height) {
		// Return value
		int ret = 0;

		// Variables
		png_structp png = NULL;
		png_infop info = NULL;
		FILE *file = NULL;
		png_colorp palette = NULL;
		png_bytep rows[height];
		for (int i = 0; i < height; ++i) {
			rows[height - i - 1] = (png_bytep) (&pixels[i * line_size]);
		}

		// Init
		png = png_create_write_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
		if (!png) {
			ret = 1;
			goto ret;
		}
		info = png_create_info_struct(png);
		if (!info) {
			ret = 1;
			goto ret;
		}

		// Open File
		file = fopen(filename, "wb");
		if (!file) {
			ret = 1;
			goto ret;
		}

		// Prepare To Write
		png_init_io(png, file);
		png_set_IHDR(png, info, width, height, 8 /* Depth */, PNG_COLOR_TYPE_RGB_ALPHA, PNG_INTERLACE_NONE, PNG_COMPRESSION_TYPE_BASE, PNG_FILTER_TYPE_BASE);
		palette = (png_colorp) png_malloc(png, PNG_MAX_PALETTE_LENGTH * sizeof(png_color));
		if (!palette) {
			ret = 1;
			goto ret;
		}
		png_set_PLTE(png, info, palette, PNG_MAX_PALETTE_LENGTH);
		png_write_info(png, info);
		png_set_packing(png);

		// Write
		png_write_image(png, rows);
		png_write_end(png, info);

	 ret:
		// Free
		if (palette != NULL) {
			png_free(png, palette);
		}
		if (file != NULL) {
			fclose(file);
		}
		if (png != NULL) {
			png_destroy_write_struct(&png, &info);
		}

		// Return
		return ret;
	}
	void saveScreenshot(const std::string& filename, int glWidth, int glHeight) {
		// Get Directory
		std::string screenshots = _storageDir + "/screenshots";

		// Get Timestamp
		time_t rawtime;
		struct tm *timeinfo;
		time(&rawtime);
		timeinfo = localtime(&rawtime);
		char time[TIME_SIZE];
		strftime(time, TIME_SIZE, "%Y-%m-%d_%H.%M.%S", timeinfo);

		// Ensure Screenshots Folder Exists
		ensure_screenshots_folder(screenshots.c_str());

		// Prevent Overwriting Screenshots
		int num = 1;
		std::string file = screenshots + '/' + time + ".png";
		while (access(file.c_str(), F_OK) != -1) {
			file = screenshots + '/' + time + '-' + std::to_string(num) + ".png";
			num++;
		}

		// Get Image Size
		GLint viewport[4];
		glGetIntegerv(GL_VIEWPORT, viewport);
		int x = viewport[0];
		int y = viewport[1];
		int width = viewport[2];
		int height = viewport[3];

		// Get Line Size
		int line_size = width * 4;
		{
			// Handle Alignment
			int alignment;
			glGetIntegerv(GL_PACK_ALIGNMENT, &alignment);
			// Round
			int diff = line_size % alignment;
			if (diff > 0) {
				line_size = line_size + (alignment - diff);
			}
		}
		int size = height * line_size;

		// Read Pixels
		unsigned char pixels[size];
		glReadPixels(x, y, width, height, GL_RGBA, GL_UNSIGNED_BYTE, pixels);

		// Save Image
		if (save_png(file.c_str(), pixels, line_size, width, height)) {
			LOGW("Screenshot Failed: %s\n", file.c_str());
		} else {
			LOGI("Screenshot Saved: %s\n", file.c_str());
		}
	}
#endif
private:
	std::string _storageDir;
};
