#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "assembler/diagnostics.h"
#include "assembler/lexer.h"
#include "assembler/source.h"
#include "util/slice.h"
#include "util/vector.h"

struct Expected {
  enum TokenKind kind;
  const char *text;
};

struct LexerTest {
  const char *in;
  struct Expected *exp;
  size_t exp_count;
};

#define COUNT(a) (sizeof(a) / sizeof((a)[0]))

#define TEST(input, ...) \
  { \
    .in = input, \
    .exp = (struct Expected[]){__VA_ARGS__}, \
    .exp_count = COUNT(((struct Expected[]){__VA_ARGS__})) \
  }

#define TEST_EMPTY(input) { .in = input, .exp = NULL, .exp_count = 0 }

#define T_ID(s)    {TK_IDENT,   s}
#define T_NUM(s)   {TK_NUM,     s}
#define T_PUNCT(s) {TK_PUNCT,   s}
#define T_BAD(s)   {TK_INVALID, s}
#define T_NL       {TK_NEWLINE, NULL}

static const struct LexerTest tests[] = {
  TEST_EMPTY(""),
  TEST_EMPTY("\n"),
  TEST_EMPTY("\n\n\n"),
  TEST_EMPTY(" "),
  TEST_EMPTY("   \t  "),
  TEST_EMPTY("\r"),
  TEST_EMPTY("\r\n"),
  TEST_EMPTY("\r\n\r\n"),
  TEST_EMPTY("\r\r\n\t \r"),
  TEST_EMPTY(" \n \n \n"),
  TEST_EMPTY("\t\n\t\n"),
  TEST_EMPTY("; comment"),
  TEST_EMPTY(";"),
  TEST_EMPTY(";\n"),
  TEST_EMPTY(";;;;\n"),
  TEST_EMPTY("; a\n; b\n; c\n"),
  TEST_EMPTY("\n; c\n\n"),
  TEST_EMPTY("   ; c   \n   \n"),
  TEST_EMPTY("\n\n   \n\t\n; x\n\n"),
  TEST_EMPTY("\r\n; x\r\n\r\n"),
  TEST_EMPTY("; @#$%:,123\x7F\xFF\r\n"),
  TEST_EMPTY("\t; tab comment\r"),

  TEST("A",              T_ID("A"), T_NL),
  TEST("_",              T_ID("_"), T_NL),
  TEST("___",            T_ID("___"), T_NL),
  TEST("_0",             T_ID("_0"), T_NL),
  TEST("0",              T_NUM("0"), T_NL),
  TEST("9",              T_NUM("9"), T_NL),
  TEST("NOP",            T_ID("NOP"), T_NL),
  TEST("NOP\n",          T_ID("NOP"), T_NL),
  TEST("NOP\n\n\n",      T_ID("NOP"), T_NL),
  TEST("\nNOP",          T_ID("NOP"), T_NL),
  TEST("\n\n\nNOP\n",    T_ID("NOP"), T_NL),
  TEST("   NOP   ",      T_ID("NOP"), T_NL),
  TEST("NOP ; c",        T_ID("NOP"), T_NL),
  TEST("NOP;c",          T_ID("NOP"), T_NL),
  TEST("NOP;c\n",        T_ID("NOP"), T_NL),
  TEST("NOP\r\n",        T_ID("NOP"), T_NL),
  TEST("NOP\r",          T_ID("NOP"), T_NL),
  TEST("\r\nNOP\r\n",    T_ID("NOP"), T_NL),
  TEST("\r\r\rNOP",      T_ID("NOP"), T_NL),
  TEST("NOP\rHLT",       T_ID("NOP"), T_ID("HLT"), T_NL),
  TEST("NOP\r;c\nHLT",   T_ID("NOP"), T_NL, T_ID("HLT"), T_NL),
  TEST("255",            T_NUM("255"), T_NL),
  TEST(":",              T_PUNCT(":"), T_NL),
  TEST(",",              T_PUNCT(","), T_NL),
  TEST("@",              T_BAD("@"), T_NL),

  TEST("NOP\nHLT\n",                T_ID("NOP"), T_NL, T_ID("HLT"), T_NL),
  TEST("NOP\nHLT\nNOP\n",           T_ID("NOP"), T_NL, T_ID("HLT"), T_NL, T_ID("NOP"), T_NL),
  TEST("NOP\n\nHLT\n",              T_ID("NOP"), T_NL, T_ID("HLT"), T_NL),
  TEST("NOP\n\n\n\nHLT",            T_ID("NOP"), T_NL, T_ID("HLT"), T_NL),
  TEST("NOP\n   \n\t\nHLT\n",       T_ID("NOP"), T_NL, T_ID("HLT"), T_NL),
  TEST("NOP\n \n \nHLT\n \n",       T_ID("NOP"), T_NL, T_ID("HLT"), T_NL),
  TEST("NOP\n; comment\nHLT\n",     T_ID("NOP"), T_NL, T_ID("HLT"), T_NL),
  TEST("NOP ; c\n; d\nHLT",         T_ID("NOP"), T_NL, T_ID("HLT"), T_NL),
  TEST("NOP\r\n\r\nHLT\r\n",        T_ID("NOP"), T_NL, T_ID("HLT"), T_NL),
  TEST("NOP\n\r\n\r\nHLT",          T_ID("NOP"), T_NL, T_ID("HLT"), T_NL),
  TEST("\n\nNOP\n\n\nHLT\n\n\n",    T_ID("NOP"), T_NL, T_ID("HLT"), T_NL),
  TEST(";NOP\nHLT\n",               T_ID("HLT"), T_NL),
  TEST("NOP\n;HLT",                 T_ID("NOP"), T_NL),
  TEST(",\n,\n",                    T_PUNCT(","), T_NL, T_PUNCT(","), T_NL),
  TEST("NOP;a\r\nHLT;b",            T_ID("NOP"), T_NL, T_ID("HLT"), T_NL),
  TEST("@\n#\n",                    T_BAD("@"), T_NL, T_BAD("#"), T_NL),
  TEST("@\n\n#",                    T_BAD("@"), T_NL, T_BAD("#"), T_NL),

  TEST("MOV A,B\n",         T_ID("MOV"), T_ID("A"), T_PUNCT(","), T_ID("B"), T_NL),
  TEST("MOV A, B\n",        T_ID("MOV"), T_ID("A"), T_PUNCT(","), T_ID("B"), T_NL),
  TEST("MOV A , B\n",       T_ID("MOV"), T_ID("A"), T_PUNCT(","), T_ID("B"), T_NL),
  TEST("MOV\tA,\tB",        T_ID("MOV"), T_ID("A"), T_PUNCT(","), T_ID("B"), T_NL),
  TEST("mov a,b;c\n",       T_ID("mov"), T_ID("a"), T_PUNCT(","), T_ID("b"), T_NL),
  TEST("mov a,b ;c\n",      T_ID("mov"), T_ID("a"), T_PUNCT(","), T_ID("b"), T_NL),
  TEST("mov a,;b\n",        T_ID("mov"), T_ID("a"), T_PUNCT(","), T_NL),
  TEST("MVI A, 0x1F\n",     T_ID("MVI"), T_ID("A"), T_PUNCT(","), T_NUM("0x1F"), T_NL),
  TEST("MVI A, 0b101 ; x\n",T_ID("MVI"), T_ID("A"), T_PUNCT(","), T_NUM("0b101"), T_NL),
  TEST("LXI H, 0o17\n",     T_ID("LXI"), T_ID("H"), T_PUNCT(","), T_NUM("0o17"), T_NL),
  TEST("LXI H,0x1234;c\n",  T_ID("LXI"), T_ID("H"), T_PUNCT(","), T_NUM("0x1234"), T_NL),
  TEST("JMP loop\n",        T_ID("JMP"), T_ID("loop"), T_NL),
  TEST("NOP;;;\n",          T_ID("NOP"), T_NL),
  TEST("RST 7\n",           T_ID("RST"), T_NUM("7"), T_NL),

  TEST("start:\n",          T_ID("start"), T_PUNCT(":"), T_NL),
  TEST("start: NOP\n",      T_ID("start"), T_PUNCT(":"), T_ID("NOP"), T_NL),
  TEST("start:NOP\n",       T_ID("start"), T_PUNCT(":"), T_ID("NOP"), T_NL),
  TEST("start:\nNOP\n",     T_ID("start"), T_PUNCT(":"), T_NL, T_ID("NOP"), T_NL),
  TEST("start:;comment\n",  T_ID("start"), T_PUNCT(":"), T_NL),
  TEST("a: b: NOP\n",       T_ID("a"), T_PUNCT(":"), T_ID("b"), T_PUNCT(":"), T_ID("NOP"), T_NL),
  TEST("a:\n\n\nb:\n",      T_ID("a"), T_PUNCT(":"), T_NL, T_ID("b"), T_PUNCT(":"), T_NL),
  TEST("_x1:\n",            T_ID("_x1"), T_PUNCT(":"), T_NL),
  TEST("__a_0_Z__:\n",      T_ID("__a_0_Z__"), T_PUNCT(":"), T_NL),
  TEST(":::\n",             T_PUNCT(":"), T_PUNCT(":"), T_PUNCT(":"), T_NL),
  TEST(",,,\n",             T_PUNCT(","), T_PUNCT(","), T_PUNCT(","), T_NL),
  TEST(",:,:\n",            T_PUNCT(","), T_PUNCT(":"), T_PUNCT(","), T_PUNCT(":"), T_NL),
  TEST("loop1: DCR B\n \
       JNZ loop1\n",
       T_ID("loop1"), T_PUNCT(":"), T_ID("DCR"), T_ID("B"), T_NL,
       T_ID("JNZ"), T_ID("loop1"), T_NL),

  TEST("0x1F\n",      T_NUM("0x1F"), T_NL),
  TEST("0XDEAD\n",    T_NUM("0XDEAD"), T_NL),
  TEST("0b101\n",     T_NUM("0b101"), T_NL),
  TEST("0B101\n",     T_NUM("0B101"), T_NL),
  TEST("0o17\n",      T_NUM("0o17"), T_NL),
  TEST("0O77\n",      T_NUM("0O77"), T_NL),
  TEST("0000\n",      T_NUM("0000"), T_NL),
  TEST("12abc\n",     T_NUM("12abc"), T_NL),
  TEST("0b102\n",     T_NUM("0b102"), T_NL),
  TEST("0x\n",        T_NUM("0x"), T_NL),
  TEST("0xG1\n",      T_NUM("0xG1"), T_NL),
  TEST("ADI 0x0x5\n", T_ID("ADI"), T_NUM("0x0x5"), T_NL),
  TEST("18446744073709551615\n", T_NUM("18446744073709551615"), T_NL),
  TEST("999999999999999999999999999999\n", T_NUM("999999999999999999999999999999"), T_NL),
  TEST("5,6\n",       T_NUM("5"), T_PUNCT(","), T_NUM("6"), T_NL),
  TEST("0x10: NOP\n", T_NUM("0x10"), T_PUNCT(":"), T_ID("NOP"), T_NL),
  TEST("9lives:\n",   T_NUM("9lives"), T_PUNCT(":"), T_NL),
  TEST("12_34\n",     T_NUM("12"), T_ID("_34"), T_NL),
  TEST("0x10_ff\n",   T_NUM("0x10"), T_ID("_ff"), T_NL),
  TEST("0_a\n",       T_NUM("0"), T_ID("_a"), T_NL),
  TEST("0x10;c\n",    T_NUM("0x10"), T_NL),
  TEST("0x10@20\n",   T_NUM("0x10"), T_BAD("@"), T_NUM("20"), T_NL),

  TEST("foo@bar\n",   T_ID("foo"), T_BAD("@"), T_ID("bar"), T_NL),
  TEST("@foo\n",      T_BAD("@"), T_ID("foo"), T_NL),
  TEST("foo@\n",      T_ID("foo"), T_BAD("@"), T_NL),
  TEST("a,b:c@d;e\n", T_ID("a"), T_PUNCT(","), T_ID("b"), T_PUNCT(":"), T_ID("c"), T_BAD("@"), T_ID("d"), T_NL),
  TEST("MVI A, 'x'\n",T_ID("MVI"), T_ID("A"), T_PUNCT(","), T_BAD("'"), T_ID("x"), T_BAD("'"), T_NL),
  TEST("MVI A, +1\n", T_ID("MVI"), T_ID("A"), T_PUNCT(","), T_BAD("+"), T_NUM("1"), T_NL),
  TEST("MVI A, -1\n", T_ID("MVI"), T_ID("A"), T_PUNCT(","), T_BAD("-"), T_NUM("1"), T_NL),
  TEST("JMP $+3\n",   T_ID("JMP"), T_BAD("$"), T_BAD("+"), T_NUM("3"), T_NL),
  TEST(".org 0\n",    T_BAD("."), T_ID("org"), T_NUM("0"), T_NL),

  TEST("@\n",         T_BAD("@"), T_NL),
  TEST("NOP @\n",     T_ID("NOP"), T_BAD("@"), T_NL),
  TEST("@@@\n",       T_BAD("@"), T_BAD("@"), T_BAD("@"), T_NL),
  TEST("!\"#$%&'()*+-./",
       T_BAD("!"), T_BAD("\""), T_BAD("#"), T_BAD("$"), T_BAD("%"),
       T_BAD("&"), T_BAD("'"), T_BAD("("), T_BAD(")"), T_BAD("*"),
       T_BAD("+"), T_BAD("-"), T_BAD("."), T_BAD("/"), T_NL),
  TEST("<=>?@[\\]^`{|}~",
       T_BAD("<"), T_BAD("="), T_BAD(">"), T_BAD("?"), T_BAD("@"),
       T_BAD("["), T_BAD("\\"), T_BAD("]"), T_BAD("^"), T_BAD("`"),
       T_BAD("{"), T_BAD("|"), T_BAD("}"), T_BAD("~"), T_NL),
  TEST("a\vb\fc",     T_ID("a"), T_BAD("\v"), T_ID("b"), T_BAD("\f"), T_ID("c"), T_NL),
  TEST("\x01\x02\x08\x0E\x1F",
       T_BAD("\x01"), T_BAD("\x02"), T_BAD("\x08"), T_BAD("\x0E"), T_BAD("\x1F"), T_NL),
  TEST("\x7F\n",      T_BAD("\x7F"), T_NL),
  TEST("\x80\xAA\xFF\n", T_BAD("\x80"), T_BAD("\xAA"), T_BAD("\xFF"), T_NL),
  TEST("\xC3\xA9",    T_BAD("\xC3"), T_BAD("\xA9"), T_NL),
};

static int passed, failed;

static const char *kind_name(enum TokenKind k) {
  switch (k) {
    case TK_NONE:    return "NONE";
    case TK_IDENT:   return "IDENT";
    case TK_PUNCT:   return "PUNCT";
    case TK_NUM:     return "NUM";
    case TK_NEWLINE: return "NL";
    case TK_INVALID: return "INVALID";
  }
  return "?";
}

static void put_escaped(FILE *out, const char *p, size_t len) {
  for (size_t i = 0; i < len; i++) {
    unsigned char c = (unsigned char)p[i];
    switch (c) {
      case '\n': fputs("\\n", out);  break;
      case '\r': fputs("\\r", out);  break;
      case '\t': fputs("\\t", out);  break;
      case '\\': fputs("\\\\", out); break;
      default:
        if (c >= 0x20 && c < 0x7F) fputc(c, out);
        else fprintf(out, "\\x%02X", c);
    }
  }
}

static void print_expected(FILE *out, const struct LexerTest *t) {
  for (size_t i = 0; i < t->exp_count; i++) {
    if (i) fputc(' ', out);
    fputs(kind_name(t->exp[i].kind), out);
    if (t->exp[i].text) {
      fputc(':', out);
      put_escaped(out, t->exp[i].text, strlen(t->exp[i].text));
    }
  }
  fputc('\n', out);
}

static void print_tokens(FILE *out, const struct SourceFile *sf) {
  for (size_t i = 0; i < vector_len(sf->tokens); i++) {
    const struct Token *tok = vector_get_elem(sf->tokens, i);
    if (i) fputc(' ', out);
    fputs(kind_name(tok->kind), out);
    if (tok->kind != TK_NEWLINE) {
      fputc(':', out);
      put_escaped(out, tok->slice.text, tok->slice.len);
    }
  }
  fputc('\n', out);
}

static bool tokens_match(const struct SourceFile *sf, const struct LexerTest *t) {
  if (vector_len(sf->tokens) != t->exp_count) return false;
  for (size_t i = 0; i < t->exp_count; i++) {
    const struct Token *tok = vector_get_elem(sf->tokens, i);
    if (tok->kind != t->exp[i].kind) return false;
    if (t->exp[i].text && !slice_eq(tok->slice, slice_whole(t->exp[i].text), false)) return false;
  }
  return true;
}

static bool run_test(const struct LexerTest *t, size_t index) {
  struct SourceFile *sf = source_file_new("test.asm", t->in);

  bool lexed = lexer_tokenize(sf);
  bool pass = lexed && tokens_match(sf, t);

  if (!pass) {
    failed++;
    fprintf(stderr, "FAIL test #%zu%s\n", index, lexed ? "" : " (lexer returned false)");
    fputs("      input:    \"", stderr);
    put_escaped(stderr, t->in, strlen(t->in));
    fputs("\"\n      expected: ", stderr);
    print_expected(stderr, t);
    fputs("      got:      ", stderr);
    print_tokens(stderr, sf);
  } else {
    passed++;
  }

  source_file_free(sf);
  return pass;
}

static void check(bool cond, const char *label) {
  if (cond) {
    passed++;
  } else {
    failed++;
    fprintf(stderr, "FAIL %s\n", label);
  }
}

static void test_ranges(void) {
  const char *src = "; skip\n\n  lbl: MOV A, 0x10 ; c\r\n@\nHLT";
  struct SourceFile *sf = source_file_new("ranges.asm", src);

  static const struct {
    enum TokenKind kind;
    size_t lineno;
    size_t start;
    size_t end;
  } exp[] = {
    {TK_IDENT,   2, 10, 13},
    {TK_PUNCT,   2, 13, 14},
    {TK_IDENT,   2, 15, 18},
    {TK_IDENT,   2, 19, 20},
    {TK_PUNCT,   2, 20, 21},
    {TK_NUM,     2, 22, 26},
    {TK_NEWLINE, 2, 31, 32},
    {TK_INVALID, 3, 32, 33},
    {TK_NEWLINE, 3, 33, 34},
    {TK_IDENT,   4, 34, 37},
    {TK_NEWLINE, 4,  0,  0},
  };

  bool ok = lexer_tokenize(sf) && vector_len(sf->tokens) == COUNT(exp);
  for (size_t i = 0; ok && i < COUNT(exp); i++) {
    const struct Token *tok = vector_get_elem(sf->tokens, i);
    ok = tok->kind == exp[i].kind &&
         tok->range.lineno == exp[i].lineno &&
         tok->range.start_offset == exp[i].start &&
         tok->range.end_offset == exp[i].end &&
         tok->slice.len == exp[i].end - exp[i].start;
  }
  check(ok, "test_ranges");
  source_file_free(sf);
}

static void test_diagnostics(void) {
  struct SourceFile *valid = source_file_new("valid.asm", "NOP\nMOV A, B\n");
  bool ok_valid = lexer_tokenize(valid) && vector_len(valid->diagnostics) == 0;
  check(ok_valid, "test_diagnostics_valid");
  source_file_free(valid);

  struct SourceFile *inv = source_file_new("inv.asm", "@ #\n  $");
  static const struct SourceRange exp[] = {
    {0, 0, 1},
    {0, 2, 3},
    {1, 6, 7},
  };
  bool ok_inv = lexer_tokenize(inv) && vector_len(inv->diagnostics) == COUNT(exp);
  for (size_t i = 0; ok_inv && i < COUNT(exp); i++) {
    const struct Diagnostic *d = vector_get_elem(inv->diagnostics, i);
    ok_inv = d->kind == DIAG_UNRECOGNISED_CHAR &&
             d->range.lineno == exp[i].lineno &&
             d->range.start_offset == exp[i].start_offset &&
             d->range.end_offset == exp[i].end_offset;
  }
  check(ok_inv, "test_diagnostics_invalid");
  source_file_free(inv);
}

static void test_peek_consume(void) {
  check(!lexer_tokenize(NULL), "tokenize_null");
  check(lexer_peek_token(NULL, 1) == NULL, "peek_null");
  check(lexer_consume_token(NULL, 1) == NULL, "consume_null");

  struct SourceFile *empty = source_file_new("empty.asm", "");
  check(lexer_tokenize(empty), "tokenize_empty");
  check(lexer_peek_token(empty, 0) == NULL, "empty_peek_0");
  check(lexer_peek_token(empty, 1) == NULL, "empty_peek_1");
  check(lexer_consume_token(empty, 0) == NULL, "empty_consume_0");
  check(lexer_consume_token(empty, 1) == NULL, "empty_consume_1");
  source_file_free(empty);

  struct SourceFile *sf = source_file_new("cursor.asm", "MOV A, B");
  check(lexer_tokenize(sf) && vector_len(sf->tokens) == 5, "cursor_tokenize");
  check(lexer_peek_token(sf, 0) == NULL, "cursor_peek_0");
  check(lexer_consume_token(sf, 0) == NULL, "cursor_consume_0");

  struct Token *p1 = lexer_peek_token(sf, 1);
  struct Token *p2 = lexer_peek_token(sf, 2);
  struct Token *p4 = lexer_peek_token(sf, 4);
  struct Token *p5 = lexer_peek_token(sf, 5);
  check(p1 && slice_eq(p1->slice, slice_whole("MOV"), false), "cursor_peek_1");
  check(p2 && slice_eq(p2->slice, slice_whole("A"), false), "cursor_peek_2");
  check(p4 && slice_eq(p4->slice, slice_whole("B"), false), "cursor_peek_4");
  check(p5 && p5->kind == TK_NEWLINE, "cursor_peek_5");
  check(lexer_peek_token(sf, 6) == NULL, "cursor_peek_oob");
  check(sf->token_cursor == 0, "cursor_unchanged_after_peek");
  check(lexer_consume_token(sf, 6) == NULL && sf->token_cursor == 0, "cursor_consume_oob");

  struct Token *c1 = lexer_consume_token(sf, 1);
  check(c1 && slice_eq(c1->slice, slice_whole("MOV"), false) && sf->token_cursor == 1, "cursor_consume_1");
  struct Token *c2 = lexer_consume_token(sf, 2);
  check(c2 && slice_eq(c2->slice, slice_whole(","), false) && sf->token_cursor == 3, "cursor_consume_2");
  check(lexer_consume_token(sf, 3) == NULL && sf->token_cursor == 3, "cursor_consume_mid_oob");
  struct Token *c_end = lexer_consume_token(sf, 2);
  check(c_end && c_end->kind == TK_NEWLINE && sf->token_cursor == 5, "cursor_consume_end");
  check(lexer_peek_token(sf, 1) == NULL && lexer_consume_token(sf, 1) == NULL, "cursor_eof");
  source_file_free(sf);
}

int main(void) {
  for (size_t i = 0; i < COUNT(tests); i++) run_test(&tests[i], i);
  test_ranges();
  test_diagnostics();
  test_peek_consume();
  printf("%d test cases, %d passed, %d failed\n", passed + failed, passed, failed);
  return failed ? 1 : 0;
}
