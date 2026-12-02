#include <stdio.h>
#include <string.h>

#include "assembler/assembler.h"
#include "disassembler/disassembler.h"

static void print_usage(FILE *out, const char *prog) {
  fprintf(out,
          "Usage:\n"
          "  %s -a | --assemble <input.asm> <output.bin> Assemble a source file\n"
          "  %s -d | --disassemble <input.bin>           Disassemble a binary file\n"
          "  %s --dump=MODE <input.asm>                  Print an intermediate stage and exit\n"
          "  %s -h | --help                              Show this help\n"
          "\n"
          "Dump modes: tokens, parsed, diagnostics, diagnostics-raw\n",
          prog, prog, prog, prog
        );
}

static const char *const dump_mode_names[] = {
  [DUMP_TOKENS]          = "tokens",
  [DUMP_PARSED]          = "parsed",
  [DUMP_DIAGNOSTICS]     = "diagnostics",
  [DUMP_DIAGNOSTICS_RAW] = "diagnostics-raw",
};

static bool parse_dump_mode(const char *s, enum DumpMode *out) {
  size_t n = sizeof dump_mode_names / sizeof *dump_mode_names;
  for (size_t m = 1; m < n; m++) {
    if (!strcmp(s, dump_mode_names[m])) {
      *out = (enum DumpMode)m;
      return true;
    }
  }
  return false;
}

int main(int argc, char **argv) {
  const char *opt = argc > 1 ? argv[1] : "";

  if (!strcmp(opt, "-h") || !strcmp(opt, "--help")) {
    print_usage(stdout, argv[0]);
    return 0;
  }

  if ((!strcmp(opt, "-a") || !strcmp(opt, "--assemble")) && argc == 4)
    return assemble_file(argv[2], argv[3], DUMP_NONE) ? 0 : 1;
  else if ((!strcmp(opt, "-d") || !strcmp(opt, "--disassemble")) && argc == 3)
    return disassemble_file(argv[2]) ? 0 : 1;
  else if (!strncmp(opt, "--dump=", 7) && argc == 3) {
    enum DumpMode mode;
    if (!parse_dump_mode(opt + 7, &mode)) {
      fprintf(stderr, "unknown dump mode '%s'\n", opt + 7);
      print_usage(stderr, argv[0]);
      return 1;
    }
    return assemble_file(argv[2], NULL, mode) ? 0 : 1;
  }

  print_usage(stderr, argv[0]);
  return 1;
}
