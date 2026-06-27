#ifndef HV_AST_H
#define HV_AST_H

#include "hv/common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    AST_NODE_TRANSLATION_UNIT,
    AST_NODE_FUNCTION,
    AST_NODE_VARIABLE,
    AST_NODE_STRUCT,
    AST_NODE_UNION,
    AST_NODE_ENUM,
    AST_NODE_TYPEDEF,
    AST_NODE_EXPRESSION,
    AST_NODE_BINARY,
    AST_NODE_UNARY,
    AST_NODE_ASSIGNMENT,
    AST_NODE_CALL,
    AST_NODE_IDENTIFIER,
    AST_NODE_LITERAL,
    AST_NODE_CAST,
    AST_NODE_MEMBER_ACCESS,
    AST_NODE_ARRAY_ACCESS,
    AST_NODE_POINTER_DEREF,
    AST_NODE_IF,
    AST_NODE_SWITCH,
    AST_NODE_WHILE,
    AST_NODE_FOR,
    AST_NODE_RETURN,
    AST_NODE_BREAK,
    AST_NODE_CONTINUE
} ASTNodeType;

typedef struct AstSourceLocation {
    size_t line;
    size_t column;
    const char* filename;
} AstSourceLocation;

typedef struct AstNode {
    ASTNodeType type;
    AstSourceLocation location;
    struct AstNode* parent;
    struct AstNode** children;
    size_t child_count;
    size_t child_capacity;
} AstNode;

AstNode* ast_new_translation_unit(AstSourceLocation location);
AstNode* ast_new_function(AstSourceLocation location);
AstNode* ast_new_variable(AstSourceLocation location);
AstNode* ast_new_struct(AstSourceLocation location);
AstNode* ast_new_union(AstSourceLocation location);
AstNode* ast_new_enum(AstSourceLocation location);
AstNode* ast_new_typedef(AstSourceLocation location);
AstNode* ast_new_expression(ASTNodeType expr_type, AstSourceLocation location);
AstNode* ast_new_binary(ASTNodeType op_type, AstSourceLocation location, AstNode* left, AstNode* right);
AstNode* ast_new_unary(ASTNodeType op_type, AstSourceLocation location, AstNode* operand);
AstNode* ast_new_assignment(AstSourceLocation location, AstNode* lhs, AstNode* rhs);
AstNode* ast_new_if(AstSourceLocation location, AstNode* cond, AstNode* then_stmt, AstNode* else_stmt);
AstNode* ast_new_switch(AstSourceLocation location, AstNode* cond, AstNode** cases, size_t case_count);
AstNode* ast_new_while(AstSourceLocation location, AstNode* cond, AstNode* body);
AstNode* ast_new_for(AstSourceLocation location, AstNode* init, AstNode* cond, AstNode* step, AstNode* body);
AstNode* ast_new_return(AstSourceLocation location, AstNode* expr);
AstNode* ast_new_break(AstSourceLocation location);
AstNode* ast_new_continue(AstSourceLocation location);
AstNode* ast_new_call(AstSourceLocation location, AstNode* callee, AstNode** args, size_t arg_count);
AstNode* ast_new_identifier(AstSourceLocation location, const char* name);
AstNode* ast_new_literal(AstSourceLocation location, const char* value);
AstNode* ast_new_cast(AstSourceLocation location, AstNode* target_type, AstNode* expr);
AstNode* ast_new_member_access(AstSourceLocation location, AstNode* obj, const char* member);
AstNode* ast_new_array_access(AstSourceLocation location, AstNode* array, AstNode* index);
AstNode* ast_new_pointer_deref(AstSourceLocation location, AstNode* operand);

void ast_destroy(AstNode* node);
void ast_print(const AstNode* node, int indent);

#ifdef __cplusplus
}
#endif

#endif