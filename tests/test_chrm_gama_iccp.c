#include <spng.h>
#include <math.h>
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

    CHECK(spng_set_gama(enc, -1.0) != 0);
    CHECK(spng_set_gama(enc, 0.0) != 0);
    CHECK(spng_set_gama(enc, NAN) != 0);
    CHECK(spng_set_gama(enc, INFINITY) != 0);
    CHECK(spng_set_gama(enc, -INFINITY) != 0);
    CHECK(spng_set_gama(enc, 1e20) != 0);

    struct spng_chrm bad_chrm = { -1.0, NAN, INFINITY, 1e20, 0.1, 0.2, 0.3, 0.4 };
    CHECK(spng_set_chrm(enc, &bad_chrm) == SPNG_ECHRM);

    struct spng_iccp bad_iccp;
    memset(&bad_iccp, 0, sizeof(bad_iccp));
    strcpy(bad_iccp.profile_name, "icc");
    bad_iccp.profile_len = 4;
    bad_iccp.profile = NULL;
    CHECK(spng_set_iccp(enc, &bad_iccp) != 0);

    struct spng_ihdr ihdr;
    memset(&ihdr, 0, sizeof(ihdr));
    ihdr.width = 1;
    ihdr.height = 1;
    ihdr.bit_depth = 8;
    ihdr.color_type = SPNG_COLOR_TYPE_TRUECOLOR_ALPHA;

    CHECK(spng_set_option(enc, SPNG_ENCODE_TO_BUFFER, 1) == 0);
    CHECK(spng_set_ihdr(enc, &ihdr) == 0);
    CHECK(spng_set_gama(enc, 0.45455) == 0);

    struct spng_chrm srgb = { 0.3127, 0.3290, 0.64, 0.33, 0.30, 0.60, 0.15, 0.06 };
    CHECK(spng_set_chrm(enc, &srgb) == 0);

    uint8_t pixel[4] = { 1, 2, 3, 255 };
    CHECK(spng_encode_image(enc, pixel, sizeof(pixel), SPNG_FMT_PNG, SPNG_ENCODE_FINALIZE) == 0);

    int err = 0;
    size_t png_len = 0;
    void *png = spng_get_png_buffer(enc, &png_len, &err);
    CHECK(png != NULL && png_len > 0 && err == 0);
    spng_ctx_free(enc);

    spng_ctx *dec = spng_ctx_new(0);
    CHECK(dec != NULL);
    CHECK(spng_set_png_buffer(dec, png, png_len) == 0);

    double gamma = 0.0;
    CHECK(spng_get_gama(dec, &gamma) == 0);
    CHECK(fabs(gamma - 0.45455) < 1e-5);

    struct spng_chrm_int ci;
    CHECK(spng_get_chrm_int(dec, &ci) == 0);
    CHECK(ci.white_point_x == (uint32_t)(0.3127 * 100000.0));
    CHECK(ci.white_point_y == (uint32_t)(0.3290 * 100000.0));
    CHECK(ci.red_x == (uint32_t)(0.64 * 100000.0));
    CHECK(ci.blue_y == (uint32_t)(0.06 * 100000.0));

    spng_ctx_free(dec);
    free(png);
    return 0;
}
