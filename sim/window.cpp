#define SDL_MAIN_HANDLED
#include <SDL.h>
#include "window.h"

static SDL_Window *sWin = nullptr;
static SDL_Renderer *sRen = nullptr;
static SDL_Texture *sTex = nullptr;
static int sScale = 1;
static bool sDown = false;

bool winOpen(int scale, const char *title) {
  sScale = scale < 1 ? 1 : scale;
  if (SDL_Init(SDL_INIT_VIDEO) != 0) {
    fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
    return false;
  }
  sWin = SDL_CreateWindow(title, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, 480 * sScale, 480 * sScale, SDL_WINDOW_SHOWN);
  if (!sWin) return false;
  sRen = SDL_CreateRenderer(sWin, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
  if (!sRen) sRen = SDL_CreateRenderer(sWin, -1, SDL_RENDERER_SOFTWARE);
  if (!sRen) return false;
  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest");
  sTex = SDL_CreateTexture(sRen, SDL_PIXELFORMAT_RGB565, SDL_TEXTUREACCESS_STREAMING, 480, 480);
  return sTex != nullptr;
}

void winPresent(const uint16_t *fb, int w, int h) {
  if (!sTex) return;
  SDL_UpdateTexture(sTex, nullptr, fb, w * 2);
  SDL_RenderClear(sRen);
  SDL_RenderCopy(sRen, sTex, nullptr, nullptr);
  SDL_RenderPresent(sRen);
  (void)h;
}

void winPoll(WinInput &in) {
  in.mouseChanged = false;
  in.pwrPressed = in.shotPressed = false;
  SDL_Event e;
  while (SDL_PollEvent(&e)) {
    switch (e.type) {
      case SDL_QUIT: in.quit = true; break;
      case SDL_MOUSEBUTTONDOWN:
        if (e.button.button == SDL_BUTTON_LEFT) { sDown = true; in.mouseChanged = true; in.mx = e.button.x / sScale; in.my = e.button.y / sScale; }
        break;
      case SDL_MOUSEBUTTONUP:
        if (e.button.button == SDL_BUTTON_LEFT) { sDown = false; in.mouseChanged = true; in.mx = e.button.x / sScale; in.my = e.button.y / sScale; }
        break;
      case SDL_MOUSEMOTION:
        in.mx = e.motion.x / sScale;
        in.my = e.motion.y / sScale;
        break;
      case SDL_KEYDOWN:
        if (e.key.keysym.sym == SDLK_p) in.pwrPressed = true;
        if (e.key.keysym.sym == SDLK_s) in.shotPressed = true;
        if (e.key.keysym.sym == SDLK_ESCAPE) in.quit = true;
        break;
    }
  }
  in.mouseDown = sDown;
}

void winClose() {
  if (sTex) SDL_DestroyTexture(sTex);
  if (sRen) SDL_DestroyRenderer(sRen);
  if (sWin) SDL_DestroyWindow(sWin);
  SDL_Quit();
  sTex = nullptr; sRen = nullptr; sWin = nullptr;
}

uint32_t simTicks() { return SDL_GetTicks(); }
