#include "ast.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char* ast_node_kind_str(ASTNodeKind kind) {
    switch (kind) {
        case AST_NODE_TRANSLATION_UNIT: return "TranslationUnit";
        case AST_NODE_DECL_LIST:        return "DeclList";
        case AST_NODE_FUNC_DECL:        return "FunctionDecl";
        case AST_NODE_GLOBAL_VAR_DECL:  return "GlobalVarDecl";
        case AST_NODE_TYPE:             return "Type";
        case AST_NODE_PARAM_LIST:       return "ParamList";
        case AST_NODE_PARAM_DECL:       return "ParamDecl";
        case AST_NODE_BLOCK:            return "Block";
        case AST_NODE_EXPR_STMT:        return "ExprStmt";
        case AST_NODE_RETURN_STMT:      return "ReturnStmt";
        case AST_NODE_IF_STMT:          return "IfStmt";
        case AST_NODE_WHILE_STMT:       return "WhileStmt";
        case AST_NODE_FOR_STMT:         return "ForStmt";
        case AST_NODE_BREAK_STMT:       return "BreakStmt";
        case AST_NODE_CONTINUE_STMT:    return "ContinueStmt";
        case AST_NODE_VAR_DECL_STMT:    return "VarDeclStmt";
        case AST_NODE_ASSIGN:           return "Assign";
        case AST_NODE_BINARY_OP:        return "BinaryOp";
        case AST_NODE_UNARY_OP:         return "UnaryOp";
        case AST_NODE_CALL:             return "Call";
        case AST_NODE_IDENTIFIER:       return "Identifier";
        case AST_NODE_LITERAL_INT:      return "LiteralInt";
        case AST_NODE_LITERAL_FLOAT:    return "LiteralFloat";
        case AST_NODE_LITERAL_STRING:   return "LiteralString";
        case AST_NODE_EMPTY:            return "Empty";
        default:                        return "Unknown";
    }
}

ASTNode* ast_node_new(ASTNodeKind kind) {
    ASTNode* node = (ASTNode*)calloc(1, sizeof(ASTNode));
    node->kind = kind;
    node->children = NULL;
    node->num_children = 0;
    node->children_cap = 0;
    return node;
}

void ast_node_append_child(ASTNode* parent, ASTNode* child) {
    if (!parent || !child) return;
    if (parent->num_children == parent->children_cap) {
        size_t cap = parent->children_cap ? parent->children_cap * 2 : 4;
        ASTNode** new_children = (ASTNode**)realloc(parent->children, sizeof(ASTNode*) * cap);
        if (!new_children) return;
        parent->children = new_children;
        parent->children_cap = cap;
    }
    parent->children[parent->num_children++] = child;
}

void ast_node_free(ASTNode* node) {
    if (!node) return;
    for (size_t i = 0; i < node->num_children; ++i) {
        ast_node_free(node->children[i]);
    }
    free(node->children);
    node->children = NULL;
    switch (node->kind) {
        case AST_NODE_IDENTIFIER:
        case AST_NODE_LITERAL_STRING:
        case AST_NODE_TYPE:
            free(node->strval);
            break;
        case AST_NODE_FUNC_DECL:
            free(node->name);
            break;
        default:
            break;
    }
    free(node);
}

static void ast_dump_internal(const ASTNode* node, int depth) {
    if (!node) return;
    for (int i = 0; i < depth; ++i) printf("  ");
    printf("%s", ast_node_kind_str(node->kind));
    switch (node->kind) {
        case AST_NODE_IDENTIFIER:
        case AST_NODE_LITERAL_STRING:
        case AST_NODE_TYPE:
            if (node->strval) printf(" \"%s\"", node->strval);
            break;
        case AST_NODE_LITERAL_INT:
            printf(" %lld", (long long)node->ival);
            break;
        case AST_NODE_LITERAL_FLOAT:
            printf(" %g", node->fval);
            break;
        case AST_NODE_FUNC_DECL:
            if (node->name) printf(" %s", node->name);
            break;
        case AST_NODE_BINARY_OP:
            printf(" '%s'", node->op);
            break;
        case AST_NODE_UNARY_OP:
            printf(" '%s'", node->op);
            break;
        default:
            break;
    }
    printf("\n");
    for (size_t i = 0; i < node->num_children; ++i) {
        ast_dump_internal(node->children[i], depth + 1);
    }
}

void ast_dump(const ASTNode* root) {
    ast_dump_internal(root, 0);
}

ASTNode* ast_make_translation_unit(ASTNode* decl_list) {
    ASTNode* node = ast_node_new(AST_NODE_TRANSLATION_UNIT);
    if (decl_list) ast_node_append_child(node, decl_list);
    return node;
}

ASTNode* ast_make_decl_list(void) {
    return ast_node_new(AST_NODE_DECL_LIST);
}

void ast_decl_list_append(ASTNode* decl_list, ASTNode* decl) {
    ast_node_append_child(decl_list, decl);
}

ASTNode* ast_make_func_decl(const char* name, ASTNode* ret_type, ASTNode* params, ASTNode* body) {
    ASTNode* node = ast_node_new(AST_NODE_FUNC_DECL);
    if (name) node->name = strdup(name);
    if (ret_type) ast_node_append_child(node, ret_type);
    if (params) ast_node_append_child(node, params);
    if (body) ast_node_append_child(node, body);
    return node;
}

ASTNode* ast_make_global_var_decl(ASTNode* type, const char* name, ASTNode* init) {
    ASTNode* node = ast_node_new(AST_NODE_GLOBAL_VAR_DECL);
    if (name) node->name = strdup(name);
    if (type) ast_node_append_child(node, type);
    if (init) ast_node_append_child(node, init);
    return node;
}

ASTNode* ast_make_type(const char* typename) {
    ASTNode* node = ast_node_new(AST_NODE_TYPE);
    if (typename) node->strval = strdup(typename);
    return node;
}

ASTNode* ast_make_identifier(const char* name) {
    ASTNode* node = ast_node_new(AST_NODE_IDENTIFIER);
    if (name) node->strval = strdup(name);
    return node;
}

ASTNode* ast_make_literal_int(long long ival) {
    ASTNode* node = ast_node_new(AST_NODE_LITERAL_INT);
    node->ival = ival;
    return node;
}

ASTNode* ast_make_literal_float(double fval) {
    ASTNode* node = ast_node_new(AST_NODE_LITERAL_FLOAT);
    node->fval = fval;
    return node;
}

ASTNode* ast_make_literal_string(const char* sval) {
    ASTNode* node = ast_node_new(AST_NODE_LITERAL_STRING);
    if (sval) node->strval = strdup(sval);
    return node;
}