/* System Manager row icons (cut from OS 02.20; the 8th is CG100+'s), 32 x 24 each, RGB565; 0xffff = background */
/* The data: assets/raw/sys_icons.bin (big-endian RGB565), LZ-packed into rawpack.c (tools/mkraw.py) */
extern uint16_t const (*sys_icons)[24][32];
/* the chevron at the end of each row (18 x 24, bit 17 = left) */
static uint32_t const sys_chevron[24] = {0x00000,0x00000,0x00000,0x00000,0x00000,0x00000,0x00000,0x00c00,0x00e00,0x00700,0x00380,0x001c0,0x001c0,0x00380,0x00700,0x00e00,0x00c00,0x00000,0x00000,0x00000,0x00000,0x00000,0x00000,0x00000};
