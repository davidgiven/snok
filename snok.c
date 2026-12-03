#include <stdint.h>
#include <string.h>
#include <pet.h>
#include <cbm.h>

#define VRAM ((volatile uint8_t*)0x8000)

#define pet_chrout ((void (*)(uint8_t))0xFFD2)

static void clear_screen(void)
{
    uint8_t i = 0;
    do
    {
        VRAM[i+0x000] = ' ';
        VRAM[i+0x100] = ' ';
        VRAM[i+0x200] = ' ';
        VRAM[i+0x300] = ' ';
    }
    while (--i);
}

int main(int argc, const char* argv[])
{
    clear_screen();
    cbm_k_chrout(14);
}

