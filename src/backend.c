#include "ir.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef enum {
    BACKEND_TARGET_VM,
    BACKEND_TARGET_NATIVE
} BackendTarget;

typedef struct {
    unsigned char* data;
    size_t size;
    size_t cap;
} ByteBuf;

static void bb_init(ByteBuf* buf) {
    buf->size = 0;
    buf->cap = 128;
    buf->data = malloc(buf->cap);
}
static void bb_free(ByteBuf* buf) {
    free(buf->data);
    buf->data = NULL;
}
static void bb_write(ByteBuf* buf, const void* src, size_t n) {
    if (buf->size + n > buf->cap) {
        while (buf->size + n > buf->cap)
            buf->cap *= 2;
        buf->data = realloc(buf->data, buf->cap);
    }
    memcpy(buf->data + buf->size, src, n);
    buf->size += n;
}
static void bb_write_u8(ByteBuf* buf, unsigned char v)     { bb_write(buf, &v, 1); }
static void bb_write_u32(ByteBuf* buf, unsigned v)         { bb_write(buf, &v, 4); }
static void bb_write_i64(ByteBuf* buf, long long v)        { bb_write(buf, &v, 8); }
static void bb_write_f64(ByteBuf* buf, double v)           { bb_write(buf, &v, 8); }

static void encode_vm_instr(IRInstr* in, ByteBuf* out) {
    bb_write_u8(out, (unsigned char)in->op);
    switch (in->op) {
        case IR_ADD: case IR_SUB: case IR_MUL: case IR_DIV:
        case IR_CMP_EQ: case IR_CMP_NE: case IR_CMP_LT: case IR_CMP_LE:
        case IR_CMP_GT: case IR_CMP_GE:
            bb_write_u32(out, in->dst.temp_index);
            bb_write_u32(out, in->src1.temp_index);
            bb_write_u32(out, in->src2.temp_index);
            break;
        case IR_NEG:
            bb_write_u32(out, in->dst.temp_index);
            bb_write_u32(out, in->src1.temp_index);
            break;
        case IR_LOAD:
        case IR_STORE:
            bb_write_u32(out, in->dst.temp_index);
            bb_write_u32(out, in->src1.temp_index);
            break;
        case IR_MOV:
            bb_write_u32(out, in->dst.temp_index);
            bb_write_u32(out, in->src1.temp_index);
            break;
        case IR_JMP:
            bb_write_u32(out, in->label_id);
            break;
        case IR_JZ:
        case IR_JNZ:
            bb_write_u32(out, in->src1.temp_index);
            bb_write_u32(out, in->label_id);
            break;
        case IR_CALL:
            bb_write_u32(out, in->dst.temp_index);
            bb_write_u32(out, in->num_args);
            for (int i = 0; i < in->num_args; ++i)
                bb_write_u32(out, in->args[i].temp_index);
            {
                uint8_t len = (uint8_t)strlen(in->call_func);
                bb_write_u8(out, len);
                bb_write(out, in->call_func, len);
            }
            break;
        case IR_LABEL:
            bb_write_u32(out, in->label_id);
            break;
        case IR_RET:
            bb_write_u32(out, in->src1.temp_index);
            break;
        case IR_NOP:
            break;
        default:
            break;
    }
}

static void backend_emit_vm(IRFunction* ir, const char* out_file) {
    ByteBuf buf;
    bb_init(&buf);

    unsigned char magic[4] = {'H', 'V', 'B', 'C'};
    bb_write(&buf, magic, 4);
    bb_write_u32(&buf, 1);
    bb_write_u32(&buf, 1);

    for (IRFunction* fn = ir; fn; fn = fn->next) {
        uint16_t name_len = fn->name ? strlen(fn->name) : 0;
        bb_write(&buf, &name_len, sizeof(name_len));
        if (name_len)
            bb_write(&buf, fn->name, name_len);
        bb_write_u32(&buf, fn->num_params);
        bb_write_u32(&buf, fn->num_temps_allocated);

        unsigned block_count = 0;
        for (IRBasicBlock* bb = fn->bblocks; bb; bb = bb->next)
            block_count++;
        bb_write_u32(&buf, block_count);

        for (IRBasicBlock* bb = fn->bblocks; bb; bb = bb->next) {
            bb_write_u32(&buf, bb->label_id);

            unsigned ins_count = 0;
            for (IRInstr* in = bb->instrs; in; in = in->next)
                ins_count++;
            bb_write_u32(&buf, ins_count);
            for (IRInstr* in = bb->instrs; in; in = in->next)
                encode_vm_instr(in, &buf);
        }
    }

    FILE* f = fopen(out_file, "wb");
    if (!f) {
        fprintf(stderr, "backend_emit_vm: Could not open %s for output\n", out_file);
        bb_free(&buf);
        return;
    }
    fwrite(buf.data, 1, buf.size, f);
    fclose(f);
    bb_free(&buf);
}

static void backend_emit_native(IRFunction* ir, const char* out_file) {
    (void)ir;
    (void)out_file;
    fprintf(stderr, "Native backend not implemented yet.\n");
}

void backend_compile(IRFunction* ir, BackendTarget target, const char* out_file) {
    if (!ir)
        return;
    switch (target) {
        case BACKEND_TARGET_VM:
            backend_emit_vm(ir, out_file);
            break;
        case BACKEND_TARGET_NATIVE:
            backend_emit_native(ir, out_file);
            break;
        default:
            fprintf(stderr, "Unknown backend target.\n");
            break;
    }
}