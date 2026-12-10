/* LATCHI Mirror Original Edition1.0.0 — display-only additions, Apache-2.0.
 * No decoder/codec/audio/controller processing, pixel readback, telemetry or timer.
 * Mouse gestures starting on the overlay never leak a release to the phone;
 * gestures starting on the phone keep their matching motion/release there.
 */
#include "latchi_panel.h"
#include <string.h>

#define PW 320.f
#define PH 236.f
static bool in(float x,float y,float a,float b,float w,float h) {
    return x>=a&&x<a+w&&y>=b&&y<b+h;
}
void sc_latchi_panel_init(struct sc_latchi_panel *p,bool lock,bool stretched) {
    memset(p,0,sizeof(*p));p->scale=1;
    p->mode=stretched?SC_LATCHI_STRETCH:SC_LATCHI_FIT;
    p->initial_aspect_lock=lock;
}
void sc_latchi_panel_layout(struct sc_latchi_panel *p,int w,int h) {
    p->width=w>0?(float)w:1;p->height=h>0?(float)h:1;
    p->scale=SDL_min(1.25f,SDL_min(p->width/350.f,p->height/315.f));
    if(p->scale<.05f)p->scale=.05f;
}
bool sc_latchi_cover_rect(int w,int h,int sw,int sh,SDL_FRect *r) {
    if(w<=0||h<=0||sw<=0||sh<=0||!r)return false;
    float factor=SDL_max((float)w/sw,(float)h/sh);
    r->w=sw*factor;r->h=sh*factor;
    r->x=(w-r->w)/2.f;r->y=(h-r->h)/2.f;
    return true;
}
bool sc_latchi_panel_event(struct sc_latchi_panel *p,const SDL_Event *e,
                            enum sc_latchi_action *a) {
    *a=SC_LATCHI_NONE;
    if(e->type==SDL_EVENT_WINDOW_FOCUS_LOST) {
        p->captured_buttons=0;return false;
    }
    /* Keyboard/gamepad/touch events keep exactly the original scrcpy route. */
    if(e->type!=SDL_EVENT_MOUSE_BUTTON_DOWN&&e->type!=SDL_EVENT_MOUSE_BUTTON_UP
            &&e->type!=SDL_EVENT_MOUSE_MOTION&&e->type!=SDL_EVENT_MOUSE_WHEEL)
        return false;
    float x,y;
    if(e->type==SDL_EVENT_MOUSE_MOTION){x=e->motion.x;y=e->motion.y;}
    else if(e->type==SDL_EVENT_MOUSE_WHEEL)SDL_GetMouseState(&x,&y);
    else {x=e->button.x;y=e->button.y;}
    x/=p->scale;y/=p->scale;
    float right=p->width/p->scale;
    bool icon=in(x,y,right-56,12,44,38);
    bool panel=p->open&&in(x,y,right-PW-12,62,PW,PH);
    if(e->type==SDL_EVENT_MOUSE_MOTION) {
        if(e->motion.state&&!p->captured_buttons)return false;
        return icon||panel||p->captured_buttons;
    }
    if(e->type==SDL_EVENT_MOUSE_WHEEL)return icon||panel;
    if(e->button.button<1||e->button.button>32)return false;
    uint32_t mask=SDL_BUTTON_MASK(e->button.button);
    if(e->type==SDL_EVENT_MOUSE_BUTTON_UP) {
        if(p->captured_buttons&mask){p->captured_buttons&=~mask;return true;}
        return false;
    }
    if(!icon&&!panel)return false;
    p->captured_buttons|=mask;
    if(e->button.button!=SDL_BUTTON_LEFT)return true;
    if(icon){p->open=!p->open;return true;}
    float rx=x-(right-PW-12),ry=y-62;
    if(in(rx,ry,PW-38,8,30,30))p->open=false;
    else if(in(rx,ry,12,70,PW-24,30))*a=SC_LATCHI_FIT;
    else if(in(rx,ry,12,108,PW-24,30))*a=SC_LATCHI_FILL;
    else if(in(rx,ry,12,146,PW-24,30))*a=SC_LATCHI_STRETCH;
    else if(in(rx,ry,12,184,PW-24,34))*a=SC_LATCHI_FULLSCREEN;
    if(*a==SC_LATCHI_FIT||*a==SC_LATCHI_FILL||*a==SC_LATCHI_STRETCH)p->mode=*a;
    return true;
}
static void box(SDL_Renderer *r,float x,float y,float w,float h,
                Uint8 red,Uint8 green,Uint8 blue,Uint8 alpha) {
    SDL_FRect rect={x,y,w,h};SDL_SetRenderDrawColor(r,red,green,blue,alpha);
    SDL_RenderFillRect(r,&rect);
}
static void text(SDL_Renderer *r,float x,float y,const char *s) {
    SDL_SetRenderDrawColor(r,233,243,249,255);SDL_RenderDebugText(r,x,y,s);
}
static void button(SDL_Renderer *r,float x,float y,float h,const char *s,bool on) {
    box(r,x,y,PW-24,h,on?18:36,on?112:48,on?109:64,255);
    text(r,x+12,y+(h-8)/2.f,s);
}
void sc_latchi_panel_draw(const struct sc_latchi_panel *p,SDL_Renderer *r,bool full) {
    float sx,sy;SDL_GetRenderScale(r,&sx,&sy);
    SDL_BlendMode blend;SDL_GetRenderDrawBlendMode(r,&blend);
    Uint8 red,green,blue,alpha;SDL_GetRenderDrawColor(r,&red,&green,&blue,&alpha);
    int w,h;if(!SDL_GetCurrentRenderOutputSize(r,&w,&h))return;
    SDL_SetRenderScale(r,w/p->width*p->scale,h/p->height*p->scale);
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
    float right=p->width/p->scale,ix=right-56;
    box(r,ix,12,44,38,17,26,39,237);box(r,ix,12,3,38,72,225,195,255);
    for(int i=0;i<3;++i){box(r,ix+10,22+i*8,25,2,228,243,249,255);box(r,ix+14+(i%2)*10,19+i*8,4,7,72,225,195,255);}
    if(p->open) {
        float x=right-PW-12,y=62;
        box(r,x+3,y+4,PW,PH,0,0,0,120);box(r,x,y,PW,PH,17,26,39,250);
        box(r,x,y,PW,3,72,225,195,255);
        text(r,x+14,y+18,"LATCHI MIRROR / AFFICHAGE");text(r,x+PW-27,y+18,"X");
        text(r,x+14,y+44,"ORIGINAL 1.0.0 / USB + UHID");
        button(r,x+12,y+70,30,"FIT - IMAGE ENTIERE",p->mode==SC_LATCHI_FIT);
        button(r,x+12,y+108,30,"FILL - BORDS COUPES",p->mode==SC_LATCHI_FILL);
        button(r,x+12,y+146,30,"ETIRER - IMAGE DEFORMEE",p->mode==SC_LATCHI_STRETCH);
        button(r,x+12,y+184,34,full?"QUITTER PLEIN ECRAN":"PLEIN ECRAN",full);
    }
    SDL_SetRenderScale(r,sx,sy);SDL_SetRenderDrawBlendMode(r,blend);
    SDL_SetRenderDrawColor(r,red,green,blue,alpha);
}
