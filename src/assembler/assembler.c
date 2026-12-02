#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "source.h"
#include "lexer.h"
#include "diagnostics.h"
#include "parser.h"
#include "labels.h"
#include "assembler.h"

#include "i8080/i8080.h"
#include "util/vector.h"
#include "util/file.h"

static bool assemble(struct SourceFile *source_file, struct Vector *buffer) {
  if (!source_file || !buffer) return false;

  for (size_t i = 0; i < vector_len(source_file->parsed_items); i++) {
    struct ParsedItem *p = vector_get_elem(source_file->parsed_items, i);

    switch (p->type) {
      case PARSED_INSTR: {
        uint8_t size = i8080_instr_size(p->instr.enc_t);
        struct I8080Instr instr = {
          p->instr.opcode, p->instr.enc_t, p->instr.reg1.value,
          p->instr.reg2.value, p->instr.number.value, size
        };
        struct I8080Bytes bytes;
        i8080_encode_instr(instr, &bytes);
        for (uint8_t b_i = 0; b_i < bytes.size; b_i++) {
          if (!vector_append(buffer, &bytes.bytes[b_i])) return false;
        }
        break;
      }
      default:
        break;
    }

  }

  return vector_len(buffer) > 0;
}

static bool assemble_source(const char *file_text, const char *file_name, struct Vector *buffer, enum DumpMode dump_mode) {
  if (!file_text || !file_name) return false;

  bool ret = true;

  struct SourceFile *source_file = source_file_new(file_name, file_text);
  if (!source_file) return false;

  lexer_tokenize(source_file);
  if (vector_len(source_file->tokens) == 0) {
    printf("No tokens found!!!\n");
    ret = false;
    goto end;
  }
  if (dump_mode == DUMP_TOKENS) {
    lexer_print_tokens(source_file);
    goto end;
  }

  parser_parse(source_file);
  labels_build_table(source_file);
  labels_resolve_all(source_file);
  parser_validate(source_file);

  if (dump_mode != DUMP_NONE) {
    switch (dump_mode) {
      case DUMP_PARSED:
        parser_print_items(source_file);
        break;
      case DUMP_DIAGNOSTICS:
        diagnostics_print_pretty(source_file);
        break;
      case DUMP_DIAGNOSTICS_RAW:
        diagnostics_print_raw(source_file);
        break;
      default:
        break;
    }
    goto end;
  }

  if (vector_len(source_file->diagnostics)) {
    diagnostics_print_pretty(source_file);
    ret = false;
  } else {
    ret = assemble(source_file, buffer);
  }

end:
  source_file_free(source_file);
  return ret;
}

bool assemble_file(const char *in, const char *out, enum DumpMode dump_mode) {
  if (!in || (dump_mode == DUMP_NONE && !out)) return false;
  if (!strlen(in) || (dump_mode == DUMP_NONE && !strlen(out))) return false;

  char *text = file_read(in);
  if (!text) {
    fprintf(stderr, "Error: cannot read '%s'\n", in);
    return false;
  }

  struct Vector *buf = NULL;

  if (dump_mode == DUMP_NONE) {
    buf = vector_new(sizeof(uint8_t));
    if (!buf) {
      fprintf(stderr, "Error: out of memory\n");
      free(text);
      return false;
    }
  }
  
  bool ok = assemble_source(text, in, buf, dump_mode);
  if (ok && dump_mode == DUMP_NONE) {
    if (file_write(out, vector_get_data(buf), vector_len(buf))) {
      printf("Written to %s\n", out);
    } else {
      fprintf(stderr, "Error: cannot write '%s'\n", out);
      ok = false;
    }
  }

  free(text);
  vector_free(buf);
  return ok;
}
