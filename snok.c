#include <stdbool.h>
#include <stdint.h>
#include <string.h>

/* Whoops, these are wrong in llvm-mos! */
#define __PIA_H
struct __pia
{
    uint8_t porta;
    uint8_t pactl;
    uint8_t portb;
    uint8_t pbctl;
};
#include <cbm.h>
#include <pet.h>

#undef CRTC
#define VRAM ((volatile uint8_t*)0x8000)
#define CRTC (*(volatile struct __6545*)0xE880)

typedef void (*irq_t)(void);
#define IRQV (*(irq_t volatile*)0x0090)

#define pet_chrout ((void (*)(uint8_t))0xFFD2)

typedef enum
{
    UP = 0,
    RIGHT,
    DOWN,
    LEFT
} Direction;

static uint16_t scroll_position = 0;
static uint8_t seed = 1;
static uint8_t direction;
static uint8_t audio_ticks;
static bool graphics_keyboard;

static const int8_t direction_offsets[] = {-32, 1, 32, -1};

static const uint8_t direction_chars[] = {
    /* up */
    0x5d,
    0x55,
    0,
    0x49,
    /* right */
    0x4b,
    0x40,
    0x49,
    0,
    /* down */
    0,
    0x4a,
    0x5d,
    0x4b,
    /* left */
    0x4a,
    0,
    0x55,
    0x40,
};

static const uint8_t direction_freqs[] = {0xee, 0x9e, 0xee, 0x9e};

static const uint8_t logo_data[4][10] = {
    {32,  32,  32,  32,  32,  32,  32,  225, 32,  32 },
    {236, 226, 225, 226, 123, 236, 251, 225, 108, 126},
    {226, 251, 225, 32,  97,  97,  225, 225, 127, 32 },
    {226, 226, 124, 32,  126, 226, 226, 124, 32,  126},
};

__attribute__((interrupt_norecurse, used)) static void irq_handler(void)
{
    if (PIA1.pbctl & 0x80)
    {
        (void)PIA1.portb;
        if (audio_ticks != 0)
        {
            audio_ticks--;
            if (audio_ticks == 0)
                VIA.acr = 0;
        }
    }
}

__attribute__((naked)) void irq_entry(void)
{
    /* On entry, the stack contains Y X A P (in that order). */
    __asm__ volatile(
        "pla\n"
        "tay\n"
        "pla\n"
        "tax\n"
        "pla\n"
        "jmp irq_handler\n");
}

static void sound(uint8_t shift, uint8_t freq, uint8_t ticks)
{
    asm("sei");
    VIA.sr = shift;
    VIA.t2_lo = freq;
    VIA.acr = 0x10;
    audio_ticks = ticks;
    asm("cli");
}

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

static void wait_for_vsync_2(void)
{
    wait_for_vsync();
    wait_for_vsync();
}

static void wait_for_vsync_4(void)
{
    wait_for_vsync_2();
    wait_for_vsync_2();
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
    uint8_t x = ++seed;
    uint8_t l = x >> 4;
    uint8_t r = x & 15;

    static const uint8_t s[16] = {
        12, 5, 6, 11, 9, 0, 10, 13, 3, 14, 15, 8, 4, 7, 1, 2};

    l ^= s[r];
    r ^= s[l ^ 3];
    l ^= s[r ^ 7];
    r ^= s[l ^ 11];

    return (l << 4) | r;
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
    volatile uint8_t* p = find_char(x, y);
    for (;;)
    {
        uint8_t c = *s++;
        if (!c)
            break;
        *p++ = ascii_to_screencode(c);
    }
}

static void put_raw_string(uint8_t x, uint8_t y, const char* s)
{
    volatile uint8_t* p = find_char(x, y);
    for (;;)
    {
        uint8_t c = *s++;
        if (!c)
            break;
        *p++ = c;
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

static void put_digit(uint8_t x, uint8_t y, uint8_t digit)
{
    static const uint8_t number_font[160] =
        "\x00\x00\x3C\x7E\x66\x66\x66\x6E\x76\x66\x66\x66\x7E\x3C\x00\x00"
        "\x00\x00\x18\x18\x38\x38\x18\x18\x18\x18\x18\x18\x7E\x7E\x00\x00"
        "\x00\x00\x3C\x7E\x66\x66\x0C\x0C\x18\x18\x30\x30\x7E\x7E\x00\x00"
        "\x00\x00\x7E\x7E\x0C\x0C\x18\x18\x0C\x0C\x66\x66\x7E\x3C\x00\x00"
        "\x00\x00\x0C\x0C\x1C\x1C\x3C\x3C\x6C\x6C\x7E\x7E\x0C\x0C\x00\x00"
        "\x00\x00\x7E\x7E\x60\x60\x7C\x7E\x06\x06\x06\x66\x7E\x3C\x00\x00"
        "\x00\x00\x1C\x3C\x70\x60\x60\x7C\x7E\x66\x66\x66\x7E\x3C\x00\x00"
        "\x00\x00\x7E\x7E\x06\x06\x0C\x0C\x18\x18\x30\x30\x30\x30\x00\x00"
        "\x00\x00\x3C\x7E\x66\x66\x3C\x3C\x66\x66\x66\x66\x7E\x3C\x00\x00"
        "\x00\x00\x3C\x7E\x66\x66\x7E\x3E\x06\x06\x06\x0E\x3C\x38\x00\x00";

    for (uint8_t yy = 0; yy != 16; yy++)
    {
        uint8_t row = number_font[digit * 16 + yy];
        for (uint8_t xx = 0; xx != 8; xx++)
        {
            *find_char(x + xx, y) = (row & 0x80) ? 0xa0 : 0x20;
            row <<= 1;
        }
        y++;
        wait_for_vsync();
    }
}

static void put_number(uint8_t x, uint8_t y, uint16_t value)
{
    static const uint8_t digit_freqs[] = {0xee, 0xd2, 0xbc, 0xb1};

    x += 8 * 3;

    for (uint8_t i = 0; i != 4; i++)
    {
        sound(0x15, digit_freqs[i], 15);
        put_digit(x, y, value % 10);
        value /= 10;
        x -= 8;
    }
}

static bool probe_key(uint8_t row, uint8_t mask)
{
    PIA1.porta = row;
    return !(PIA1.portb & mask);
}

static void update_direction(void)
{
    if (graphics_keyboard ? probe_key(3, 0x01) : probe_key(4, 0x02))
    {
        if (direction != DOWN)
            direction = UP;
    }
    else if (graphics_keyboard ? probe_key(4, 0x01) : probe_key(3, 0x01))
    {
        if (direction != RIGHT)
            direction = LEFT;
    }
    else if (graphics_keyboard ? probe_key(5, 0x01) : probe_key(2, 0x02))
    {
        if (direction != UP)
            direction = DOWN;
    }
    else if (graphics_keyboard ? probe_key(4, 0x02) : probe_key(3, 0x02))
    {
        if (direction != LEFT)
            direction = RIGHT;
    }
}

static void wait(uint8_t ticks)
{
    while (ticks--)
        wait_for_vsync();
}

static void clear_byte(volatile uint8_t* ptr)
{
    if ((*ptr == 32) || (*ptr == ascii_to_screencode('.')))
        return;
    *ptr = ' ';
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

    /* Install the interrupt handler for audio. This also uninstalls the MOS
     * handler. */
    asm("sei");
    IRQV = irq_entry;
    VIA.ier = 0b01111111; /* disable external interrupt generation */
    VIA.ifr = 0b01111111; /* clear pending interrupt flags */
    PIA1.pactl &= 0b11111110;
    PIA2.pactl &= 0b11111110;
    PIA1.pbctl |= 0b00000001; /* enable vsync interrupts */
    asm("cli");

    stars();
    put_logo(11, 10);
    put_raw_string(14, 17, "\x6c\x62\x7b");
    put_raw_string(14, 18, "\xe1\x97\x61");
    put_raw_string(14, 19, "\x7c\xe2\x7e");
    put_string(13, 20, "a s d");

    for (;;)
    {
        /* Wait for the user to press W; use this to detect the keyboard type.
         */
        for (;;)
        {
            if (probe_key(3, 0x01))
            {
                graphics_keyboard = true;
                break;
            }
            else if (probe_key(4, 0x02))
            {
                graphics_keyboard = false;
                break;
            }
        }

        /* Start sequence. */
        memset((void*)VRAM, ' ', 0x400);
        scroll_position = 0;
        scroll_by(0);

        stars();
        *find_char(16, 15) = 0x51;

        for (uint8_t i = 0; i != 3; i++)
        {
            *find_char(14 + i * 2, 17) = 0x5a;
            sound(0x15, 0xee, 5);
            wait(30);
        }

        for (uint8_t i = 0; i != 4; i++)
            *find_char(14 + i * 2, 17) = 0x20;
        sound(0x15, 0x76, 5);
        wait(5);

        direction = UP;
        uint16_t score = 0;
        for (;;)
        {
            wait_for_vsync_2();
            sound(0x15, direction_freqs[direction], 1);

            uint8_t old_direction = direction;
            update_direction();

            *find_char(16, 15) =
                direction_chars[(old_direction << 2) | direction];
            scroll_by(direction_offsets[direction]);

            volatile uint8_t* p = find_char(16, 15);
            if ((*p != ' ') && (*p != ascii_to_screencode('.')))
                break;
            *p = 0x51;

            score++;
        }

        for (uint8_t i = 0; i != 5; i++)
        {
            volatile uint8_t* p = find_char(16, 15);
            *p = ' ';
            wait_for_vsync_4();
            *p = 0x51;
            wait_for_vsync_4();
        }

        seed = 0;
        do
        {
            uint8_t x = random();
            clear_byte(VRAM + 0x000 + x);
            clear_byte(VRAM + 0x100 + x);
            clear_byte(VRAM + 0x200 + x);
            clear_byte(VRAM + 0x300 + x);
            if (!(seed & 0x07))
            {
                sound(0x15, random(), 1);
                seed--;
                wait_for_vsync();
            }
        } while (seed);

        for (uint8_t i = 0; i != 20; i++)
            wait_for_vsync();

        put_number(0, 8, score);
    }
}
