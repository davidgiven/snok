#include <stdint.h>
#include <string.h>

#define VRAM ((uint8_t*)0x8000)

int main(int argc, const char* argv[])
{
    memset(VRAM, ' ', 0x400);
}

