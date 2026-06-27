#include "semantic.h"
#include "ast.h"
#include "hv/diagnostics.h"
#include <stdlib.h>
#include <string.h>
#include <stdio.h>

typedef struct Symbol {
    char *name;
    ASTType *type;
    enum { SYM_VAR, SYM_FUNC, SYM_TYPE } sym_kind;
    void* decl;
    struct Symbol* next;
} Symbol;

#define SYM_TAB_SIZE 97
typedef struct SymbolTable {
    Symbol *buckets[SYM_TAB_SIZE];
    struct SymbolTable *parent;
} SymbolTable;

static unsigned sym_hash(const char *s) {
    unsigned h = 0;
    for (; *s; s++)
        h = h * 31 + (unsigned char)(*s);
    return h % SYM_TAB_SIZE;
}

static Symbol* symtab_lookup(SymbolTable* tab, const char* name) {
    for (; tab != NULL; tab = tab->parent) {
        unsigned idx = sym_hash(name);
        Symbol* sym = tab->buckets[idx];
        while (sym) {
            if (strcmp(sym->name, name) == 0)
                return sym;
            sym = sym->next;
        }
    }
    return NULL;
}

static Symbol* symtab_insert(SymbolTable* tab, const char* name, ASTType* type, int kind, void* decl) {
    unsigned idx = sym_hash(name);
    Symbol* sym = (Symbol*)calloc(1, sizeof(Symbol));
    sym->name = strdup(name);
    sym->type = type;
    sym->sym_kind = kind;
    sym->decl = decl;
    sym->next = tab->buckets[idx];
    tab->buckets[idx] = sym;
    return sym;
}

typedef struct SemanticContext {
    SymbolTable *current_scope;
    const char* filename;
    int error_count;
} SemanticContext;

static SymbolTable* symtab_push_scope(SymbolTable* cur) {
    SymbolTable* newtab = (SymbolTable*)calloc(1, sizeof(SymbolTable));
    newtab->parent = cur;
    return newtab;
}

static SymbolTable* symtab_pop_scope(SymbolTable* cur) {
    SymbolTable* parent = cur->parent;
    for (int i = 0; i < SYM_TAB_SIZE; ++i) {
        Symbol* sym = cur->buckets[i];
        while (sym) {
            Symbol* next = sym->next;
            free(sym->name);
            free(sym);
            sym = next;
        }
    }
    free(cur);
    return parent;
}

static int type_equals(ASTType* a, ASTType* b) {
    if (a == NULL || b == NULL) return 0;
    if (a->type_kind != b->type_kind) return 0;
    if (a->type_kind == TYPE_STRUCT || a->type_kind == TYPE_ENUM) {
        return strcmp(a->name, b->name) == 0;
    }
    return 1;
}

static void annotate_type(ASTNode* node, ASTType* type) {
    node->type = type;
}

static void semantic_error(SemanticContext* sema, const ASTNode* node, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    diagnostic_verror(sema->filename, node ? node->line : 0, node ? node->col : 0, fmt, ap);
    va_end(ap);
    sema->error_count++;
}

static void analyze_decl(SemanticContext*, ASTNode*);
static void analyze_stmt(SemanticContext*, ASTNode*);
static ASTType* analyze_expr(SemanticContext*, ASTNode*);
static ASTType* analyze_type(SemanticContext*, ASTNode*);

void analyze(ASTNode* translation_unit, const char* filename) {
    SemanticContext sema = {0};
    sema.current_scope = symtab_push_scope(NULL);
    sema.filename = filename;
    sema.error_count = 0;

    if (!translation_unit || translation_unit->kind != AST_NODE_TRANSLATION_UNIT) {
        diagnostic_error(filename, 0, 0, "Semantic error: Not a translation unit.");
        return;
    }

    ASTNode* decls = translation_unit->children[0];
    for (size_t i = 0; i < decls->num_children; ++i) {
        analyze_decl(&sema, decls->children[i]);
    }

    symtab_pop_scope(sema.current_scope);

    if (sema.error_count > 0) {
        printf("Semantic analysis failed with %d error(s).\n", sema.error_count);
    }
}

static void analyze_decl(SemanticContext* sema, ASTNode* decl) {
    if (!decl) return;

    switch (decl->kind) {
    case AST_NODE_FUNC_DECL: {
        const char* name = decl->strval;
        if (symtab_lookup(sema->current_scope, name)) {
            semantic_error(sema, decl, "Redefinition of function '%s'", name);
            return;
        }
        ASTType* type = analyze_type(sema, decl->children[0]);
        symtab_insert(sema->current_scope, name, type, SYM_FUNC, decl);
        sema->current_scope = symtab_push_scope(sema->current_scope);
        ASTNode* params = decl->children[1];
        for (size_t i = 0; i < params->num_children; ++i) {
            ASTNode* param = params->children[i];
            const char* pname = param->strval;
            ASTType* ptype = analyze_type(sema, param->children[0]);
            if (symtab_lookup(sema->current_scope, pname)) {
                semantic_error(sema, param, "Duplicate parameter name '%s'", pname);
                continue;
            }
            symtab_insert(sema->current_scope, pname, ptype, SYM_VAR, param);
        }
        analyze_stmt(sema, decl->children[2]);
        sema->current_scope = symtab_pop_scope(sema->current_scope);
        break;
    }
    case AST_NODE_GLOBAL_VAR_DECL: {
        const char* name = decl->strval;
        if (symtab_lookup(sema->current_scope, name)) {
            semantic_error(sema, decl, "Redefinition of global variable '%s'", name);
            return;
        }
        ASTType* type = analyze_type(sema, decl->children[0]);
        symtab_insert(sema->current_scope, name, type, SYM_VAR, decl);
        if (decl->num_children > 1 && decl->children[1])
            analyze_expr(sema, decl->children[1]);
        break;
    }
    default:
        break;
    }
}

static void analyze_stmt(SemanticContext* sema, ASTNode* stmt) {
    if (!stmt) return;
    switch (stmt->kind) {
    case AST_NODE_BLOCK: {
        sema->current_scope = symtab_push_scope(sema->current_scope);
        for (size_t i = 0; i < stmt->num_children; ++i) {
            analyze_stmt(sema, stmt->children[i]);
        }
        sema->current_scope = symtab_pop_scope(sema->current_scope);
        break;
    }
    case AST_NODE_VAR_DECL_STMT: {
        const char* name = stmt->strval;
        if (symtab_lookup(sema->current_scope, name)) {
            semantic_error(sema, stmt, "Redefinition of variable '%s'", name);
            return;
        }
        ASTType* type = analyze_type(sema, stmt->children[0]);
        symtab_insert(sema->current_scope, name, type, SYM_VAR, stmt);
        if (stmt->num_children > 1 && stmt->children[1])
            analyze_expr(sema, stmt->children[1]);
        break;
    }
    case AST_NODE_EXPR_STMT:
        if (stmt->num_children > 0)
            analyze_expr(sema, stmt->children[0]);
        break;
    case AST_NODE_RETURN_STMT:
        if (stmt->num_children > 0)
            analyze_expr(sema, stmt->children[0]);
        break;
    case AST_NODE_IF_STMT: {
        if (stmt->num_children > 0)
            analyze_expr(sema, stmt->children[0]);
        if (stmt->num_children > 1)
            analyze_stmt(sema, stmt->children[1]);
        if (stmt->num_children > 2)
            analyze_stmt(sema, stmt->children[2]);
        break;
    }
    case AST_NODE_WHILE_STMT:
    case AST_NODE_FOR_STMT:
        for (size_t i = 0; i < stmt->num_children; ++i)
            analyze_stmt(sema, stmt->children[i]);
        break;
    case AST_NODE_BREAK_STMT:
    case AST_NODE_CONTINUE_STMT:
        break;
    default:
        break;
    }
}

static ASTType* analyze_expr(SemanticContext* sema, ASTNode* expr) {
    if (!expr) return NULL;
    switch (expr->kind) {
    case AST_NODE_IDENTIFIER: {
        Symbol* sym = symtab_lookup(sema->current_scope, expr->strval);
        if (!sym) {
            semantic_error(sema, expr, "Undeclared identifier '%s'", expr->strval);
            return NULL;
        }
        annotate_type(expr, sym->type);
        return sym->type;
    }
    case AST_NODE_LITERAL_INT:
        annotate_type(expr, ast_make_type_basic(TYPE_INT));
        return expr->type;
    case AST_NODE_LITERAL_FLOAT:
        annotate_type(expr, ast_make_type_basic(TYPE_FLOAT));
        return expr->type;
    case AST_NODE_ASSIGN: {
        ASTType* lhs_type = analyze_expr(sema, expr->children[0]);
        ASTType* rhs_type = analyze_expr(sema, expr->children[1]);
        if (!type_equals(lhs_type, rhs_type)) {
            semantic_error(sema, expr, "Type mismatch in assignment: cannot assign '%s' to '%s'",
                          lhs_type ? ast_type_to_str(lhs_type) : "<unknown>",
                          rhs_type ? ast_type_to_str(rhs_type) : "<unknown>");
        }
        annotate_type(expr, lhs_type);
        return lhs_type;
    }
    case AST_NODE_BINARY_OP: {
        ASTType* lhs_type = analyze_expr(sema, expr->children[0]);
        ASTType* rhs_type = analyze_expr(sema, expr->children[1]);
        if (!type_equals(lhs_type, rhs_type)) {
            semantic_error(sema, expr, "Type mismatch in binary operation: '%s' and '%s'",
                          lhs_type ? ast_type_to_str(lhs_type) : "<unknown>",
                          rhs_type ? ast_type_to_str(rhs_type) : "<unknown>");
        }
        annotate_type(expr, lhs_type);
        return lhs_type;
    }
    case AST_NODE_CALL: {
        Symbol* sym = NULL;
        if (expr->children[0]->kind == AST_NODE_IDENTIFIER) {
            sym = symtab_lookup(sema->current_scope, expr->children[0]->strval);
        }
        if (!sym || sym->sym_kind != SYM_FUNC) {
            semantic_error(sema, expr, "Called object is not a function");
            return NULL;
        }
        ASTType* fn_type = sym->type;
        ASTNode* args = expr->children[1];
        if (args) {
            for (size_t i = 0; i < args->num_children; ++i) {
                analyze_expr(sema, args->children[i]);
            }
        }
        annotate_type(expr, fn_type ? fn_type->ret_type : NULL);
        return expr->type;
    }
    case AST_NODE_UNARY_OP:
        return analyze_expr(sema, expr->children[0]);
    default:
        break;
    }
    return NULL;
}

static ASTType* analyze_type(SemanticContext* sema, ASTNode* type_node) {
    if (!type_node) return NULL;
    if (type_node->kind == AST_NODE_TYPE)
        return (ASTType*)type_node->type;
    return NULL;
}