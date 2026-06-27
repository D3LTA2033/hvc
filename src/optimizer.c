#include "ir.h"
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <stdio.h>

typedef struct {
    bool constant_folding;
    bool dead_code_elim;
    bool copy_propagation;
    bool strength_reduction;
    bool peephole;
} OptFlags;

static bool ir_constant_folding(IRFunction *fn);
static bool ir_dead_code_elim(IRFunction *fn);
static bool ir_copy_propagation(IRFunction *fn);
static bool ir_strength_reduction(IRFunction *fn);
static bool ir_peephole_opt(IRFunction *fn);

static OptFlags default_opt_flags(void) {
    OptFlags f = {1, 1, 1, 1, 1};
    return f;
}

void optimize(IRFunction *ir_module) {
    if (!ir_module) return;
    OptFlags flags = default_opt_flags();
    for (IRFunction *fn = ir_module; fn; fn = fn->next) {
        bool changed;
        do {
            changed = false;
            if (flags.constant_folding)   changed |= ir_constant_folding(fn);
            if (flags.copy_propagation)   changed |= ir_copy_propagation(fn);
            if (flags.strength_reduction) changed |= ir_strength_reduction(fn);
            if (flags.peephole)           changed |= ir_peephole_opt(fn);
            if (flags.dead_code_elim)     changed |= ir_dead_code_elim(fn);
        } while (changed);
    }
}

static bool is_const_value(IRValue *v) {
    return v->kind == IRV_CONST;
}

static bool ir_constant_folding(IRFunction *fn) {
    bool changed = false;
    for (IRBasicBlock *bb = fn->bblocks; bb; bb = bb->next) {
        for (IRInstr *in = bb->instrs; in; in = in->next) {
            switch (in->op) {
                case IR_ADD: case IR_SUB: case IR_MUL: case IR_DIV:
                case IR_CMP_EQ: case IR_CMP_NE: case IR_CMP_LT: case IR_CMP_LE:
                case IR_CMP_GT: case IR_CMP_GE:
                {
                    if (is_const_value(&in->src1) && is_const_value(&in->src2)) {
                        long long v1 = in->src1.ival;
                        long long v2 = in->src2.ival;
                        long long result = 0;
                        bool valid = true;
                        switch (in->op) {
                            case IR_ADD: result = v1 + v2; break;
                            case IR_SUB: result = v1 - v2; break;
                            case IR_MUL: result = v1 * v2; break;
                            case IR_DIV: if (v2 == 0) valid = false;
                                         else result = v1 / v2; break;
                            case IR_CMP_EQ: result = (v1 == v2); break;
                            case IR_CMP_NE: result = (v1 != v2); break;
                            case IR_CMP_LT: result = (v1 <  v2); break;
                            case IR_CMP_LE: result = (v1 <= v2); break;
                            case IR_CMP_GT: result = (v1 >  v2); break;
                            case IR_CMP_GE: result = (v1 >= v2); break;
                            default: valid = false; break;
                        }
                        if (valid) {
                            in->op = IR_MOV;
                            in->src1.kind = IRV_CONST;
                            in->src1.ival = result;
                            in->src2.kind = IRV_TEMP;
                            changed = true;
                        }
                    }
                    break;
                }
                case IR_NEG:
                    if (is_const_value(&in->src1)) {
                        in->op = IR_MOV;
                        in->src1.kind = IRV_CONST;
                        in->src1.ival = -(in->src1.ival);
                        changed = true;
                    }
                    break;
                default: break;
            }
        }
    }
    return changed;
}

static bool ir_copy_propagation(IRFunction *fn) {
    bool changed = false;
    for (IRBasicBlock *bb = fn->bblocks; bb; bb = bb->next) {
        for (IRInstr *in = bb->instrs; in; in = in->next) {
            if (in->op == IR_MOV &&
                in->dst.kind == IRV_TEMP &&
                in->src1.kind == IRV_TEMP) {
                int from = in->dst.temp_index;
                int to = in->src1.temp_index;
                for (IRInstr *scan = in->next; scan; scan = scan->next) {
                    if ((scan->dst.kind == IRV_TEMP && scan->dst.temp_index == from))
                        break;
                    if (scan->src1.kind == IRV_TEMP && scan->src1.temp_index == from) {
                        scan->src1.temp_index = to;
                        changed = true;
                    }
                    if (scan->src2.kind == IRV_TEMP && scan->src2.temp_index == from) {
                        scan->src2.temp_index = to;
                        changed = true;
                    }
                }
            }
        }
    }
    return changed;
}

static bool is_power_of_two(long long x) {
    return x > 0 && (x & (x - 1)) == 0;
}

static int log2_ll(long long x) {
    int res = 0;
    while (x >>= 1) ++res;
    return res;
}

static bool ir_strength_reduction(IRFunction *fn) {
    bool changed = false;
    for (IRBasicBlock *bb = fn->bblocks; bb; bb = bb->next) {
        for (IRInstr *in = bb->instrs; in; in = in->next) {
            if ((in->op == IR_MUL || in->op == IR_DIV) &&
                ((is_const_value(&in->src1) && is_power_of_two(in->src1.ival)) ||
                 (is_const_value(&in->src2) && is_power_of_two(in->src2.ival)))) {
                if (in->op == IR_MUL && is_const_value(&in->src2) && is_power_of_two(in->src2.ival)) {
                    in->op = IR_SHL;
                    in->src2.ival = log2_ll(in->src2.ival);
                    changed = true;
                } else if (in->op == IR_MUL && is_const_value(&in->src1) && is_power_of_two(in->src1.ival)) {
                    IRValue tmp = in->src1;
                    in->src1 = in->src2;
                    in->src2 = tmp;
                    in->op = IR_SHL;
                    in->src2.ival = log2_ll(in->src2.ival);
                    changed = true;
                } else if (in->op == IR_DIV && is_const_value(&in->src2) && is_power_of_two(in->src2.ival)) {
                    in->op = IR_SHR;
                    in->src2.ival = log2_ll(in->src2.ival);
                    changed = true;
                }
            }
        }
    }
    return changed;
}

static bool ir_peephole_opt(IRFunction *fn) {
    bool changed = false;
    for (IRBasicBlock *bb = fn->bblocks; bb; bb = bb->next) {
        for (IRInstr *in = bb->instrs; in; in = in->next) {
            if (in->op == IR_NOP) {
                IRInstr *prev = NULL, *cur = bb->instrs;
                while (cur && cur != in) { prev = cur; cur = cur->next; }
                if (prev)
                    prev->next = in->next;
                else
                    bb->instrs = in->next;
                if (bb->instrs_tail == in)
                    bb->instrs_tail = prev;
                IRInstr *to_free = in;
                in = prev;
                free(to_free);
                changed = true;
            } else if ((in->op == IR_ADD || in->op == IR_SUB) &&
                       ((is_const_value(&in->src1) && in->src1.ival == 0) ||
                        (is_const_value(&in->src2) && in->src2.ival == 0))) {
                in->op = IR_MOV;
                if (in->op == IR_ADD) {
                    in->src1 = is_const_value(&in->src1) && in->src1.ival == 0 ? in->src2 : in->src1;
                }
                in->src2.kind = IRV_TEMP;
                changed = true;
            }
        }
    }
    return changed;
}

static bool uses_temp(IRInstr *in, int temp) {
    return (in->src1.kind == IRV_TEMP && in->src1.temp_index == temp) ||
           (in->src2.kind == IRV_TEMP && in->src2.temp_index == temp);
}

static bool ir_dead_code_elim(IRFunction *fn) {
    bool changed = false;
    for (IRBasicBlock *bb = fn->bblocks; bb; bb = bb->next) {
        unsigned used[1024] = {0};
        for (IRInstr *in = bb->instrs; in; in = in->next) {
            if (in->src1.kind == IRV_TEMP) used[in->src1.temp_index] = 1;
            if (in->src2.kind == IRV_TEMP) used[in->src2.temp_index] = 1;
        }
        IRInstr *prev = NULL, *curr = bb->instrs;
        while (curr) {
            bool to_remove = false;
            if (curr->dst.kind == IRV_TEMP &&
                !used[curr->dst.temp_index]) {
                switch (curr->op) {
                    case IR_MOV: case IR_ADD: case IR_SUB: case IR_MUL: case IR_DIV:
                    case IR_NEG: case IR_CMP_EQ: case IR_CMP_NE:
                    case IR_CMP_LT: case IR_CMP_LE: case IR_CMP_GT: case IR_CMP_GE:
                        to_remove = true;
                        break;
                    default:
                        break;
                }
            }
            if (to_remove) {
                IRInstr *to_free = curr;
                if (prev)
                    prev->next = curr->next;
                else
                    bb->instrs = curr->next;
                if (bb->instrs_tail == curr)
                    bb->instrs_tail = prev;
                curr = curr->next;
                free(to_free);
                changed = true;
            } else {
                prev = curr;
                curr = curr->next;
            }
        }
    }
    return changed;
}