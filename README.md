# Intel 8080 Assembler, Disassembler and Emulator in C.

## Status

- [x] Assembler
- [x] Disassembler
- [ ] Emulator

## Usage

```
Usage:
  i8080ade -a | --assemble <input.asm> <output.bin> Assemble a source file
  i8080ade -d | --disassemble <input.bin>           Disassemble a binary file
  i8080ade      --dump=MODE <input.asm>             Print an intermediate stage and exit
  i8080ade -h | --help                              Show this help

Dump modes: tokens, parsed, diagnostics, diagnostics-raw
```

## License

This project is licensed under [MIT LICENSE](LICENSE).
