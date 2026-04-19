#include "tree_sitter/parser.h"
#include <stdbool.h>

// Must match the order of externals in grammar.js
typedef enum {
  CODE_BLOCK_LANG,
  CODE_BLOCK_CONTENT_3,
  CODE_BLOCK_CONTENT_4,
  CODE_BLOCK_CONTENT_5,
  CODE_BLOCK_CONTENT_6,
  CODE_BLOCK_END_3,
  CODE_BLOCK_END_4,
  CODE_BLOCK_END_5,
  CODE_BLOCK_END_6,
  DELIM_STR_CONTENT,
  DELIM_STR_END_1,
  DELIM_STR_END_2,
  DELIM_STR_END_3,
  DELIM_CODE_CONTENT,
  DELIM_CODE_END_1,
  DELIM_CODE_END_2,
  DELIM_CODE_END_3,
} TokenType;

// No scanner state needed (stateless scanner)

void *tree_sitter_eure_external_scanner_create(void) { return NULL; }
void tree_sitter_eure_external_scanner_destroy(void *payload) { (void)payload; }
unsigned tree_sitter_eure_external_scanner_serialize(void *payload, char *buffer) {
  (void)payload; (void)buffer;
  return 0;
}
void tree_sitter_eure_external_scanner_deserialize(void *payload, const char *buffer, unsigned length) {
  (void)payload; (void)buffer; (void)length;
}

// Scan content up to (but not including) N consecutive backticks.
// Returns true if any content was consumed (even just 1 char).
static bool scan_code_block_content(TSLexer *lexer, int close_n) {
  bool consumed = false;

  while (!lexer->eof(lexer)) {
    if (lexer->lookahead == '`') {
      // Count consecutive backticks from current position
      // We need to peek without committing.
      // Strategy: mark_end before advancing backticks.
      // If we get close_n backticks, stop (don't include them).
      // If fewer, include them in content.
      lexer->mark_end(lexer);
      int count = 0;
      while (lexer->lookahead == '`' && !lexer->eof(lexer)) {
        count++;
        lexer->advance(lexer, false);
      }
      if (count >= close_n) {
        // End delimiter found; stop content here (mark_end was set before backticks)
        return consumed;
      }
      // Fewer than close_n backticks: include them in content
      consumed = true;
      lexer->mark_end(lexer);
    } else {
      lexer->advance(lexer, false);
      lexer->mark_end(lexer);
      consumed = true;
    }
  }

  return consumed;
}

// Scan exactly N backticks as the code block end delimiter.
static bool scan_code_block_end(TSLexer *lexer, int n) {
  // Skip leading whitespace/newlines (the end marker is often at start of line)
  // Actually, per eure grammar, `CodeBlockEnd3: <InCodeBlock3>/`{3}/`
  // It just matches N backticks directly.
  for (int i = 0; i < n; i++) {
    if (lexer->eof(lexer) || lexer->lookahead != '`') return false;
    lexer->advance(lexer, false);
  }
  // Make sure it's exactly N (not more)
  if (!lexer->eof(lexer) && lexer->lookahead == '`') return false;
  lexer->mark_end(lexer);
  return true;
}

// Scan content for delimited literal string <'...'> until the closing marker.
// close_len: 1 for '>, 2 for '>> , 3 for '>>>
static bool scan_delim_str_content(TSLexer *lexer, int close_len) {
  bool consumed = false;

  while (!lexer->eof(lexer)) {
    if (lexer->lookahead == '\'') {
      // Peek at what follows the single quote
      lexer->mark_end(lexer);
      lexer->advance(lexer, false);
      int angle_count = 0;
      while (lexer->lookahead == '>' && !lexer->eof(lexer)) {
        angle_count++;
        lexer->advance(lexer, false);
      }
      if (angle_count >= close_len) {
        // End marker found; stop before the quote
        return consumed;
      }
      // Not enough '>' chars; include the quote and any '>' in content
      consumed = true;
      lexer->mark_end(lexer);
    } else {
      lexer->advance(lexer, false);
      lexer->mark_end(lexer);
      consumed = true;
    }
  }

  return consumed;
}

// Scan the delimited string end marker: ' followed by close_len '>' chars.
static bool scan_delim_str_end(TSLexer *lexer, int close_len) {
  if (lexer->eof(lexer) || lexer->lookahead != '\'') return false;
  lexer->advance(lexer, false);
  for (int i = 0; i < close_len; i++) {
    if (lexer->eof(lexer) || lexer->lookahead != '>') return false;
    lexer->advance(lexer, false);
  }
  lexer->mark_end(lexer);
  return true;
}

// Scan content for delimited code <`...`> until the closing marker.
// close_len: 1 for `>, 2 for `>>, 3 for `>>>
static bool scan_delim_code_content(TSLexer *lexer, int close_len) {
  bool consumed = false;

  while (!lexer->eof(lexer)) {
    if (lexer->lookahead == '`') {
      lexer->mark_end(lexer);
      lexer->advance(lexer, false);
      int angle_count = 0;
      while (lexer->lookahead == '>' && !lexer->eof(lexer)) {
        angle_count++;
        lexer->advance(lexer, false);
      }
      if (angle_count >= close_len) {
        // End marker found; stop before the backtick
        return consumed;
      }
      consumed = true;
      lexer->mark_end(lexer);
    } else {
      lexer->advance(lexer, false);
      lexer->mark_end(lexer);
      consumed = true;
    }
  }

  return consumed;
}

// Scan the delimited code end marker: ` followed by close_len '>' chars.
static bool scan_delim_code_end(TSLexer *lexer, int close_len) {
  if (lexer->eof(lexer) || lexer->lookahead != '`') return false;
  lexer->advance(lexer, false);
  for (int i = 0; i < close_len; i++) {
    if (lexer->eof(lexer) || lexer->lookahead != '>') return false;
    lexer->advance(lexer, false);
  }
  lexer->mark_end(lexer);
  return true;
}

bool tree_sitter_eure_external_scanner_scan(
  void *payload,
  TSLexer *lexer,
  const bool *valid_symbols
) {
  (void)payload;

  // Code block language tag: alphanumeric/underscore/hyphen sequence on the same
  // line as the opening fence. Produced before content so it has priority.
  if (valid_symbols[CODE_BLOCK_LANG]) {
    int32_t c = lexer->lookahead;
    if (((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) || c == '_' || c == '-') {
      while (!lexer->eof(lexer)) {
        c = lexer->lookahead;
        if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) && c != '_' && c != '-') break;
        lexer->advance(lexer, false);
      }
      lexer->mark_end(lexer);
      lexer->result_symbol = CODE_BLOCK_LANG;
      return true;
    }
    // No alphanumeric at current position — no lang tag, fall through
  }

  // Code block end delimiters (try before content to avoid consuming the end)
  if (valid_symbols[CODE_BLOCK_END_3] && lexer->lookahead == '`') {
    if (scan_code_block_end(lexer, 3)) {
      lexer->result_symbol = CODE_BLOCK_END_3;
      return true;
    }
  }
  if (valid_symbols[CODE_BLOCK_END_4] && lexer->lookahead == '`') {
    if (scan_code_block_end(lexer, 4)) {
      lexer->result_symbol = CODE_BLOCK_END_4;
      return true;
    }
  }
  if (valid_symbols[CODE_BLOCK_END_5] && lexer->lookahead == '`') {
    if (scan_code_block_end(lexer, 5)) {
      lexer->result_symbol = CODE_BLOCK_END_5;
      return true;
    }
  }
  if (valid_symbols[CODE_BLOCK_END_6] && lexer->lookahead == '`') {
    if (scan_code_block_end(lexer, 6)) {
      lexer->result_symbol = CODE_BLOCK_END_6;
      return true;
    }
  }

  // Code block content
  if (valid_symbols[CODE_BLOCK_CONTENT_3]) {
    if (scan_code_block_content(lexer, 3)) {
      lexer->result_symbol = CODE_BLOCK_CONTENT_3;
      return true;
    }
  }
  if (valid_symbols[CODE_BLOCK_CONTENT_4]) {
    if (scan_code_block_content(lexer, 4)) {
      lexer->result_symbol = CODE_BLOCK_CONTENT_4;
      return true;
    }
  }
  if (valid_symbols[CODE_BLOCK_CONTENT_5]) {
    if (scan_code_block_content(lexer, 5)) {
      lexer->result_symbol = CODE_BLOCK_CONTENT_5;
      return true;
    }
  }
  if (valid_symbols[CODE_BLOCK_CONTENT_6]) {
    if (scan_code_block_content(lexer, 6)) {
      lexer->result_symbol = CODE_BLOCK_CONTENT_6;
      return true;
    }
  }

  // Delimited string end markers (try before content)
  if (valid_symbols[DELIM_STR_END_1] && lexer->lookahead == '\'') {
    if (scan_delim_str_end(lexer, 1)) {
      lexer->result_symbol = DELIM_STR_END_1;
      return true;
    }
  }
  if (valid_symbols[DELIM_STR_END_2] && lexer->lookahead == '\'') {
    if (scan_delim_str_end(lexer, 2)) {
      lexer->result_symbol = DELIM_STR_END_2;
      return true;
    }
  }
  if (valid_symbols[DELIM_STR_END_3] && lexer->lookahead == '\'') {
    if (scan_delim_str_end(lexer, 3)) {
      lexer->result_symbol = DELIM_STR_END_3;
      return true;
    }
  }

  // Delimited string content
  if (valid_symbols[DELIM_STR_CONTENT]) {
    // Determine close_len from which end token is also valid
    int close_len = 1;
    if (valid_symbols[DELIM_STR_END_3]) close_len = 3;
    else if (valid_symbols[DELIM_STR_END_2]) close_len = 2;
    else if (valid_symbols[DELIM_STR_END_1]) close_len = 1;
    if (scan_delim_str_content(lexer, close_len)) {
      lexer->result_symbol = DELIM_STR_CONTENT;
      return true;
    }
  }

  // Delimited code end markers (try before content)
  if (valid_symbols[DELIM_CODE_END_1] && lexer->lookahead == '`') {
    if (scan_delim_code_end(lexer, 1)) {
      lexer->result_symbol = DELIM_CODE_END_1;
      return true;
    }
  }
  if (valid_symbols[DELIM_CODE_END_2] && lexer->lookahead == '`') {
    if (scan_delim_code_end(lexer, 2)) {
      lexer->result_symbol = DELIM_CODE_END_2;
      return true;
    }
  }
  if (valid_symbols[DELIM_CODE_END_3] && lexer->lookahead == '`') {
    if (scan_delim_code_end(lexer, 3)) {
      lexer->result_symbol = DELIM_CODE_END_3;
      return true;
    }
  }

  // Delimited code content
  if (valid_symbols[DELIM_CODE_CONTENT]) {
    int close_len = 1;
    if (valid_symbols[DELIM_CODE_END_3]) close_len = 3;
    else if (valid_symbols[DELIM_CODE_END_2]) close_len = 2;
    else if (valid_symbols[DELIM_CODE_END_1]) close_len = 1;
    if (scan_delim_code_content(lexer, close_len)) {
      lexer->result_symbol = DELIM_CODE_CONTENT;
      return true;
    }
  }

  return false;
}
