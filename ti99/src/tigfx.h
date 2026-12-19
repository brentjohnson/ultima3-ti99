/* TI-99/4A display layer: bitmap mode screen, tile cache, text. */
#ifndef TIGFX_H
#define TIGFX_H
#include "ti.h"

/* colours */
#define C_TRANS 0
#define C_BLACK 1
#define C_MGREEN 2
#define C_LGREEN 3
#define C_DBLUE 4
#define C_LBLUE 5
#define C_DRED 6
#define C_CYAN 7
#define C_MRED 8
#define C_LRED 9
#define C_DYELLOW 10
#define C_LYELLOW 11
#define C_DGREEN 12
#define C_MAGENTA 13
#define C_GRAY 14
#define C_WHITE 15

void gfx_init(void);
void gfx_cls(void);                     /* everything black, identity names */
void gfx_blank(u16 on);             /* blank / unblank the display */

/* map area = cells 0..21 x rows 0..21 (176x176 pixels) */
void map_bitmap_mode(void);             /* map area as plain bitmap, cleared */
void map_tile_mode(void);               /* map area shows 11x11 tiles */
extern u8 gMapMode;                     /* 0 = bitmap, 1 = tiles */
void map_draw_frames(const u8 *frames); /* 121 frame ids */
void map_put_frame(u16 pos, u16 frame);   /* one tile, pos = y*11+x */
void frame_changed(u16 frame);           /* re-load every slot showing frame */
void frame_scroll(u16 frame, s16 amount); /* vertically rotate a frame (RAM copy) */
void frame_override(u16 frame, u16 src);  /* make frame look like src */
void tile_blit(u16 cx, u16 cy, u16 frame);  /* identity area */
Boolean frame_is_ram(u16 frame);
void map_invert(void);                  /* swap fg/bg colours of the map area */
void map_restore(void);
void map_flash(u16 r);                 /* undo map_invert by redrawing */

/* text: x,y in the original 40x24 character grid */
extern u8 gTextLayout;                  /* 0 = full screen (6px), 1 = game (panel 5px) */
extern u8 gTextColor;                   /* colour byte for text (fg<<4|bg) */
void txt_char(u16 x, u16 y, u16 ch);
void txt_str(u16 x, u16 y, const u8 *s, u16 n);
void txt_panel_str(u16 x, u16 y, const u8 *s, u16 n);
extern u16 gPanelGen;
void txt_clear(u16 x0, u16 y0, u16 x1, u16 y1);   /* grid cells x0..x1-1, y0..y1-1 */
u16  txt_px(u16 x, u16 y, u8 *row, u8 *pitch);
void txt_scroll_msg(void);
void txt_shadow_reset(void);          /* forget what the side panel shows */              /* scroll the message area (game layout) */
void glyph_at(u16 px, u16 row, u16 ch, u16 pitch);

/* pixel graphics on bitmap areas (pixel coordinates 0..255 x 0..191) */
void pix_plot(u16 x, u16 y);
void pix_line(s16 x0, s16 y0, s16 x1, s16 y1);
void pix_target(u8 *buf);              /* pix_line into a RAM copy of 22x22 cells */
void pix_flush(void);                  /* ...then copy it to the screen */
extern s16 gClipX, gClipY;            /* pix_line clip limits (inclusive) */
void pix_hline(u16 x0, u16 x1, u16 y);
void pix_vline(u16 x, u16 y0, u16 y1);
void pix_clear(u16 x0, u16 y0, u16 x1, u16 y1);   /* x1,y1 exclusive */
void pix_fill(u16 x0, u16 y0, u16 x1, u16 y1);    /* set pixels */
void cell_color(u16 cx0, u16 cy0, u16 cx1, u16 cy1, u16 color);  /* exclusive */
void cell_invert(u16 cx0, u16 cy0, u16 cx1, u16 cy1);
void show_area_pic(u16 which);           /* 176x176 picture in the map area */
void show_title_pic(void);              /* full screen title picture */

#endif
