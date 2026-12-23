#include <spng.h>
#include <iostream>

/* 2x2, 16-bit truecolor, samples 0x8080, with an sBIT chunk.
   sBIT values <= 8 are valid for a 16-bit image and must not be
   rejected (or scaled to black) when decoding to RGBA8. */
static int decode_sbit(const unsigned char *png, size_t len,
                       unsigned char expected)
{
    spng_ctx *ctx = spng_ctx_new(0);
    spng_set_png_buffer(ctx, png, len);

    unsigned char out[16] = {0};
    int e = spng_decode_image(ctx, out, sizeof(out), SPNG_FMT_RGBA8,
                              SPNG_DECODE_USE_SBIT);
    spng_ctx_free(ctx);

    if(e) return e;
    if(out[0] != expected || out[1] != expected || out[2] != expected ||
       out[3] != 255) return 1;

    return 0;
}

int main(int argc, char **argv)
{
    (void)argc; (void)argv;
    unsigned char buf[30] = {0};
    spng_ctx *ctx = spng_ctx_new(0);

    spng_set_png_buffer(ctx, buf, 30);

    struct spng_plte plte;
    int e = spng_get_plte(ctx, &plte);
    std::cout << spng_strerror(e);

    spng_ctx_free(ctx);

    /* sBIT = 5: 0x80 scaled from 5 significant bits -> 0x84 */
    static const unsigned char sbit5[] = {
        137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82,0,0,0,2,0,0,0,2,
        16,2,0,0,0,173,68,70,48,0,0,0,3,115,66,73,84,5,5,5,24,38,222,67,
        0,0,0,14,73,68,65,84,120,156,99,104,64,2,12,200,28,0,156,26,12,1,
        60,130,115,68,0,0,0,0,73,69,78,68,174,66,96,130
    };
    /* sBIT = 12: top byte is fully significant -> 0x80 */
    static const unsigned char sbit12[] = {
        137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82,0,0,0,2,0,0,0,2,
        16,2,0,0,0,173,68,70,48,0,0,0,3,115,66,73,84,12,12,12,191,233,230,33,
        0,0,0,14,73,68,65,84,120,156,99,104,64,2,12,200,28,0,156,26,12,1,
        60,130,115,68,0,0,0,0,73,69,78,68,174,66,96,130
    };

    if(decode_sbit(sbit5, sizeof(sbit5), 0x84)) return 1;
    if(decode_sbit(sbit12, sizeof(sbit12), 0x80)) return 1;

    return 0;
}
