/* Display-only unit regression, Apache-2.0. Not a phone test. */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "latchi_panel.h"
static unsigned checks;
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"FAIL line%d: %s\n",__LINE__,#x);abort();}} while(0)
static bool click(struct sc_latchi_panel *p,float x,float y,bool down,enum sc_latchi_action *a){
 SDL_Event e={.type=down?SDL_EVENT_MOUSE_BUTTON_DOWN:SDL_EVENT_MOUSE_BUTTON_UP};
 e.button.button=SDL_BUTTON_LEFT;e.button.x=x*p->scale;e.button.y=y*p->scale;
 return sc_latchi_panel_event(p,&e,a);
}
int main(void){
 struct sc_latchi_panel p;sc_latchi_panel_init(&p,true,false);sc_latchi_panel_layout(&p,960,540);
 CHECK(p.mode==SC_LATCHI_FIT&&!p.open&&p.initial_aspect_lock);
 float right=p.width/p.scale;enum sc_latchi_action a;
 CHECK(click(&p,right-34,30,true,&a)&&p.open);CHECK(a==SC_LATCHI_NONE);
 CHECK(click(&p,2,2,false,&a));CHECK(!p.captured_buttons);
 const float ys[]={85,123,161,200};
 const enum sc_latchi_action actions[]={SC_LATCHI_FIT,SC_LATCHI_FILL,SC_LATCHI_STRETCH,SC_LATCHI_FULLSCREEN};
 for(unsigned i=0;i<4;++i){CHECK(click(&p,right-320,62+ys[i],true,&a));CHECK(a==actions[i]);CHECK(click(&p,1,1,false,&a));}
 CHECK(click(&p,right-34,30,true,&a)&&!p.open);CHECK(click(&p,1,1,false,&a));
 /* A gesture starting on video keeps its release, even over the icon. */
 CHECK(!click(&p,10,300,true,&a));CHECK(!click(&p,right-34,30,false,&a));
 for(unsigned k=SDL_EVENT_KEY_DOWN;k<=SDL_EVENT_KEY_UP;++k){SDL_Event e={.type=k};CHECK(!sc_latchi_panel_event(&p,&e,&a));}
 SDL_Event pad={.type=SDL_EVENT_GAMEPAD_AXIS_MOTION};CHECK(!sc_latchi_panel_event(&p,&pad,&a));
 SDL_Event bad={.type=SDL_EVENT_MOUSE_BUTTON_DOWN};bad.button.x=(right-34)*p.scale;bad.button.y=30*p.scale;
 bad.button.button=0;CHECK(!sc_latchi_panel_event(&p,&bad,&a));bad.button.button=33;CHECK(!sc_latchi_panel_event(&p,&bad,&a));
 CHECK(click(&p,right-34,30,true,&a));SDL_Event lost={.type=SDL_EVENT_WINDOW_FOCUS_LOST};
 CHECK(!sc_latchi_panel_event(&p,&lost,&a));CHECK(!p.captured_buttons);
 for(int w=111;w<2200;w+=137)for(int h=99;h<1400;h+=131){
  SDL_FRect r;CHECK(sc_latchi_cover_rect(w,h,1080,2400,&r));
  CHECK(r.w+0.01f>=w&&r.h+0.01f>=h);CHECK(r.x<=.01f&&r.y<=.01f);
  CHECK(fabsf(r.w/r.h-1080.f/2400.f)<.00001f);
  CHECK(fabsf((r.x+r.w/2)-w/2.f)<.01f&&fabsf((r.y+r.h/2)-h/2.f)<.01f);
 }
 SDL_FRect r;CHECK(!sc_latchi_cover_rect(0,2,2,2,&r));CHECK(!sc_latchi_cover_rect(2,2,0,2,&r));CHECK(!sc_latchi_cover_rect(2,2,2,2,NULL));
 printf("display panel: %u checks PASS; hit testing, gesture ownership, fullscreen action, cover geometry, no key/gamepad interception\n",checks);return 0;
}
