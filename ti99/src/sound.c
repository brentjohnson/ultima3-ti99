/* Sound effects on the SN76489 (resident: driven from TickCount()).
 *
 * Each effect is a sweep: a tone (or noise) going from one frequency to
 * another over a number of steps, fading out, optionally repeated.  It is
 * not the Mac's sampled sounds, but each event gets a distinct cue. */
#include "ti.h"
#include "game/u3.h"

#define SND (*(volatile u8 *)0x8400)

u8 gSoundOn = 1;

typedef struct {
    u16 f0, f1;      /* start/end frequency in Hz; f0 = 0 means noise */
    u8 steps;        /* number of steps */
    u8 ticks;        /* ticks per step */
    u8 reps;         /* times to repeat the sweep */
    u8 noise;        /* noise control (0xE0 | n) when f0 == 0 */
} Sfx;

static const Sfx sfx[SFX_COUNT] = {
    [SFX_ALARM]         = {880, 660, 2, 6, 4, 0},
    [SFX_ATTACK]        = {0, 0, 4, 1, 1, 0xE5},
    [SFX_BIGDEATH]      = {0, 0, 15, 3, 1, 0xE6},
    [SFX_BUMP]          = {120, 100, 2, 3, 1, 0},
    [SFX_COMBATSTART]   = {220, 440, 3, 4, 2, 0},
    [SFX_COMBATVICTORY] = {523, 1046, 4, 6, 1, 0},
    [SFX_CREAK]         = {0, 0, 6, 2, 1, 0xE1},
    [SFX_DEATHFEMALE]   = {700, 300, 8, 3, 1, 0},
    [SFX_DEATHMALE]     = {400, 150, 8, 3, 1, 0},
    [SFX_DOWNWARDS]     = {800, 200, 12, 2, 1, 0},
    [SFX_ERROR1]        = {160, 150, 2, 4, 1, 0},
    [SFX_ERROR2]        = {200, 140, 2, 4, 1, 0},
    [SFX_EXPLEVELUP]    = {440, 1760, 6, 3, 2, 0},
    [SFX_FAILEDSPELL]   = {300, 90, 6, 3, 1, 0},
    [SFX_FORCEFIELD]    = {0, 0, 6, 2, 2, 0xE4},
    [SFX_HEAL]          = {300, 1200, 10, 2, 1, 0},
    [SFX_HIT]           = {0, 0, 3, 1, 1, 0xE6},
    [SFX_HORSEWALK]     = {0, 0, 2, 1, 2, 0xE2},
    [SFX_IMMOLATE]      = {0, 0, 12, 2, 1, 0xE5},
    [SFX_INVOCATION]    = {1046, 523, 8, 4, 1, 0},
    [SFX_LBLEVELRISE]   = {392, 1568, 8, 4, 1, 0},
    [SFX_MISCSPELL]     = {1200, 400, 8, 2, 1, 0},
    [SFX_MONSTERSPELL]  = {200, 900, 8, 2, 1, 0},
    [SFX_MOONGATE]      = {600, 900, 4, 2, 4, 0},
    [SFX_MOUNTHORSE]    = {900, 500, 6, 2, 1, 0},
    [SFX_OUCH]          = {220, 150, 3, 3, 1, 0},
    [SFX_SHOOT]         = {0, 0, 3, 1, 1, 0xE4},
    [SFX_SHRINE]        = {523, 784, 3, 8, 1, 0},
    [SFX_SINK]          = {600, 100, 15, 3, 1, 0},
    [SFX_STEP]          = {0, 0, 1, 1, 1, 0xE3},
    [SFX_SWISH1]        = {0, 0, 3, 1, 1, 0xE4},
    [SFX_SWISH2]        = {0, 0, 3, 1, 1, 0xE5},
    [SFX_SWISH3]        = {0, 0, 4, 1, 1, 0xE4},
    [SFX_SWISH4]        = {0, 0, 4, 1, 1, 0xE5},
    [SFX_TORCHIGNITE]   = {0, 0, 8, 2, 1, 0xE6},
    [SFX_UPWARDS]       = {200, 800, 12, 2, 1, 0},
};

static const Sfx *cur;
static u8 step, tick, rep;

void sound_off(void) {
    SND = 0x9F;
    SND = 0xBF;
    SND = 0xDF;
    SND = 0xFF;
    cur = 0;
}

static void play_step(void) {
    u8 att = (u8)((step * 12) / cur->steps);    /* fade out */
    if (cur->f0 == 0) {
        SND = cur->noise;
        SND = 0xF0 | att;
    } else {
        s16 df = (s16)cur->f1 - (s16)cur->f0;
        u16 f = cur->f0 + (s16)((df * (s16)step) / (s16)(cur->steps > 1 ? cur->steps - 1 : 1));
        u16 n = (u16)(55930U / f) << 1;
        if (n > 1023)
            n = 1023;
        SND = 0x80 | (n & 0x0F);
        SND = (n >> 4) & 0x3F;
        SND = 0x90 | att;
    }
}

void PlaySfx(u16 which) {
    if (!gSoundOn || which == 0 || which >= SFX_COUNT || sfx[which].steps == 0)
        return;
    sound_off();
    cur = &sfx[which];
    step = 0;
    tick = 0;
    rep = 0;
    play_step();
}

void sound_update(void) {
    if (!cur)
        return;
    if (++tick < cur->ticks)
        return;
    tick = 0;
    if (++step >= cur->steps) {
        step = 0;
        if (++rep >= cur->reps) {
            sound_off();
            return;
        }
    }
    play_step();
}
