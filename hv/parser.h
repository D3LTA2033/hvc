#ifndef HV_PARSER_H
#define HV_PARSER_H

#ifdef __cplusplus
extern "C" {
#endif

#include "hv/common.h"
#include "hv/lexer.h"

typedef struct AstNode AstNode;
typedef struct AstTranslationUnit AstTranslationUnit;
typedef struct AstStatement AstStatement;
typedef struct AstExpression AstExpression;
typedef struct AstDecl AstDecl;

typedef enum ParserState {
    PARSER_STATE_OK = 0,
    PARSER_STATE_ERROR,
    PARSER_STATE_SYNCHRONIZING
} ParserState;

typedef struct Parser {
    struct Lexer* lexer;
    const Token* current_token;
    const Token* previous_token;
    ParserState state;
    size_t error_count;
    size_t warning_count;
} Parser;

Parser* parser_init(struct Lexer* lexer);
void parser_destroy(Parser* parser);
AstTranslationUnit* parser_parse(Parser* parser);
int parser_has_errors(const Parser* parser);
void parser_sync(Parser* parser);

#ifdef __cplusplus
}
#endif

#endif