# README_RISCV_CUSTOM

This directory stores the version-specific QEMU integration assets for the custom packed-vector and matrix extensions.

## Target QEMU version

- Upstream source tree: `software/qemu-upstream/qemu-6.2.0`
- Built target: `riscv64-softmmu`
- Verified build artifact: `software/qemu-upstream/qemu-6.2.0/build-custom/qemu-system-riscv64`

## Real patch status

The project-local templates have been converged to the real QEMU 6.2.0 patch and the upstream tree was patched in these files:

- `target/riscv/cpu.h`
- `target/riscv/helper.h`
- `target/riscv/meson.build`
- `target/riscv/translate.c`
- `target/riscv/op_helper.c`
- `target/riscv/customext.decode`
- `target/riscv/insn_trans/trans_custom.c.inc`

## Build command used

```bash
cd software/qemu-upstream/qemu-6.2.0
mkdir -p build-custom
cd build-custom
../configure --target-list=riscv64-softmmu --disable-werror
ninja -j$(nproc)
./qemu-system-riscv64 --version
```

## Runtime validation command used

```bash
riscv64-linux-gnu-gcc -march=rv64gc -mabi=lp64d -mcmodel=medany -nostdlib -nostartfiles \
  -ffreestanding -fno-pic -fno-pie -no-pie -static -O2 \
  -Isoftware/sdk/include \
  test/qemu_runtime_start.S test/qemu_runtime_custom_ext.c \
  -Wl,-T,test/qemu_runtime.ld -Wl,--build-id=none \
  -o test/qemu_runtime_custom_ext.elf

cd software/qemu-upstream/qemu-6.2.0/build-custom
./qemu-system-riscv64 -machine virt -cpu rv64 -nographic -bios none \
  -kernel /mnt/c/Users/CEG/Downloads/RISC_V/RISC_V/test/qemu_runtime_custom_ext.elf
```

## Validation boundary

Verified in this repository state:

- source-tree patch integration in QEMU 6.2.0
- successful `riscv64-softmmu` build
- patched binary startup via `--version`
- bare-metal runtime execution of custom vector instructions
- bare-metal runtime execution of matrix load / store / MAC instructions

## Asset notes

The files under `software/qemu/target/riscv/` are patch assets for QEMU 6.2.0, not a standalone QEMU tree. They mirror the exact changes that were needed in the upstream build tree.
