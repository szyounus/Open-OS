# Open OS 
A hobby x86_64 UEFI based Bootloader and future Kernel + OS. 

# Status
Currently it can only take keyboard inputs, that too Alphabets(Lowercase and Uppercase) + Symbols, but doesn't work with the numpad.

# Features
1. Boots using UEFI for x86_64
2. Text Output of 8x8 font and 2x size.
3. Takes input from PS/2 Keyboard input

# Requirements
- `clang`
- `lld` (provides `lld-link`)
- `qemu-system-x86`
- OVMF (UEFI firmware for QEMU)

On Fedora:

```sh
sudo dnf install clang lld qemu-system-x86 edk2-ovmf
```

# Building and Running
> [!IMPORTANT]
> These steps are only tested on Linux (Fedora on WSL).

```sh
sh build.sh   # build only
sh run.sh     # build, then run in QEMU
```
OVMF must be at `/usr/share/edk2/ovmf/`,since `run.sh` expects it there (Fedora's location). On other
distributions, edit the path in `run.sh`.

Press **Esc** to shut down.

# Booting from a USB
> [!CAUTION]
> Formatting erases everything on the USB stick. Back up anything important first.

1. Get a USB and format it to FAT32 (Your data will be lost, so verify if there's anything
2. important and backup it from the USB).\
3. Then copy the BOOTX64.EFI file to EFI/BOOT/ folder in the USB.\
4. Disable Secure Boot in your BIOS/UEFI settings.
5. Ensure the EFI/BOOT/BOOTX64.EFI is not in any other subdirectory.\
> [!WARNING]
> If Windows on your device uses BitLocker, have your recovery key ready
> before changing Secure Boot.

## How it works

The project is a single UEFI application (`BOOTX64.EFI`) that acts as both
bootloader and a very small "kernel".

### Boot flow

1. **Firmware starts.** The computer's UEFI firmware looks for
   `EFI/BOOT/BOOTX64.EFI` on a FAT-formatted disk and then loads it.
2. **Entry point.** The firmware calls `efi_main` (in `main.c`).
3. **Find the screen.** The program asks the firmware for the Graphics Output
   Protocol (GOP) and reads the framebuffer address, resolution and
   pixels-per-row.
4. **Leave the firmware.** It fetches the memory map and calls
   `ExitBootServices`. If the call fails because the map changed, it fetches
   the map again and retries. After this, the program owns the machine and the
   firmware's boot services are gone.
5. **Draw.** The screen is cleared and text is drawn by writing pixels
   directly into the framebuffer.
6. **Main loop.** The program polls the PS/2 keyboard forever. Each key press
   is translated to a character and printed/drawn on screen.

### Components

| File | Role |
|---|---|
| `main.c` | Entry point, screen setup, pixel drawing, main loop |
| `efi.h` | Few hand-written UEFI definitions (tables, GOP, GUIDs) |
| `keyboard.c / .h` | Reads PS/2 scancodes and converts them to characters |
| `font.c / .h` | 8x8 bitmap font (letters A-Z , a-z, 0-9, and a few Special Characters) |
| `io.h` | Port I/O helper (`inb`) |
| `build.sh` | Compiles and links the EFI binary |
| `run.sh` | Builds, then runs it in QEMU with OVMF firmware |

### Text Drawing on Screen

Each character is an 8x8 bitmap, stored as 8 bytes (one per row, one bit per
pixel). The program draws each set bit as a 2x2 block of pixels, so a glyph is
16x16 pixels, with 20 pixels between characters and 24 between lines. Lines
wrap at the right edge, and the screen is cleared when the text reaches the
bottom. The scancodes for a key press and release are shown on the right bottomm part of the screen.

### Keyboard input

The keyboard is read directly from the PS/2 controller: port `0x64` says
whether a byte is waiting, and port `0x60` holds the scancode. Key Presses and Releases are both shown on screen, and a lookup table converts scancodes to characters.

### Current limitations

- Numpad is not usable.
- No arrow keys.
- Backspacing on the beginning of a line will get to the line before it but at the end even if there wasn't anything typed there.
- Any keyboards that are USB connected won't work since, BootServices are exited and no USB keyboard is being loaded. So only those with PC/2 (which most built-in laptop keyboard are) can be used.
- No interrupts, memory management or separate kernel yet.

## Acknowledgements and References

- [UEFI Specification](https://uefi.org/specifications), the source for the
  structures, GUIDs and calling convention in `efi.h`.
- [EDK II (TianoCore)](https://github.com/tianocore/edk2) was used as a
  reference for UEFI definitions (BSD-2-Clause-Patent).
- [OVMF](https://github.com/tianocore/edk2/tree/master/OvmfPkg) is the UEFI
  firmware used to run the project in QEMU.
- [QEMU](https://www.qemu.org/), used for testing.