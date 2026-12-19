/* Start-up of the TI side. */
#include "ti.h"

void platform_init(void) {
    kb_init();
    SeedRandom(0x1234 ^ VDPSTA);
}
