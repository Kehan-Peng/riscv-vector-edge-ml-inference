# QEMU 6.2.0 patch hunk for target/riscv/meson.build.
# Add the extra decoder beside insn16.decode and insn32.decode.

gen = [
  decodetree.process('insn16.decode', extra_args: ['--static-decode=decode_insn16', '--insnwidth=16']),
  decodetree.process('insn32.decode', extra_args: '--static-decode=decode_insn32'),
  decodetree.process('customext.decode', extra_args: '--static-decode=decode_customext'),
]
