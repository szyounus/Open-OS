#!/bin/sh
set -e
sh build.sh
[ -f OVMF_VARS.fd ] || cp /usr/share/edk2/ovmf/OVMF_VARS.fd ./OVMF_VARS.fd
qemu-system-x86_64 -m 512M \
  -drive if=pflash,format=raw,readonly=on,file=/usr/share/edk2/ovmf/OVMF_CODE.fd \
  -drive if=pflash,format=raw,file=./OVMF_VARS.fd \
  -drive format=raw,file=fat:rw:esp \
  -net none