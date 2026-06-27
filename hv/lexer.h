#ifndef HV_LEXER_H
#define HV_LEXER_H

#include "hv/common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    TOKEN_EOF = 0,
    TOKEN_UNKNOWN,

    TOKEN_IDENTIFIER,
    TOKEN_INTEGER_LITERAL,
    TOKEN_FLOAT_LITERAL,
    TOKEN_STRING_LITERAL,
    TOKEN_CHAR_LITERAL,

    TOKEN_AUTO,
    TOKEN_BREAK,
    TOKEN_CASE,
    TOKEN_CHAR,
    TOKEN_CONST,
    TOKEN_CONTINUE,
    TOKEN_DEFAULT,
    TOKEN_DO,
    TOKEN_DOUBLE,
    TOKEN_ELSE,
    TOKEN_ENUM,
    TOKEN_EXTERN,
    TOKEN_FLOAT,
    TOKEN_FOR,
    TOKEN_GOTO,
    TOKEN_IF,
    TOKEN_INLINE,
    TOKEN_INT,
    TOKEN_LONG,
    TOKEN_REGISTER,
    TOKEN_RESTRICT,
    TOKEN_RETURN,
    TOKEN_SHORT,
    TOKEN_SIGNED,
    TOKEN_SIZEOF,
    TOKEN_STATIC,
    TOKEN_STRUCT,
    TOKEN_SWITCH,
    TOKEN_TYPEDEF,
    TOKEN_UNION,
    TOKEN_UNSIGNED,
    TOKEN_VOID,
    TOKEN_VOLATILE,
    TOKEN_WHILE,
    TOKEN_ALIGNAS,
    TOKEN_ALIGNOF,
    TOKEN_ATOMIC,
    TOKEN_BOOL,
    TOKEN_COMPLEX,
    TOKEN_GENERIC,
    TOKEN_IMAGINARY,
    TOKEN_NORETURN,
    TOKEN_STATIC_ASSERT,
    TOKEN_THREAD_LOCAL,

    TOKEN_CHAR8_T,
    TOKEN_CONSTEXPR,
    TOKEN_CONSTINIT,
    TOKEN_TYPEOF,
    TOKEN_DECLTYPE,
    TOKEN_EXPORT,
    TOKEN_IMPORT,
    TOKEN_MODULE,
    TOKEN_THREAD,
    TOKEN_NOEXCEPT,

    TOKEN_PLUS,
    TOKEN_MINUS,
    TOKEN_ASTERISK,
    TOKEN_SLASH,
    TOKEN_PERCENT,
    TOKEN_INCREMENT,
    TOKEN_DECREMENT,
    TOKEN_ASSIGN,
    TOKEN_PLUS_ASSIGN,
    TOKEN_MINUS_ASSIGN,
    TOKEN_MUL_ASSIGN,
    TOKEN_DIV_ASSIGN,
    TOKEN_MOD_ASSIGN,
    TOKEN_BITAND,
    TOKEN_BITOR,
    TOKEN_BITXOR,
    TOKEN_BITNOT,
    TOKEN_SHL,
    TOKEN_SHR,
    TOKEN_SHL_ASSIGN,
    TOKEN_SHR_ASSIGN,
    TOKEN_AND_ASSIGN,
    TOKEN_OR_ASSIGN,
    TOKEN_XOR_ASSIGN,
    TOKEN_AND,
    TOKEN_OR,
    TOKEN_NOT,
    TOKEN_LT,
    TOKEN_GT,
    TOKEN_LE,
    TOKEN_GE,
    TOKEN_EQ,
    TOKEN_NEQ,
    TOKEN_ARROW,
    TOKEN_DOT,
    TOKEN_ELLIPSIS,

    TOKEN_LPAREN,
    TOKEN_RPAREN,
    TOKEN_LBRACKET,
    TOKEN_RBRACKET,
    TOKEN_LBRACE,
    TOKEN_RBRACE,
    TOKEN_COMMA,
    TOKEN_SEMICOLON,
    TOKEN_COLON,
    TOKEN_QUESTION,
    TOKEN_HASH,
    TOKEN_DOUBLE_HASH,
    TOKEN_BACKSLASH,

    TOKEN_PP_INCLUDE,
    TOKEN_PP_DEFINE,
    TOKEN_PP_UNDEF,
    TOKEN_PP_IF,
    TOKEN_PP_IFDEF,
    TOKEN_PP_IFNDEF,
    TOKEN_PP_ELIF,
    TOKEN_PP_ELSE,
    TOKEN_PP_ENDIF,
    TOKEN_PP_LINE,
    TOKEN_PP_ERROR,
    TOKEN_PP_PRAGMA,

    TOKEN_COMMENT_SINGLE,
    TOKEN_COMMENT_MULTI,

    TOKEN_MAX
} TokenType;

typedef struct {
    TokenType type;
    const char* lexeme;
    size_t length;
    size_t line;
    size_t column;
    const char* filename;
} Token;

typedef struct Lexer Lexer;

Lexer* lexer_init(const char* src, size_t length, const char* filename);
void lexer_destroy(Lexer* lexer);
const Token* lexer_next(Lexer* lexer);
const Token* lexer_peek(Lexer* lexer);
void lexer_reset(Lexer* lexer);
const char* lexer_token_name(TokenType type);

#ifdef __cplusplus
}
#endif

#endif