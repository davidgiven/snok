#include <stdint.h>
#include <string.h>
#include <pet.h>
#include <cbm.h>

#undef CRTC
#define VRAM ((volatile uint8_t*)0x8000)
#define CRTC (*(volatile struct __6545*)0xE880)

#define pet_chrout ((void (*)(uint8_t))0xFFD2)

static uint16_t scroll_position = 0;
static uint8_t seed = 1;

static void poke_crtc(uint8_t reg, uint8_t val)
{
    CRTC.ctrl = reg;
    CRTC.data = val;
}

static void wait_for_vsync(void)
{
    while ((VIA.prb & 0x20))
        ;
    while (!(VIA.prb & 0x20))
        ;
}

static volatile uint8_t* find_char(uint8_t x, uint8_t y)
{
    return VRAM + ((scroll_position + (y*32) + x) & 0x3ff);
}

static void scroll_by(int16_t offset)
{
    scroll_position = (scroll_position + offset) & 0x3ff;
    poke_crtc(12, 0x10 | (scroll_position>>8)); /* display address hi */
    poke_crtc(13, scroll_position&0xff); /* display address lo */
}

static uint8_t ascii_to_screencode(uint8_t c)
{
    if (c < 0x60)
        return c;
    return c - 0x60;
}

static uint8_t random(void)
{
    if (seed & 0x80)
        seed = (seed<<1) ^ 0xcf;
    else
        seed <<= 1;
    return seed;
}

static void stars(void)
{
    seed = 1;
    for (uint8_t i=0; i<20; i++)
        *find_char(random() & 0x1f, random() & 0x1f) = ascii_to_screencode('.');
}

static void put_string(uint8_t x, uint8_t y, const char* s)
{
    for (;;)
    {
        uint8_t c = *s++;
        if (!c)
            break;
        *find_char(x, y) = ascii_to_screencode(c);
        x++;
   }
}

int main(int argc, const char* argv[])
{
    /* Switch to graphics mode */
    memset((void*)VRAM, ' ', 0x400);
    wait_for_vsync();
    cbm_k_chrout(142);

    /* Enable our custom 32x32 mode */
    poke_crtc(1, 32); /* horizontal displayed */
    poke_crtc(6, 32); /* vertical displayed */
    poke_crtc(9, 6); /* raster height minus one */

    stars();
    for (;;)
    {
        wait_for_vsync();
        wait_for_vsync();
        *find_char(16, 15) = ' ';
        scroll_by(32);
        *find_char(16, 15) = 'q';
    }
}

