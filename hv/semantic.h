#ifndef HV_SEMANTIC_H
#define HV_SEMANTIC_H

#include "hv/common.h"
#include "hv/ast.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum TypeKind {
    TYPE_INVALID = 0,
    TYPE_VOID,
    TYPE_BOOL,
    TYPE_CHAR,
    TYPE_SHORT,
    TYPE_INT,
    TYPE_LONG,
    TYPE_FLOAT,
    TYPE_DOUBLE,
    TYPE_POINTER,
    TYPE_ARRAY,
    TYPE_FUNCTION,
    TYPE_STRUCT,
    TYPE_UNION,
    TYPE_ENUM,
    TYPE_TYPEDEF,
} TypeKind;

typedef struct Type {
    TypeKind kind;
    union {
        struct {
            struct Type* base;
            size_t array_len;
        };
        struct {
            struct Type** param_types;
            size_t param_count;
            struct Type* return_type;
            bool is_variadic;
        } func;
        struct {
            const char* tag;
        } agg;
        struct {
            const char* name;
            struct Type* aliased;
        } tdef;
    };
    size_t size;
    size_t align;
} Type;

typedef enum SymbolKind {
    SYMBOL_INVALID = 0,
    SYMBOL_VARIABLE,
    SYMBOL_FUNCTION,
    SYMBOL_STRUCT,
    SYMBOL_UNION,
    SYMBOL_ENUM,
    SYMBOL_TYPEDEF,
} SymbolKind;

typedef struct Symbol {
    SymbolKind kind;
    const char* name;
    Type* type;
    AstNode* decl_node;
    bool is_defined;
    bool is_used;
    struct Symbol* next;
} Symbol;

typedef struct Scope {
    struct Scope* parent;
    Symbol** symbols;
    size_t symbol_count;
    size_t symbol_capacity;
    AstNode* scope_node;
} Scope;

typedef struct SemanticContext {
    Scope* global_scope;
    Scope* current_scope;
    size_t error_count;
    size_t warning_count;
} SemanticContext;

SemanticContext* semantic_init(void);
void semantic_destroy(SemanticContext* ctx);
int semantic_check(SemanticContext* ctx, AstNode* root);
Symbol* semantic_resolve(SemanticContext* ctx, const char* name);
int semantic_validate(SemanticContext* ctx, AstNode* root);

#ifdef __cplusplus
}
#endif

#endif