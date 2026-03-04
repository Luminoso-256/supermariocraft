#include "DynamicTexture.h"

#include <cstring>
#include "../Textures.h"
#include "../../../world/level/tile/Tile.h"
#include "../../../world/level/tile/FireTile.h"
#include "../../../util/Mth.h"

//
// DynamicTexture
//
DynamicTexture::DynamicTexture(int tex_)
:   tex(tex_),
	replicate(1)
{
	memset(pixels, 0, 16*16*4);
}

void DynamicTexture::bindTexture(Textures* tex) {
	tex->loadAndBindTexture("terrain.png");
}

//
// WaterTexture
// I was thinking of adding something simple (a simple frame copy from a
// "still water image sequence") every n:th tick for calm water, and shifting
// the rows of a texture for the running water. I might do that, but I got
// impressed over the java code, so I will try that first.. and I suspect they
// wont mix very good.
/*
WaterTexture::WaterTexture()
:   super(Tile::water->tex),
	_tick(0),
	_frame(0)
{
}

void WaterTexture::tick() {
}
*/

WaterTexture::WaterTexture()
:   super(Tile::water->tex),
	_tick(0),
	_frame(0)
{
	current = new float[16*16];
	next = new float[16*16];
	heat = new float[16*16];
	heata = new float[16*16];

	for (int i = 0; i < 256; ++i) {
		current[i] = 0;
		next[i] = 0;
		heat[i] = 0;
		heata[i] = 0;
	}
}

WaterTexture::~WaterTexture() {
	delete[] current;
	delete[] next;
	delete[] heat;
	delete[] heata;
}

void WaterTexture::tick()
{
	for (int x = 0; x < 16; x++)
		for (int y = 0; y < 16; y++) {
			float pow = 0;
			for (int xx = x - 1; xx <= x + 1; xx++) {
				int xi = (xx) & 15;
				int yi = (y) & 15;
				pow += current[xi + yi * 16];
			}
			next[x + y * 16] = pow / 3.3f + heat[x + y * 16] * 0.8f;
		}

	for (int x = 0; x < 16; x++)
		for (int y = 0; y < 16; y++) {
			heat[x + y * 16] += heata[x + y * 16] * 0.05f;

			if (heat[x + y * 16] < 0) heat[x + y * 16] = 0;
			heata[x + y * 16] -= 0.1f;
			if (Mth::random() < 0.05f) {
				heata[x + y * 16] = 0.5f;
			}
		}

	float* tmp = next;
	next = current;
	current = tmp;

	for (int i = 0; i < 256; i++) {
		float pow = current[i];
		if (pow > 1) pow = 1;
		if (pow < 0) pow = 0;

		float pp = pow * pow;

		int r = (int) (32 + pp * 32);
		int g = (int) (50 + pp * 64);
		int b = (int) (255);
		int a = (int) (146 + pp * 50);

		//if (anaglyph3d) {
		//	int rr = (r * 30 + g * 59 + b * 11) / 100;
		//	int gg = (r * 30 + g * 70) / (100);
		//	int bb = (r * 30 + b * 70) / (100);

		//	r = rr;
		//	g = gg;
		//	b = bb;
		//}

		pixels[i * 4 + 0] = r;
		pixels[i * 4 + 1] = g;
		pixels[i * 4 + 2] = b;
		pixels[i * 4 + 3] = a;
	}
}

//
// WaterSideTexture
//
WaterSideTexture::WaterSideTexture()
:   super(Tile::water->tex + 1),
	_tick(0),
	_frame(0),
	_tickCount(0)
{
	replicate = 2;

	current = new float[16*16];
	next = new float[16*16];
	heat = new float[16*16];
	heata = new float[16*16];

	for (int i = 0; i < 256; ++i) {
		current[i] = 0;
		next[i] = 0;
		heat[i] = 0;
		heata[i] = 0;
	}
}

WaterSideTexture::~WaterSideTexture() {
	delete[] current;
	delete[] next;
	delete[] heat;
	delete[] heata;
}

void WaterSideTexture::tick() {
	++_tickCount;
	for (int x = 0; x < 16; x++)
		for (int y = 0; y < 16; y++) {
			float pow = 0;
			for (int xx = y - 2; xx <= y; xx++) {
				int xi = (x) & 15;
				int yi = (xx) & 15;
				pow += current[xi + yi * 16];
			}
			next[x + y * 16] = pow / 3.2f + heat[x + y * 16] * 0.8f;
		}

	for (int x = 0; x < 16; x++)
		for (int y = 0; y < 16; y++) {
			heat[x + y * 16] += heata[x + y * 16] * 0.05f;

			if (heat[x + y * 16] < 0) heat[x + y * 16] = 0;
			heata[x + y * 16] -= 0.3f;
			if (Mth::random() < 0.2) {
				heata[x + y * 16] = 0.5f;
			}
		}
	float* tmp = next;
	next = current;
	current = tmp;

	for (int i = 0; i < 256; i++) {
		float pow = current[(i - _tickCount * 16) & 255];
		if (pow > 1) pow = 1;
		if (pow < 0) pow = 0;

		float pp = pow * pow;

		int r = (int) (32 + pp * 32);
		int g = (int) (50 + pp * 64);
		int b = (int) (255);
		int a = (int) (146 + pp * 50);

		//if (anaglyph3d) {
		//	int rr = (r * 30 + g * 59 + b * 11) / 100;
		//	int gg = (r * 30 + g * 70) / (100);
		//	int bb = (r * 30 + b * 70) / (100);

		//	r = rr;
		//	g = gg;
		//	b = bb;
		//}

		pixels[i * 4 + 0] = r;
		pixels[i * 4 + 1] = g;
		pixels[i * 4 + 2] = b;
		pixels[i * 4 + 3] = a;
	}
}

// LavaTexture
static int tileSize = 16;
static int tileSizeSq = tileSize * tileSize;
LavaTexture::LavaTexture()
:   super(Tile::lava->tex),
	_tick(0),
	_frame(0)
{
	current = new float[tileSizeSq];
	next = new float[tileSizeSq];
	heat = new float[tileSizeSq];
	heata = new float[tileSizeSq];

	for (int i = 0; i < tileSizeSq; ++i) {
		current[i] = 0;
		next[i] = 0;
		heat[i] = 0;
		heata[i] = 0;
	}
}

LavaTexture::~LavaTexture() {
	delete[] current;
	delete[] next;
	delete[] heat;
	delete[] heata;
}

void LavaTexture::tick()
{
	for (int x = 0; x < tileSize; x++)
		for (int y = 0; y < tileSize; y++) {
			float pow = 0;
			int xxo = (int) (sinf(y * M_PI * 2 / 16) * 1.2f);
			int yyo = (int) (sinf(x * M_PI * 2 / 16) * 1.2f);
			for (int xx = x - 1; xx <= x + 1; xx++)
				for (int yy = y - 1; yy <= y + 1; yy++) {
					int xi = (xx + xxo) & (tileSize - 1);
					int yi = (yy + yyo) & (tileSize - 1);
					pow += current[xi + yi * tileSize];
				}
			next[x + y * tileSize] = pow
					/ 10.f
					+ (heat[((x + 0) & (tileSize - 1)) + ((y + 0) & (tileSize - 1)) * tileSize] + heat[((x + 1) & (tileSize - 1)) + ((y + 0) & (tileSize - 1)) * tileSize]
							+ heat[((x + 1) & (tileSize - 1)) + ((y + 1) & (tileSize - 1)) * tileSize] + heat[((x + 0) & (tileSize - 1)) + ((y + 1) & (tileSize - 1)) * tileSize]) / 4.0f * 0.8f;

			heat[x + y * tileSize] += heata[x + y * tileSize] * 0.01f;

			if (heat[x + y * tileSize] < 0) heat[x + y * tileSize] = 0;
			heata[x + y * tileSize] -= 0.06f;
			if (Mth::random() < 0.005) {
				heata[x + y * tileSize] = 1.5f;
			}
		}
	float* tmp = next;
	next = current;
	current = tmp;

	for (int i = 0; i < tileSizeSq; i++) {
		float pow = current[i] * 2;
		if (pow > 1) pow = 1;
		if (pow < 0) pow = 0;

		float pp = pow;
		int r = (int) (pp * 100 + 155);
		int g = (int) (pp * pp * 255);
		int b = (int) (pp * pp * pp * pp * 128);

		/*if (anaglyph3d) {
			int rr = (r * 30 + g * 59 + b * 11) / 100;
			int gg = (r * 30 + g * 70) / (100);
			int bb = (r * 30 + b * 70) / (100);

			r = rr;
			g = gg;
			b = bb;
		}*/

		pixels[i * 4 + 0] = (char) r;
		pixels[i * 4 + 1] = (char) g;
		pixels[i * 4 + 2] = (char) b;
		pixels[i * 4 + 3] = (char) 255;
	}
}

// LavaSideTexture
LavaSideTexture::LavaSideTexture()
:   super(Tile::lava->tex + 1),
	_tick(0),
	_frame(0),
	_tickCount(0)
{
	replicate = 2;

	current = new float[tileSizeSq];
	next = new float[tileSizeSq];
	heat = new float[tileSizeSq];
	heata = new float[tileSizeSq];

	for (int i = 0; i < tileSizeSq; ++i) {
		current[i] = 0;
		next[i] = 0;
		heat[i] = 0;
		heata[i] = 0;
	}
}

LavaSideTexture::~LavaSideTexture() {
	delete[] current;
	delete[] next;
	delete[] heat;
	delete[] heata;
}

void LavaSideTexture::tick() {
	++_tickCount;
	for (int x = 0; x < tileSize; x++)
		for (int y = 0; y < tileSize; y++) {
			float pow = 0;
			int xxo = (int) (sinf(y * M_PI * 2 / 16) * 1.2f);
			int yyo = (int) (sinf(x * M_PI * 2 / 16) * 1.2f);
			for (int xx = x - 1; xx <= x + 1; xx++)
				for (int yy = y - 1; yy <= y + 1; yy++) {
					int xi = (xx + xxo) & (tileSize - 1);
					int yi = (yy + yyo) & (tileSize - 1);
					pow += current[xi + yi * tileSize];
				}
			next[x + y * tileSize] = pow
					/ 10.f
					+ (heat[((x + 0) & (tileSize - 1)) + ((y + 0) & (tileSize - 1)) * tileSize] + heat[((x + 1) & (tileSize - 1)) + ((y + 0) & (tileSize - 1)) * tileSize]
							+ heat[((x + 1) & (tileSize - 1)) + ((y + 1) & (tileSize - 1)) * tileSize] + heat[((x + 0) & (tileSize - 1)) + ((y + 1) & (tileSize - 1)) * tileSize]) / 4.0f * 0.8f;

			heat[x + y * tileSize] += heata[x + y * tileSize] * 0.01f;

			if (heat[x + y * tileSize] < 0) heat[x + y * tileSize] = 0;
			heata[x + y * tileSize] -= 0.06f;
			if (Mth::random() < 0.005) {
				heata[x + y * tileSize] = 1.5f;
			}
		}
	float* tmp = next;
	next = current;
	current = tmp;

	for (int i = 0; i < tileSizeSq; i++) {
		float pow = current[(i - (_tickCount / 3) * tileSize) & (tileSizeSq - 1)] * 2;
		if (pow > 1) pow = 1;
		if (pow < 0) pow = 0;

		float pp = pow;
		int r = (int) (pp * 100 + 155);
		int g = (int) (pp * pp * 255);
		int b = (int) (pp * pp * pp * pp * 128);

		/*if (anaglyph3d) {
			int rr = (r * 30 + g * 59 + b * 11) / 100;
			int gg = (r * 30 + g * 70) / (100);
			int bb = (r * 30 + b * 70) / (100);

			r = rr;
			g = gg;
			b = bb;
		}*/

		pixels[i * 4 + 0] = (char) r;
		pixels[i * 4 + 1] = (char) g;
		pixels[i * 4 + 2] = (char) b;
		pixels[i * 4 + 3] = (char) 255;
	}
}

// FireTexture
static int tileHeight = (tileSize * 5) / 4;
static float fireDieRate = 1.07f - ((float) tileSize / 16.0f) * .01f;
FireTexture::FireTexture(int id)
:   super(Tile::fire->tex + (id * 16)),
	_tick(0),
	_frame(0)
{
	int size = tileSize * tileHeight;
	current = new float[size];
	next = new float[size];

	for (int i = 0; i < size; ++i) {
		current[i] = 0;
		next[i] = 0;
	}
}

FireTexture::~FireTexture() {
	delete[] current;
	delete[] next;
}

void FireTexture::tick() {
	for (int x = 0; x < tileSize; x++)
		for (int y = 0; y < tileHeight; y++) {
			int count = tileHeight - 2;
			float pow = current[x + ((y + 1) % tileHeight) * tileSize] * count;
			for (int xx = x - 1; xx <= x + 1; xx++)
				for (int yy = y; yy <= y + 1; yy++) {
					int xi = (xx);
					int yi = (yy);
					if (xi >= 0 && yi >= 0 && xi < tileSize && yi < tileHeight) {
						pow += current[xi + yi * tileSize];
					}
					count++;
				}
			next[x + y * tileSize] = pow / (count * fireDieRate);
			if (y >= (tileHeight - 1)) {
				next[x + y * tileSize] = (float) (Mth::random() * Mth::random() * Mth::random() * 4 + Mth::random() * 0.1f + 0.2f);
			}
		}
	float* tmp = next;
	next = current;
	current = tmp;

	const int sizeSq = (tileSize * tileSize);
	for (int i = 0; i < sizeSq; i++) {
		float pow = current[i] * 1.8f;
		if (pow > 1) pow = 1;
		if (pow < 0) pow = 0;

		float pp = pow;
		int r = (int) (pp * 155 + 100);
		int g = (int) (pp * pp * 255);
		int b = (int) (pp * pp * pp * pp * pp * pp * pp * pp * pp * pp * 255);
		int a = 255;

		if (pp < 0.5f) {
			a = 0;
		}
		pp = (pp - 0.5f) * 2;

		/*if (anaglyph3d) {
			int rr = (r * 30 + g * 59 + b * 11) / 100;
			int gg = (r * 30 + g * 70) / (100);
			int bb = (r * 30 + b * 70) / (100);

			r = rr;
			g = gg;
			b = bb;
		}*/

		pixels[i * 4 + 0] = (char) r;
		pixels[i * 4 + 1] = (char) g;
		pixels[i * 4 + 2] = (char) b;
		pixels[i * 4 + 3] = (char) a;
	}
}
