/* Cheap, opt-in SDR display operations only. Apache-2.0. */
#include "latchi_panel.h"
#include <string.h>
#include "util/log.h"
static bool draw(SDL_Renderer *r,SDL_Texture *t,const SDL_FRect *src,
                 const SDL_FRect *dst,double angle,SDL_FlipMode flip,bool rotated) {
    return rotated?SDL_RenderTextureRotated(r,t,src,dst,angle,NULL,flip)
                  :SDL_RenderTexture(r,t,src,dst);
}
bool sc_latchi_render_texture(struct sc_latchi_panel *p,SDL_Renderer *r,
                             SDL_Texture *t,const SDL_FRect *src,
                             const SDL_FRect *dst,double angle,
                             SDL_FlipMode flip,bool rotated) {
    if(!p->nearest&&!p->gain)return draw(r,t,src,dst,angle,flip,rotated);
    SDL_ScaleMode scale=SDL_SCALEMODE_LINEAR;
    bool changed_scale=false;
    if(p->nearest) {
        changed_scale=SDL_GetTextureScaleMode(t,&scale)
                   &&SDL_SetTextureScaleMode(t,SDL_SCALEMODE_NEAREST);
        if(!changed_scale) {
            p->nearest=false;p->nearest_blocked=true;
            LOGW("PC nearest scaling unavailable; original display retained");
        }
    }
    bool ok=draw(r,t,src,dst,angle,flip,rotated);
    if(p->gain&&ok) {
        const char *name=SDL_GetRendererName(r);
        float red=1,green=1,blue=1;
        SDL_BlendMode blend=SDL_BLENDMODE_NONE;
        bool state=SDL_GetTextureColorModFloat(t,&red,&green,&blue)
                &&SDL_GetTextureBlendMode(t,&blend);
        bool capable=name&&strcmp(name,"software")&&state;
        bool applied=false;
        if(capable) {
            applied=SDL_SetTextureColorModFloat(t,red*.06f,green*.06f,blue*.06f)
                  &&SDL_SetTextureBlendMode(t,SDL_BLENDMODE_ADD);
            if(applied)applied=draw(r,t,src,dst,angle,flip,rotated);
        }
        if(state) {
            SDL_SetTextureColorModFloat(t,red,green,blue);
            SDL_SetTextureBlendMode(t,blend);
        }
        if(!applied) {
            p->gain=false;p->gain_blocked=true;
            LOGW("Optional SDR gain unavailable; original draw retained (no extra framebuffer)");
        }
    }
    if(changed_scale)SDL_SetTextureScaleMode(t,scale);
    return ok;
}
