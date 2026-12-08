/* LATCHI Mirror, Apache-2.0. Synthetic frames through the ACTUAL screen path.
 * No ADB, real phone, transport or hardware video decoder is used here.
 */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <SDL3/SDL.h>
#include "screen.h"
#include "events.h"
static int checks;
#define CHECK(x) do { if(!(x)){fprintf(stderr,"FAILED line %d: %s / %s\n",__LINE__,#x,SDL_GetError());abort();}++checks;} while(0)
static void press(struct sc_screen *s,SDL_Keycode key) {
 SDL_Event e={.type=SDL_EVENT_KEY_DOWN};e.key.key=key;
 sc_screen_handle_event(s,&e);SDL_PumpEvents();
}
int main(void) {
 CHECK(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_EVENTS));CHECK(sc_main_thread_init());
 struct sc_screen s;
 struct sc_screen_params p={.video=true,.window_title="LATCHI screen pipeline test",
  .window_width=640,.window_height=360,
  .window_x=SC_WINDOW_POSITION_UNDEFINED,.window_y=SC_WINDOW_POSITION_UNDEFINED,
  .render_fit=SC_RENDER_FIT_LETTERBOX,.hwdec_mode=SC_HWDEC_MODE_DISABLED,
  .orientation=SC_ORIENTATION_0};
 CHECK(sc_screen_init(&s,&p));
 /* Never save diagnostic preferences over the owner's real settings. */
 SDL_free(s.mirror.settings_file);s.mirror.settings_file=NULL;
 s.mirror.brightness=0;s.mirror.rgb[0]=s.mirror.rgb[1]=s.mirror.rgb[2]=100;
 AVCodecContext ctx={.pix_fmt=AV_PIX_FMT_YUV420P,.width=360,.height=720};
 struct sc_stream_session session={.video={.width=360,.height=720}};
 CHECK(s.frame_sink.ops->open(&s.frame_sink,&ctx,&session));
 SDL_Event e;CHECK(sc_dequeue_event(SC_EVENT_OPEN_WINDOW,&e));sc_screen_handle_event(&s,&e);
 CHECK(s.window_shown&&s.frame_size.width==360&&s.frame_size.height==720);
 AVFrame *f=av_frame_alloc();CHECK(f);f->format=AV_PIX_FMT_YUV420P;f->width=360;f->height=720;
 CHECK(av_frame_get_buffer(f,32)>=0);
 for(int plane=0;plane<3;++plane)for(int y=0;y<(plane?360:720);++y)
  SDL_memset(f->data[plane]+y*f->linesize[plane],plane?128:170,plane?180:360);
 CHECK(s.frame_sink.ops->push(&s.frame_sink,f)==SC_SINK_OK);
 CHECK(sc_dequeue_event(SC_EVENT_NEW_FRAME,&e));sc_screen_handle_event(&s,&e);
 CHECK(sc_texture_get(&s.tex));CHECK(s.rect.w<640&&s.rect.h<=360.1f);
 press(&s,SDLK_F8);CHECK(s.mirror.panel);
 press(&s,SDLK_F9);CHECK(s.render_fit==SC_RENDER_FIT_COVER);
 CHECK(s.rect.w>=639.9f&&s.rect.h>360&&s.rect.y<0);
 struct sc_point center=sc_screen_convert_window_to_frame_coords(&s,320,180);
 CHECK(abs(center.x-180)<=1&&abs(center.y-360)<=1);
 press(&s,SDLK_F9);CHECK(s.render_fit==SC_RENDER_FIT_STRETCHED);
 CHECK(fabsf(s.rect.w-640)<.1f&&fabsf(s.rect.h-360)<.1f);
 press(&s,SDLK_F9);CHECK(s.render_fit==SC_RENDER_FIT_LETTERBOX);
 s.mirror.rgb[2]=50;press(&s,SDLK_F8);
 float red,green,blue;CHECK(SDL_GetTextureColorModFloat(sc_texture_get(&s.tex),&red,&green,&blue));
 CHECK(fabsf(blue-.5f)<.001f&&fabsf(red-1)<.001f);
 press(&s,SDLK_F10);CHECK(!s.mirror.visible&&!s.mirror.panel);
 press(&s,SDLK_F11);CHECK(SDL_GetWindowFlags(s.window)&SDL_WINDOW_FULLSCREEN);
 press(&s,SDLK_ESCAPE);CHECK(!(SDL_GetWindowFlags(s.window)&SDL_WINDOW_FULLSCREEN));
 /* Pixel-density/layout updates must not change the phone mapping. */
 CHECK(SDL_SetWindowSize(s.window,800,450));SDL_SyncWindow(s.window);
 e.type=SDL_EVENT_WINDOW_EXPOSED;sc_screen_handle_event(&s,&e);
 CHECK(s.rect.w>0&&s.rect.h>0);
 press(&s,SDLK_F8);CHECK(s.mirror.panel&&s.mirror.visible);
 e.type=SDL_EVENT_MOUSE_BUTTON_DOWN;e.button.button=SDL_BUTTON_LEFT;
 e.button.x=(s.mirror.ww/s.mirror.ui_scale-372+290)*s.mirror.ui_scale;
 e.button.y=(60+428)*s.mirror.ui_scale;sc_screen_handle_event(&s,&e);
 CHECK(sc_dequeue_event(SDL_EVENT_QUIT,&e));
 av_frame_free(&f);s.frame_sink.ops->close(&s.frame_sink);
 sc_screen_interrupt(&s);sc_screen_join(&s);sc_screen_destroy(&s);
 sc_main_thread_destroy();SDL_Quit();
 printf("actual screen pipeline: %d checks PASS; YUV upload, crop mapping, live colors, clean fullscreen, UI quit\n",checks);
 return 0;
}
