#include "tree_sitter/parser.h"

#include <stdbool.h>

enum TokenType { BLOCK_COMMENT, FORMAT_TILDE, ERROR_SENTINEL };

static bool is_one_of(int32_t c, const char *set) {
    for (; *set; set++) {
        if (c == (unsigned char)*set) {
            return true;
        }
    }
    return false;
}

static bool is_digit(int32_t c) { return c >= '0' && c <= '9'; }

static void next(TSLexer *lexer) { lexer->advance(lexer, false); }

/* `#| ... |#`, which nests (CLHS 2.4.8.19). The depth lives only within one call, so there is no state. */
static bool scan_block_comment(TSLexer *lexer) {
    next(lexer);
    if (lexer->lookahead != '|') {
        return false;
    }
    next(lexer);
    uint32_t depth = 1;
    while (!lexer->eof(lexer)) {
        int32_t c = lexer->lookahead;
        next(lexer);
        if (c == '|' && lexer->lookahead == '#') {
            next(lexer);
            if (--depth == 0) {
                lexer->result_symbol = BLOCK_COMMENT;
                return true;
            }
        } else if (c == '#' && lexer->lookahead == '|') {
            next(lexer);
            depth++;
        }
    }
    return false;
}

/* Reads one directive parameter and reports whether there was one. */
static bool scan_parameter(TSLexer *lexer, bool *valid) {
    if (is_digit(lexer->lookahead) || lexer->lookahead == '+' || lexer->lookahead == '-') {
        if (!is_digit(lexer->lookahead)) {
            next(lexer);
            *valid = is_digit(lexer->lookahead);
        }
        while (is_digit(lexer->lookahead)) {
            next(lexer);
        }
        return true;
    }
    if (lexer->lookahead == '\'') {
        next(lexer);
        *valid = !lexer->eof(lexer) && !is_one_of(lexer->lookahead, "\"\\\r\n");
        if (*valid) {
            next(lexer);
        }
        return true;
    }
    if (is_one_of(lexer->lookahead, "vV#")) {
        next(lexer);
        return true;
    }
    return false;
}

static bool scan_name_part(TSLexer *lexer) {
    bool found = false;
    while (!lexer->eof(lexer) && !is_one_of(lexer->lookahead, "/: \t\r\n\f\"\\()[]{}^'`,;#")) {
        next(lexer);
        found = true;
    }
    return found;
}

/* `/name/` or `/package:name/`, as `format_directive_type` reads it. */
static bool scan_function_name(TSLexer *lexer) {
    next(lexer);
    if (!scan_name_part(lexer)) {
        return false;
    }
    if (lexer->lookahead == ':') {
        next(lexer);
        if (lexer->lookahead == ':') {
            next(lexer);
        }
        if (!scan_name_part(lexer)) {
            return false;
        }
    }
    return lexer->lookahead == '/';
}

/*
 * The `~` of a directive that `format_specifier` can parse in full. Any other `~` is ordinary string text, so
 * that a control string of another dialect never breaks the string that holds it.
 */
static bool scan_format_tilde(TSLexer *lexer) {
    next(lexer);
    lexer->mark_end(lexer);
    lexer->result_symbol = FORMAT_TILDE;

    bool valid = true;
    unsigned parameters = 0;
    unsigned commas = 0;
    for (;;) {
        if (lexer->lookahead == ',') {
            next(lexer);
            commas++;
        } else if (scan_parameter(lexer, &valid)) {
            parameters++;
        } else {
            break;
        }
        if (!valid) {
            return false;
        }
    }

    bool modified = false;
    if (lexer->lookahead == '@') {
        next(lexer);
        modified = true;
        if (lexer->lookahead == ':') {
            next(lexer);
        }
    } else if (lexer->lookahead == ':') {
        next(lexer);
        modified = true;
        if (lexer->lookahead == '@') {
            next(lexer);
        }
    }

    int32_t directive = lexer->lookahead;
    bool simple = commas == 0 && parameters <= 1;
    if (is_one_of(directive, "~%&|*")) {
        return modified || simple;
    }
    if (directive == '/') {
        return (modified || (commas == 0 && parameters == 0)) && scan_function_name(lexer);
    }
    return is_one_of(directive, "cC^\r\npPiIwWaA_(){}[]<>;?$rRbBdDgGxXeEoOsStTfF");
}

void *tree_sitter_commonlisp_external_scanner_create(void) { return NULL; }

void tree_sitter_commonlisp_external_scanner_destroy(void *payload) { (void)payload; }

unsigned tree_sitter_commonlisp_external_scanner_serialize(void *payload, char *buffer) {
    (void)payload;
    (void)buffer;
    return 0;
}

void tree_sitter_commonlisp_external_scanner_deserialize(void *payload, const char *buffer, unsigned length) {
    (void)payload;
    (void)buffer;
    (void)length;
}

bool tree_sitter_commonlisp_external_scanner_scan(void *payload, TSLexer *lexer, const bool *valid_symbols) {
    (void)payload;
    bool recovering = valid_symbols[ERROR_SENTINEL];
    bool in_string = valid_symbols[FORMAT_TILDE] && !recovering;
    if (in_string) {
        return lexer->lookahead == '~' && scan_format_tilde(lexer);
    }
    return valid_symbols[BLOCK_COMMENT] && lexer->lookahead == '#' && scan_block_comment(lexer);
}
