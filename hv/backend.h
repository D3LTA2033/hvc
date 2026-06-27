#ifndef HV_BACKEND_H
#define HV_BACKEND_H

#include "hv/ir.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum BackendTarget {
    HV_BACKEND_VM = 0,
    HV_BACKEND_NATIVE,
    HV_BACKEND_X86_64,
    HV_BACKEND_ARM64,
    HV_BACKEND_RISCV,
    HV_BACKEND_LLVM,
} BackendTarget;

int backend_init(BackendTarget target);

void backend_shutdown(void);

int backend_compile(IRModule* module, BackendTarget target);

int backend_emit_vm(const IRModule* module, const char* out_path);

int backend_emit_native(const IRModule* module, const char* out_path, BackendTarget target);

#ifdef __cplusplus
}
#endif

#endif