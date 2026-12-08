/* LATCHI Mirror modifications, Apache-2.0.
 * Actual synthetic H.264 encode/decode and recovery, not a phone E2E test.
 * With a fixture argument the same test runs against the shipped Windows DLLs.
 */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <libavcodec/avcodec.h>
#include <libavutil/crc.h>
#include <libavutil/opt.h>
#include "decoder.h"
#include "mirror_latency.h"

#define COUNT 60
static AVPacket *packets[COUNT];
static uint32_t baseline[COUNT];
static bool seen[COUNT];
static int checks;
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAILED line %d: %s\n",__LINE__,#x); abort(); } ++checks; } while(0)

static uint32_t crc_frame(const AVFrame *f) {
 const AVCRC *table=av_crc_get_table(AV_CRC_32_IEEE);
 uint32_t crc=0;
 for(int p=0;p<3;++p) {
  int w=p?f->width/2:f->width,h=p?f->height/2:f->height;
  for(int y=0;y<h;++y)crc=av_crc(table,crc,f->data[p]+y*f->linesize[p],w);
 }
 return crc;
}
static int decode(AVCodecContext *ctx,const AVPacket *p,bool compare) {
 CHECK(avcodec_send_packet(ctx,p)>=0);
 AVFrame *f=av_frame_alloc();CHECK(f);int count=0,ret;
 while((ret=avcodec_receive_frame(ctx,f))>=0) {
  CHECK(f->pts>=0&&f->pts<COUNT);
  CHECK(f->format==AV_PIX_FMT_YUV420P);
  if(compare)CHECK(seen[f->pts]&&baseline[f->pts]==crc_frame(f));
  else { baseline[f->pts]=crc_frame(f);seen[f->pts]=true; }
  ++count;av_frame_unref(f);
 }
 CHECK(ret==AVERROR(EAGAIN)||ret==AVERROR_EOF);
 av_frame_free(&f);return count;
}
static AVCodecContext *new_decoder(void) {
 const AVCodec *codec=avcodec_find_decoder(AV_CODEC_ID_H264);CHECK(codec);
 AVCodecContext *c=avcodec_alloc_context3(codec);CHECK(c);
 c->thread_count=2;c->thread_type=FF_THREAD_SLICE;
 c->flags|=AV_CODEC_FLAG_LOW_DELAY;c->pkt_timebase=(AVRational){1,30};
 CHECK(avcodec_open2(c,codec,NULL)>=0);return c;
}
static void write_u32(FILE *f,uint32_t x) {
 uint8_t b[4]={(uint8_t)x,(uint8_t)(x>>8),(uint8_t)(x>>16),(uint8_t)(x>>24)};
 CHECK(fwrite(b,1,4,f)==4);
}
static uint32_t read_u32(FILE *f) {
 uint8_t b[4];CHECK(fread(b,1,4,f)==4);
 return (uint32_t)b[0]|((uint32_t)b[1]<<8)|((uint32_t)b[2]<<16)|((uint32_t)b[3]<<24);
}
static void save_fixture(const char *path) {
 FILE *f=fopen(path,"wb");CHECK(f);CHECK(fwrite("LMH26401",1,8,f)==8);write_u32(f,COUNT);
 for(int i=0;i<COUNT;++i) {
  write_u32(f,(uint32_t)packets[i]->flags);write_u32(f,(uint32_t)packets[i]->size);
  CHECK(fwrite(packets[i]->data,1,packets[i]->size,f)==(size_t)packets[i]->size);
 }
 CHECK(!fclose(f));
}
static void load_fixture(const char *path) {
 FILE *f=fopen(path,"rb");CHECK(f);char magic[8];CHECK(fread(magic,1,8,f)==8);
 CHECK(!memcmp(magic,"LMH26401",8));CHECK(read_u32(f)==COUNT);
 for(int i=0;i<COUNT;++i) {
  uint32_t flags=read_u32(f),size=read_u32(f);CHECK(size>0&&size<5*1024*1024);
  AVPacket *p=av_packet_alloc();CHECK(p);CHECK(av_new_packet(p,size)>=0);
  CHECK(fread(p->data,1,size,f)==size);p->flags=flags;p->pts=p->dts=i;p->duration=1;
  packets[i]=p;
 }
 CHECK(fgetc(f)==EOF);fclose(f);
}
static bool generate(void) {
 const AVCodec *encoder=avcodec_find_encoder_by_name("libx264");
 if(!encoder) { puts("SKIP: libx264 encoder unavailable; supply a fixture to test decoder DLLs");return false; }
 AVCodecContext *ctx=avcodec_alloc_context3(encoder);CHECK(ctx);
 ctx->width=160;ctx->height=96;ctx->pix_fmt=AV_PIX_FMT_YUV420P;
 ctx->time_base=(AVRational){1,30};ctx->framerate=(AVRational){30,1};
 ctx->gop_size=10;ctx->max_b_frames=0;ctx->thread_count=1;
 av_opt_set(ctx->priv_data,"preset","ultrafast",0);
 av_opt_set(ctx->priv_data,"tune","zerolatency",0);
 av_opt_set(ctx->priv_data,"x264-params","keyint=10:min-keyint=10:scenecut=0:repeat-headers=1",0);
 CHECK(avcodec_open2(ctx,encoder,NULL)>=0);
 AVFrame *f=av_frame_alloc();CHECK(f);f->width=160;f->height=96;f->format=ctx->pix_fmt;
 CHECK(av_frame_get_buffer(f,32)>=0);int n=0;
 for(int i=0;i<=COUNT;++i) {
  if(i<COUNT) {
   CHECK(av_frame_make_writable(f)>=0);f->pts=i;
   for(int y=0;y<96;++y)for(int x=0;x<160;++x)f->data[0][y*f->linesize[0]+x]=(x+y+i*3)%220+16;
   for(int p=1;p<3;++p)for(int y=0;y<48;++y)memset(f->data[p]+y*f->linesize[p],p==1?96+i:160-i,80);
  }
  CHECK(avcodec_send_frame(ctx,i<COUNT?f:NULL)>=0);
  for(;;) {
   AVPacket *p=av_packet_alloc();CHECK(p);int ret=avcodec_receive_packet(ctx,p);
   if(ret==AVERROR(EAGAIN)||ret==AVERROR_EOF) { av_packet_free(&p);break; }
   CHECK(ret>=0&&n<COUNT);CHECK(p->pts==n);packets[n++]=p;
  }
 }
 CHECK(n==COUNT);av_frame_free(&f);avcodec_free_context(&ctx);return true;
}
int main(int argc,char **argv) {
 av_log_set_level(AV_LOG_ERROR);
 if(argc>1 && strncmp(argv[1],"--write-fixture=",16))load_fixture(argv[1]);
 else if(!generate())return 77;
 if(argc>1&&!strncmp(argv[1],"--write-fixture=",16))save_fixture(argv[1]+16);
 AVCodecContext *full=new_decoder();int total=0;
 for(int i=0;i<COUNT;++i)total+=decode(full,packets[i],false);
 total+=decode(full,NULL,false);CHECK(total==COUNT);avcodec_free_context(&full);
 AVCodecContext *catchup=new_decoder();int prefix=0;
 for(int i=0;i<5;++i)prefix+=decode(catchup,packets[i],true);
 CHECK(prefix==5);
 struct sc_decoder_queue queue=SC_VECDEQUE_INITIALIZER;
 for(int i=5;i<40;++i) {
  struct sc_decoder_packet item={.type=SC_DECODER_PACKET_TYPE_AV_PACKET,
   .mirror_reset=false,.packet=av_packet_clone(packets[i])};CHECK(item.packet);
  bool ok=sc_vecdeque_push(&queue,item);CHECK(ok);
 }
 CHECK(sc_mirror_h264_is_idr(packets[40]));
 CHECK(sc_mirror_latency_prune(&queue,true,true,packets[40])==35);
 CHECK(sc_vecdeque_is_empty(&queue));
 /* Identical order to the modified consumer: flush only on its own thread. */
 avcodec_flush_buffers(catchup);int recovered=0;
 for(int i=40;i<COUNT;++i)recovered+=decode(catchup,packets[i],true);
 recovered+=decode(catchup,NULL,true);CHECK(recovered==20);
 sc_vecdeque_destroy(&queue);avcodec_free_context(&catchup);
 for(int i=0;i<COUNT;++i)av_packet_free(&packets[i]);
 printf("H264 recovery: %d checks PASS; baseline=60 frames, stale=35, recovered=20, matching pixel CRCs\n",checks);
 return 0;
}
