// main.c - UEFI bootloader + bare-metal renderer & keyboard input
#include "efi.h"
#include "io.h"
#include "keyboard.h"
#include "font.h"


// 1. Bare-Metal CPU Port I/O (Inline Assembly)
static inline void cli(void)
{
    __asm__ volatile("cli");
}

// 3. Terminal State & Pixel Drawing Engine
typedef struct
{
    uint32_t *fb;
    uint32_t width;
    uint32_t height;
    uint32_t pitch;
    uint32_t cursor_x;
    uint32_t cursor_y;
    uint32_t color;
} Terminal;

void clear_screen(Terminal *t, uint32_t bg_color)
{
    for (uint32_t y = 0; y < t->height; y++)
    {
        for (uint32_t x = 0; x < t->width; x++)
        {
            t->fb[y * t->pitch + x] = bg_color;
        }
    }
    t->cursor_x = 30;
    t->cursor_y = 30;
}

void draw_glyph(Terminal *t, const uint8_t glyph[8])
{
    // Horizontal wrap (2x scale = 16x16 px glyphs)
    if (t->cursor_x + 20 >= t->width)
    {
        t->cursor_x = 20;
        t->cursor_y += 24;
    }

    // Vertical wrap
    if (t->cursor_y + 20 >= t->height)
    {
        clear_screen(t, 0x00101820);
    }

    for (int row = 0; row < 8; row++)
    {
        for (int col = 0; col < 8; col++)
        {
            if (glyph[row] & (0x80 >> col))
            {
                int px = t->cursor_x + (col * 2);
                int py = t->cursor_y + (row * 2);
                t->fb[py * t->pitch + px] = t->color;
                t->fb[py * t->pitch + (px + 1)] = t->color;
                t->fb[(py + 1) * t->pitch + px] = t->color;
                t->fb[(py + 1) * t->pitch + (px + 1)] = t->color;
            }
        }
    }

    t->cursor_x += 20;
}

// Draw one character: handles newline, space and unknown characters safely.
void put_char(Terminal *t, char c)
{
    if (c == '\n')
    {
        t->cursor_x = 20;
        t->cursor_y += 24;
        return;
    }
    if (c == ' ')
    {
        t->cursor_x += 20;
        return;
    }
    const uint8_t *glyph = font_lookup[(uint8_t)c];
    if (glyph != NULL)
    {
        draw_glyph(t, glyph);
    }
}

// Draw a whole string at the current cursor position.
void draw_string(Terminal *t, const char *s)
{
    while (*s)
    {
        put_char(t, *s);
        s++;
    }
}

// Width in pixels. Only count characters that put_char will actually
// advance for (space, or something that has a glyph).
static uint32_t text_width(const char *s)
{
    uint32_t n = 0;
    for (; *s; s++)
    {
        if (*s == ' ' || font_lookup[(uint8_t)*s] != NULL)
        {
            n++;
        }
    }
    return n ? n * 20 - 4 : 0;
}

void draw_string_centered(Terminal *t, const char *s)
{
    uint32_t w = text_width(s);
    if (w > t->width)
        w = t->width; // avoid underflow on tiny screens

    t->cursor_x = (t->width - w) / 2;
    t->cursor_y = (t->height - 16) / 2;
    draw_string(t, s);
    t->cursor_x = 20;
    t->cursor_y = 20;
}

static char hex_val(uint8_t nibble)
{
    return (nibble < 10) ? (char)('0' + nibble) : (char)('A' + (nibble - 10));
}

void displaykeycode(Terminal *t, uint8_t scancode)
{

    uint32_t temp_cursor_x = t->cursor_x;
    uint32_t temp_cursor_y = t->cursor_y;
    t->cursor_x = t->width - (t->width) / 6;
    t->cursor_y = t->height - 50;

    for (uint32_t y = 0; y < 28; y++)
    {
        for (uint32_t x = 0; x < 114; x++)
        {
            t->fb[(t->cursor_y + y) * t->pitch + t->cursor_x + x] = 0x00111820;
        }
    }

    char buf[5];
    buf[0] = '0';
    buf[1] = 'x';
    buf[2] = hex_val((scancode >> 4) & 0x0F);
    buf[3] = hex_val(scancode & 0x0F);
    buf[4] = '\0';

    for (size_t i = 0; i < (sizeof(buf) - 1); i++)
    {
        put_char(t, buf[i]);
    }
    t->cursor_x = temp_cursor_x;
    t->cursor_y = temp_cursor_y;
}

void clear_char_backspace(Terminal *t)
{

    if(t->cursor_x < 30)
    {
        if(t->cursor_y <= 30)
            return;
        t->cursor_x = t->width-20;
        t->cursor_y-=24;
    }
    t->cursor_x-=20;
    for(int row = 0; row<8;row++)
    {
        for(int col = 0; col < 8; col++)
        {
            int px = t->cursor_x + (col * 2);
            int py = t->cursor_y + (row * 2);
            t->fb[py * t->pitch + px] = 0x00101820;
            t->fb[py * t->pitch + (px + 1)] = 0x00101820;
            t->fb[(py + 1) * t->pitch + px] = 0x00101820;
            t->fb[(py + 1) * t->pitch + (px + 1)] = 0x00101820;
        }
    }
    
}

// 4. UEFI Entry Point
EFI_STATUS EFIAPI efi_main(EFI_HANDLE ImageHandle, EFI_SYSTEM_TABLE *SystemTable)
{
    EFI_BOOT_SERVICES *bs = SystemTable->BootServices;

    // A. Discover Framebuffer via UEFI GOP
    EFI_GUID gop_guid = EFI_GRAPHICS_OUTPUT_PROTOCOL_GUID;
    EFI_GRAPHICS_OUTPUT_PROTOCOL *gop = NULL;
    EFI_STATUS status = bs->LocateProtocol(&gop_guid, NULL, (void **)&gop);
    if (status != EFI_SUCCESS || gop == NULL || gop->Mode == NULL || gop->Mode->Info == NULL)
    {
        return status;
    }

    Terminal term = {
        .fb = (uint32_t *)(uintptr_t)gop->Mode->FrameBufferBase,
        .width = gop->Mode->Info->HorizontalResolution,
        .height = gop->Mode->Info->VerticalResolution,
        .pitch = gop->Mode->Info->PixelsPerScanLine,
        .cursor_x = 30,
        .cursor_y = 30,
        .color = 0x0000FF88 // Mint green
    };

    // B. Obtain Memory Map & Shut Down UEFI Boot Services
    static uint8_t mem_map[65536];
    uint64_t map_size = 0;
    uint64_t map_key = 0;
    uint64_t desc_size = 0;
    uint32_t desc_ver = 0;

    status = EFI_BUFFER_TOO_SMALL;
    for (int attempt = 0; attempt < 8; attempt++)
    {
        map_size = sizeof(mem_map);
        status = bs->GetMemoryMap(&map_size, mem_map, &map_key, &desc_size, &desc_ver);
        if (status == EFI_BUFFER_TOO_SMALL)
        {
            continue;
        }
        if (status != EFI_SUCCESS)
        {
            return status;
        }

        status = bs->ExitBootServices(ImageHandle, map_key);
        if (status == EFI_SUCCESS)
        {
            break;
        }
    }

    if (status != EFI_SUCCESS)
    {
        return status; // Boot services are still active, so returning cleanly is safe
    }

    // BARE-METAL EXECUTION STARTS HERE
    cli();
    clear_screen(&term, 0x00101820);
    draw_string_centered(&term, "HELLO WORLD");

    // C. Main loop: poll the PS/2 keyboard forever (never return after ExitBootServices until esc is pressed)
    while (1)
    {
        uint8_t scancode = poll_keyboard();
        if (scancode != 0)
        {
            displaykeycode(&term, scancode);
            char c = translate_code(scancode);
            if (c == 27)
            {
                SystemTable->RuntimeServices->ResetSystem(
                    EFI_RESET_SHUTDOWN, EFI_SUCCESS, 0, NULL);
            }
            if(c=='\b')
            {
                clear_char_backspace(&term);
            }
            else if (c != '\0')
            {
                put_char(&term, c);
            }
        }
        else
        {
            __asm__ volatile("pause");
        }
    }
}