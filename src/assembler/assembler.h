#ifndef ASSEMBLER_H
#define ASSEMBLER_H

#include <stdbool.h>

enum DumpMode {
  DUMP_NONE,
  DUMP_TOKENS,
  DUMP_PARSED,
  DUMP_DIAGNOSTICS,
  DUMP_DIAGNOSTICS_RAW,
};

bool assemble_file(const char *in, const char *out, enum DumpMode dump_mode);

#endif
