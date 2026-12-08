#include "line_reader.h"

void fw_lines_feed(FwLines* p, const uint8_t* data, size_t size, void* ctx, FwLineCallback line,
                   FwPromptCallback prompt, FwOverflowCallback overflow) {
    for(size_t i = 0; i < size; ++i) {
        uint8_t c = data[i];
        if(c == '\r')
            continue;
        if(c == '\n') {
            if(!p->overflow) {
                p->bytes[p->used] = 0;
                line(ctx, p->bytes);
            }
            p->used = 0;
            p->overflow = false;
        } else if(!p->overflow) {
            if(c < 32 || c > 126 || p->used == sizeof(p->bytes) - 1) {
                p->overflow = true;
                p->used = 0;
                overflow(ctx);
            } else {
                p->bytes[p->used++] = (char)c;
                if(p->used == 2 && p->bytes[0] == '>' && p->bytes[1] == ' ') {
                    p->used = 0;
                    prompt(ctx);
                }
            }
        }
    }
}
