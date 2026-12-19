#include "../tigfx.h"
void kb_init(void);
static void say(u8 x, u8 y, const char *s) { while (*s) txt_char(x++, y, *s++); }
int main(void) {
    u8 f[121];
    u8 i, k, x = 0;
    kb_init();
    gfx_init();
    gTextLayout = 1;
    say(24, 1, "HELLO SOSARIA");
    map_tile_mode();
    say(24, 3, "A");
    map_put_frame(1, 4);
    say(25, 3, "B");
    map_put_frame(12, 6);
    say(26, 3, "C");
    for (i = 0; i < 121; i++) f[i] = (i * 2) % 192;
    map_draw_frames(f);
    say(27, 3, "D");
    say(24, 2, "abcdefghijklmno");
    say(24, 17, "Message area");
    txt_char(33, 5, 'd');
    txt_char(26, 7, 'd');
    txt_char(30, 9, 'M');
    while (1) {
        k = kb_get();
        if (k) {
            txt_char(24 + x, 23, k);
            if (++x > 15) { x = 0; txt_scroll_msg(); }
            if (k == ' ') { for (i = 0; i < 121; i++) f[i] = (f[i] + 2) % 192; map_draw_frames(f); }
        }
        if ((gTicks & 3) == 0) frame_scroll(0, 1);
        WaitTick();
    }
}
void sound_update(void) {}
