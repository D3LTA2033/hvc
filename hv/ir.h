#ifndef HV_IR_H
#define HV_IR_H

#include "hv/common.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum HVIROpcode {
    HVIR_INVALID = 0,
    HVIR_ADD,
    HVIR_SUB,
    HVIR_MUL,
    HVIR_DIV,
    HVIR_LOAD_CONST,
    HVIR_LOAD,
    HVIR_STORE,
    HVIR_CALL,
    HVIR_RET,
    HVIR_BR,
    HVIR_CBR,
    HVIR_CMP,
    HVIR_PHI
} HVIROpcode;

typedef enum HVIRValueKind {
    HVIR_VALUE_INVALID = 0,
    HVIR_VALUE_CONST,
    HVIR_VALUE_TEMP,
    HVIR_VALUE_ARG,
    HVIR_VALUE_GLOBAL,
    HVIR_VALUE_VAR
} HVIRValueKind;

typedef struct HVIRValue HVIRValue;
typedef struct HVIRInstruction HVIRInstruction;
typedef struct HVIRBasicBlock HVIRBasicBlock;
typedef struct HVIRFunction HVIRFunction;
typedef struct HVIRModule HVIRModule;

struct HVIRValue {
    HVIRValueKind kind;
    int type_id;
    union {
        int64_t i64;
        double f64;
        const char* name;
    };
};

struct HVIRInstruction {
    HVIROpcode opcode;
    HVIRValue* result;
    HVIRValue** operands;
    size_t operand_count;
    HVIRInstruction* next;
};

struct HVIRBasicBlock {
    const char* name;
    HVIRInstruction* head;
    HVIRInstruction* tail;
    HVIRInstruction* terminator;
    HVIRBasicBlock* next;
};

struct HVIRFunction {
    const char* name;
    HVIRValue** args;
    size_t arg_count;
    HVIRBasicBlock* entry;
    HVIRBasicBlock* blocks;
    HVIRFunction* next;
};

struct HVIRModule {
    HVIRFunction** functions;
    size_t function_count;
    HVIRValue** globals;
    size_t global_count;
};

#ifdef __cplusplus
}
#endif

#endif