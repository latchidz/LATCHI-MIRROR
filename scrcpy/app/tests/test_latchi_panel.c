/* Apache-2.0. Pointer ownership and independent default-OFF PC controls. */
#include <stdio.h>
#include <stdlib.h>
#include "latchi_panel.h"
static unsigned checks;
#define CHECK(x) do{++checks;if(!(x)){fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);abort();}}while(0)
static bool click(struct sc_latchi_panel *p,float x,float y,bool down,enum sc_latchi_action *a){
 SDL_Event e={.type=down?SDL_EVENT_MOUSE_BUTTON_DOWN:SDL_EVENT_MOUSE_BUTTON_UP};e.button.button=SDL_BUTTON_LEFT;e.button.x=x*p->scale;e.button.y=y*p->scale;return sc_latchi_panel_event(p,&e,a);
}
int main(void){
 struct sc_latchi_panel p;enum sc_latchi_action a;
 for(int w=111;w<2200;w+=137)for(int h=99;h<1400;h+=131){
  sc_latchi_panel_init(&p);sc_latchi_panel_layout(&p,w,h);CHECK(!p.open&&!p.nearest&&!p.gain&&!p.nearest_blocked&&!p.gain_blocked);
  float right=p.width/p.scale;
  CHECK(click(&p,right-34,30,true,&a)&&p.open&&a==SC_LATCHI_NONE);CHECK(click(&p,0,0,false,&a));
  const float ys[]={85,127,165,206};const enum sc_latchi_action actions[]={SC_LATCHI_FULLSCREEN,SC_LATCHI_NEAREST,SC_LATCHI_GAIN,SC_LATCHI_ORIGINAL};
  for(unsigned i=0;i<4;++i){CHECK(click(&p,right-190,62+ys[i],true,&a)&&a==actions[i]);CHECK(click(&p,0,0,false,&a));if(i==1)CHECK(p.nearest&&!p.gain);if(i==2)CHECK(p.nearest&&p.gain);}
  CHECK(!p.nearest&&!p.gain);
  p.nearest_blocked=p.gain_blocked=true;
  for(unsigned i=1;i<3;++i){CHECK(click(&p,right-190,62+ys[i],true,&a)&&a==SC_LATCHI_NONE);CHECK(click(&p,0,0,false,&a));}
  CHECK(!p.nearest&&!p.gain);
  CHECK(click(&p,right-34,30,true,&a)&&!p.open);CHECK(click(&p,0,0,false,&a));
  CHECK(!click(&p,10,300,true,&a));CHECK(!click(&p,right-34,30,false,&a));
 }
 for(unsigned type=SDL_EVENT_KEY_DOWN;type<=SDL_EVENT_TEXT_INPUT;++type){SDL_Event e={.type=type};CHECK(!sc_latchi_panel_event(&p,&e,&a));}
 for(unsigned type=SDL_EVENT_GAMEPAD_AXIS_MOTION;type<=SDL_EVENT_GAMEPAD_REMOVED;++type){SDL_Event e={.type=type};CHECK(!sc_latchi_panel_event(&p,&e,&a));}
 SDL_Event touch={.type=SDL_EVENT_FINGER_DOWN};CHECK(!sc_latchi_panel_event(&p,&touch,&a));
 SDL_Event bad={.type=SDL_EVENT_MOUSE_BUTTON_DOWN};bad.button.x=p.width-34*p.scale;bad.button.y=30*p.scale;bad.button.button=0;CHECK(!sc_latchi_panel_event(&p,&bad,&a));bad.button.button=33;CHECK(!sc_latchi_panel_event(&p,&bad,&a));
 float right=p.width/p.scale;CHECK(click(&p,right-34,30,true,&a));SDL_Event lost={.type=SDL_EVENT_WINDOW_FOCUS_LOST};CHECK(!sc_latchi_panel_event(&p,&lost,&a));CHECK(!p.captured_buttons);
 printf("display panel: %u checks PASS; default OFF, independent toggles, original bypass, no fit/fill menu, pointer ownership, no key/gamepad/touch interception\n",checks);return 0;
}
