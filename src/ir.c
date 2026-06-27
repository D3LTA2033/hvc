#include "ir.h"
#include "ast.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    IR_ADD, IR_SUB, IR_MUL, IR_DIV,
    IR_NEG,
    IR_LOAD, IR_STORE,
    IR_MOV,
    IR_CMP_EQ, IR_CMP_NE, IR_CMP_LT, IR_CMP_LE, IR_CMP_GT, IR_CMP_GE,
    IR_JMP, IR_JZ, IR_JNZ,
    IR_CALL,
    IR_LABEL,
    IR_RET,
    IR_NOP,
} IROpcode;

typedef struct IRValue {
    enum { IRV_TEMP, IRV_CONST, IRV_LABEL, IRV_FUNCARG } kind;
    union {
        int temp_index;
        long long ival;
        double fval;
        int label_id;
        int arg_index;
    };
} IRValue;

typedef struct IRInstr {
    IROpcode op;
    IRValue dst;
    IRValue src1;
    IRValue src2;
    char *call_func;
    int num_args;
    IRValue* args;
    int label_id;
    struct IRInstr* next;
} IRInstr;

typedef struct IRBasicBlock {
    int label_id;
    IRInstr* instrs;
    IRInstr* instrs_tail;
    struct IRBasicBlock* next;
} IRBasicBlock;

typedef struct IRFunction {
    char* name;
    int num_params;
    int num_temps_allocated;
    IRBasicBlock* bblocks;
    IRBasicBlock* bblocks_tail;
    struct IRFunction* next;
} IRFunction;

typedef struct IRModule {
    IRFunction* functions;
    IRFunction* functions_tail;
} IRModule;

typedef struct IRBuilder {
    IRModule* module;
    IRFunction* cur_func;
    IRBasicBlock* cur_bb;
    int temp_id_gen;
    int label_id_gen;
} IRBuilder;

static IRValue irv_temp(int id) {
    IRValue v;
    v.kind = IRV_TEMP;
    v.temp_index = id;
    return v;
}
static IRValue irv_const(long long val) {
    IRValue v;
    v.kind = IRV_CONST;
    v.ival = val;
    return v;
}
static IRValue irv_label(int id) {
    IRValue v;
    v.kind = IRV_LABEL;
    v.label_id = id;
    return v;
}
static IRValue irv_funcarg(int index) {
    IRValue v;
    v.kind = IRV_FUNCARG;
    v.arg_index = index;
    return v;
}

static IRInstr* ir_instr_new(IROpcode op) {
    IRInstr* instr = (IRInstr*)calloc(1, sizeof(IRInstr));
    instr->op = op;
    return instr;
}
static void ir_bb_append(IRBasicBlock* bb, IRInstr* instr) {
    if (!bb->instrs) {
        bb->instrs = instr;
        bb->instrs_tail = instr;
    } else {
        bb->instrs_tail->next = instr;
        bb->instrs_tail = instr;
    }
}
static IRBasicBlock* ir_func_append_bb(IRFunction* fn, int label_id) {
    IRBasicBlock* bb = (IRBasicBlock*)calloc(1, sizeof(IRBasicBlock));
    bb->label_id = label_id;
    if (!fn->bblocks) {
        fn->bblocks = fn->bblocks_tail = bb;
    } else {
        fn->bblocks_tail->next = bb;
        fn->bblocks_tail = bb;
    }
    return bb;
}

static void irgen_stmt(IRBuilder* irb, ASTNode* n);
static IRValue irgen_expr(IRBuilder* irb, ASTNode* n);

static int ir_new_temp(IRBuilder* irb) {
    int id = irb->temp_id_gen++;
    if (irb->cur_func && id >= irb->cur_func->num_temps_allocated) {
        irb->cur_func->num_temps_allocated = id + 1;
    }
    return id;
}
static int ir_new_label(IRBuilder* irb) {
    return irb->label_id_gen++;
}

static void irgen_block(IRBuilder* irb, ASTNode* block) {
    if (!block || block->kind != AST_NODE_BLOCK) return;
    for (int i = 0; i < block->num_children; ++i) {
        irgen_stmt(irb, block->children[i]);
    }
}
static void irgen_func(IRBuilder* irb, ASTNode* func_decl) {
    IRFunction* fn = (IRFunction*)calloc(1, sizeof(IRFunction));
    fn->name = strdup(func_decl->strval);
    fn->num_params = func_decl->children[1] ? func_decl->children[1]->num_children : 0;
    if (irb->module->functions_tail) {
        irb->module->functions_tail->next = fn;
        irb->module->functions_tail = fn;
    } else {
        irb->module->functions = irb->module->functions_tail = fn;
    }
    irb->cur_func = fn;
    irb->temp_id_gen = 0;
    irb->label_id_gen = 0;
    int entry_label = ir_new_label(irb);
    IRBasicBlock* bb = ir_func_append_bb(fn, entry_label);
    irb->cur_bb = bb;
    for (int i = 0; i < fn->num_params; ++i) {
        IRInstr* mov = ir_instr_new(IR_MOV);
        mov->dst = irv_temp(ir_new_temp(irb));
        mov->src1 = irv_funcarg(i);
        ir_bb_append(irb->cur_bb, mov);
    }
    if (func_decl->num_children > 2)
        irgen_block(irb, func_decl->children[2]);
    IRInstr* ret = ir_instr_new(IR_RET);
    ir_bb_append(irb->cur_bb, ret);
    irb->cur_func = NULL;
    irb->cur_bb = NULL;
}

static void irgen_stmt(IRBuilder* irb, ASTNode* n) {
    switch (n->kind) {
        case AST_NODE_VAR_DECL_STMT:
            if (n->num_children >= 3 && n->children[2]) {
                IRValue rhs = irgen_expr(irb, n->children[2]);
                int tid = ir_new_temp(irb);
                IRInstr* mov = ir_instr_new(IR_MOV);
                mov->dst = irv_temp(tid);
                mov->src1 = rhs;
                ir_bb_append(irb->cur_bb, mov);
            }
            break;
        case AST_NODE_EXPR_STMT:
            if (n->num_children >= 1)
                irgen_expr(irb, n->children[0]);
            break;
        case AST_NODE_RETURN_STMT: {
            IRInstr* ret = ir_instr_new(IR_RET);
            if (n->num_children > 0)
                ret->src1 = irgen_expr(irb, n->children[0]);
            ir_bb_append(irb->cur_bb, ret);
            break;
        }
        case AST_NODE_BLOCK:
            irgen_block(irb, n);
            break;
        case AST_NODE_IF_STMT: {
            IRValue cond = irgen_expr(irb, n->children[0]);
            int then_label = ir_new_label(irb);
            int else_label = n->num_children > 2 ? ir_new_label(irb) : -1;
            int end_label = ir_new_label(irb);
            IRInstr* jz = ir_instr_new(IR_JZ);
            jz->src1 = cond;
            jz->dst = irv_label(n->num_children > 2 ? else_label : end_label);
            ir_bb_append(irb->cur_bb, jz);
            IRBasicBlock* then_bb = ir_func_append_bb(irb->cur_func, then_label);
            irb->cur_bb = then_bb;
            irgen_stmt(irb, n->children[1]);
            IRInstr* jmp = ir_instr_new(IR_JMP);
            jmp->dst = irv_label(end_label);
            ir_bb_append(irb->cur_bb, jmp);
            if (n->num_children > 2) {
                IRBasicBlock* else_bb = ir_func_append_bb(irb->cur_func, else_label);
                irb->cur_bb = else_bb;
                irgen_stmt(irb, n->children[2]);
                IRInstr* jmp2 = ir_instr_new(IR_JMP);
                jmp2->dst = irv_label(end_label);
                ir_bb_append(irb->cur_bb, jmp2);
            }
            IRBasicBlock* end_bb = ir_func_append_bb(irb->cur_func, end_label);
            irb->cur_bb = end_bb;
            break;
        }
        case AST_NODE_WHILE_STMT: {
            int cond_label = ir_new_label(irb);
            int body_label = ir_new_label(irb);
            int end_label = ir_new_label(irb);
            IRBasicBlock* cond_bb = ir_func_append_bb(irb->cur_func, cond_label);
            irb->cur_bb = cond_bb;
            IRValue cond = irgen_expr(irb, n->children[0]);
            IRInstr* jz = ir_instr_new(IR_JZ);
            jz->src1 = cond;
            jz->dst = irv_label(end_label);
            ir_bb_append(irb->cur_bb, jz);
            IRBasicBlock* body_bb = ir_func_append_bb(irb->cur_func, body_label);
            irb->cur_bb = body_bb;
            irgen_stmt(irb, n->children[1]);
            IRInstr* jmp = ir_instr_new(IR_JMP);
            jmp->dst = irv_label(cond_label);
            ir_bb_append(irb->cur_bb, jmp);
            IRBasicBlock* end_bb = ir_func_append_bb(irb->cur_func, end_label);
            irb->cur_bb = end_bb;
            break;
        }
        default:
            break;
    }
}

static IRValue irgen_expr(IRBuilder* irb, ASTNode* n) {
    switch (n->kind) {
        case AST_NODE_LITERAL_INT:
            return irv_const(n->ival);
        case AST_NODE_LITERAL_FLOAT:
            return irv_const((long long)n->fval);
        case AST_NODE_IDENTIFIER: {
            int tid = ir_new_temp(irb);
            return irv_temp(tid);
        }
        case AST_NODE_ASSIGN: {
            IRValue rhs = irgen_expr(irb, n->children[1]);
            IRValue lhs = irgen_expr(irb, n->children[0]);
            IRInstr* store = ir_instr_new(IR_MOV);
            store->dst = lhs;
            store->src1 = rhs;
            ir_bb_append(irb->cur_bb, store);
            return lhs;
        }
        case AST_NODE_BINARY_OP: {
            int op = n->ival;
            IRValue l = irgen_expr(irb, n->children[0]);
            IRValue r = irgen_expr(irb, n->children[1]);
            int tid = ir_new_temp(irb);
            IRInstr* instr = NULL;
            switch (op) {
                case '+': instr = ir_instr_new(IR_ADD); break;
                case '-': instr = ir_instr_new(IR_SUB); break;
                case '*': instr = ir_instr_new(IR_MUL); break;
                case '/': instr = ir_instr_new(IR_DIV); break;
                default: instr = ir_instr_new(IR_NOP); break;
            }
            instr->dst = irv_temp(tid);
            instr->src1 = l;
            instr->src2 = r;
            ir_bb_append(irb->cur_bb, instr);
            return irv_temp(tid);
        }
        case AST_NODE_UNARY_OP: {
            int op = n->ival;
            IRValue src = irgen_expr(irb, n->children[0]);
            int tid = ir_new_temp(irb);
            IRInstr* instr = NULL;
            switch (op) {
                case '-': instr = ir_instr_new(IR_NEG); break;
                default: instr = ir_instr_new(IR_NOP); break;
            }
            instr->dst = irv_temp(tid);
            instr->src1 = src;
            ir_bb_append(irb->cur_bb, instr);
            return irv_temp(tid);
        }
        case AST_NODE_CALL: {
            ASTNode* callee = n->children[0];
            int nargs = n->num_children - 1;
            IRInstr* call = ir_instr_new(IR_CALL);
            call->call_func = callee->strval;
            call->num_args = nargs;
            if (nargs > 0) {
                call->args = (IRValue*)calloc(nargs, sizeof(IRValue));
                for (int i = 0; i < nargs; ++i)
                    call->args[i] = irgen_expr(irb, n->children[i+1]);
            }
            int ret_tid = ir_new_temp(irb);
            call->dst = irv_temp(ret_tid);
            ir_bb_append(irb->cur_bb, call);
            return irv_temp(ret_tid);
        }
        default:
            return irv_temp(ir_new_temp(irb));
    }
}

static void ir_print_val(IRValue v) {
    switch (v.kind) {
        case IRV_TEMP:    printf("t%d", v.temp_index); break;
        case IRV_CONST:   printf("%lld", v.ival); break;
        case IRV_LABEL:   printf("L%d", v.label_id); break;
        case IRV_FUNCARG: printf("arg%d", v.arg_index); break;
        default: printf("?"); break;
    }
}
static void ir_print_instr(IRInstr* i) {
    switch (i->op) {
        case IR_ADD: printf("  "); ir_print_val(i->dst); printf(" = "); ir_print_val(i->src1); printf(" + "); ir_print_val(i->src2); puts(""); break;
        case IR_SUB: printf("  "); ir_print_val(i->dst); printf(" = "); ir_print_val(i->src1); printf(" - "); ir_print_val(i->src2); puts(""); break;
        case IR_MUL: printf("  "); ir_print_val(i->dst); printf(" = "); ir_print_val(i->src1); printf(" * "); ir_print_val(i->src2); puts(""); break;
        case IR_DIV: printf("  "); ir_print_val(i->dst); printf(" = "); ir_print_val(i->src1); printf(" / "); ir_print_val(i->src2); puts(""); break;
        case IR_NEG: printf("  "); ir_print_val(i->dst); printf(" = -"); ir_print_val(i->src1); puts(""); break;
        case IR_MOV: printf("  "); ir_print_val(i->dst); printf(" = "); ir_print_val(i->src1); puts(""); break;
        case IR_LOAD: printf("  "); ir_print_val(i->dst); printf(" = *"); ir_print_val(i->src1); puts(""); break;
        case IR_STORE: printf("  *"); ir_print_val(i->dst); printf(" = "); ir_print_val(i->src1); puts(""); break;
        case IR_CMP_EQ: case IR_CMP_NE: case IR_CMP_LT: case IR_CMP_LE:
        case IR_CMP_GT: case IR_CMP_GE:
            printf("  "); ir_print_val(i->dst); printf(" = cmp(%d) ", i->op); ir_print_val(i->src1); printf(", "); ir_print_val(i->src2); puts(""); break;
        case IR_JMP: printf("  jmp "); ir_print_val(i->dst); puts(""); break;
        case IR_JZ:  printf("  jz "); ir_print_val(i->src1); printf(", "); ir_print_val(i->dst); puts(""); break;
        case IR_JNZ: printf("  jnz "); ir_print_val(i->src1); printf(", "); ir_print_val(i->dst); puts(""); break;
        case IR_CALL:
            printf("  ");
            ir_print_val(i->dst);
            printf(" = call %s(", i->call_func);
            for (int a = 0; a < i->num_args; ++a) {
                ir_print_val(i->args[a]);
                if (a < i->num_args-1) printf(", ");
            }
            printf(")\n");
            break;
        case IR_LABEL: printf("L%d:\n", i->label_id); break;
        case IR_RET: printf("  ret "); ir_print_val(i->src1); puts(""); break;
        case IR_NOP: printf("  nop\n"); break;
        default: printf("  ??\n"); break;
    }
}
static void ir_print_bb(IRBasicBlock* bb) {
    printf("L%d:\n", bb->label_id);
    for (IRInstr* i = bb->instrs; i; i = i->next)
        ir_print_instr(i);
}
static void ir_print_func(IRFunction* fn) {
    printf("function %s(%d temps):\n", fn->name, fn->num_temps_allocated);
    for (IRBasicBlock* bb = fn->bblocks; bb; bb = bb->next)
        ir_print_bb(bb);
}
static void ir_print_module(IRModule* mod) {
    for (IRFunction* fn = mod->functions; fn; fn = fn->next) {
        ir_print_func(fn);
    }
}

static int ir_validate_module(IRModule* mod) {
    int ok = 1;
    for (IRFunction* fn = mod->functions; fn; fn = fn->next) {
        if (!fn->bblocks) {
            printf("Warning: function %s has no code.\n", fn->name);
            ok = 0;
        }
    }
    return ok;
}

IRModule* ir_build(ASTNode* ast) {
    IRBuilder builder = {0};
    builder.module = (IRModule*)calloc(1, sizeof(IRModule));
    if (ast->kind == AST_NODE_TRANSLATION_UNIT) {
        for (int i = 0; i < ast->num_children; ++i) {
            ASTNode* child = ast->children[i];
            if (child->kind == AST_NODE_FUNC_DECL) {
                irgen_func(&builder, child);
            }
        }
    }
    return builder.module;
}

void ir_print(IRModule* mod) {
    ir_print_module(mod);
}

int ir_validate(IRModule* mod) {
    return ir_validate_module(mod);
}