/* LATCHI Mirror1.2.0, Apache-2.0.
 * Regression through the ACTUAL asynchronous decoder, not the pruning helper.
 * Feed the same H.264 GOPs in a deliberately blocked/bursty producer case and
 * compare every decoded pixel CRC and PTS with a sequential FFmpeg reference.
 * This is NOT a phone/USB/latency benchmark. --legacy demonstrates the retired
 *1.1 decoder's intentional packet loss when its queue is artificially behind.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <SDL3/SDL.h>
#include <libavutil/crc.h>
#include "decoder.h"

#define FRAMES 60
#define REPEATS 10
#define TOTAL (FRAMES * REPEATS)
static unsigned checks;
#define CHECK(x) do { if (!(x)) { fprintf(stderr,"FAILED line %d: %s\n",__LINE__,#x); abort(); } ++checks; } while(0)
static AVPacket *packets[FRAMES];
static uint32_t reference[FRAMES];
static SDL_AtomicInt entered, gate, count, ended;
static bool success;
struct sink {
    struct sc_frame_sink base;
    int64_t pts[TOTAL];
    uint32_t crcs[TOTAL];
    bool wrong_format, opened, closed;
};
static uint32_t crc_frame(const AVFrame *f) {
    const AVCRC *table=av_crc_get_table(AV_CRC_32_IEEE);
    uint32_t crc=0;
    for(int p=0;p<3;++p) {
        int w=p?f->width/2:f->width, h=p?f->height/2:f->height;
        for(int y=0;y<h;++y)crc=av_crc(table,crc,f->data[p]+y*f->linesize[p],w);
    }
    return crc;
}
static uint32_t read_u32(FILE *f) {
    uint8_t b[4];CHECK(fread(b,1,4,f)==4);
    return (uint32_t)b[0]|((uint32_t)b[1]<<8)|((uint32_t)b[2]<<16)|((uint32_t)b[3]<<24);
}
static void load(const char *path) {
    FILE *f=fopen(path,"rb");CHECK(f);char magic[8];CHECK(fread(magic,1,8,f)==8);
    CHECK(!memcmp(magic,"LMH26401",8));CHECK(read_u32(f)==FRAMES);
    for(int i=0;i<FRAMES;++i) {
        uint32_t flags=read_u32(f),size=read_u32(f);CHECK(size&&size<5*1024*1024);
        AVPacket *p=av_packet_alloc();CHECK(p);CHECK(av_new_packet(p,size)>=0);
        CHECK(fread(p->data,1,size,f)==size);
        p->flags=flags;p->pts=p->dts=i;p->duration=1;packets[i]=p;
    }
    CHECK(fgetc(f)==EOF);fclose(f);
}
static bool sink_open(struct sc_frame_sink *base,const AVCodecContext *ctx,
                       const struct sc_stream_session *session) {
    struct sink *s=container_of(base,struct sink,base);
    s->opened=ctx->codec_id==AV_CODEC_ID_H264&&session
           &&session->video.width==160&&session->video.height==96;
    return s->opened;
}
static void sink_close(struct sc_frame_sink *base) {
    struct sink *s=container_of(base,struct sink,base);s->closed=true;
}
static enum sc_sink_result sink_push(struct sc_frame_sink *base,const AVFrame *f) {
    struct sink *s=container_of(base,struct sink,base);
    int n=SDL_GetAtomicInt(&count);
    if(n==0) {
        SDL_SetAtomicInt(&entered,1);
        while(!SDL_GetAtomicInt(&gate))SDL_Delay(1);
    }
    if(n>=TOTAL||f->format!=AV_PIX_FMT_YUV420P||f->width!=160||f->height!=96) {
        s->wrong_format=true;return SC_SINK_KO;
    }
    s->pts[n]=f->pts;s->crcs[n]=crc_frame(f);
    SDL_SetAtomicInt(&count,n+1);
    return SC_SINK_OK;
}
static void on_ended(struct sc_decoder *decoder,bool ok,void *userdata) {
    (void)decoder;(void)userdata;success=ok;SDL_SetAtomicInt(&ended,1);
}
int main(int argc,char **argv) {
    CHECK(argc>=2);bool legacy=argc>2&&!strcmp(argv[2],"--legacy");
    av_log_set_level(AV_LOG_ERROR);CHECK(SDL_Init(0));load(argv[1]);
    const AVCodec *codec=avcodec_find_decoder(AV_CODEC_ID_H264);CHECK(codec);
    AVCodecContext *ref=avcodec_alloc_context3(codec);CHECK(ref);
    ref->flags|=AV_CODEC_FLAG_LOW_DELAY;CHECK(avcodec_open2(ref,codec,NULL)>=0);
    AVFrame *f=av_frame_alloc();CHECK(f);unsigned got=0;
    for(int i=0;i<FRAMES;++i) {
        CHECK(avcodec_send_packet(ref,packets[i])>=0);int result;
        while((result=avcodec_receive_frame(ref,f))>=0) {
            CHECK(got<FRAMES&&f->pts==got&&f->format==AV_PIX_FMT_YUV420P);
            reference[got++]=crc_frame(f);av_frame_unref(f);
        }
        CHECK(result==AVERROR(EAGAIN));
    }
    CHECK(got==FRAMES);av_frame_free(&f);avcodec_free_context(&ref);
    struct sink s={0};
    static const struct sc_frame_sink_ops ops={.open=sink_open,.close=sink_close,.push=sink_push};
    s.base.ops=&ops;
    static const struct sc_decoder_callbacks cbs={.on_ended=on_ended};
    struct sc_decoder d;CHECK(sc_decoder_init(&d,"video",NULL,false,&cbs,NULL));
    sc_frame_source_add_sink(&d.frame_source,&s.base);
    AVCodecParameters *params=avcodec_parameters_alloc();CHECK(params);
    params->codec_id=AV_CODEC_ID_H264;params->codec_type=AVMEDIA_TYPE_VIDEO;
    params->format=AV_PIX_FMT_YUV420P;params->width=160;params->height=96;
    struct sc_stream_session session={.video={.width=160,.height=96}};
    CHECK(d.packet_sink.ops->open(&d.packet_sink,params,&session));
    avcodec_parameters_free(&params);CHECK(sc_decoder_start(&d));
    CHECK(d.packet_sink.ops->push(&d.packet_sink,packets[0])==SC_SINK_OK);
    Uint64 until=SDL_GetTicks()+10000;
    while(!SDL_GetAtomicInt(&entered)&&SDL_GetTicks()<until)SDL_Delay(1);
    CHECK(SDL_GetAtomicInt(&entered));
    for(int i=1;i<TOTAL;++i) {
        AVPacket *p=av_packet_clone(packets[i%FRAMES]);CHECK(p);
        p->pts=p->dts=i;
        CHECK(d.packet_sink.ops->push(&d.packet_sink,p)==SC_SINK_OK);av_packet_free(&p);
    }
    sc_mutex_lock(&d.mutex);size_t pending=sc_vecdeque_size(&d.queue);sc_mutex_unlock(&d.mutex);
    if(!legacy)CHECK(pending==TOTAL-1);
    SDL_SetAtomicInt(&gate,1);
    until=SDL_GetTicks()+(legacy?1500:10000);
    while(SDL_GetAtomicInt(&count)<TOTAL&&!SDL_GetAtomicInt(&ended)&&SDL_GetTicks()<until)SDL_Delay(1);
    sc_decoder_stop(&d);sc_decoder_join(&d);
    d.packet_sink.ops->close(&d.packet_sink);sc_decoder_destroy(&d);
    int decoded=SDL_GetAtomicInt(&count);CHECK(success&&s.opened&&s.closed&&!s.wrong_format);
    CHECK(decoded>0&&decoded<=TOTAL);
    unsigned gaps=0;
    for(int i=0;i<decoded;++i) {
        CHECK(s.pts[i]>=0&&s.pts[i]<TOTAL);
        CHECK(s.crcs[i]==reference[s.pts[i]%FRAMES]);
        if(i)CHECK(s.pts[i]>s.pts[i-1]);
        if(s.pts[i]!=i)++gaps;
    }
    if(legacy){CHECK(decoded<TOTAL);CHECK(gaps>0);CHECK(pending<TOTAL-1);}
    else {CHECK(decoded==TOTAL);CHECK(gaps==0);}
    for(int i=0;i<FRAMES;++i)av_packet_free(&packets[i]);
    SDL_Quit();
    printf("actual decoder %s: %u checks PASS; decoded=%d/%d; pending-before-release=%u; PTS gaps=%u; all decoded pixel CRCs match sequential reference; synthetic burst only, NOT phone latency\n",
           legacy?"legacy-pruning-reproduction":"upstream-restored",checks,decoded,TOTAL,(unsigned)pending,gaps);
    return 0;
}
