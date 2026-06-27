#ifndef HV_VM_H
#define HV_VM_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum {
    HV_OP_NOP = 0,

    HV_OP_LOAD_CONST,   
    HV_OP_LOAD,         
    HV_OP_STORE,        
    HV_OP_MOVE,         

    HV_OP_ADD,          
    HV_OP_SUB,          
    HV_OP_MUL,          
    HV_OP_DIV,          
    HV_OP_MOD,          

    HV_OP_AND,          
    HV_OP_OR,           
    HV_OP_XOR,          
    HV_OP_SHL,          
    HV_OP_SHR,          

    HV_OP_CMP,          

    HV_OP_JMP,          
    HV_OP_JZ,           
    HV_OP_JNZ,          
    HV_OP_JEQ,          
    HV_OP_JNE,          
    HV_OP_JLT,          
    HV_OP_JGT,          

    HV_OP_CALL,         
    HV_OP_RET,          
    HV_OP_PUSH_ARG,     
    HV_OP_POP_ARG,      

    HV_OP_ALLOC,        
    HV_OP_FREE,         
    HV_OP_LOAD_MEM,     
    HV_OP_STORE_MEM,    

    HV_OP_HALT,         

    HV_OP_COUNT
} HVOpCode;

#define HV_REG_COUNT 16

typedef uint8_t HVReg;

typedef struct {
    HVOpCode opcode;
    union {
        struct { HVReg dst, src1, src2;      } r3;
        struct { HVReg dst, src;  int32_t imm; } r2i;
        struct { HVReg dst; uint64_t imm;    } r1l;
        struct { HVReg dst, addr;            } r2;
        struct { HVReg dst;                  } r1;
        struct { HVReg cond, target;         } branch;
        struct { uint64_t imm;               } imm;
    } u;
} HVInstruction;

typedef enum {
    HV_REG_R0 = 0, HV_REG_R1, HV_REG_R2, HV_REG_R3,
    HV_REG_R4, HV_REG_R5, HV_REG_R6, HV_REG_R7,
    HV_REG_R8, HV_REG_R9, HV_REG_R10, HV_REG_R11,
    HV_REG_R12, HV_REG_R13, HV_REG_R14, HV_REG_R15
} HVRegister;

typedef enum {
    HV_STATE_STOPPED = 0,
    HV_STATE_READY,
    HV_STATE_RUNNING,
    HV_STATE_HALTED,
    HV_STATE_FAULT,
    HV_STATE_EXITED,
} HVVMState;

typedef enum {
    HV_STATUS_OK = 0,
    HV_STATUS_HALT,
    HV_STATUS_EXIT,
    HV_STATUS_FAULT_MEMORY,
    HV_STATUS_FAULT_ILLEGAL,
    HV_STATUS_FAULT_OVERFLOW,
    HV_STATUS_LIMIT_STACK,
    HV_STATUS_LIMIT_HEAP,
    HV_STATUS_LIMIT_TIMEOUT,
} HVVMExecutionStatus;

/*
Execution Semantics (per opcode, abbreviated):
- HV_OP_LOAD_CONST: dst = imm64
- HV_OP_LOAD: dst = mem[src + imm32]
- HV_OP_STORE: mem[dst + imm32] = src
- HV_OP_MOVE: dst = src
- HV_OP_ADD/SUB/MUL/DIV/MOD: dst = src1 op src2
- HV_OP_AND/OR/XOR/SHL/SHR: dst = src1 op src2
- HV_OP_CMP: sets condition flags based on (src1 - src2)
- HV_OP_JMP: pc = target
- HV_OP_JZ/JEQ/JNE/JLT/JGT/JNZ: conditional branch per flags/cond
- HV_OP_CALL: pushes return address, jumps to target
- HV_OP_RET: pops return address
- HV_OP_PUSH_ARG: pushes src onto call stack
- HV_OP_POP_ARG: pops from call stack to dst
- HV_OP_ALLOC/FREE: alloc/dealloc heap memory (pointer in dst/src)
- HV_OP_LOAD_MEM/STORE_MEM: dst = mem[src+imm] / mem[dst+imm] = src
- HV_OP_HALT: end execution
- HV_OP_NOP: no operation
*/

#ifdef __cplusplus
}
#endif

#endif