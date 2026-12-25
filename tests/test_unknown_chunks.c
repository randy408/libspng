#include <spng.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define CHECK(cond) do { \
    if(!(cond)) { \
        fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
        return 1; \
    } \
} while(0)

int main(void)
{
    spng_ctx *enc = spng_ctx_new(SPNG_CTX_ENCODER);
    CHECK(enc != NULL);

    struct spng_ihdr ihdr;
    memset(&ihdr, 0, sizeof(ihdr));
    ihdr.width = 1;
    ihdr.height = 1;
    ihdr.bit_depth = 8;
    ihdr.color_type = SPNG_COLOR_TYPE_TRUECOLOR_ALPHA;

    CHECK(spng_set_option(enc, SPNG_ENCODE_TO_BUFFER, 1) == 0);
    CHECK(spng_set_ihdr(enc, &ihdr) == 0);

    uint8_t d0[3] = { 'a', 'b', 'c' };
    uint8_t d1[4] = { 'w', 'x', 'y', 'z' };
    uint8_t d2[2] = { 0x11, 0x22 };

    struct spng_unknown_chunk in[3];
    memset(in, 0, sizeof(in));
    memcpy(in[0].type, "teSt", 4);
    in[0].length = sizeof(d0);
    in[0].data = d0;
    in[0].location = SPNG_AFTER_IHDR;

    memcpy(in[1].type, "teSu", 4);
    in[1].length = sizeof(d1);
    in[1].data = d1;
    in[1].location = SPNG_AFTER_IHDR;

    memcpy(in[2].type, "teSv", 4);
    in[2].length = sizeof(d2);
    in[2].data = d2;
    in[2].location = SPNG_AFTER_IDAT;

    CHECK(spng_set_unknown_chunks(enc, in, 3) == 0);

    uint8_t pixel[4] = { 1, 2, 3, 255 };
    CHECK(spng_encode_image(enc, pixel, sizeof(pixel), SPNG_FMT_PNG, SPNG_ENCODE_FINALIZE) == 0);

    int err = 0;
    size_t png_len = 0;
    void *png = spng_get_png_buffer(enc, &png_len, &err);
    CHECK(png != NULL && png_len > 0 && err == 0);
    spng_ctx_free(enc);

    spng_ctx *dec = spng_ctx_new(0);
    CHECK(dec != NULL);
    CHECK(spng_set_option(dec, SPNG_KEEP_UNKNOWN_CHUNKS, 1) == 0);
    CHECK(spng_set_png_buffer(dec, png, png_len) == 0);

    size_t img_size = 0;
    CHECK(spng_decoded_image_size(dec, SPNG_FMT_RGBA8, &img_size) == 0);
    unsigned char *img = malloc(img_size);
    CHECK(img != NULL);
    CHECK(spng_decode_image(dec, img, img_size, SPNG_FMT_RGBA8, 0) == 0);
    free(img);

    uint32_t n = 0;
    CHECK(spng_get_unknown_chunks(dec, NULL, &n) == 0);
    CHECK(n == 3);

    struct spng_unknown_chunk out[3];
    memset(out, 0xAA, sizeof(out));
    CHECK(spng_get_unknown_chunks(dec, out, &n) == 0);

    uint32_t i;
    for(i = 0; i < 3; i++)
    {
        CHECK(memcmp(out[i].type, in[i].type, 4) == 0);
        CHECK(out[i].length == in[i].length);
        CHECK(out[i].data != NULL);
        CHECK(memcmp(out[i].data, in[i].data, in[i].length) == 0);
        CHECK(out[i].location == in[i].location);
    }

    spng_ctx_free(dec);
    free(png);
    return 0;
}
