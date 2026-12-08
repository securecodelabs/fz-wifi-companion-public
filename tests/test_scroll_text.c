#include "scroll_text.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

/* Zig's optimized Windows builds may define NDEBUG. Checks must still run. */
#define CHECK(condition) do { \
    if(!(condition)) { \
        fprintf(stderr, "line %d: %s\n", __LINE__, #condition); \
        exit(1); \
    } \
} while(0)

struct Canvas { char text[36]; size_t width; unsigned draws; };
uint16_t canvas_string_width(Canvas* canvas, const char* text) {
    (void)canvas;
    uint16_t width = 0;
    while(*text) width += *text++ == '.' ? 2 : 6;
    return width;
}
void canvas_draw_str(Canvas* canvas, int32_t x, int32_t y, const char* text) {
    CHECK(x == 12 && y == 19);
    CHECK(strlen(text) < sizeof(canvas->text));
    CHECK(canvas_string_width(canvas, text) <= canvas->width);
    strcpy(canvas->text, text);
    ++canvas->draws;
}
int main(void) {
    Canvas canvas = {.width = 70};
    fw_scroll_text_draw(&canvas, 12, 19, canvas.width, "short", UINT32_MAX);
    CHECK(!strcmp(canvas.text, "short"));
    const char* full = "0123456789abcdefghijklmnopqrstuv";
    for(unsigned frame = 0; frame < 20000; ++frame) {
        canvas.width = frame % 125;
        unsigned before = canvas.draws;
        fw_scroll_text_draw(&canvas, 12, 19, canvas.width, full, UINT32_MAX - frame);
        CHECK(canvas.draws == before + (canvas.width != 0));
    }
    canvas.width = 70;
    fw_scroll_text_draw(&canvas, 12, 19, canvas.width, full, 0);
    CHECK(!strcmp(canvas.text, "0123456789..."));
    fw_scroll_text_draw(&canvas, 12, 19, canvas.width, full, 31);
    CHECK(!strcmp(canvas.text, "v..."));
    fw_scroll_text_draw(&canvas, 12, 19, canvas.width, full, 35);
    CHECK(!strcmp(canvas.text, "0123456789..."));
    fw_scroll_text_draw(&canvas, 12, 19, canvas.width, "", 0);
    CHECK(!canvas.text[0]);
    char unterminated[32]; memset(unterminated, 'X', sizeof(unterminated));
    fw_scroll_text_draw(&canvas, 12, 19, canvas.width, unterminated, 0);
    CHECK(!strcmp(canvas.text, "XXXXXXXXXX..."));
    puts("PASS: 20,000 bounded scrolling redraws and row boundaries");
    return 0;
}
