#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>

#define VM_MAX_STACK 4096
#define VM_MAX_HEAP (1024 * 1024)
#define VM_MAX_REGS 256
#define VM_EXEC_LIMIT 10000000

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

typedef union {
    int64_t i;
    double d;
    void* ptr;
} VMValue;

typedef struct {
    int64_t i[VM_MAX_REGS];
    double f[VM_MAX_REGS];
} VMRegs;

typedef struct {
    uint8_t* code;
    size_t size;
} VMBytecode;

typedef struct {
    uint8_t* mem;
    size_t size;
} VMHeap;

typedef struct {
    uint8_t* ip;
    VMBytecode bytecode;
    VMRegs regs;
    int64_t stack[VM_MAX_STACK];
    size_t sp;
    VMHeap heap;
    size_t exec_count;
    bool terminated;
    int exit_code;
} VM;

static void vm_diag(VM* vm, const char* msg) {
    fprintf(stderr, "[VM ERROR] %s\n", msg);
    vm->terminated = true;
    vm->exit_code = 1;
}

static uint8_t vm_fetch_u8(VM* vm) { return *(vm->ip++); }
static uint32_t vm_fetch_u32(VM* vm) {
    uint32_t v = *(uint32_t*)vm->ip;
    vm->ip += 4;
    return v;
}
static int64_t vm_fetch_i64(VM* vm) {
    int64_t v = *(int64_t*)vm->ip;
    vm->ip += 8;
    return v;
}
static double vm_fetch_f64(VM* vm) {
    double v = *(double*)vm->ip;
    vm->ip += 8;
    return v;
}

static bool vm_bounds_check_reg(VM* vm, uint32_t regno) {
    if (regno >= VM_MAX_REGS) {
        vm_diag(vm, "Register out of bounds.");
        return false;
    }
    return true;
}
static bool vm_bounds_check_stack(VM* vm, size_t sp) {
    if (sp >= VM_MAX_STACK) {
        vm_diag(vm, "Stack overflow.");
        return false;
    }
    return true;
}
static bool vm_bounds_check_heap(VM* vm, size_t addr, size_t len) {
    if (addr + len > vm->heap.size) {
        vm_diag(vm, "Heap access out of bounds.");
        return false;
    }
    return true;
}

static void vm_syscall(VM* vm, int call_id, int64_t* args, int nargs) {
    if (call_id == 0) {
        int code = (nargs > 0) ? (int)args[0] : 0;
        vm->terminated = true;
        vm->exit_code = code;
        return;
    } else if (call_id == 1) {
        if (nargs < 3) { vm_diag(vm, "sys_write: wrong number of args."); return; }
        int fd = (int)args[0];
        size_t ptr = (size_t)args[1];
        size_t len = (size_t)args[2];
        if (!vm_bounds_check_heap(vm, ptr, len)) return;
        ssize_t res = write(fd, vm->heap.mem + ptr, len);
        (void)res;
        return;
    }
    vm_diag(vm, "Unknown VM syscall.");
}

static size_t* vm_scan_labels(VMBytecode* bc, size_t* label_count_out) {
    size_t nlabels = 0, cap = 32;
    size_t* label_map = malloc(cap * 2 * sizeof(size_t));
    size_t ip = 0;
    while (ip < bc->size) {
        uint8_t op = bc->code[ip];
        if (op == IR_LABEL) {
            if (nlabels * 2 + 2 > cap * 2) {
                cap *= 2;
                label_map = realloc(label_map, cap * 2 * sizeof(size_t));
            }
            uint32_t label_id = *(uint32_t*)&bc->code[ip + 1];
            label_map[nlabels * 2] = label_id;
            label_map[nlabels * 2 + 1] = ip;
            nlabels++;
            ip += 5;
        } else {
            switch (op) {
                case IR_ADD: case IR_SUB: case IR_MUL: case IR_DIV:
                case IR_CMP_EQ: case IR_CMP_NE: case IR_CMP_LT: case IR_CMP_LE:
                case IR_CMP_GT: case IR_CMP_GE:
                    ip += 1 + 4 * 3;
                    break;
                case IR_NEG: case IR_LOAD: case IR_STORE: case IR_MOV:
                    ip += 1 + 4 * 2;
                    break;
                case IR_JMP:
                    ip += 1 + 4;
                    break;
                case IR_JZ: case IR_JNZ:
                    ip += 1 + 4 * 2;
                    break;
                case IR_CALL: {
                    ip += 1;
                    uint32_t dst = *(uint32_t*)&bc->code[ip]; ip += 4;
                    uint32_t func_id = *(uint32_t*)&bc->code[ip]; ip += 4;
                    uint32_t nargs = *(uint32_t*)&bc->code[ip]; ip += 4;
                    ip += 4 * nargs;
                    break;
                }
                case IR_RET:
                    ip += 1 + 4;
                    break;
                case IR_NOP:
                    ip += 1;
                    break;
                default:
                    ip += 1;
                    break;
            }
        }
    }
    *label_count_out = nlabels;
    return label_map;
}

static size_t vm_find_label_offset(size_t* map, size_t map_n, uint32_t label_id) {
    for (size_t i = 0; i < map_n; ++i)
        if (map[2 * i] == label_id)
            return map[2 * i + 1];
    return (size_t)-1;
}

int vm_execute(VMBytecode* bc) {
    VM vm = {0};
    vm.bytecode = *bc;
    vm.ip = bc->code;
    vm.heap.mem = calloc(1, VM_MAX_HEAP);
    vm.heap.size = VM_MAX_HEAP;
    vm.sp = 0;
    vm.terminated = false;
    vm.exit_code = 0;
    size_t nlabels = 0;
    size_t* labelmap = vm_scan_labels(bc, &nlabels);
    while (!vm.terminated && (size_t)(vm.ip - bc->code) < bc->size) {
        if (++vm.exec_count > VM_EXEC_LIMIT) {
            vm_diag(&vm, "Instruction execution limit exceeded.");
            break;
        }
        uint8_t op = vm_fetch_u8(&vm);
        switch (op) {
            case IR_ADD:
            case IR_SUB:
            case IR_MUL:
            case IR_DIV: {
                uint32_t dst = vm_fetch_u32(&vm);
                uint32_t lhs = vm_fetch_u32(&vm);
                uint32_t rhs = vm_fetch_u32(&vm);
                if (!vm_bounds_check_reg(&vm, dst) ||
                    !vm_bounds_check_reg(&vm, lhs) ||
                    !vm_bounds_check_reg(&vm, rhs))
                    break;
                int64_t lval = vm.regs.i[lhs];
                int64_t rval = vm.regs.i[rhs];
                switch (op) {
                    case IR_ADD: vm.regs.i[dst] = lval + rval; break;
                    case IR_SUB: vm.regs.i[dst] = lval - rval; break;
                    case IR_MUL: vm.regs.i[dst] = lval * rval; break;
                    case IR_DIV:
                        if (rval == 0) {
                            vm_diag(&vm, "Division by zero");
                            break;
                        }
                        vm.regs.i[dst] = lval / rval;
                        break;
                }
                break;
            }
            case IR_NEG: {
                uint32_t dst = vm_fetch_u32(&vm);
                uint32_t src = vm_fetch_u32(&vm);
                if (!vm_bounds_check_reg(&vm, dst) ||
                    !vm_bounds_check_reg(&vm, src))
                    break;
                vm.regs.i[dst] = -vm.regs.i[src];
                break;
            }
            case IR_LOAD: {
                uint32_t dst = vm_fetch_u32(&vm);
                uint32_t src = vm_fetch_u32(&vm);
                if (!vm_bounds_check_reg(&vm, dst) ||
                    !vm_bounds_check_reg(&vm, src))
                    break;
                int64_t addr = vm.regs.i[src];
                if (!vm_bounds_check_heap(&vm, (size_t)addr, sizeof(int64_t)))
                    break;
                vm.regs.i[dst] = *(int64_t*)(vm.heap.mem + addr);
                break;
            }
            case IR_STORE: {
                uint32_t dst = vm_fetch_u32(&vm);
                uint32_t src = vm_fetch_u32(&vm);
                if (!vm_bounds_check_reg(&vm, dst) ||
                    !vm_bounds_check_reg(&vm, src))
                    break;
                int64_t addr = vm.regs.i[dst];
                if (!vm_bounds_check_heap(&vm, (size_t)addr, sizeof(int64_t)))
                    break;
                *(int64_t*)(vm.heap.mem + addr) = vm.regs.i[src];
                break;
            }
            case IR_MOV: {
                uint32_t dst = vm_fetch_u32(&vm);
                uint32_t src = vm_fetch_u32(&vm);
                if (!vm_bounds_check_reg(&vm, dst) ||
                    !vm_bounds_check_reg(&vm, src))
                    break;
                vm.regs.i[dst] = vm.regs.i[src];
                break;
            }
            case IR_CMP_EQ: case IR_CMP_NE: case IR_CMP_LT: case IR_CMP_LE: case IR_CMP_GT: case IR_CMP_GE: {
                uint32_t dst = vm_fetch_u32(&vm);
                uint32_t lhs = vm_fetch_u32(&vm);
                uint32_t rhs = vm_fetch_u32(&vm);
                if (!vm_bounds_check_reg(&vm, dst) ||
                    !vm_bounds_check_reg(&vm, lhs) ||
                    !vm_bounds_check_reg(&vm, rhs))
                    break;
                int64_t lval = vm.regs.i[lhs];
                int64_t rval = vm.regs.i[rhs];
                int64_t result;
                switch (op) {
                    case IR_CMP_EQ: result = (lval == rval); break;
                    case IR_CMP_NE: result = (lval != rval); break;
                    case IR_CMP_LT: result = (lval < rval); break;
                    case IR_CMP_LE: result = (lval <= rval); break;
                    case IR_CMP_GT: result = (lval > rval); break;
                    case IR_CMP_GE: result = (lval >= rval); break;
                    default: result = 0; break;
                }
                vm.regs.i[dst] = result;
                break;
            }
            case IR_JMP: {
                uint32_t label = vm_fetch_u32(&vm);
                size_t off = vm_find_label_offset(labelmap, nlabels, label);
                if (off == (size_t)-1) {
                    vm_diag(&vm, "Invalid jump: label not found");
                    break;
                }
                vm.ip = vm.bytecode.code + off + 5;
                break;
            }
            case IR_JZ:
            case IR_JNZ: {
                uint32_t cond = vm_fetch_u32(&vm);
                uint32_t label = vm_fetch_u32(&vm);
                if (!vm_bounds_check_reg(&vm, cond)) break;
                int64_t v = vm.regs.i[cond];
                int should_branch = ((op == IR_JZ && v == 0) || (op == IR_JNZ && v != 0));
                if (should_branch) {
                    size_t off = vm_find_label_offset(labelmap, nlabels, label);
                    if (off == (size_t)-1) {
                        vm_diag(&vm, "Invalid branch: label not found");
                        break;
                    }
                    vm.ip = vm.bytecode.code + off + 5;
                }
                break;
            }
            case IR_LABEL: {
                vm_fetch_u32(&vm);
                break;
            }
            case IR_CALL: {
                uint32_t dst = vm_fetch_u32(&vm);
                uint32_t func_id = vm_fetch_u32(&vm);
                uint32_t nargs = vm_fetch_u32(&vm);
                int64_t args[16];
                if (nargs > 16) {
                    vm_diag(&vm, "CALL: too many args");
                    break;
                }
                for (uint32_t i = 0; i < nargs; ++i) {
                    uint32_t src = vm_fetch_u32(&vm);
                    if (!vm_bounds_check_reg(&vm, src)) break;
                    args[i] = vm.regs.i[src];
                }
                if (func_id < 1000) {
                    vm_syscall(&vm, func_id, args, nargs);
                } else {
                    vm_diag(&vm, "CALL: only syscall layer implemented");
                }
                break;
            }
            case IR_RET: {
                uint32_t reg = vm_fetch_u32(&vm);
                if (!vm_bounds_check_reg(&vm, reg)) break;
                vm.terminated = true;
                vm.exit_code = (int)vm.regs.i[reg];
                break;
            }
            case IR_NOP: {
                break;
            }
            default:
                vm_diag(&vm, "Invalid or unsupported opcode");
                vm.terminated = true;
                break;
        }
    }
    free(labelmap);
    free(vm.heap.mem);
    return vm.exit_code;
}