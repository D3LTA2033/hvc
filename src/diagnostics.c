#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <string.h>
#include <stdarg.h>

#define ANSI_BOLD     "\033[1m"
#define ANSI_RESET    "\033[0m"
#define ANSI_RED      "\033[31m"
#define ANSI_YELLOW   "\033[33m"
#define ANSI_CYAN     "\033[36m"
#define ANSI_MAGENTA  "\033[35m"
#define ANSI_BLUE     "\033[34m"
#define ANSI_DIM      "\033[2m"

typedef enum {
    DIAG_ERROR,
    DIAG_WARNING,
    DIAG_NOTE,
    DIAG_HINT,
    DIAG_FATAL
} DiagKind;

typedef struct {
    const char* filename;
    unsigned line;
    unsigned col;
    const char* src_line;
    DiagKind kind;
    char message[512];
} Diagnostic;

static struct {
    unsigned error_count;
    unsigned warning_count;
    Diagnostic last_diag;
} diag_ctx = {0};

static const char* diag_kind_str(DiagKind kind) {
    switch (kind) {
        case DIAG_ERROR: return "error";
        case DIAG_WARNING: return "warning";
        case DIAG_NOTE: return "note";
        case DIAG_HINT: return "hint";
        case DIAG_FATAL: return "fatal";
        default: return "msg";
    }
}

static const char* diag_kind_color(DiagKind kind) {
    switch (kind) {
        case DIAG_ERROR:   return ANSI_BOLD ANSI_RED;
        case DIAG_FATAL:   return ANSI_BOLD ANSI_RED;
        case DIAG_WARNING: return ANSI_BOLD ANSI_YELLOW;
        case DIAG_NOTE:    return ANSI_BOLD ANSI_BLUE;
        case DIAG_HINT:    return ANSI_BOLD ANSI_CYAN;
        default: return "";
    }
}

static void diag_highlight_line(const char* line, unsigned col, unsigned len, FILE* out) {
    fputs("    ", out);
    fputs(line, out);
    if (line[strlen(line) - 1] != '\n') fputc('\n', out);
    fputs("    ", out);
    for (unsigned i = 1; i < col; ++i) {
        if (line[i-1] == '\t')
            fputc('\t', out);
        else
            fputc(' ', out);
    }
    fputs(ANSI_BOLD ANSI_RED, out);
    fputc('^', out);
    for (unsigned i = 1; i < len; ++i)
        fputc('~', out);
    fputs(ANSI_RESET "\n", out);
}

static void diag_print(DiagKind kind, const char* filename, unsigned line, unsigned col, const char* src_line, const char* fmt, va_list ap) {
    char msgbuf[512];
    vsnprintf(msgbuf, sizeof(msgbuf), fmt, ap);
    fprintf(stderr,
        ANSI_BOLD "%s:%u:%u: %s%s: " ANSI_RESET "%s\n",
        filename ? filename : "<unknown>",
        line,
        col,
        diag_kind_color(kind),
        diag_kind_str(kind),
        msgbuf
    );
    if (src_line && *src_line) {
        diag_highlight_line(src_line, col, 1, stderr);
    }
}

static void diag_store_last(DiagKind kind, const char* filename, unsigned line, unsigned col, const char* src_line, const char* fmt, va_list ap) {
    Diagnostic *d = &diag_ctx.last_diag;
    d->filename = filename;
    d->line = line;
    d->col = col;
    d->src_line = src_line ? src_line : "";
    d->kind = kind;
    vsnprintf(d->message, sizeof(d->message), fmt, ap);
}

static void diag_inc_counter(DiagKind kind) {
    switch (kind) {
        case DIAG_ERROR:
        case DIAG_FATAL:
            diag_ctx.error_count++;
            break;
        case DIAG_WARNING:
            diag_ctx.warning_count++;
            break;
        default:
            break;
    }
}

void diag(DiagKind kind, const char* filename, unsigned line, unsigned col, const char* src_line, const char* fmt, ...) {
    va_list ap, ap2;
    va_start(ap, fmt);
    va_copy(ap2, ap);
    diag_store_last(kind, filename, line, col, src_line, fmt, ap2);
    diag_print(kind, filename, line, col, src_line, fmt, ap);
    diag_inc_counter(kind);
    va_end(ap2);
    va_end(ap);
    if (kind == DIAG_FATAL)
        exit(1);
}

void diag_error(const char* filename, unsigned line, unsigned col, const char* src_line, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    diag(DIAG_ERROR, filename, line, col, src_line, fmt, ap);
    va_end(ap);
}

void diag_warning(const char* filename, unsigned line, unsigned col, const char* src_line, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    diag(DIAG_WARNING, filename, line, col, src_line, fmt, ap);
    va_end(ap);
}

void diag_note(const char* filename, unsigned line, unsigned col, const char* src_line, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    diag(DIAG_NOTE, filename, line, col, src_line, fmt, ap);
    va_end(ap);
}

void diag_hint(const char* filename, unsigned line, unsigned col, const char* src_line, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    diag(DIAG_HINT, filename, line, col, src_line, fmt, ap);
    va_end(ap);
}

void diag_fatal(const char* filename, unsigned line, unsigned col, const char* src_line, const char* fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    diag(DIAG_FATAL, filename, line, col, src_line, fmt, ap);
    va_end(ap);
}

unsigned diag_error_count(void) { return diag_ctx.error_count; }
unsigned diag_warning_count(void) { return diag_ctx.warning_count; }
const Diagnostic* diag_last(void) { return &diag_ctx.last_diag; }
void diag_clear(void) {
    diag_ctx.error_count = 0;
    diag_ctx.warning_count = 0;
    memset(&diag_ctx.last_diag, 0, sizeof(Diagnostic));
}