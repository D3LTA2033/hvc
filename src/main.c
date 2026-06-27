#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hv/diagnostics.h"
#include "hv/ir.h"
#include "hv/backend.h"
#include "hv/vm.h"

#define HV_VERSION "0.1.0"

static void print_help(void) {
    puts("hvcompile - HV Compiler\n");
    puts("Usage:");
    puts("  hvcompile <file.c> [--vm|--native|--run|--test] [--help] [--version]");
    puts("");
    puts("Options:");
    puts("  --vm        Compile to VM bytecode (default)");
    puts("  --native    Compile to native code");
    puts("  --run       Compile and run on the VM");
    puts("  --test      Run file as a test suite");
    puts("  --help      Show this help message");
    puts("  --version   Show compiler version");
}

static void print_version(void) {
    printf("hvcompile " HV_VERSION "\n");
}

static int compile_to_ir(const char* filename, IRModule** out_module) {
    *out_module = ir_create();
    if (!*out_module) {
        diag_error(filename, 0, 0, DIAG_CODE_OUT_OF_MEMORY, "Failed to allocate IR module");
        return 1;
    }
    return 0;
}

static int run_tests(IRModule* module) {
    puts("[test] Running tests... (not implemented)");
    return 0;
}

static int run_with_vm(IRModule* module) {
    puts("[run] Executing on VM... (not implemented)");
    return 0;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        print_help();
        return 1;
    }

    const char* input_file = NULL;
    enum { MODE_VM, MODE_NATIVE, MODE_RUN, MODE_TEST } mode = MODE_VM;

    for (int i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--help") || !strcmp(argv[i], "-h")) {
            print_help();
            return 0;
        } else if (!strcmp(argv[i], "--version")) {
            print_version();
            return 0;
        } else if (!strcmp(argv[i], "--vm")) {
            mode = MODE_VM;
        } else if (!strcmp(argv[i], "--native")) {
            mode = MODE_NATIVE;
        } else if (!strcmp(argv[i], "--run")) {
            mode = MODE_RUN;
        } else if (!strcmp(argv[i], "--test")) {
            mode = MODE_TEST;
        } else if (argv[i][0] == '-') {
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            print_help();
            return 1;
        } else {
            if (input_file) {
                fprintf(stderr, "Multiple input files specified!\n");
                return 1;
            }
            input_file = argv[i];
        }
    }

    if (!input_file) {
        fprintf(stderr, "No input file specified!\n");
        print_help();
        return 1;
    }

    int diag_res = diag_init();
    if (diag_res != 0) {
        fprintf(stderr, "Failed to initialize diagnostics\n");
        return 1;
    }

    int exit_code = 0;
    IRModule* module = NULL;
    int compile_err = compile_to_ir(input_file, &module);
    if (compile_err != 0 || !module) {
        diag_shutdown();
        return 1;
    }

    switch (mode) {
        case MODE_VM:
            if (backend_init(HV_BACKEND_VM) != 0) {
                diag_error(input_file, 0, 0, DIAG_CODE_INTERNAL, "Failed to initialize backend (VM)");
                exit_code = 1;
                break;
            }
            if (backend_emit_vm(module, "a.hvm") != 0) {
                diag_error(input_file, 0, 0, DIAG_CODE_IO_ERROR, "Failed to emit VM bytecode");
                exit_code = 1;
            } else {
                puts("Output: a.hvm");
            }
            backend_shutdown();
            break;
        case MODE_NATIVE:
            if (backend_init(HV_BACKEND_NATIVE) != 0) {
                diag_error(input_file, 0, 0, DIAG_CODE_INTERNAL, "Failed to initialize backend (native)");
                exit_code = 1;
                break;
            }
            if (backend_emit_native(module, "a.out", HV_BACKEND_NATIVE) != 0) {
                diag_error(input_file, 0, 0, DIAG_CODE_IO_ERROR, "Failed to emit native binary");
                exit_code = 1;
            } else {
                puts("Output: a.out");
            }
            backend_shutdown();
            break;
        case MODE_RUN:
            if (backend_init(HV_BACKEND_VM) != 0) {
                diag_error(input_file, 0, 0, DIAG_CODE_INTERNAL, "Failed to initialize backend (VM)");
                exit_code = 1;
                break;
            }
            if (backend_emit_vm(module, "a.hvm") != 0) {
                diag_error(input_file, 0, 0, DIAG_CODE_IO_ERROR, "Failed to emit VM bytecode");
                exit_code = 1;
            } else {
                exit_code = run_with_vm(module);
                if (exit_code != 0)
                    exit_code = 2;
            }
            backend_shutdown();
            break;
        case MODE_TEST:
            exit_code = run_tests(module);
            break;
        default:
            diag_error(input_file, 0, 0, DIAG_CODE_INTERNAL, "Unknown driver mode");
            exit_code = 1;
            break;
    }

    ir_destroy(module);

    diag_shutdown();

    return exit_code;
}