#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "spng.h"

/* Regression test: a chunk discarded because of a bad CRC (the default
   ancillary action is SPNG_CRC_DISCARD) must not poison the duplicate /
   position state for the chunks that follow it. */

static unsigned char png[8192]; static size_t png_len;
static void put32(unsigned char *p, unsigned v){p[0]=v>>24;p[1]=v>>16;p[2]=v>>8;p[3]=v;}
static void chunk(const char *type, const unsigned char *data, size_t len, int bad_crc){
    put32(png+png_len,(unsigned)len); memcpy(png+png_len+4,type,4);
    if(len) memcpy(png+png_len+8,data,len);
    unsigned crc=0xffffffffu;
    const unsigned char *parts[2]={(const unsigned char*)type,data};
    size_t part_len[2]={4,len};
    for(int part=0;part<2;part++)
        for(size_t i=0;i<part_len[part];i++){
            crc^=parts[part][i];
            for(int k=0;k<8;k++) crc=(crc>>1)^((crc&1)?0xedb88320u:0);
        }
    crc^=0xffffffffu;
    if(bad_crc) crc^=0xff;
    put32(png+png_len+8+len,crc); png_len+=12+len;
}
static void begin_png(int color_type){
    static const unsigned char sig[8]={137,80,78,71,13,10,26,10};
    memcpy(png,sig,8); png_len=8;
    unsigned char ihdr[13]={0,0,0,1, 0,0,0,1, 8,(unsigned char)color_type,0,0,0};
    chunk("IHDR",ihdr,13,0);
}
static void end_png(int color_type){
    /* zlib streams for the 1x1 raw scanlines {0,10,20,30} and {0,0} */
    static const unsigned char idat_rgb[12]={120,156,99,224,18,145,3,0,0,104,0,61};
    static const unsigned char idat_gray[10]={120,156,99,96,0,0,0,2,0,1};
    if(color_type==2) chunk("IDAT",idat_rgb,sizeof(idat_rgb),0);
    else chunk("IDAT",idat_gray,sizeof(idat_gray),0);
    chunk("IEND",NULL,0,0);
}
static int decode(void){
    spng_ctx *ctx=spng_ctx_new(0);
    spng_set_crc_action(ctx,SPNG_CRC_ERROR,SPNG_CRC_DISCARD);
    spng_set_png_buffer(ctx,png,png_len);
    unsigned char out[4]={0,0,0,0};
    int ret=spng_decode_image(ctx,out,sizeof(out),SPNG_FMT_RGBA8,0);
    printf("decode ret=%d (%s) pixel=%u,%u,%u,%u\n",ret,spng_strerror(ret),out[0],out[1],out[2],out[3]);
    spng_ctx_free(ctx);
    return ret;
}
int main(void){
    int fails=0;
    /* A: bad-CRC tRNS (discard) then PLTE, truecolor */
    printf("A bad-CRC tRNS then PLTE (ancillary=DISCARD): ");
    begin_png(2);
    { unsigned char trns[6]={0,10,0,20,0,30}; chunk("tRNS",trns,6,1); }
    { unsigned char plte[3]={255,0,0}; chunk("PLTE",plte,3,0); }
    end_png(2);
    if(decode()) fails++;

    /* A control: no tRNS */
    printf("A control PLTE only: ");
    begin_png(2);
    { unsigned char plte[3]={255,0,0}; chunk("PLTE",plte,3,0); }
    end_png(2);
    if(decode()) fails++;

    /* B: bad-CRC gAMA then valid gAMA */
    printf("B bad-CRC gAMA then valid gAMA: ");
    begin_png(2);
    { unsigned char g[4]={0,0,0x8f,0x0d}; chunk("gAMA",g,4,1); } /* 0.55-ish junk */
    { unsigned char g[4]={0,0,0xb1,0x8f}; chunk("gAMA",g,4,0); } /* 45455 = 0.45455 */
    end_png(2);
    {
        spng_ctx *ctx=spng_ctx_new(0);
        spng_set_crc_action(ctx,SPNG_CRC_ERROR,SPNG_CRC_DISCARD);
        spng_set_png_buffer(ctx,png,png_len);
        double gamma=0; int ret=spng_get_gama(ctx,&gamma);
        printf("get_gama ret=%d (%s) gamma=%f\n",ret,spng_strerror(ret),gamma);
        if(ret || gamma<0.4545 || gamma>0.4546) fails++;
        spng_ctx_free(ctx);
    }
    /* C: bad-CRC eXIf then valid eXIf */
    printf("C bad-CRC eXIf then valid eXIf: ");
    begin_png(2);
    { unsigned char exif[8]={'I','I',42,0, 1,2,3,4}; chunk("eXIf",exif,8,1); }
    { unsigned char exif[8]={'I','I',42,0, 5,6,7,8}; chunk("eXIf",exif,8,0); }
    end_png(2);
    {
        spng_ctx *ctx=spng_ctx_new(0);
        spng_set_png_buffer(ctx,png,png_len);
        struct spng_exif exif={0}; int ret=spng_get_exif(ctx,&exif);
        printf("get_exif ret=%d (%s) length=%zu first=%u\n",ret,spng_strerror(ret),
               exif.length, exif.data ? exif.data[4] : 0);
        if(ret || exif.length!=8 || !exif.data || exif.data[4]!=5) fails++;
        spng_ctx_free(ctx);
    }
    /* D: bad-CRC iCCP then valid iCCP */
    printf("D bad-CRC iCCP then valid iCCP: ");
    begin_png(2);
    {
        static const unsigned char profile[29]={120,156,75,75,204,78,213,205,76,78,214,45,40,202,79,203,204,73,213,77,73,44,73,4,0,85,168,7,217};
        unsigned char iccp[64]; size_t n=0;
        memcpy(iccp,"test",5); n=5; iccp[n++]=0;
        memcpy(iccp+n,profile,sizeof(profile)); n+=sizeof(profile);
        chunk("iCCP",iccp,n,1);
        chunk("iCCP",iccp,n,0);
    }
    end_png(2);
    {
        spng_ctx *ctx=spng_ctx_new(0);
        spng_set_png_buffer(ctx,png,png_len);
        struct spng_iccp iccp={0}; int ret=spng_get_iccp(ctx,&iccp);
        printf("get_iccp ret=%d (%s) name=%s profile_len=%zu\n",ret,spng_strerror(ret),
               iccp.profile_name, iccp.profile_len);
        if(ret || strcmp(iccp.profile_name,"test") || iccp.profile_len!=21) fails++;
        spng_ctx_free(ctx);
    }
    printf(fails ? "RESULT: %d case(s) broken\n" : "RESULT: all ok\n", fails);
    return fails?1:0;
}
