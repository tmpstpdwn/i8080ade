#ifndef DIAGNOSTICS_H
#define DIAGNOSTICS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#include "lexer.h"
#include "util/slice.h"
#include "source.h"

enum DiagKind {
  DIAG_UNRECOGNISED_CHAR,
  DIAG_LABEL_IS_MNEMONIC,
  DIAG_LABEL_IS_REGISTER,
  DIAG_INVALID_LABEL_NAME,
  DIAG_EXPECTED_MNEMONIC,
  DIAG_INCOMPLETE_INSTRUCTION,
  DIAG_EXPECTED_COMMA,
  DIAG_MALFORMED_NUMBER,
  DIAG_EXPECTED_NUMBER_OR_LABEL,
  DIAG_EXPECTED_NUMBER,
  DIAG_EXPECTED_REGISTER,
  DIAG_TRAILING_TOKENS,
  DIAG_MOV_M_M,
  DIAG_VALUE_OUT_OF_RANGE,
  DIAG_DUPLICATE_LABEL,
  DIAG_PROGRAM_TOO_LARGE,
  DIAG_UNDEFINED_LABEL,
};

enum DiagArgKind {
  ARG_SLICE,
  ARG_NUM,
};

struct DiagArg {
  enum DiagArgKind kind;
  union {
    struct Slice slice;
    uint64_t num;
  };
};

#define DIAG_MAX_ARGS 4

struct Diagnostic {
  enum DiagKind kind;
  struct SourceRange range;
  const char *fmt;
  uint8_t arg_count;
  struct DiagArg args[DIAG_MAX_ARGS];
};

bool diagnostics_add(struct SourceFile *source_file, enum DiagKind kind, struct SourceRange range, const char *fmt, ...);
void diagnostics_print_pretty(struct SourceFile *source_file);
void diagnostics_print_raw(struct SourceFile *source_file);

#endif
