/* LATCHI Mirror 1.1.0, Apache-2.0. Deterministic safety regressions, no phone. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "mirror_safety.h"
#include "hid/hid_gamepad.h"
#include "util/binary.h"
static unsigned checks;
static uint16_t read16le(const uint8_t *p){return (uint16_t)(p[0]|((uint16_t)p[1]<<8));}
#define CHECK(x) do { ++checks; if (!(x)) { fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x); abort(); } } while (0)
static struct sc_control_msg report(uint16_t id, uint16_t axis, uint16_t buttons) {
 struct sc_control_msg msg={.type=SC_CONTROL_MSG_TYPE_UHID_INPUT,
  .uhid_input={.id=id,.size=15}};
 sc_write16le(msg.uhid_input.data,axis);
 sc_write16le(msg.uhid_input.data+12,buttons);return msg;
}
static void test_deadzone(void) {
 for(unsigned zone=0;zone<=30;zone+=2) {
  CHECK(sc_mirror_filter_axis(0,zone)==0);
  CHECK(sc_mirror_filter_axis(INT16_MIN,zone)==INT16_MIN);
  CHECK(sc_mirror_filter_axis(INT16_MAX,zone)==INT16_MAX);
  CHECK(sc_mirror_filter_axis((int16_t)(32767*zone/100),zone)==0);
  int16_t last=INT16_MIN;
  for(int value=INT16_MIN;value<=INT16_MAX;value+=37) {
   int16_t out=sc_mirror_filter_axis((int16_t)value,zone);
   CHECK(out>=last);CHECK(value<0?out<=0:out>=0);last=out;
  }
 }
 CHECK(sc_mirror_filter_axis(2000,12)==0);
 CHECK(sc_mirror_filter_axis(-2500,12)==0);
 CHECK(sc_mirror_filter_axis(20000,12)>0);
 CHECK(sc_mirror_filter_axis(-20000,12)<0);
}
static void test_hid(void) {
 struct sc_hid_gamepad h;sc_hid_gamepad_init(&h);
 struct sc_hid_open open;struct sc_hid_close close;struct sc_hid_input in;
 CHECK(sc_hid_gamepad_generate_open(&h,&open,23));CHECK(open.hid_id==3);
 CHECK(!sc_hid_gamepad_generate_open(&h,&open,23));
 struct sc_gamepad_axis_event a={.gamepad_id=23,.axis=SC_GAMEPAD_AXIS_RIGHTX,.value=24000};
 CHECK(sc_hid_gamepad_generate_input_from_axis(&h,&in,&a));CHECK(read16le(in.data+4)==56768);
 struct sc_gamepad_button_event b={.gamepad_id=23,.button=SC_GAMEPAD_BUTTON_SOUTH,.action=SC_ACTION_DOWN};
 CHECK(sc_hid_gamepad_generate_input_from_button(&h,&in,&b));CHECK(in.data[12]==1);
 CHECK(sc_hid_gamepad_generate_reset(&h,&in,23));CHECK(in.size==15&&in.hid_id==3);
 for(unsigned i=0;i<8;i+=2)CHECK(read16le(in.data+i)==32768);
 for(unsigned i=8;i<15;++i)CHECK(in.data[i]==0);
 CHECK(!sc_hid_gamepad_generate_reset(&h,&in,999));
 for(unsigned i=1;i<SC_MAX_GAMEPADS;++i)CHECK(sc_hid_gamepad_generate_open(&h,&open,23+i));
 CHECK(!sc_hid_gamepad_generate_open(&h,&open,999));
 CHECK(sc_hid_gamepad_generate_close(&h,&close,23));CHECK(close.hid_id==3);
 CHECK(sc_hid_gamepad_generate_open(&h,&open,999));CHECK(open.hid_id==3);
}
static void test_queue(void) {
 struct sc_control_msg_queue q=SC_VECDEQUE_INITIALIZER;
 struct sc_control_msg m=report(3,32768,0);
 CHECK(!sc_mirror_coalesce_gamepad(&q,&m));CHECK(sc_vecdeque_push(&q,m));
 // 100,000 alternating full-state axis reports remain <=8 pending reports.
 for(unsigned i=0;i<100000;++i) {
  m=report((uint16_t)(3+i%8),(uint16_t)i,0);
  if(!sc_mirror_coalesce_gamepad(&q,&m))CHECK(sc_vecdeque_push(&q,m));
  if(i%1000==0)CHECK(q.size<=8);
 }
 CHECK(q.size==8);
 m=report(3,32768,1);CHECK(!sc_mirror_coalesce_gamepad(&q,&m));CHECK(sc_vecdeque_push(&q,m));
 m=report(3,44000,1);CHECK(sc_mirror_coalesce_gamepad(&q,&m));CHECK(q.size==9);
 m=report(3,32768,0);CHECK(!sc_mirror_coalesce_gamepad(&q,&m));CHECK(sc_vecdeque_push(&q,m));
 CHECK(q.size==10); // button-down and button-up edges both retained
 struct sc_control_msg barrier={.type=SC_CONTROL_MSG_TYPE_UHID_DESTROY,.uhid_destroy={.id=3}};
 CHECK(sc_vecdeque_push(&q,barrier));CHECK(!sc_mirror_coalesce_gamepad(&q,&m));
 while(!sc_vecdeque_is_empty(&q))(void)sc_vecdeque_popref(&q);
 // Wrap the deque origin, then merge only the pending, not already sent, tail.
 for(unsigned i=0;i<9;++i){m=report(3,(uint16_t)i,0);CHECK(sc_vecdeque_push(&q,m));}
 for(unsigned i=0;i<8;++i)(void)sc_vecdeque_popref(&q);
 m=report(3,55000,0);CHECK(sc_mirror_coalesce_gamepad(&q,&m));CHECK(q.size==1);
 CHECK(read16le(sc_vecdeque_popref(&q)->uhid_input.data)==55000);
 m=report(1,0,0);CHECK(!sc_mirror_coalesce_gamepad(&q,&m)); // keyboard reports never merge
 sc_vecdeque_destroy(&q);
 struct sc_control_msg key={.type=SC_CONTROL_MSG_TYPE_INJECT_KEYCODE,.inject_keycode={.action=AKEY_EVENT_ACTION_UP}};
 CHECK(!sc_control_msg_is_droppable(&key));key.inject_keycode.action=AKEY_EVENT_ACTION_DOWN;
 CHECK(!sc_control_msg_is_droppable(&key));key.inject_keycode.repeat=1;CHECK(sc_control_msg_is_droppable(&key));
 CHECK(!sc_control_msg_is_droppable(&m));
 m.type=SC_CONTROL_MSG_TYPE_RESET_VIDEO;CHECK(!sc_control_msg_is_droppable(&m));
 m.type=SC_CONTROL_MSG_TYPE_INJECT_TOUCH_EVENT;m.inject_touch_event.action=AMOTION_EVENT_ACTION_UP;CHECK(!sc_control_msg_is_droppable(&m));
 m.inject_touch_event.action=AMOTION_EVENT_ACTION_MOVE;CHECK(sc_control_msg_is_droppable(&m));
}
static void test_watchdog(void) {
 struct sc_mirror_watchdog w;sc_mirror_watchdog_init(&w,true,100);
 CHECK(sc_mirror_watchdog_check(&w,20099,true,false)==SC_MIRROR_RECOVERY_NONE);
 CHECK(sc_mirror_watchdog_check(&w,20100,true,false)==SC_MIRROR_RECOVERY_RESET);
 sc_mirror_watchdog_frame(&w,21000);
 CHECK(sc_mirror_watchdog_check(&w,27000,true,false)==SC_MIRROR_RECOVERY_NONE);
 CHECK(sc_mirror_watchdog_check(&w,1000000,true,false)==SC_MIRROR_RECOVERY_NONE); // static image is valid
 CHECK(sc_mirror_watchdog_check(&w,27000,true,true)==SC_MIRROR_RECOVERY_RESET);
 sc_mirror_watchdog_request(&w,27000);
 CHECK(sc_mirror_watchdog_check(&w,34999,true,false)==SC_MIRROR_RECOVERY_NONE);
 CHECK(sc_mirror_watchdog_check(&w,35000,true,false)==SC_MIRROR_RECOVERY_RECONNECT);
 sc_mirror_watchdog_frame(&w,35001);CHECK(!w.pending);
 CHECK(sc_mirror_watchdog_check(&w,42000,true,true)==SC_MIRROR_RECOVERY_NONE);
 CHECK(sc_mirror_watchdog_check(&w,50002,true,true)==SC_MIRROR_RECOVERY_RESET);
 sc_mirror_watchdog_request(&w,50002);
 CHECK(sc_mirror_watchdog_check(&w,51000,false,true)==SC_MIRROR_RECOVERY_NONE);CHECK(!w.pending);
 sc_mirror_watchdog_init(&w,false,0);CHECK(sc_mirror_watchdog_check(&w,200000,true,true)==SC_MIRROR_RECOVERY_NONE);
 sc_mirror_watchdog_request(&w,200000);CHECK(sc_mirror_watchdog_check(&w,208000,true,false)==SC_MIRROR_RECOVERY_RECONNECT); // explicit F7 still times out
}
int main(void) {
 test_deadzone();test_hid();test_queue();test_watchdog();
 printf("mirror safety: %u checks PASS; deadzones, duplicate HID, 100000 reports, release edges, wraparound, recovery states\n",checks);
 return 0;
}
