/* LATCHI Mirror 1.1.0, Apache-2.0.
 * ACTUAL SDL3 -> input_manager -> UHID/SDK -> controller queue, virtual devices.
 * No physical gamepad, phone, Windows hardware or Android control permission is tested.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL3/SDL.h>
#include "screen.h"
#include "cli.h"
#include "events.h"
#include "keyboard_sdk.h"
#include "mouse_sdk.h"
#include "uhid/gamepad_uhid.h"
static unsigned checks;
#define CHECK(x) do { ++checks; if (!(x)) { fprintf(stderr,"FAIL %d: %s / %s\n",__LINE__,#x,SDL_GetError()); abort(); } } while (0)
static uint16_t read16le(const uint8_t *p){return (uint16_t)(p[0]|((uint16_t)p[1]<<8));}
static void ended(struct sc_controller *c,bool error,void *data){(void)c;(void)error;(void)data;}
static void clear(struct sc_controller *c){
 while(!sc_vecdeque_is_empty(&c->queue)){struct sc_control_msg m=sc_vecdeque_pop(&c->queue);sc_control_msg_destroy(&m);}
}
static struct sc_control_msg *tail(struct sc_controller *c){
 CHECK(c->queue.size>0);return &c->queue.data[(c->queue.origin+c->queue.size-1)%c->queue.cap];
}
static void neutral(const struct sc_control_msg *m){
 CHECK(m->type==SC_CONTROL_MSG_TYPE_UHID_INPUT);CHECK(m->uhid_input.size==15);
 for(unsigned i=0;i<8;i+=2)CHECK(read16le(m->uhid_input.data+i)==32768);
 for(unsigned i=8;i<15;++i)CHECK(m->uhid_input.data[i]==0);
}
static void axis(struct sc_screen *s,SDL_JoystickID id,int axis,int16_t value){
 SDL_Event e={.type=SDL_EVENT_GAMEPAD_AXIS_MOTION};e.gaxis.which=id;e.gaxis.axis=(Uint8)axis;e.gaxis.value=value;sc_screen_handle_event(s,&e);
}
static void button(struct sc_screen *s,SDL_JoystickID id,bool down){
 SDL_Event e={.type=down?SDL_EVENT_GAMEPAD_BUTTON_DOWN:SDL_EVENT_GAMEPAD_BUTTON_UP};e.gbutton.which=id;e.gbutton.button=SDL_GAMEPAD_BUTTON_SOUTH;sc_screen_handle_event(s,&e);
}
static void window_event(struct sc_screen *s,Uint32 type){SDL_Event e={.type=type};sc_screen_handle_event(s,&e);}
static void key(struct sc_screen *s,SDL_Keycode k,SDL_Scancode scan,bool down){
 SDL_Event e={.type=down?SDL_EVENT_KEY_DOWN:SDL_EVENT_KEY_UP};e.key.key=k;e.key.scancode=scan;sc_screen_handle_event(s,&e);
}
static SDL_JoystickID attach(void){
 SDL_VirtualJoystickDesc d;SDL_INIT_INTERFACE(&d);d.type=SDL_JOYSTICK_TYPE_GAMEPAD;
 d.naxes=6;d.nbuttons=15;d.axis_mask=(1u<<6)-1;d.button_mask=(1u<<15)-1;d.name="LATCHI virtual regression gamepad";
 SDL_JoystickID id=SDL_AttachVirtualJoystick(&d);CHECK(id);CHECK(SDL_IsGamepad(id));return id;
}
static void device(struct sc_screen *s,SDL_JoystickID id,bool add){SDL_Event e={.type=add?SDL_EVENT_GAMEPAD_ADDED:SDL_EVENT_GAMEPAD_REMOVED};e.gdevice.which=id;sc_screen_handle_event(s,&e);}
static void launcher_cli_matrix(void){
 for(int input=0;input<3;++input)for(int renderer=0;renderer<4;++renderer){
  struct scrcpy_cli_args args={.opts=scrcpy_options_default};
  char *av[40]={"scrcpy","--video-codec=h264","--max-size=960","--max-fps=60",
   "--video-bit-rate=4M","--video-buffer=0","--video-codec-options=i-frame-interval=1",
   "--no-mipmaps","--no-window-aspect-ratio-lock","--no-terminal-title",
   "--window-title=LATCHI Mirror","--render-fit=letterbox","--fullscreen","--audio-buffer=40",
   "--no-clipboard-autosync","--select-usb"};
  int n=16;
  av[n++]=input==0?"--gamepad=uhid":input==1?"--no-control":"--gamepad=disabled";
  av[n++]=renderer==1?"--render-driver=opengl":renderer==2?"--render-driver=software":"--render-driver=direct3d11";
  av[n++]=renderer==0?"--hwdec=auto":"--hwdec=disabled";
  if(input!=1){av[n++]="--stay-awake";av[n++]="--keep-active";av[n++]="--no-mouse-hover";}
  CHECK(scrcpy_parse_args(&args,n,av));CHECK(args.opts.control==(input!=1));
  CHECK(args.opts.video_buffer==0);CHECK(!args.opts.turn_screen_off);
 }
}
int main(void){
 launcher_cli_matrix();
 CHECK(SDL_Init(SDL_INIT_VIDEO|SDL_INIT_GAMEPAD|SDL_INIT_EVENTS));CHECK(sc_main_thread_init());
 SDL_JoystickID id=attach();
 // The real server-connection wait consumes default events before im exists.
 SDL_FlushEvent(SDL_EVENT_GAMEPAD_ADDED);
 struct sc_controller c;static const struct sc_controller_callbacks callbacks={.on_ended=ended};
 CHECK(sc_controller_init(&c,SC_SOCKET_NONE,&callbacks,NULL));
 struct sc_gamepad_uhid gp;sc_gamepad_uhid_init(&gp,&c);
 struct sc_keyboard_sdk kb;sc_keyboard_sdk_init(&kb,&c,SC_KEY_INJECT_MODE_MIXED,true);
 struct sc_mouse_sdk mouse;sc_mouse_sdk_init(&mouse,&c,false);
 struct sc_screen s;
 struct sc_screen_params p={.video=true,.window_title="LATCHI input regression",
  .window_width=640,.window_height=360,.window_x=SC_WINDOW_POSITION_UNDEFINED,.window_y=SC_WINDOW_POSITION_UNDEFINED,
  .render_fit=SC_RENDER_FIT_LETTERBOX,.hwdec_mode=SC_HWDEC_MODE_DISABLED,
  .controller=&c,.gp=&gp.gamepad_processor,.kp=&kb.key_processor,.mp=&mouse.mouse_processor};
 CHECK(sc_screen_init(&s,&p));SDL_free(s.mirror.settings_file);s.mirror.settings_file=NULL;s.im.deadzone=12;
 AVCodecContext ctx={.pix_fmt=AV_PIX_FMT_YUV420P,.width=320,.height=180};
 struct sc_stream_session session={.video={.width=320,.height=180}};
 CHECK(s.frame_sink.ops->open(&s.frame_sink,&ctx,&session));SDL_Event e;CHECK(sc_dequeue_event(SC_EVENT_OPEN_WINDOW,&e));sc_screen_handle_event(&s,&e);
 AVFrame *frame=av_frame_alloc();CHECK(frame);frame->format=AV_PIX_FMT_YUV420P;frame->width=320;frame->height=180;CHECK(av_frame_get_buffer(frame,32)>=0);
 for(unsigned plane=0;plane<3;++plane)for(int y=0;y<(plane?90:180);++y)memset(frame->data[plane]+y*frame->linesize[plane],128,plane?160:320);
 CHECK(s.frame_sink.ops->push(&s.frame_sink,frame)==SC_SINK_OK);CHECK(sc_dequeue_event(SC_EVENT_NEW_FRAME,&e));sc_screen_handle_event(&s,&e);
 sc_input_manager_sync_gamepads(&s.im);CHECK(c.queue.size==2);
 sc_input_manager_sync_gamepads(&s.im);device(&s,id,true);device(&s,id,true);CHECK(c.queue.size==2);neutral(tail(&c));CHECK(SDL_GetGamepadFromID(id));clear(&c);
 for(int i=-2000;i<2000;i+=31)axis(&s,id,SDL_GAMEPAD_AXIS_RIGHTX,(int16_t)i);
 CHECK(c.queue.size==0);axis(&s,id,SDL_GAMEPAD_AXIS_RIGHTX,24000);CHECK(c.queue.size==1);CHECK(read16le(tail(&c)->uhid_input.data+4)>32768);
 for(int i=0;i<5000;++i)axis(&s,id,SDL_GAMEPAD_AXIS_RIGHTX,(int16_t)(15000+i%10000));
 CHECK(c.queue.size==1);button(&s,id,true);CHECK(c.queue.size==2);axis(&s,id,SDL_GAMEPAD_AXIS_RIGHTX,0);CHECK(c.queue.size==2);button(&s,id,false);CHECK(c.queue.size==3);neutral(tail(&c));clear(&c);
 // Fill beyond the original soft limit: release reports and key-ups must survive.
 struct sc_control_msg filler={.type=SC_CONTROL_MSG_TYPE_INJECT_KEYCODE,.inject_keycode={.action=AKEY_EVENT_ACTION_DOWN,.keycode=AKEYCODE_DPAD_UP}};
 for(unsigned i=0;i<80;++i)CHECK(sc_controller_push_msg(&c,&filler));
 axis(&s,id,SDL_GAMEPAD_AXIS_RIGHTX,25000);button(&s,id,true);window_event(&s,SDL_EVENT_WINDOW_FOCUS_LOST);
 CHECK(!s.im.focused);CHECK(c.queue.size>80);neutral(tail(&c));size_t size=c.queue.size;
 axis(&s,id,SDL_GAMEPAD_AXIS_RIGHTX,27000);button(&s,id,true);CHECK(c.queue.size==size);
 window_event(&s,SDL_EVENT_WINDOW_FOCUS_GAINED);axis(&s,id,SDL_GAMEPAD_AXIS_RIGHTX,27000);CHECK(c.queue.size==size);
 axis(&s,id,SDL_GAMEPAD_AXIS_RIGHTX,0);button(&s,id,false);axis(&s,id,SDL_GAMEPAD_AXIS_RIGHTX,27000);CHECK(c.queue.size==size+1);
 clear(&c);
 key(&s,SDLK_F6,SDL_SCANCODE_F6,true);neutral(tail(&c));size=c.queue.size;key(&s,SDLK_F6,SDL_SCANCODE_F6,false);CHECK(c.queue.size==size);
 axis(&s,id,SDL_GAMEPAD_AXIS_RIGHTX,0);axis(&s,id,SDL_GAMEPAD_AXIS_RIGHTX,22000);sc_screen_set_paused(&s,true);CHECK(s.im.suspended);neutral(tail(&c));
 size=c.queue.size;axis(&s,id,SDL_GAMEPAD_AXIS_LEFTX,26000);CHECK(c.queue.size==size);sc_screen_set_paused(&s,false);CHECK(!s.im.suspended);
 axis(&s,id,SDL_GAMEPAD_AXIS_RIGHTX,0);clear(&c);
 // An ordinary forwarded key is released on Alt-Tab (not only joystick state).
 key(&s,SDLK_W,SDL_SCANCODE_W,true);CHECK(s.im.key_held[SDL_SCANCODE_W]);
 window_event(&s,SDL_EVENT_WINDOW_FOCUS_LOST);CHECK(!s.im.key_held[SDL_SCANCODE_W]);
 CHECK(tail(&c)->type==SC_CONTROL_MSG_TYPE_INJECT_KEYCODE);CHECK(tail(&c)->inject_keycode.action==AKEY_EVENT_ACTION_UP);
 window_event(&s,SDL_EVENT_WINDOW_FOCUS_GAINED);clear(&c);
 // A forwarded mouse drag is released before focus is given away.
 e=(SDL_Event){.type=SDL_EVENT_MOUSE_BUTTON_DOWN};e.button.button=SDL_BUTTON_LEFT;e.button.x=100;e.button.y=120;
 sc_screen_handle_event(&s,&e);CHECK(s.im.mouse_buttons_state==SC_MOUSE_BUTTON_LEFT);
 window_event(&s,SDL_EVENT_WINDOW_FOCUS_LOST);CHECK(!s.im.mouse_buttons_state);CHECK(tail(&c)->type==SC_CONTROL_MSG_TYPE_INJECT_TOUCH_EVENT);CHECK(tail(&c)->inject_touch_event.action==AMOTION_EVENT_ACTION_UP);
 window_event(&s,SDL_EVENT_WINDOW_FOCUS_GAINED);clear(&c);
 // Real screen F7 path uses the existing unchanged server RESET_VIDEO protocol.
 key(&s,SDLK_F7,SDL_SCANCODE_F7,true);CHECK(s.watchdog.pending);CHECK(tail(&c)->type==SC_CONTROL_MSG_TYPE_RESET_VIDEO);
 size=c.queue.size;key(&s,SDLK_F7,SDL_SCANCODE_F7,true);CHECK(c.queue.size==size);
 CHECK(sc_screen_poll_recovery(&s,s.watchdog.requested_at+8000));clear(&c);
 sc_mirror_watchdog_init(&s.watchdog,false,SDL_GetTicks());
 // Settings suspend input and send one neutral; closing does not reapply held axes.
 key(&s,SDLK_F8,SDL_SCANCODE_F8,true);CHECK(s.mirror.panel&&s.im.suspended);neutral(tail(&c));
 size=c.queue.size;axis(&s,id,SDL_GAMEPAD_AXIS_RIGHTX,29000);CHECK(c.queue.size==size);
 key(&s,SDLK_F8,SDL_SCANCODE_F8,true);CHECK(!s.mirror.panel&&!s.im.suspended);clear(&c);
 device(&s,id,false);CHECK(c.queue.size==2);CHECK(tail(&c)->type==SC_CONTROL_MSG_TYPE_UHID_DESTROY);CHECK(!SDL_GetGamepadFromID(id));
 CHECK(SDL_DetachVirtualJoystick(id));clear(&c);
 for(unsigned i=0;i<24;++i){id=attach();device(&s,id,true);device(&s,id,true);CHECK(c.queue.size==2);device(&s,id,false);CHECK(!SDL_GetGamepadFromID(id));CHECK(SDL_DetachVirtualJoystick(id));clear(&c);}
 CHECK(sc_controller_flush(&c,SC_TICK_FROM_MS(20)));
 CHECK(sc_controller_push_msg(&c,&filler));Uint64 before=SDL_GetTicks();CHECK(!sc_controller_flush(&c,SC_TICK_FROM_MS(20)));CHECK(SDL_GetTicks()-before<500);clear(&c);
 sc_controller_stop(&c);CHECK(!sc_controller_push_msg(&c,&filler));
 av_frame_free(&frame);s.frame_sink.ops->close(&s.frame_sink);sc_screen_interrupt(&s);sc_screen_join(&s);sc_screen_destroy(&s);sc_controller_destroy(&c);
 sc_main_thread_destroy();SDL_Quit();
 printf("actual input pipeline: %u checks PASS; duplicate/hotplug, drift, 5000 axis events, full-queue neutral, focus/pause/F6/F7, key/mouse releases\n",checks);
 return 0;
}
