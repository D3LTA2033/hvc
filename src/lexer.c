#include "lexer.h"
#include "hv/diagnostics.h"
#include <string.h>
#include <ctype.h>
#include <stdarg.h>

typedef struct {
    const char *name;
    TokenKind kind;
} Keyword;

static const Keyword keywords[] = {
    {"if", TOKEN_KW_IF},
    {"else", TOKEN_KW_ELSE},
    {"while", TOKEN_KW_WHILE},
    {"for", TOKEN_KW_FOR},
    {"return", TOKEN_KW_RETURN},
    {"struct", TOKEN_KW_STRUCT},
    {"union", TOKEN_KW_UNION},
    {"enum", TOKEN_KW_ENUM},
    {"typedef", TOKEN_KW_TYPEDEF},
    {"break", TOKEN_KW_BREAK},
    {"continue", TOKEN_KW_CONTINUE},
    {"switch", TOKEN_KW_SWITCH},
    {"case", TOKEN_KW_CASE},
    {"default", TOKEN_KW_DEFAULT},
    {"const", TOKEN_KW_CONST},
    {"static", TOKEN_KW_STATIC},
    {"void", TOKEN_KW_VOID},
    {"int", TOKEN_KW_INT},
    {"char", TOKEN_KW_CHAR},
    {"float", TOKEN_KW_FLOAT},
    {"double", TOKEN_KW_DOUBLE},
    {"unsigned", TOKEN_KW_UNSIGNED},
    {"signed", TOKEN_KW_SIGNED},
    {"long", TOKEN_KW_LONG},
    {"short", TOKEN_KW_SHORT},
    {NULL, TOKEN_IDENTIFIER}
};

static inline int is_ident_start(char c) {
    return (c == '_' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'));
}

static inline int is_ident_char(char c) {
    return (c == '_' || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'));
}

static inline int is_eof(const Lexer *lx) {
    return *(lx->cur) == 0;
}

static inline char peek_next(const Lexer *lx) {
    return lx->cur[1];
}

static inline void diag(Lexer *lx, DiagnosticCode code, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    char msg[256];
    vsnprintf(msg, sizeof(msg), fmt, ap);
    va_end(ap);
    diag_error(lx->filename, lx->line, lx->column, code, "%s", msg);
}

static TokenKind keyword_lookup(const char *start, int length) {
    for (int i = 0; keywords[i].name; ++i) {
        if ((int)strlen(keywords[i].name) == length &&
            strncmp(start, keywords[i].name, length) == 0)
            return keywords[i].kind;
    }
    return TOKEN_IDENTIFIER;
}

static inline void advance(Lexer *lx) {
    if (*(lx->cur)) {
        if (*(lx->cur) == '\n') {
            lx->line++;
            lx->column = 1;
        } else {
            lx->column++;
        }
        lx->cur++;
    }
}

static void skip_ws_and_comments(Lexer *lx) {
    for (;;) {
        char c = *lx->cur;
        switch (c) {
            case ' ': case '\t': case '\r':
                advance(lx);
                continue;
            case '\n':
                advance(lx);
                continue;
            case '/':
                if (lx->cur[1] == '/') {
                    lx->cur += 2; lx->column += 2;
                    for (;;) {
                        char cc = *lx->cur;
                        if (cc == '\n' || cc == 0) break;
                        advance(lx);
                    }
                    continue;
                } else if (lx->cur[1] == '*') {
                    lx->cur += 2; lx->column += 2;
                    for (;;) {
                        char cc = *lx->cur;
                        if (cc == 0) {
                            diag(lx, DIAG_CODE_SYNTAX_ERROR, "Unterminated block comment");
                            return;
                        }
                        if (cc == '*' && lx->cur[1] == '/') {
                            lx->cur += 2; lx->column += 2;
                            break;
                        }
                        advance(lx);
                    }
                    continue;
                }
                return;
            default:
                return;
        }
    }
}

static void make_token(Lexer *lx, Token *out, TokenKind kind, const char *start, int len, int line, int col) {
    out->kind = kind;
    out->start = start;
    out->length = len;
    out->line = line;
    out->column = col;
    out->filename = lx->filename;
}

static void lex_identifier(Lexer *lx, Token *out) {
    const char *begin = lx->cur;
    int line = lx->line, col = lx->column;
    while (is_ident_char(*lx->cur)) advance(lx);
    int len = (int)(lx->cur - begin);
    TokenKind kind = keyword_lookup(begin, len);
    make_token(lx, out, kind, begin, len, line, col);
}

static void lex_number(Lexer *lx, Token *out) {
    const char *begin = lx->cur;
    int line = lx->line, col = lx->column;
    int is_float = 0;
    char c = *lx->cur;
    if (c == '0' && (lx->cur[1] == 'x' || lx->cur[1] == 'X')) {
        lx->cur += 2; lx->column += 2;
        while (isxdigit(*lx->cur)) advance(lx);
        make_token(lx, out, TOKEN_LITERAL_INT, begin, (int)(lx->cur - begin), line, col);
        return;
    }
    while (isdigit(*lx->cur)) advance(lx);
    if (*lx->cur == '.') {
        is_float = 1;
        advance(lx);
        while (isdigit(*lx->cur)) advance(lx);
    }
    if (*lx->cur == 'e' || *lx->cur == 'E') {
        is_float = 1;
        advance(lx);
        if (*lx->cur == '+' || *lx->cur == '-') advance(lx);
        while (isdigit(*lx->cur)) advance(lx);
    }
    if (*lx->cur == 'f' || *lx->cur == 'F') {
        is_float = 1;
        advance(lx);
    }
    make_token(lx, out, is_float ? TOKEN_LITERAL_FLOAT : TOKEN_LITERAL_INT,
               begin, (int)(lx->cur - begin), line, col);
}

static void lex_string(Lexer *lx, Token *out) {
    const char *begin = lx->cur;
    int line = lx->line, col = lx->column;
    advance(lx);
    for (;;) {
        char c = *lx->cur;
        if (c == '"') {
            advance(lx);
            break;
        }
        if (c == 0) {
            diag(lx, DIAG_CODE_SYNTAX_ERROR, "Unterminated string literal");
            make_token(lx, out, TOKEN_UNKNOWN, begin, (int)(lx->cur - begin), line, col);
            return;
        }
        if (c == '\\') {
            advance(lx);
            if (*lx->cur == 0) break;
            char esc = *lx->cur;
            switch (esc) {
                case 'n': case 'r': case 't': case '\\': case '"': case '0': case '\'': break;
                default: diag(lx, DIAG_CODE_SYNTAX_ERROR, "Invalid escape sequence in string"); break;
            }
        }
        if (*lx->cur == '\n') {
            diag(lx, DIAG_CODE_SYNTAX_ERROR, "Unterminated string literal (newline)");
            make_token(lx, out, TOKEN_UNKNOWN, begin, (int)(lx->cur - begin), line, col);
            return;
        }
        advance(lx);
    }
    make_token(lx, out, TOKEN_LITERAL_STRING, begin, (int)(lx->cur - begin), line, col);
}

static void lex_char(Lexer *lx, Token *out) {
    const char *begin = lx->cur;
    int line = lx->line, col = lx->column;
    advance(lx);
    if (*lx->cur == 0 || *lx->cur == '\n') {
        diag(lx, DIAG_CODE_SYNTAX_ERROR, "Unterminated character literal");
        make_token(lx, out, TOKEN_UNKNOWN, begin, (int)(lx->cur - begin), line, col);
        return;
    }
    if (*lx->cur == '\\') {
        advance(lx);
        char c = *lx->cur;
        switch (c) {
            case 'n': case 'r': case 't': case '\\': case '\'': case '"': case '0': break;
            default: diag(lx, DIAG_CODE_SYNTAX_ERROR, "Invalid character escape sequence"); break;
        }
        advance(lx);
    } else {
        advance(lx);
    }
    if (*lx->cur != '\'') {
        diag(lx, DIAG_CODE_SYNTAX_ERROR, "Unterminated or multi-character char literal");
        while (*lx->cur && *lx->cur != '\'' && *lx->cur != '\n') advance(lx);
        if (*lx->cur == '\'') advance(lx);
        make_token(lx, out, TOKEN_UNKNOWN, begin, (int)(lx->cur - begin), line, col);
        return;
    }
    advance(lx);
    make_token(lx, out, TOKEN_LITERAL_CHAR, begin, (int)(lx->cur - begin), line, col);
}

static struct {
    const char *str;
    int len;
    TokenKind kind;
} ops[] = {
    {"<<=", 3, TOKEN_OP_SHL_ASSIGN},
    {">>=", 3, TOKEN_OP_SHR_ASSIGN},
    {"==", 2, TOKEN_OP_EQ},
    {"!=", 2, TOKEN_OP_NE},
    {"<=", 2, TOKEN_OP_LE},
    {">=", 2, TOKEN_OP_GE},
    {"&&", 2, TOKEN_OP_AND},
    {"||", 2, TOKEN_OP_OR},
    {"++", 2, TOKEN_OP_INC},
    {"--", 2, TOKEN_OP_DEC},
    {"<<", 2, TOKEN_OP_SHL},
    {">>", 2, TOKEN_OP_SHR},
    {"+=", 2, TOKEN_OP_ADD_ASSIGN},
    {"-=", 2, TOKEN_OP_SUB_ASSIGN},
    {"*=", 2, TOKEN_OP_MUL_ASSIGN},
    {"/=", 2, TOKEN_OP_DIV_ASSIGN},
    {"%=", 2, TOKEN_OP_MOD_ASSIGN},
    {"&=", 2, TOKEN_OP_AND_ASSIGN},
    {"|=", 2, TOKEN_OP_OR_ASSIGN},
    {"^=", 2, TOKEN_OP_XOR_ASSIGN},
    {"::", 2, TOKEN_OP_SCOPE},
    {"+", 1, TOKEN_OP_ADD},
    {"-", 1, TOKEN_OP_SUB},
    {"*", 1, TOKEN_OP_MUL},
    {"/", 1, TOKEN_OP_DIV},
    {"%", 1, TOKEN_OP_MOD},
    {"=", 1, TOKEN_OP_ASSIGN},
    {"<", 1, TOKEN_OP_LT},
    {">", 1, TOKEN_OP_GT},
    {"!", 1, TOKEN_OP_NOT},
    {"&", 1, TOKEN_OP_BIT_AND},
    {"|", 1, TOKEN_OP_BIT_OR},
    {"^", 1, TOKEN_OP_BIT_XOR},
    {"~", 1, TOKEN_OP_BIT_NOT},
    {"?", 1, TOKEN_OP_QUESTION},
    {";", 1, TOKEN_SEMICOLON},
    {",", 1, TOKEN_COMMA},
    {".", 1, TOKEN_DOT},
    {":", 1, TOKEN_OP_COLON},
    {"(", 1, TOKEN_LPAREN},
    {")", 1, TOKEN_RPAREN},
    {"[", 1, TOKEN_LBRACKET},
    {"]", 1, TOKEN_RBRACKET},
    {"{", 1, TOKEN_LBRACE},
    {"}", 1, TOKEN_RBRACE},
    {"#", 1, TOKEN_PP_HASH},
    {NULL, 0, TOKEN_UNKNOWN}
};

static const char punct_table[256] = {
    [';']=1, [',']=1, ['.']=1, [':']=1, ['(']=1, [')']=1, ['[']=1, [']']=1, ['{']=1, ['}']=1
};

static void lex_operator_or_punct(Lexer *lx, Token *out) {
    const char *begin = lx->cur;
    int line = lx->line, col = lx->column;
    for (int i = 0; ops[i].str; ++i) {
        if (strncmp(lx->cur, ops[i].str, ops[i].len) == 0) {
            lx->cur += ops[i].len;
            lx->column += ops[i].len;
            make_token(lx, out, ops[i].kind, begin, ops[i].len, line, col);
            return;
        }
    }
    if (punct_table[(unsigned char)*lx->cur]) {
        advance(lx);
        make_token(lx, out, TOKEN_PUNCT, begin, 1, line, col);
        return;
    }
    advance(lx);
    make_token(lx, out, TOKEN_UNKNOWN, begin, 1, line, col);
}

static int is_preproc_directive(const char *cur) {
    if (cur[0] != '#')
        return 0;
    for (int i=1; ; ++i) {
        char c = cur[i];
        if (c == 0 || c == '\n' || c == ' ' || c == '\t') break;
        if (isalpha((unsigned char)c) || c == '_') return 1;
    }
    return 0;
}

void lexer_init(Lexer *lx, const char *input, const char *filename) {
    memset(lx, 0, sizeof(*lx));
    lx->input = input;
    lx->cur = input;
    lx->line = 1;
    lx->column = 1;
    lx->filename = filename ? filename : "<input>";
    memset(&lx->last_token, 0, sizeof(Token));
    memset(&lx->peek_token, 0, sizeof(Token));
    lx->peek_valid = 0;
}

void lexer_reset(Lexer *lx) {
    lx->cur = lx->input;
    lx->line = 1;
    lx->column = 1;
    lx->peek_valid = 0;
}

void lexer_destroy(Lexer *lx) {
    (void)lx;
}

const Token* lexer_next(Lexer *lx) {
    Token *out = &lx->last_token;
    *out = (Token){0};
    skip_ws_and_comments(lx);

    int line = lx->line;
    int col = lx->column;
    const char *begin = lx->cur;
    char c = *lx->cur;

    if (c == 0) {
        make_token(lx, out, TOKEN_EOF, lx->cur, 0, line, col);
        return out;
    }

    if (c == '#' && (lx->cur == lx->input || lx->cur[-1] == '\n')) {
        const char *start = lx->cur;
        advance(lx);
        while (*lx->cur && *lx->cur != '\n')
            advance(lx);
        make_token(lx, out, TOKEN_PP_DIRECTIVE, start, (int)(lx->cur - start), line, col);
        return out;
    }

    if (is_ident_start(c)) {
        lex_identifier(lx, out);
        return out;
    }

    if ((c >= '0' && c <= '9') || (c == '.' && (lx->cur[1]>='0' && lx->cur[1]<='9'))) {
        lex_number(lx, out);
        return out;
    }

    if (c == '"') {
        lex_string(lx, out);
        return out;
    }

    if (c == '\'') {
        lex_char(lx, out);
        return out;
    }

    lex_operator_or_punct(lx, out);
    return out;
}

const Token *lexer_peek(Lexer *lx) {
    if (lx->peek_valid) return &lx->peek_token;
    const char *save_cur = lx->cur;
    int save_line = lx->line;
    int save_col = lx->column;
    Token save_last = lx->last_token;

    const Token *t = lexer_next(lx);
    lx->peek_token = *t;
    lx->peek_valid = 1;

    lx->cur = save_cur;
    lx->line = save_line;
    lx->column = save_col;
    lx->last_token = save_last;
    return &lx->peek_token;
}

void lexer_consume_peek(Lexer *lx) {
    if (!lx->peek_valid) return;
    lx->last_token = lx->peek_token;
    lx->peek_valid = 0;
    lx->cur = lx->peek_token.start + lx->peek_token.length;
    lx->line = lx->peek_token.line;
    lx->column = lx->peek_token.column + lx->peek_token.length;
}

const char *lexer_token_name(TokenKind kind) {
    switch (kind) {
        case TOKEN_KW_IF: return "if";
        case TOKEN_KW_ELSE: return "else";
        case TOKEN_KW_WHILE: return "while";
        case TOKEN_KW_FOR: return "for";
        case TOKEN_KW_RETURN: return "return";
        case TOKEN_KW_STRUCT: return "struct";
        case TOKEN_KW_UNION: return "union";
        case TOKEN_KW_ENUM: return "enum";
        case TOKEN_KW_TYPEDEF: return "typedef";
        case TOKEN_KW_BREAK: return "break";
        case TOKEN_KW_CONTINUE: return "continue";
        case TOKEN_KW_SWITCH: return "switch";
        case TOKEN_KW_CASE: return "case";
        case TOKEN_KW_DEFAULT: return "default";
        case TOKEN_KW_CONST: return "const";
        case TOKEN_KW_STATIC: return "static";
        case TOKEN_KW_VOID: return "void";
        case TOKEN_KW_INT: return "int";
        case TOKEN_KW_CHAR: return "char";
        case TOKEN_KW_FLOAT: return "float";
        case TOKEN_KW_DOUBLE: return "double";
        case TOKEN_KW_UNSIGNED: return "unsigned";
        case TOKEN_KW_SIGNED: return "signed";
        case TOKEN_KW_LONG: return "long";
        case TOKEN_KW_SHORT: return "short";
        case TOKEN_LITERAL_INT: return "int";
        case TOKEN_LITERAL_FLOAT: return "float";
        case TOKEN_LITERAL_STRING: return "string";
        case TOKEN_LITERAL_CHAR: return "char";
        case TOKEN_IDENTIFIER: return "identifier";
        case TOKEN_OP_ADD: return "+";
        case TOKEN_OP_SUB: return "-";
        case TOKEN_OP_MUL: return "*";
        case TOKEN_OP_DIV: return "/";
        case TOKEN_OP_MOD: return "%";
        case TOKEN_OP_EQ: return "==";
        case TOKEN_OP_NE: return "!=";
        case TOKEN_OP_LE: return "<=";
        case TOKEN_OP_GE: return ">=";
        case TOKEN_OP_LT: return "<";
        case TOKEN_OP_GT: return ">";
        case TOKEN_OP_AND: return "&&";
        case TOKEN_OP_OR: return "||";
        case TOKEN_OP_NOT: return "!";
        case TOKEN_OP_BIT_AND: return "&";
        case TOKEN_OP_BIT_OR: return "|";
        case TOKEN_OP_BIT_XOR: return "^";
        case TOKEN_OP_BIT_NOT: return "~";
        case TOKEN_OP_SHL: return "<<";
        case TOKEN_OP_SHR: return ">>";
        case TOKEN_OP_INC: return "++";
        case TOKEN_OP_DEC: return "--";
        case TOKEN_OP_ASSIGN: return "=";
        case TOKEN_OP_ADD_ASSIGN: return "+=";
        case TOKEN_OP_SUB_ASSIGN: return "-=";
        case TOKEN_OP_MUL_ASSIGN: return "*=";
        case TOKEN_OP_DIV_ASSIGN: return "/=";
        case TOKEN_OP_MOD_ASSIGN: return "%=";
        case TOKEN_OP_AND_ASSIGN: return "&=";
        case TOKEN_OP_OR_ASSIGN: return "|=";
        case TOKEN_OP_XOR_ASSIGN: return "^=";
        case TOKEN_OP_SCOPE: return "::";
        case TOKEN_OP_COLON: return ":";
        case TOKEN_OP_QUESTION: return "?";
        case TOKEN_SEMICOLON: return ";";
        case TOKEN_COMMA: return ",";
        case TOKEN_DOT: return ".";
        case TOKEN_LPAREN: return "(";
        case TOKEN_RPAREN: return ")";
        case TOKEN_LBRACE: return "{";
        case TOKEN_RBRACE: return "}";
        case TOKEN_LBRACKET: return "[";
        case TOKEN_RBRACKET: return "]";
        case TOKEN_PUNCT: return "punct";
        case TOKEN_PP_HASH: return "#";
        case TOKEN_PP_DIRECTIVE: return "preprocessor";
        case TOKEN_EOF: return "eof";
        case TOKEN_UNKNOWN: return "unknown";
        default: return "<unknown token>";
    }
}