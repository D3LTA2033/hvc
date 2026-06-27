#ifndef HV_DIAGNOSTICS_H
#define HV_DIAGNOSTICS_H

#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef enum DiagnosticLevel {
    DIAG_INFO = 0,
    DIAG_NOTE,
    DIAG_WARNING,
    DIAG_ERROR,
    DIAG_FATAL,
    DIAG_INTERNAL_ERROR
} DiagnosticLevel;

typedef enum DiagnosticCode {
    DIAG_CODE_NONE = 0,
    DIAG_CODE_SYNTAX_ERROR,
    DIAG_CODE_TYPE_MISMATCH,
    DIAG_CODE_UNDECLARED_IDENTIFIER,
    DIAG_CODE_OUT_OF_MEMORY,
    DIAG_CODE_IO_ERROR,
    DIAG_CODE_OVERFLOW,
    DIAG_CODE_UNREACHABLE_CODE,
    DIAG_CODE_DEPRECATED,
    DIAG_CODE_UNIMPLEMENTED,
    DIAG_CODE_ASSERTION_FAILED,
    DIAG_CODE_INTERNAL,
} DiagnosticCode;

typedef struct Diagnostic {
    const char* message;
    const char* file;
    int line;
    int column;
    DiagnosticLevel severity;
    DiagnosticCode code;
    const char* source_snippet;
    const char* suggestion;
} Diagnostic;

int diag_init(void);

void diag_shutdown(void);

void diag_error(const char* file, int line, int column, DiagnosticCode code, const char* message, ...);

void diag_warning(const char* file, int line, int column, DiagnosticCode code, const char* message, ...);

void diag_note(const char* file, int line, int column, const char* message, ...);

void diag_hint(const char* file, int line, int column, const char* suggestion, ...);

void diag_fatal(const char* file, int line, int column, const char* message, ...);

void diag_print(int as_json, int as_sarif);

void diag_clear(void);

#ifdef __cplusplus
}
#endif

#endif