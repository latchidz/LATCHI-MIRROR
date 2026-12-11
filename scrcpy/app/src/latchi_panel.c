/* LATCHI Mirror Original 1.1.0 — Apache-2.0.
 * Mouse gestures captured here never leak a release to the phone.
 * No keyboard, touch, controller, media queue, or phone setting interception.
 */
#include "latchi_panel.h"
#include <string.h>
#define PW 360.f
#define PH 266.f
static bool in(float x,float y,float a,float b,float w,float h) {
    return x>=a&&x<a+w&&y>=b&&y<b+h;
}
void sc_latchi_panel_init(struct sc_latchi_panel *p) {
    memset(p,0,sizeof(*p));p->scale=1;
}
void sc_latchi_panel_layout(struct sc_latchi_panel *p,int w,int h) {
    p->width=w>0?(float)w:1;p->height=h>0?(float)h:1;
    p->scale=SDL_min(1.25f,SDL_min(p->width/390.f,p->height/340.f));
    if(p->scale<.001f)p->scale=.001f;
}
bool sc_latchi_panel_event(struct sc_latchi_panel *p,const SDL_Event *e,
                          enum sc_latchi_action *a) {
    *a=SC_LATCHI_NONE;
    if(e->type==SDL_EVENT_WINDOW_FOCUS_LOST) {
        p->captured_buttons=0;return false;
    }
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
    else if(in(rx,ry,12,70,PW-24,34))*a=SC_LATCHI_FULLSCREEN;
    else if(in(rx,ry,12,112,PW-24,30)&&!p->nearest_blocked) {
        p->nearest=!p->nearest;*a=SC_LATCHI_NEAREST;
    } else if(in(rx,ry,12,150,PW-24,30)&&!p->gain_blocked) {
        p->gain=!p->gain;*a=SC_LATCHI_GAIN;
    } else if(in(rx,ry,12,190,PW-24,32)) {
        p->nearest=p->gain=false;*a=SC_LATCHI_ORIGINAL;
    }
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
        text(r,x+14,y+18,"LATCHI ORIGINAL 1.1.0 / PC");text(r,x+PW-27,y+18,"X");
        text(r,x+14,y+44,full?"PLEIN ECRAN = IMAGE ETIREE":"FENETRE = PROPORTIONS NORMALES");
        button(r,x+12,y+70,34,full?"QUITTER PLEIN ECRAN":"PLEIN ECRAN + ETIRER",full);
        button(r,x+12,y+112,30,p->nearest_blocked?"PIXELS RETRO / INDISPONIBLE":p->nearest?"PIXELS NETS (RETRO) : ON":"PIXELS NETS (RETRO) : OFF",p->nearest);
        button(r,x+12,y+150,30,p->gain_blocked?"ECLAT SDR / INDISPONIBLE":p->gain?"ECLAT SDR +6% : ON":"ECLAT SDR +6% : OFF",p->gain);
        button(r,x+12,y+190,32,"ORIGINAL / DESACTIVER LES EFFETS",!p->nearest&&!p->gain);
        text(r,x+14,y+238,"PAS DE HDR / PAS DE FRAME GENERATION");
    }
    SDL_SetRenderScale(r,sx,sy);SDL_SetRenderDrawBlendMode(r,blend);
    SDL_SetRenderDrawColor(r,red,green,blue,alpha);
}
