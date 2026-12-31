/* Colors as plain structs, lists of them, and text both ways. */
#include <colr.h>
#include <stdio.h>
#include <string.h>

#define CHECK(condition)                                                       \
    if (!(condition)) {                                                        \
        printf("failed at line %d: %s\n", __LINE__, #condition);               \
        return 1;                                                              \
    }

static fol_str_view_t view(const char *text) {
    fol_str_view_t made = { (const uint8_t *)text, strlen(text) };
    return made;
}

int main(void) {
    fol_color_t red, white, black;
    fol_owned_str_t text;
    CHECK(colr_parse(view("#ff0000"), &red, &text) == FOL_STATUS_OK);
    CHECK(red.r == 255 && red.g == 0 && red.b == 0);
    CHECK(colr_parse(view("white"), &white, &text) == FOL_STATUS_OK);
    CHECK(colr_parse(view("black"), &black, &text) == FOL_STATUS_OK);
    CHECK(colr_parse(view("no such color"), &red, &text) == FOL_STATUS_REPORT);
    CHECK(text.len > 0 && colr_free_str(text) == FOL_STATUS_OK);
    CHECK(colr_hex(red, &text) == FOL_STATUS_OK);
    CHECK(strcmp((const char *)text.ptr, "#ff0000") == 0);
    CHECK(colr_free_str(text) == FOL_STATUS_OK);

    double ratio = 0;
    CHECK(colr_contrast(white, black, &ratio) == FOL_STATUS_OK && ratio > 20.9 && ratio < 21.1);
    CHECK(colr_difference(red, red, &ratio) == FOL_STATUS_OK && ratio < 0.0001);

    fol_owned_color_t steps;
    CHECK(colr_gradient(black, white, 5, &steps) == FOL_STATUS_OK && steps.len == 5);
    CHECK(steps.ptr[0].r == 0 && steps.ptr[4].r == 255 && steps.ptr[1].r < steps.ptr[2].r);
    fol_color_t best;
    CHECK(colr_best_contrast(black, (fol_slice_color_t){ steps.ptr, steps.len }, &best) == FOL_STATUS_OK);
    CHECK(best.r == 255);
    CHECK(colr_free_color(steps) == FOL_STATUS_OK);
    puts("libcolr works from C");
    return 0;
}
