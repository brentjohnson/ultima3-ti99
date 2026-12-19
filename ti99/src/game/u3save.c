#include "u3.h"
// Saved games on disk (DSK1).  Two INT/FIX 128 files:
//   U3ROST  roster, party and the moongate/location tables
//   U3SOSA  the Sosaria map, whirlpool and outdoor monsters
// The disk controller keeps its buffers at the top of VDP RAM, where
// the last 40 bytes of the bitmap colour table also live; those bytes
// are swapped around every disk operation.

u16 dsr_call(u16 pab);

#define PAB      0x1B80
#define BUF      0x1C00
#define DSRTOP   0x37D8
#define DSRLEN   40

#define OP_OPEN  0
#define OP_CLOSE 1
#define OP_READ  2
#define OP_WRITE 3
#define F_INTFIX 0x08
#define M_OUTPUT 0x02
#define M_INPUT  0x04

#define MAGIC0 'U'
#define MAGIC1 '3'
#define MAGIC2 'T'
#define MAGIC3 '1'

Boolean gHaveSave;
Boolean gSosFromSave;

static u8 sDsrArea[DSRLEN];     // the disk controller's bytes, saved at boot
static u8 sSavedParty[64];
static Boolean sPartyNoted;
static u8 sRec[128];

typedef struct {
    u8 magic[4];
    u8 sosValid;
    u8 pad;
    u8 moonX[8], moonY[8];
    u8 locX[20], locY[20];
} SaveHdr;

void save_capture_vdp(void) {
    vdp_read(DSRTOP, sDsrArea, DSRLEN);
}

static u8 sScreenBytes[DSRLEN];

static void dsr_enter(void) {
    vdp_read(DSRTOP, sScreenBytes, DSRLEN);
    vdp_write(DSRTOP, sDsrArea, DSRLEN);
}

static void dsr_leave(void) {
    vdp_read(DSRTOP, sDsrArea, DSRLEN);
    vdp_write(DSRTOP, sScreenBytes, DSRLEN);
}

static u16 sRecNo;      /* record number for the next READ/WRITE */

static u16 file_op(u16 op, u16 flags, const char *name) {
    u8 pab[10 + 12];
    u16 n = strlen(name);
    memset(pab, 0, sizeof(pab));
    pab[0] = op;
    pab[1] = flags;
    pab[2] = BUF >> 8;
    pab[3] = BUF & 0xFF;
    pab[4] = 128;
    pab[5] = 128;
    pab[6] = sRecNo >> 8;   /* fixed records are read/written by number */
    pab[7] = sRecNo & 0xFF;
    pab[9] = n;
    memcpy(pab + 10, name, n);
    vdp_write(PAB, pab, 10 + n);
    return dsr_call(PAB);
}

/* Streams len bytes from/to memory through 128 byte records. */
static u16 stream(Boolean write, const char *name, u8 *const *parts, const u16 *lens, u16 nparts) {
    u16 err, flags = F_INTFIX | (write ? M_OUTPUT : M_INPUT);
    u16 p, off = 0, fill = 0;

    dsr_enter();
    sRecNo = 0;
    err = file_op(OP_OPEN, flags, name);
    if (err)
        goto out;
    p = 0;
    off = 0;
    while (p < nparts) {
        if (!write && fill == 0) {
            err = file_op(OP_READ, flags, name);
            if (err)
                break;
            sRecNo++;
            vdp_read(BUF, sRec, 128);
        }
        {
            u16 take = 128 - fill, left = lens[p] - off;
            if (take > left)
                take = left;
            if (write)
                memcpy(sRec + fill, parts[p] + off, take);
            else
                memcpy(parts[p] + off, sRec + fill, take);
            fill += take;
            off += take;
            if (off == lens[p]) {
                p++;
                off = 0;
            }
        }
        if (fill == 128 || p == nparts) {
            if (write) {
                if (fill < 128)
                    memset(sRec + fill, 0, 128 - fill);
                vdp_write(BUF, sRec, 128);
                err = file_op(OP_WRITE, flags, name);
                if (err)
                    break;
                sRecNo++;
            }
            fill = 0;
        }
    }
    file_op(OP_CLOSE, flags, name);
out:
    dsr_leave();
    return err;
}

static SaveHdr sHdr;

static u16 roster_io(Boolean write) {
    u8 *parts[3];
    u16 lens[3];
    parts[0] = (u8 *)&sHdr;          lens[0] = sizeof(SaveHdr);
    parts[1] = sSavedParty;          lens[1] = 64;
    parts[2] = &Player[1][0];        lens[2] = 20 * 65;
    return stream(write, "DSK1.U3ROST", parts, lens, 3);
}

static u8 sWhirl[6];

static u16 sosaria_io(Boolean write) {
    u8 *parts[3];
    u16 lens[3];
    parts[0] = sWhirl;     lens[0] = 6;
    parts[1] = Map;        lens[1] = 4096;
    parts[2] = Monsters;   lens[2] = 256;
    return stream(write, "DSK1.U3SOSA", parts, lens, 3);
}

void save_note_party(void) {
    memcpy(sSavedParty, Party + 1, 64);
    sPartyNoted = TRUE;
}

/* Called once at start-up: loads the saved roster if there is one. */
void save_init(void) {
    gHaveSave = FALSE;
    gSosFromSave = FALSE;
    if (roster_io(FALSE) != 0)
        return;
    if (sHdr.magic[0] != MAGIC0 || sHdr.magic[1] != MAGIC1 ||
        sHdr.magic[2] != MAGIC2 || sHdr.magic[3] != MAGIC3)
        return;
    gHaveSave = TRUE;
    gSosFromSave = sHdr.sosValid;
    memcpy(Party + 1, sSavedParty, 64);
    sPartyNoted = TRUE;
    GetMiscStuff(0);
    memcpy(MoonXTable, sHdr.moonX, 8);
    memcpy(MoonYTable, sHdr.moonY, 8);
    memcpy(LocationX, sHdr.locX, 20);
    memcpy(LocationY, sHdr.locY, 20);
}

/* withMap: also write Sosaria (only when the party is outdoors). */
Boolean save_game(short withMap) {
    if (!sPartyNoted || Party[3] == 0)
        save_note_party();
    if (withMap) {
        sWhirl[0] = gCurMapSize;
        sWhirl[1] = WhirlX;
        sWhirl[2] = WhirlY;
        sWhirl[3] = WhirlDX;
        sWhirl[4] = WhirlDY;
        if (sosaria_io(TRUE) != 0)
            return FALSE;
        gSosFromSave = TRUE;
    }
    sHdr.magic[0] = MAGIC0;
    sHdr.magic[1] = MAGIC1;
    sHdr.magic[2] = MAGIC2;
    sHdr.magic[3] = MAGIC3;
    sHdr.sosValid = gSosFromSave;
    memcpy(sHdr.moonX, MoonXTable, 8);
    memcpy(sHdr.moonY, MoonYTable, 8);
    memcpy(sHdr.locX, LocationX, 20);
    memcpy(sHdr.locY, LocationY, 20);
    if (roster_io(TRUE) != 0)
        return FALSE;
    gHaveSave = TRUE;
    return TRUE;
}

Boolean save_load_sosaria(void) {
    if (sosaria_io(FALSE) != 0)
        return FALSE;
    gCurMapSize = sWhirl[0] ? sWhirl[0] : 64;
    WhirlX = sWhirl[1];
    WhirlY = sWhirl[2];
    WhirlDX = (char)sWhirl[3];
    WhirlDY = (char)sWhirl[4];
    return TRUE;
}
