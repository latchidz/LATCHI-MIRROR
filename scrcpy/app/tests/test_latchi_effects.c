/* Apache-2.0. Pixel readback exists ONLY in this test, never in production. */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include "latchi_panel.h"
static unsigned checks;
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s / %s\n",__LINE__,#x,SDL_GetError());abort();}}while(0)
static Uint8 sample(SDL_Renderer *r,int x,int y) {
 SDL_Surface *s=SDL_RenderReadPixels(r,NULL);CHECK(s);SDL_Surface *rgba=SDL_ConvertSurface(s,SDL_PIXELFORMAT_RGBA32);CHECK(rgba);
 Uint8 red=*((Uint8*)rgba->pixels+y*rgba->pitch+x*4);SDL_DestroySurface(rgba);SDL_DestroySurface(s);return red;
}
static void clear(SDL_Renderer *r){CHECK(SDL_SetRenderDrawColor(r,0,0,0,255));CHECK(SDL_RenderClear(r));}
int main(void){
 CHECK(SDL_Init(SDL_INIT_VIDEO));SDL_Window *w=SDL_CreateWindow("LATCHI opt-in SDR regression",64,64,SDL_WINDOW_HIDDEN);CHECK(w);SDL_Renderer *r=SDL_CreateRenderer(w,NULL);CHECK(r);
 printf("Display regression renderer: %s (not physical owner GPU)\n",SDL_GetRendererName(r));
 SDL_Surface *source=SDL_CreateSurface(2,2,SDL_PIXELFORMAT_RGBA32);CHECK(source);CHECK(SDL_FillSurfaceRect(source,NULL,SDL_MapSurfaceRGB(source,128,128,128)));
 SDL_Texture *t=SDL_CreateTextureFromSurface(r,source);CHECK(t);SDL_DestroySurface(source);CHECK(SDL_SetTextureBlendMode(t,SDL_BLENDMODE_NONE));
 struct sc_latchi_panel p;sc_latchi_panel_init(&p);clear(r);CHECK(SDL_RenderTexture(r,t,NULL,NULL));Uint8 baseline=sample(r,20,20);CHECK(baseline>=120&&baseline<=136);
 clear(r);CHECK(sc_latchi_render_texture(&p,r,t,NULL,NULL,0,0,false));CHECK(sample(r,20,20)==baseline);CHECK(!p.gain&&!p.nearest);
 p.gain=true;clear(r);CHECK(sc_latchi_render_texture(&p,r,t,NULL,NULL,0,0,false));Uint8 gained=sample(r,20,20);
 if(p.gain_blocked)CHECK(gained==baseline&&!p.gain);else CHECK(gained>baseline&&gained<=baseline+12&&p.gain);
 float red,green,blue;SDL_BlendMode blend;CHECK(SDL_GetTextureColorModFloat(t,&red,&green,&blue));CHECK(fabsf(red-1)<.001f&&fabsf(green-1)<.001f&&fabsf(blue-1)<.001f);CHECK(SDL_GetTextureBlendMode(t,&blend)&&blend==SDL_BLENDMODE_NONE);
 p.nearest=true;p.gain=false;CHECK(SDL_SetTextureScaleMode(t,SDL_SCALEMODE_LINEAR));clear(r);CHECK(sc_latchi_render_texture(&p,r,t,NULL,NULL,90,SDL_FLIP_HORIZONTAL,true));SDL_ScaleMode mode;CHECK(SDL_GetTextureScaleMode(t,&mode)&&mode==SDL_SCALEMODE_LINEAR);
 sc_latchi_panel_init(&p);clear(r);CHECK(sc_latchi_render_texture(&p,r,t,NULL,NULL,0,0,false));CHECK(sample(r,20,20)==baseline);
 SDL_DestroyTexture(t);SDL_DestroyRenderer(r);SDL_DestroyWindow(w);
 // Explicit software backend: unsupported extra pass safely becomes original.
 SDL_Surface *out=SDL_CreateSurface(64,64,SDL_PIXELFORMAT_RGBA32);CHECK(out);r=SDL_CreateSoftwareRenderer(out);CHECK(r);source=SDL_CreateSurface(2,2,SDL_PIXELFORMAT_RGBA32);CHECK(source);CHECK(SDL_FillSurfaceRect(source,NULL,SDL_MapSurfaceRGB(source,128,128,128)));t=SDL_CreateTextureFromSurface(r,source);CHECK(t);SDL_DestroySurface(source);
 sc_latchi_panel_init(&p);p.gain=true;clear(r);CHECK(sc_latchi_render_texture(&p,r,t,NULL,NULL,0,0,false));CHECK(p.gain_blocked&&!p.gain);CHECK(sample(r,20,20)==128);
 SDL_DestroyTexture(t);SDL_DestroyRenderer(r);SDL_DestroySurface(out);SDL_Quit();
 printf("PC display effects: %u checks PASS; real SDR gain when supported, state restore, original bypass, safe software fallback; no HDR/framegen/detail recovery\n",checks);return 0;
}
