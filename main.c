#include <SDL3/SDL.h>
#include <SDL3/SDL_events.h>
#include <SDL3/SDL_gpu.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_mouse.h>

#include <stdlib.h>
#include <time.h>
#include <math.h>

#include "spt.h"

static SPT_pt *sptPts = NULL;
static int sptPtsNum = 0;
static void addPoint(SPT_pt pt) {
	static int cap = 0;
	if (sptPtsNum >= cap) {
		cap += 16;
		sptPts = realloc(sptPts, cap * sizeof(SPT_pt));
		if(!sptPts)
			abort();
	}
	sptPts[sptPtsNum] = pt;
	sptPtsNum += 1;
}

static int sptPtsI = 0;
static bool getPt(SPT_pt* pt, void* user) {
	if (sptPtsI < sptPtsNum) {
		*pt = sptPts[sptPtsI];
		sptPtsI += 1;
		return true;
	} else {
		return false;
	}
}

static void addPointAt(SPT_vec2 pos) {
	SPT_pt pt;
	pt.pos = pos;
	pt.w = rand() % 7 + 50;
	pt.color.r = rand() / (RAND_MAX + 1.0f);
	pt.color.g = rand() / (RAND_MAX + 1.0f);
	pt.color.b = rand() / (RAND_MAX + 1.0f);
	pt.color.a = 1.0f;
	addPoint(pt);
}

static void modifyLastPoint(SPT_vec2 pos) {
	if (sptPtsNum < 2) {
		addPointAt(pos);
		return;
	}
	SPT_vec2 last = sptPts[sptPtsNum - 2].pos;
	const float distance = sqrtf((last.x - pos.x) * (last.x - pos.x) + (last.y - pos.y) * (last.y - pos.y));
	if (distance > 50.0f) {
		addPointAt(pos);
		return;
	}
	sptPts[sptPtsNum - 1].pos = pos;
}

static SDL_Window* window;
static SDL_Renderer* renderer;

static bool addTri(SPT_tri tri, SPT_color color, void* user) {
	SDL_FPoint pts[4] = {
		{tri.a.x, tri.a.y},
		{tri.b.x, tri.b.y},
		{tri.c.x, tri.c.y},
		{tri.a.x, tri.a.y},
	};
	SDL_SetRenderDrawColorFloat(renderer, color.r, color.g, color.b, color.a);
	const bool out = SDL_RenderLines(renderer, pts, 4);
	return out;
}

static bool addQuad(SPT_quad quad, SPT_color color, void* user) {
	SDL_FPoint pts[5] = {
		{quad.a.x, quad.a.y},
		{quad.b.x, quad.b.y},
		{quad.c.x, quad.c.y},
		{quad.d.x, quad.d.y},
		{quad.a.x, quad.a.y},
	};
	SDL_SetRenderDrawColorFloat(renderer, color.r, color.g, color.b, color.a);
	const bool out = SDL_RenderLines(renderer, pts, 5);
	return out;
}

static bool addArc(SPT_vec2 pos, float a1, float a2, float r, SPT_color color, void* user) {
	const int segments = ceil((a2 - a1) / 0.5f);
	const int ptsNum = segments + 3;
	SDL_FPoint *pts = malloc(ptsNum * sizeof(SDL_FPoint));
	pts[0] = (SDL_FPoint){pos.x, pos.y};
	for (int i = 0; i < segments + 1; ++i) {
		const float a = a1 + (a2 - a1) * ((float)i / segments);
		pts[i + 1] = (SDL_FPoint){
			pos.x + cos(a) * r,
			pos.y + sin(a) * r
		};
	}
	pts[segments + 2] = (SDL_FPoint){pos.x, pos.y};
	SDL_SetRenderDrawColorFloat(renderer, color.r, color.g, color.b, color.a);
	const bool out = SDL_RenderLines(renderer, pts, ptsNum);
	free(pts);
	return out;
}

int main() {
	srand((unsigned int)time(NULL));

	if (!SDL_Init(SDL_INIT_VIDEO)) {
		SDL_Log("SDL_Init error: %s", SDL_GetError());
		return 1;
	}

	window = SDL_CreateWindow(
		"SDL3 Test",
		640 | SDL_WINDOWPOS_CENTERED,
		480 | SDL_WINDOWPOS_CENTERED,
		0
	);
	if (!window) {
		SDL_Log("SDL_CreateWindow error: %s", SDL_GetError());
		SDL_Quit();
		return 2;
	}

	renderer = SDL_CreateRenderer(window, NULL);
	if (!renderer) {
		SDL_Log("SDL_CreateRenderer error: %s", SDL_GetError());
		SDL_DestroyWindow(window);
		SDL_Quit();
		return 3;
	}
	SDL_SetRenderVSync(renderer, SDL_RENDERER_VSYNC_ADAPTIVE);

	bool running = true;
	SDL_Event event;

	bool tris = true;

	while (running) {
		// Event loop
		while (SDL_PollEvent(&event)) {
			if (event.type == SDL_EVENT_QUIT) {
				running = false;
			} else if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN) {
				tris = !tris;
			} else if (event.type == SDL_EVENT_MOUSE_MOTION) {
				modifyLastPoint((SPT_vec2){event.button.x, event.button.y});
			}
		}

		// Clear screen: set draw color then clear
		SDL_SetRenderDrawColor(renderer, 0, 0, 0, 255);  // black
		SDL_RenderClear(renderer);

		sptPtsI = 0;
		if(tris)
			SPT_tris(getPt, addTri, NULL);
		else
			SPT_prims(getPt, addQuad, addArc, NULL);

		// Present (flip buffers)
		SDL_RenderPresent(renderer);

		// Delay a little to avoid busy loop (optional)
		SDL_Delay(16);  // ~60 FPS cap
	}

	SDL_Quit();

	return 0;
}