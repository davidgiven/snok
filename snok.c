#include <cbm.h>
#include <pet.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#undef CRTC
#define VRAM ((volatile uint8_t*)0x8000)
#define CRTC (*(volatile struct __6545*)0xE880)

#define pet_chrout ((void (*)(uint8_t))0xFFD2)

static uint16_t scroll_position = 0;
static uint8_t seed = 1;
static int8_t direction = 0;

static const uint8_t logo_data[4][10] = {
    {32,  32,  32,  32,  32,  32,  32,  225, 32,  32 },
    {236, 226, 225, 226, 123, 236, 251, 225, 108, 126},
    {226, 251, 225, 32,  97,  97,  225, 225, 127, 32 },
    {226, 226, 124, 32,  126, 226, 226, 124, 32,  126},
};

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
    return VRAM + ((scroll_position + (y * 32) + x) & 0x3ff);
}

static void scroll_by(int16_t offset)
{
    scroll_position = (scroll_position + offset) & 0x3ff;
    poke_crtc(12, 0x10 | (scroll_position >> 8)); /* display address hi */
    poke_crtc(13, scroll_position & 0xff);        /* display address lo */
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
        seed = (seed << 1) ^ 0xcf;
    else
        seed <<= 1;
    return seed;
}

static void stars(void)
{
    seed = 1;
    memset((void*)VRAM, ' ', 0x400);
    for (uint8_t i = 0; i < 20; i++)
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

static void put_logo(uint8_t x, uint8_t y)
{
    const uint8_t* ptr = &logo_data[0][0];
    for (uint8_t i = 0; i != 4; i++)
    {
        memcpy((void*)find_char(x, y), ptr, 10);
        ptr += 10;
        y++;
    }
}

static void update_direction(void)
{
    switch (cbm_k_getin())
    {
        case 'W':
            direction = -32;
            break;

        case 'A':
            direction = -1;
            break;

        case 'S':
            direction = 32;
            break;

        case 'D':
            direction = 1;
            break;
    }
}

static void wait(uint8_t ticks)
{
    while (ticks--)
        wait_for_vsync();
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
    poke_crtc(9, 6);  /* raster height minus one */

    for (;;)
    {
        scroll_position = 0;
        scroll_by(0);

        stars();
        put_logo(11, 10);
        *find_char(15, 18) = ascii_to_screencode('w');
        put_string(13, 20, "a s d");

        direction = 0;
        while (!direction)
            update_direction();

        stars();
        *find_char(16, 15) = 0x51;

        for (uint8_t c = ascii_to_screencode('3');
            c != ascii_to_screencode('0');
            c--)
        {
            *find_char(16, 17) = c;
            wait(30);
        }
        *find_char(16, 17) = ' ';

        direction = -32;
        for (;;)
        {
            wait_for_vsync();
            wait_for_vsync();

            *find_char(16, 15) = 0x57;
            update_direction();
            scroll_by(direction);

            volatile uint8_t* p = find_char(16, 15);
            if ((*p != ' ') && (*p != ascii_to_screencode('.')))
                break;
            *p = 0x51;
        }
    }
}
