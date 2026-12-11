/* LATCHI Original display + repaired SDL startup/idempotent UHID path.
 * Virtual PC gamepad, synthetic video, queue serialization only. No phone,
 * physical USB/controller/GameHub or end-to-end latency is tested here.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <SDL3/SDL.h>
#include "screen.h"
#include "events.h"
#include "cli.h"
#include "uhid/gamepad_uhid.h"
static unsigned checks;
#define CHECK(x) do {++checks;if(!(x)){fprintf(stderr,"FAIL line%d: %s / %s\n",__LINE__,#x,SDL_GetError());abort();}} while(0)
static uint16_t u16(const uint8_t *p){return p[0]|((uint16_t)p[1]<<8);}
static void ended(struct sc_controller *c,bool error,void *p){(void)c;(void)error;(void)p;}
static void clear(struct sc_controller *c){while(!sc_vecdeque_is_empty(&c->queue)){struct sc_control_msg m=sc_vecdeque_pop(&c->queue);sc_control_msg_destroy(&m);}}
static struct sc_control_msg *tail(struct sc_controller *c){CHECK(c->queue.size);return &c->queue.data[(c->queue.origin+c->queue.size-1)%c->queue.cap];}
static void pointer(struct sc_screen *s,float x,float y,bool down){
 SDL_Event e={.type=down?SDL_EVENT_MOUSE_BUTTON_DOWN:SDL_EVENT_MOUSE_BUTTON_UP};e.button.button=SDL_BUTTON_LEFT;e.button.x=x;e.button.y=y;sc_screen_handle_event(s,&e);
}
static void button_ui(struct sc_screen *s,int row){
 SDL_PumpEvents();int w,h;SDL_GetWindowSize(s->window,&w,&h);sc_latchi_panel_layout(&s->latchi,w,h);
 float x=w-180*s->latchi.scale,y=(62+(row==0?85:row==1?127:row==2?165:206))*s->latchi.scale;
 pointer(s,x,y,true);pointer(s,x,y,false);SDL_SyncWindow(s->window);
 SDL_Event expose={.type=SDL_EVENT_WINDOW_EXPOSED};sc_screen_handle_event(s,&expose);
}
static void open_panel(struct sc_screen *s){
 int w,h;SDL_GetWindowSize(s->window,&w,&h);sc_latchi_panel_layout(&s->latchi,w,h);
 float x=w-34*s->latchi.scale,y=30*s->latchi.scale;pointer(s,x,y,true);pointer(s,x,y,false);
}
static void axis(struct sc_screen *s,SDL_JoystickID id,unsigned a,int16_t v){
 SDL_Event e={.type=SDL_EVENT_GAMEPAD_AXIS_MOTION};e.gaxis.which=id;e.gaxis.axis=(Uint8)a;e.gaxis.value=v;sc_screen_handle_event(s,&e);
}
int main(void){
 struct scrcpy_cli_args args={.opts=scrcpy_options_default};
 char *av[]={"scrcpy","--serial=EXPLICIT-TEST-PHONE","--gamepad=uhid","--window-title=LATCHI Mirror Original 1.1.0"};
 CHECK(scrcpy_parse_args(&args,4,av));CHECK(!strcmp(args.opts.serial,"EXPLICIT-TEST-PHONE"));CHECK(args.opts.gamepad_input_mode==SC_GAMEPAD_INPUT_MODE_UHID);
 CHECK(args.opts.max_size==scrcpy_options_default.max_size);CHECK(!args.opts.max_fps&&!args.opts.video_encoder&&!args.opts.video_codec_options);
 struct scrcpy_cli_args stock={.opts=scrcpy_options_default};char *defaults[]={"scrcpy"};CHECK(scrcpy_parse_args(&stock,1,defaults));
 CHECK(args.opts.video_bit_rate==stock.opts.video_bit_rate);CHECK(args.opts.audio_buffer==stock.opts.audio_buffer);
 CHECK(args.opts.audio_output_buffer==stock.opts.audio_output_buffer&&args.opts.video_buffer==stock.opts.video_buffer);
 CHECK(args.opts.hwdec_mode==stock.opts.hwdec_mode&&!args.opts.render_driver);
 CHECK(args.opts.render_fit==stock.opts.render_fit&&args.opts.window_aspect_ratio_lock==stock.opts.window_aspect_ratio_lock);
 CHECK(args.opts.keyboard_input_mode==stock.opts.keyboard_input_mode&&args.opts.mouse_input_mode==stock.opts.mouse_input_mode);
 CHECK(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_JOYSTICK|SDL_INIT_EVENTS));CHECK(sc_main_thread_init());
 SDL_VirtualJoystickDesc desc;SDL_INIT_INTERFACE(&desc);desc.type=SDL_JOYSTICK_TYPE_GAMEPAD;desc.naxes=6;desc.nbuttons=15;
 desc.axis_mask=(1u<<6)-1;desc.button_mask=(1u<<15)-1;desc.name="LATCHI preconnected SDL startup test gamepad";
 SDL_JoystickID id=SDL_AttachVirtualJoystick(&desc);CHECK(id);
 SDL_PumpEvents();SDL_FlushEvents(SDL_EVENT_FIRST,SDL_EVENT_LAST); // await_for_server discards these
 CHECK(!(SDL_WasInit(SDL_INIT_GAMEPAD)&SDL_INIT_GAMEPAD));CHECK(SDL_Init(SDL_INIT_GAMEPAD));CHECK(SDL_IsGamepad(id));

 struct sc_controller c;static const struct sc_controller_callbacks callbacks={.on_ended=ended};CHECK(sc_controller_init(&c,SC_SOCKET_NONE,&callbacks,NULL));
 struct sc_gamepad_uhid gp;sc_gamepad_uhid_init(&gp,&c);
 struct sc_screen s;struct sc_screen_params p={.video=true,.window_title="LATCHI Original regression",
  .window_width=640,.window_height=360,.window_x=SC_WINDOW_POSITION_UNDEFINED,.window_y=SC_WINDOW_POSITION_UNDEFINED,
  .render_fit=SC_RENDER_FIT_LETTERBOX,.hwdec_mode=SC_HWDEC_MODE_DISABLED,.controller=&c,.gp=&gp.gamepad_processor};
 CHECK(sc_screen_init(&s,&p));
 AVCodecContext ctx={.pix_fmt=AV_PIX_FMT_YUV420P,.width=360,.height=720};
 struct sc_stream_session session={.video={.width=360,.height=720}};
 CHECK(s.frame_sink.ops->open(&s.frame_sink,&ctx,&session));SDL_Event e;CHECK(sc_dequeue_event(SC_EVENT_OPEN_WINDOW,&e));sc_screen_handle_event(&s,&e);
 AVFrame *f=av_frame_alloc();CHECK(f);f->format=AV_PIX_FMT_YUV420P;f->width=360;f->height=720;CHECK(av_frame_get_buffer(f,32)>=0);
 for(int plane=0;plane<3;++plane)for(int y=0;y<(plane?360:720);++y)memset(f->data[plane]+y*f->linesize[plane],plane?128:170,plane?180:360);
 CHECK(s.frame_sink.ops->push(&s.frame_sink,f)==SC_SINK_OK);CHECK(sc_dequeue_event(SC_EVENT_NEW_FRAME,&e));sc_screen_handle_event(&s,&e);CHECK(sc_texture_get(&s.tex));
 CHECK(s.rect.w<640&&s.rect.h<=360.1f);CHECK(!s.latchi.open);
 open_panel(&s);CHECK(s.latchi.open);CHECK(!c.queue.size);
 CHECK(!s.latchi.nearest&&!s.latchi.gain);
 button_ui(&s,1);CHECK(s.latchi.nearest&&!s.latchi.gain);CHECK(s.render_fit==SC_RENDER_FIT_LETTERBOX);
 button_ui(&s,2);CHECK(s.latchi.gain||s.latchi.gain_blocked);
 button_ui(&s,3);CHECK(!s.latchi.nearest&&!s.latchi.gain);CHECK(s.render_fit==SC_RENDER_FIT_LETTERBOX);
 struct sc_point center=sc_screen_convert_window_to_frame_coords(&s,320,180);CHECK(abs(center.x-180)<=1&&abs(center.y-360)<=1);
 for(unsigned repeat=0;repeat<5;++repeat) {
  button_ui(&s,0);CHECK(SDL_GetWindowFlags(s.window)&SDL_WINDOW_FULLSCREEN);
  int fw,fh;CHECK(SDL_GetWindowSize(s.window,&fw,&fh));CHECK(fabsf(s.rect.w-fw)<1&&fabsf(s.rect.h-fh)<1&&fabsf(s.rect.x)<1&&fabsf(s.rect.y)<1);
  CHECK(s.render_fit==SC_RENDER_FIT_LETTERBOX); // fullscreen is transient, not a destructive setting
  struct sc_point middle=sc_screen_convert_window_to_frame_coords(&s,fw/2,fh/2);CHECK(abs(middle.x-180)<=2&&abs(middle.y-360)<=2);
  button_ui(&s,0);CHECK(!(SDL_GetWindowFlags(s.window)&SDL_WINDOW_FULLSCREEN));
  CHECK(fabsf(s.rect.w/s.rect.h-.5f)<.001f);CHECK(!c.queue.size);
 }
 // SDL emits exactly one event for the controller connected BEFORE gamepad init.
 CHECK(SDL_PeepEvents(&e,1,SDL_GETEVENT,SDL_EVENT_GAMEPAD_ADDED,SDL_EVENT_GAMEPAD_ADDED)==1);CHECK(e.gdevice.which==id);
 CHECK(SDL_PeepEvents(&e,1,SDL_PEEKEVENT,SDL_EVENT_GAMEPAD_ADDED,SDL_EVENT_GAMEPAD_ADDED)==0);
 e=(SDL_Event){.type=SDL_EVENT_GAMEPAD_ADDED};e.gdevice.which=id;sc_screen_handle_event(&s,&e);
 struct sc_control_msg *m=tail(&c);CHECK(m->type==SC_CONTROL_MSG_TYPE_UHID_CREATE);
 CHECK(m->uhid_create.vendor_id==0x045e&&m->uhid_create.product_id==0x028e);
 CHECK(!strcmp(m->uhid_create.name,"Microsoft X-Box 360 Pad"));CHECK(m->uhid_create.report_desc_size>30);
 CHECK(c.queue.size==1);
 sc_screen_handle_event(&s,&e);sc_screen_handle_event(&s,&e);CHECK(c.queue.size==1); // duplicates do not allocate extra HID/refcount
 struct sc_hid_open duplicate;CHECK(!sc_hid_gamepad_generate_open(&gp.hid,&duplicate,id));CHECK(c.queue.size==1);
 uint16_t hid_id=m->uhid_create.id;uint8_t bytes[SC_CONTROL_MSG_MAX_SIZE];CHECK(sc_control_msg_serialize(m,bytes)>m->uhid_create.report_desc_size);clear(&c);
 const int16_t values[]={-32768,-200,0,200,32767};
 for(unsigned a=0;a<6;++a)for(unsigned v=0;v<5;++v){
  axis(&s,id,a,values[v]);m=tail(&c);CHECK(m->type==SC_CONTROL_MSG_TYPE_UHID_INPUT&&m->uhid_input.id==hid_id&&m->uhid_input.size==15);
  uint16_t expected=a<4?(uint16_t)((int32_t)values[v]+32768):(values[v]<0?0:(uint16_t)values[v]);
  CHECK(u16(m->uhid_input.data+a*2)==expected);CHECK(sc_control_msg_serialize(m,bytes)>15);clear(&c);
 }
 for(unsigned b=0;b<15;++b){
  e=(SDL_Event){.type=SDL_EVENT_GAMEPAD_BUTTON_DOWN};e.gbutton.which=id;e.gbutton.button=(Uint8)b;sc_screen_handle_event(&s,&e);
  m=tail(&c);CHECK(m->type==SC_CONTROL_MSG_TYPE_UHID_INPUT&&m->uhid_input.size==15);CHECK(m->uhid_input.data[12]||m->uhid_input.data[13]||m->uhid_input.data[14]);clear(&c);
  e.type=SDL_EVENT_GAMEPAD_BUTTON_UP;sc_screen_handle_event(&s,&e);m=tail(&c);
  CHECK(!m->uhid_input.data[12]&&!m->uhid_input.data[13]&&!m->uhid_input.data[14]);clear(&c);
 }
 /* Controller retains the upstream report format even while the display panel is open. */
 CHECK(s.latchi.open);axis(&s,id,SDL_GAMEPAD_AXIS_LEFTX,100);CHECK(u16(tail(&c)->uhid_input.data)==32868);clear(&c);
 e=(SDL_Event){.type=SDL_EVENT_GAMEPAD_REMOVED};e.gdevice.which=id;sc_screen_handle_event(&s,&e);
 m=tail(&c);CHECK(m->type==SC_CONTROL_MSG_TYPE_UHID_DESTROY&&m->uhid_create.id==hid_id);clear(&c);CHECK(SDL_DetachVirtualJoystick(id));
 av_frame_free(&f);s.frame_sink.ops->close(&s.frame_sink);sc_screen_interrupt(&s);sc_screen_join(&s);sc_screen_destroy(&s);sc_controller_destroy(&c);sc_main_thread_destroy();SDL_Quit();
 printf("original screen/gamepad: %u checks PASS; actual auto-stretch/restore/default-OFF/SDL startup/deduplication and SDL-to-UHID Xbox360 create,6axes,15buttons,release,serialization; NOT phone/GameHub/USB latency testing\n",checks);return 0;
}
