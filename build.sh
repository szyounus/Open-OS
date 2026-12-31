#!/bin/sh
set -e
CFLAGS="-target x86_64-unknown-windows -ffreestanding -fshort-wchar -mno-red-zone -Wall -Wextra -Werror"
for f in main keyboard font; do
    clang $CFLAGS -c $f.c -o $f.o
done
lld-link -subsystem:efi_application -nodefaultlib -entry:efi_main main.o keyboard.o font.o -out:BOOTX64.EFI
mkdir -p esp/EFI/BOOT
cp BOOTX64.EFI esp/EFI/BOOT/
echo "Built esp/EFI/BOOT/BOOTX64.EFI successfully."