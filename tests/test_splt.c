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
    spng_ctx *ctx = spng_ctx_new(SPNG_CTX_ENCODER);
    CHECK(ctx != NULL);

    struct spng_splt_entry dummy_entry = { 10, 20, 30, 40, 50 };
    struct spng_splt splt;

    /* Zero entries must be rejected */
    memset(&splt, 0, sizeof(splt));
    strcpy(splt.name, "pal");
    splt.sample_depth = 8;
    splt.n_entries = 0;
    splt.entries = &dummy_entry;
    CHECK(spng_set_splt(ctx, &splt, 1) == SPNG_ECHUNK_SIZE);

    /* NULL entries pointer must be rejected */
    splt.n_entries = 1;
    splt.entries = NULL;
    CHECK(spng_set_splt(ctx, &splt, 1) != 0);

    /* 32-bit multiplication wrap for depth 8 (0x2AAAAAAB * 6 wraps to 2) */
    splt.sample_depth = 8;
    splt.n_entries = 0x2AAAAAABu;
    splt.entries = &dummy_entry;
    CHECK(spng_set_splt(ctx, &splt, 1) == SPNG_ECHUNK_STDLEN);

    /* 32-bit multiplication wrap for depth 16 (0x1999999A * 10 wraps to 4) */
    splt.sample_depth = 16;
    splt.n_entries = 0x1999999Au;
    splt.entries = &dummy_entry;
    CHECK(spng_set_splt(ctx, &splt, 1) == SPNG_ECHUNK_STDLEN);

    /* Round-trip valid 8-bit and 16-bit sPLT chunks */
    struct spng_ihdr ihdr;
    memset(&ihdr, 0, sizeof(ihdr));
    ihdr.width = 1;
    ihdr.height = 1;
    ihdr.bit_depth = 8;
    ihdr.color_type = SPNG_COLOR_TYPE_TRUECOLOR_ALPHA;

    CHECK(spng_set_option(ctx, SPNG_ENCODE_TO_BUFFER, 1) == 0);
    CHECK(spng_set_ihdr(ctx, &ihdr) == 0);

    struct spng_splt_entry e8[2] = {
        { 1, 2, 3, 4, 5 },
        { 11, 22, 33, 44, 55 }
    };
    struct spng_splt_entry e16[1] = {
        { 0x1001, 0x2002, 0x3003, 0x4004, 0x5005 }
    };
    struct spng_splt in[2];
    memset(in, 0, sizeof(in));
    strcpy(in[0].name, "p8");
    in[0].sample_depth = 8;
    in[0].n_entries = 2;
    in[0].entries = e8;
    strcpy(in[1].name, "p16");
    in[1].sample_depth = 16;
    in[1].n_entries = 1;
    in[1].entries = e16;

    CHECK(spng_set_splt(ctx, in, 2) == 0);

    uint8_t pixel[4] = { 1, 2, 3, 255 };
    CHECK(spng_encode_image(ctx, pixel, sizeof(pixel), SPNG_FMT_PNG, SPNG_ENCODE_FINALIZE) == 0);

    int err = 0;
    size_t png_len = 0;
    void *png = spng_get_png_buffer(ctx, &png_len, &err);
    CHECK(png != NULL && png_len > 0 && err == 0);
    spng_ctx_free(ctx);

    spng_ctx *dec = spng_ctx_new(0);
    CHECK(dec != NULL);
    CHECK(spng_set_png_buffer(dec, png, png_len) == 0);

    uint32_t n_splt = 0;
    CHECK(spng_get_splt(dec, NULL, &n_splt) == 0);
    CHECK(n_splt == 2);

    struct spng_splt out[2];
    memset(out, 0, sizeof(out));
    CHECK(spng_get_splt(dec, out, &n_splt) == 0);
    CHECK(strcmp(out[0].name, "p8") == 0 && out[0].sample_depth == 8 && out[0].n_entries == 2);
    CHECK(out[0].entries[1].red == 11 && out[0].entries[1].frequency == 55);
    CHECK(strcmp(out[1].name, "p16") == 0 && out[1].sample_depth == 16 && out[1].n_entries == 1);
    CHECK(out[1].entries[0].red == 0x1001 && out[1].entries[0].frequency == 0x5005);

    spng_ctx_free(dec);
    free(png);
    return 0;
}
