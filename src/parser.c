#include "parser.h"
#include "lexer.h"
#include "hv/diagnostics.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

typedef struct Parser {
    Lexer* lx;
    Token current;
    int panic_mode;
    const char* filename;
} Parser;

static void parser_advance(Parser* p);
static int parser_match(Parser* p, TokenKind kind);
static int parser_expect(Parser* p, TokenKind kind, const char* msg);
static void parser_error(Parser* p, const char* msg);
static void parser_sync(Parser* p);

static ASTExpr* parse_expression(Parser* p, int prec);
static ASTExpr* parse_primary(Parser* p);
static ASTExpr* parse_unary(Parser* p);
static ASTExpr* parse_postfix(Parser* p, ASTExpr* lhs);
static ASTExpr* parse_binary(Parser* p, ASTExpr* lhs, int prec);
static int get_precedence(TokenKind kind);

static ASTStmt* parse_statement(Parser* p);
static ASTStmt* parse_compound_stmt(Parser* p);
static ASTStmt* parse_if_stmt(Parser* p);
static ASTStmt* parse_while_stmt(Parser* p);
static ASTStmt* parse_for_stmt(Parser* p);
static ASTStmt* parse_return_stmt(Parser* p);
static ASTStmt* parse_decl_stmt(Parser* p);
static ASTStmt* parse_expr_stmt(Parser* p);

static ASTDecl* parse_function(Parser* p, ASTType* ret_type, const char* name);
static ASTDecl* parse_global(Parser* p);

static ASTType* parse_type(Parser* p);

static Parser* parser_create(Lexer* lx, const char* filename) {
    Parser* p = (Parser*)calloc(1, sizeof(Parser));
    p->lx = lx;
    p->filename = filename;
    parser_advance(p);
    return p;
}

static void parser_destroy(Parser* p) {
    free(p);
}

static void parser_advance(Parser* p) {
    p->current = lexer_next_token(p->lx);
}

static int parser_match(Parser* p, TokenKind kind) {
    if (p->current.kind == kind) {
        parser_advance(p);
        return 1;
    }
    return 0;
}

static int parser_expect(Parser* p, TokenKind kind, const char* msg) {
    if (parser_match(p, kind)) return 1;
    parser_error(p, msg);
    return 0;
}

static void parser_error(Parser* p, const char* msg) {
    if (!p->panic_mode) {
        diag_error(
            p->filename,
            p->current.line,
            p->current.column,
            DIAG_CODE_SYNTAX_ERROR,
            "%s (found '%.*s')",
            msg, (int)p->current.length, p->current.text
        );
        p->panic_mode = 1;
    }
}

static void parser_sync(Parser* p) {
    p->panic_mode = 0;
    while (p->current.kind != TOKEN_EOF) {
        switch(p->current.kind) {
            case TOKEN_SEMICOLON:
            case TOKEN_RBRACE:
                parser_advance(p);
                return;
            default:
                parser_advance(p);
        }
    }
}

enum {
    PREC_NONE = 0,
    PREC_ASSIGN = 1,
    PREC_CONDITIONAL,
    PREC_OR,
    PREC_AND,
    PREC_BITOR,
    PREC_BITXOR,
    PREC_BITAND,
    PREC_EQUALITY,
    PREC_RELATIONAL,
    PREC_SHIFT,
    PREC_ADD,
    PREC_MUL,
    PREC_PREFIX,
    PREC_POSTFIX,
    PREC_CALL,
};

static int get_precedence(TokenKind kind) {
    switch (kind) {
        case TOKEN_ASSIGN:       return PREC_ASSIGN;
        case TOKEN_PLUS:         
        case TOKEN_MINUS:        return PREC_ADD;
        case TOKEN_STAR:
        case TOKEN_SLASH:
        case TOKEN_PERCENT:      return PREC_MUL;
        case TOKEN_EQUAL:
        case TOKEN_NEQUAL:       return PREC_EQUALITY;
        case TOKEN_LT:
        case TOKEN_LTE:
        case TOKEN_GT:
        case TOKEN_GTE:          return PREC_RELATIONAL;
        case TOKEN_AND:          return PREC_AND;
        case TOKEN_OR:           return PREC_OR;
        case TOKEN_BITAND:       return PREC_BITAND;
        case TOKEN_BITOR:        return PREC_BITOR;
        case TOKEN_BITXOR:       return PREC_BITXOR;
        case TOKEN_LSHIFT:
        case TOKEN_RSHIFT:       return PREC_SHIFT;
        case TOKEN_LPAREN:       return PREC_CALL;
        case TOKEN_DOT:          return PREC_POSTFIX;
        default:                 return PREC_NONE;
    }
}

static ASTExpr* parse_primary(Parser* p) {
    ASTExpr* expr = NULL;
    if (p->current.kind == TOKEN_INT_LITERAL) {
        expr = ast_make_int_literal(p->current.value_int);
        parser_advance(p);
    } else if (p->current.kind == TOKEN_FLOAT_LITERAL) {
        expr = ast_make_float_literal(p->current.value_float);
        parser_advance(p);
    } else if (p->current.kind == TOKEN_CHAR_LITERAL) {
        expr = ast_make_char_literal(p->current.value_int);
        parser_advance(p);
    } else if (p->current.kind == TOKEN_STRING_LITERAL) {
        expr = ast_make_string_literal(strdup(p->current.text));
        parser_advance(p);
    } else if (p->current.kind == TOKEN_IDENTIFIER) {
        char* name = strndup(p->current.text, p->current.length);
        expr = ast_make_var(name);
        parser_advance(p);
    } else if (parser_match(p, TOKEN_LPAREN)) {
        expr = parse_expression(p, PREC_NONE);
        parser_expect(p, TOKEN_RPAREN, "Expected ')'");
    } else {
        parser_error(p, "Expected expression");
        parser_advance(p);
    }
    return expr;
}

static ASTExpr* parse_unary(Parser* p) {
    TokenKind k = p->current.kind;
    if (k == TOKEN_MINUS || k == TOKEN_PLUS || k == TOKEN_BANG || 
        k == TOKEN_TILDE || k == TOKEN_STAR || k == TOKEN_AND) {
        parser_advance(p);
        ASTExpr* rhs = parse_unary(p);
        return ast_make_unary(k, rhs);
    } else {
        return parse_primary(p);
    }
}

static ASTExpr* parse_postfix(Parser* p, ASTExpr* lhs) {
    for (;;) {
        if (parser_match(p, TOKEN_LPAREN)) {
            ASTExprList* args = ast_make_expr_list();
            if (p->current.kind != TOKEN_RPAREN) {
                do {
                    ASTExpr* arg = parse_expression(p, PREC_ASSIGN);
                    ast_expr_list_append(args, arg);
                } while (parser_match(p, TOKEN_COMMA));
            }
            parser_expect(p, TOKEN_RPAREN, "Expected ')'");
            lhs = ast_make_call(lhs, args);
        } else if (parser_match(p, TOKEN_LBRACKET)) {
            ASTExpr* index = parse_expression(p, PREC_ASSIGN);
            parser_expect(p, TOKEN_RBRACKET, "Expected ']'");
            lhs = ast_make_index(lhs, index);
        } else if (parser_match(p, TOKEN_DOT)) {
            if (p->current.kind != TOKEN_IDENTIFIER) {
                parser_error(p, "Expected field name after '.'");
                parser_advance(p);
                continue;
            }
            char* member = strndup(p->current.text, p->current.length);
            parser_advance(p);
            lhs = ast_make_field(lhs, member);
        } else {
            break;
        }
    }
    return lhs;
}

static ASTExpr* parse_binary(Parser* p, ASTExpr* lhs, int prec) {
    for (;;) {
        int tok_prec = get_precedence(p->current.kind);
        if (tok_prec < prec)
            break;
        TokenKind op = p->current.kind;
        parser_advance(p);
        int next_prec = tok_prec + (op == TOKEN_ASSIGN ? 0 : 1);
        ASTExpr* rhs = parse_expression(p, next_prec);
        lhs = ast_make_binary(op, lhs, rhs);
    }
    return lhs;
}

static ASTExpr* parse_expression(Parser* p, int prec) {
    ASTExpr* lhs = parse_unary(p);
    lhs = parse_postfix(p, lhs);
    return parse_binary(p, lhs, prec);
}

static ASTStmt* parse_compound_stmt(Parser* p) {
    ASTStmtList* stmts = ast_make_stmt_list();
    parser_expect(p, TOKEN_LBRACE, "Expected '{' to open compound statement");
    while (p->current.kind != TOKEN_RBRACE && p->current.kind != TOKEN_EOF) {
        ASTStmt* stmt = parse_statement(p);
        if (stmt)
            ast_stmt_list_append(stmts, stmt);
        else
            parser_sync(p);
    }
    parser_expect(p, TOKEN_RBRACE, "Expected '}' to close compound statement");
    return ast_make_compound_stmt(stmts);
}

static ASTStmt* parse_if_stmt(Parser* p) {
    parser_expect(p, TOKEN_KW_IF, "Expected 'if'");
    parser_expect(p, TOKEN_LPAREN, "Expected '(' after 'if'");
    ASTExpr* cond = parse_expression(p, PREC_ASSIGN);
    parser_expect(p, TOKEN_RPAREN, "Expected ')'");
    ASTStmt* then_branch = parse_statement(p);
    ASTStmt* else_branch = NULL;
    if (parser_match(p, TOKEN_KW_ELSE)) {
        else_branch = parse_statement(p);
    }
    return ast_make_if_stmt(cond, then_branch, else_branch);
}

static ASTStmt* parse_while_stmt(Parser* p) {
    parser_expect(p, TOKEN_KW_WHILE, "Expected 'while'");
    parser_expect(p, TOKEN_LPAREN, "Expected '(' after 'while'");
    ASTExpr* cond = parse_expression(p, PREC_ASSIGN);
    parser_expect(p, TOKEN_RPAREN, "Expected ')'");
    ASTStmt* body = parse_statement(p);
    return ast_make_while_stmt(cond, body);
}

static ASTStmt* parse_for_stmt(Parser* p) {
    parser_expect(p, TOKEN_KW_FOR, "Expected 'for'");
    parser_expect(p, TOKEN_LPAREN, "Expected '(' after 'for'");
    ASTStmt* init = NULL, *step = NULL;
    ASTExpr* cond = NULL;
    if (!parser_match(p, TOKEN_SEMICOLON))
        init = parse_expr_stmt(p);
    if (!parser_match(p, TOKEN_SEMICOLON))
        cond = parse_expression(p, PREC_ASSIGN), parser_expect(p, TOKEN_SEMICOLON, "Expected ';' in 'for'");
    if (p->current.kind != TOKEN_RPAREN)
        step = parse_expr_stmt(p);
    parser_expect(p, TOKEN_RPAREN, "Expected ')'");
    ASTStmt* body = parse_statement(p);
    return ast_make_for_stmt(init, cond, step, body);
}

static ASTStmt* parse_return_stmt(Parser* p) {
    parser_expect(p, TOKEN_KW_RETURN, "Expected 'return'");
    ASTExpr* val = NULL;
    if (p->current.kind != TOKEN_SEMICOLON)
        val = parse_expression(p, PREC_ASSIGN);
    parser_expect(p, TOKEN_SEMICOLON, "Expected ';' after 'return'");
    return ast_make_return_stmt(val);
}

static ASTStmt* parse_decl_stmt(Parser* p) {
    ASTType* type = parse_type(p);
    if (p->current.kind != TOKEN_IDENTIFIER) {
        parser_error(p, "Expected variable name");
        parser_sync(p);
        return NULL;
    }
    char* name = strndup(p->current.text, p->current.length);
    parser_advance(p);

    ASTExpr* init = NULL;
    if (parser_match(p, TOKEN_ASSIGN)) {
        init = parse_expression(p, PREC_ASSIGN);
    }
    parser_expect(p, TOKEN_SEMICOLON, "Expected ';' after variable declaration");
    return ast_make_var_decl(type, name, init);
}

static ASTStmt* parse_expr_stmt(Parser* p) {
    ASTExpr* expr = parse_expression(p, PREC_ASSIGN);
    parser_expect(p, TOKEN_SEMICOLON, "Expected ';' after expression");
    return ast_make_expr_stmt(expr);
}

static ASTStmt* parse_statement(Parser* p) {
    switch (p->current.kind) {
        case TOKEN_LBRACE:
            return parse_compound_stmt(p);
        case TOKEN_KW_IF:
            return parse_if_stmt(p);
        case TOKEN_KW_WHILE:
            return parse_while_stmt(p);
        case TOKEN_KW_FOR:
            return parse_for_stmt(p);
        case TOKEN_KW_RETURN:
            return parse_return_stmt(p);
        case TOKEN_KW_INT:
        case TOKEN_KW_FLOAT:
        case TOKEN_KW_CHAR:
        case TOKEN_KW_VOID:
            return parse_decl_stmt(p);
        default:
            return parse_expr_stmt(p);
    }
}

static ASTType* parse_type(Parser* p) {
    if (p->current.kind == TOKEN_KW_INT) {
        parser_advance(p); return ast_make_type(TYPE_INT);
    } else if (p->current.kind == TOKEN_KW_FLOAT) {
        parser_advance(p); return ast_make_type(TYPE_FLOAT);
    } else if (p->current.kind == TOKEN_KW_CHAR) {
        parser_advance(p); return ast_make_type(TYPE_CHAR);
    } else if (p->current.kind == TOKEN_KW_VOID) {
        parser_advance(p); return ast_make_type(TYPE_VOID);
    } else {
        parser_error(p, "Unknown type");
        parser_advance(p);
        return ast_make_type(TYPE_ERROR);
    }
}

static ASTDecl* parse_function(Parser* p, ASTType* ret_type, const char* name) {
    parser_expect(p, TOKEN_LPAREN, "Expected '(' after function name");
    ASTParamList* params = ast_make_param_list();
    if (p->current.kind != TOKEN_RPAREN) {
        do {
            ASTType* ty = parse_type(p);
            if (p->current.kind != TOKEN_IDENTIFIER) {
                parser_error(p, "Expected parameter name");
                parser_sync(p);
                continue;
            }
            char* pname = strndup(p->current.text, p->current.length);
            parser_advance(p);
            ast_param_list_append(params, ty, pname);
        } while (parser_match(p, TOKEN_COMMA));
    }
    parser_expect(p, TOKEN_RPAREN, "Expected ')'");
    ASTStmt* body = parse_compound_stmt(p);
    return ast_make_func_decl(ret_type, strdup(name), params, body);
}

static ASTDecl* parse_global(Parser* p) {
    ASTType* type = parse_type(p);
    if (p->current.kind != TOKEN_IDENTIFIER) {
        parser_error(p, "Expected global variable or function name");
        parser_sync(p);
        return NULL;
    }
    char* name = strndup(p->current.text, p->current.length);
    parser_advance(p);

    if (p->current.kind == TOKEN_LPAREN) {
        return parse_function(p, type, name);
    } else {
        ASTExpr* init = NULL;
        if (parser_match(p, TOKEN_ASSIGN)) {
            init = parse_expression(p, PREC_ASSIGN);
        }
        parser_expect(p, TOKEN_SEMICOLON, "Expected ';' after global variable");
        return ast_make_global_var_decl(type, name, init);
    }
}

ASTTranslationUnit* parse_translation_unit(Lexer* lx, const char* filename) {
    Parser* p = parser_create(lx, filename);
    ASTDeclList* decls = ast_make_decl_list();

    while (p->current.kind != TOKEN_EOF) {
        ASTDecl* decl = parse_global(p);
        if (decl)
            ast_decl_list_append(decls, decl);
        else
            parser_sync(p);
    }
    parser_destroy(p);
    return ast_make_translation_unit(decls);
}