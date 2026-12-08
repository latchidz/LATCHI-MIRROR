/* LATCHI Mirror modifications, Apache-2.0. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <libavutil/buffer.h>
#include "decoder.h"
#include "mirror_latency.h"
static int freed, checks;
#define CHECK(x) do { assert(x); ++checks; } while(0)
static void release(void *opaque,uint8_t *data) { (void)opaque;free(data);++freed; }
static void push(struct sc_decoder_queue *q) {
 AVPacket *p=av_packet_alloc();assert(p);
 p->buf=av_buffer_create(malloc(4),4,release,NULL,0);assert(p->buf);
 p->data=p->buf->data;p->size=4;
 struct sc_decoder_packet item={.type=SC_DECODER_PACKET_TYPE_AV_PACKET,.mirror_reset=false,.packet=p};
 bool ok=sc_vecdeque_push(q,item);assert(ok);
}
static void clear(struct sc_decoder_queue *q) {
 while(!sc_vecdeque_is_empty(q)) {
  struct sc_decoder_packet *p=sc_vecdeque_popref(q);
  if(p->type==SC_DECODER_PACKET_TYPE_AV_PACKET)av_packet_free(&p->packet);
 }
}
int main(void) {
 struct sc_decoder_queue q=SC_VECDEQUE_INITIALIZER;
 uint8_t idr[]={0,0,0,1,0x65,0x88,0x80};
 uint8_t avcc[]={0,0,0,3,0x65,0x88,0x80};
 uint8_t nonidr[]={0,0,1,0x41,0x80};
 uint8_t malformed[]={255,255,255,255,0x65,0};
 AVPacket key={.flags=AV_PKT_FLAG_KEY,.data=idr,.size=sizeof(idr)},delta={0};
 AVPacket p={.data=avcc,.size=sizeof(avcc)};
 CHECK(sc_mirror_h264_is_idr(&key));CHECK(sc_mirror_h264_is_idr(&p));
 p.data=nonidr;p.size=sizeof(nonidr);CHECK(!sc_mirror_h264_is_idr(&p));
 p.data=malformed;p.size=sizeof(malformed);CHECK(!sc_mirror_h264_is_idr(&p));
 CHECK(!sc_mirror_h264_is_idr(NULL));
 CHECK(!sc_mirror_h264_is_idr(&delta));
 CHECK(sc_mirror_latency_prune(&q,true,true,&key)==0);
 for(int i=0;i<7;++i)push(&q);
 CHECK(sc_mirror_latency_prune(&q,true,true,&key)==0);
 CHECK(q.size==7&&freed==0);push(&q);
 CHECK(sc_mirror_latency_prune(&q,false,true,&key)==0);
 CHECK(sc_mirror_latency_prune(&q,true,false,&key)==0); /* audio / other codec */
 CHECK(sc_mirror_latency_prune(&q,true,true,&delta)==0);
 CHECK(sc_mirror_latency_prune(&q,true,true,NULL)==0);
 CHECK(q.size==8&&freed==0);
 CHECK(sc_mirror_latency_prune(&q,true,true,&key)==8);
 CHECK(q.size==0&&freed==8);
 for(int i=0;i<8;++i)push(&q);
 struct sc_decoder_packet session={.type=SC_DECODER_PACKET_TYPE_SESSION,.mirror_reset=false};
 bool ok=sc_vecdeque_push(&q,session);CHECK(ok);
 CHECK(sc_mirror_latency_prune(&q,true,true,&key)==0);
 CHECK(q.size==9&&freed==8);clear(&q);CHECK(freed==16);
 /* Wrap the ring buffer to exercise nonzero origins. */
 for(int i=0;i<10;++i)push(&q);
 for(int i=0;i<4;++i) { struct sc_decoder_packet *p=sc_vecdeque_popref(&q);av_packet_free(&p->packet); }
 for(int i=0;i<4;++i)push(&q);
 CHECK(sc_mirror_latency_prune(&q,true,true,&key)==10);
 CHECK(q.size==0&&freed==30);
 sc_vecdeque_destroy(&q);
 printf("latency guard: %d checks PASS; safe IDR boundary only\n",checks);return 0;
}
