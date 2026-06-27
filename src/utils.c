#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include <errno.h>

void* xmalloc(size_t n) {
    if (!n) n = 1;
    void* p = malloc(n);
    if (!p) {
        fprintf(stderr, "Out of memory (allocating %zu bytes)\n", n);
        exit(EXIT_FAILURE);
    }
    return p;
}

void* xcalloc(size_t n, size_t sz) {
    if (!n) n = 1;
    void* p = calloc(n, sz);
    if (!p) {
        fprintf(stderr, "Out of memory (calloc %zu x %zu bytes)\n", n, sz);
        exit(EXIT_FAILURE);
    }
    return p;
}

void* xrealloc(void* old, size_t n) {
    if (!n) n = 1;
    void* p = realloc(old, n);
    if (!p) {
        fprintf(stderr, "Out of memory (realloc to %zu bytes)\n", n);
        exit(EXIT_FAILURE);
    }
    return p;
}

typedef struct {
    unsigned char* buf;
    size_t size, pos;
} Arena;

Arena arena_new(size_t sz) {
    Arena a;
    a.buf = (unsigned char*)xmalloc(sz);
    a.size = sz;
    a.pos = 0;
    return a;
}

void* arena_alloc(Arena* a, size_t n) {
    a->pos = (a->pos + 7) & ~((size_t)7);
    if (a->pos + n > a->size) {
        fprintf(stderr, "Arena overflow (alloc %zu bytes in arena of %zu)\n", n, a->size);
        exit(EXIT_FAILURE);
    }
    void* p = a->buf + a->pos;
    a->pos += n;
    return p;
}

void arena_free(Arena* a) {
    free(a->buf);
    a->buf = NULL;
    a->size = 0;
    a->pos = 0;
}

int str_eq(const char* a, const char* b) {
    return strcmp(a, b) == 0;
}

int str_cmp(const char* a, const char* b) {
    return strcmp(a, b);
}

char* str_slice(const char* s, size_t start, size_t len) {
    size_t slen = strlen(s);
    if (start > slen) start = slen;
    if (start + len > slen) len = slen - start;
    char* out = (char*)xmalloc(len + 1);
    memcpy(out, s + start, len);
    out[len] = 0;
    return out;
}

char* str_dup(const char* s) {
    size_t n = strlen(s);
    char* d = (char*)xmalloc(n + 1);
    memcpy(d, s, n + 1);
    return d;
}

char* read_file(const char* filename, size_t* out_size) {
    FILE* f = fopen(filename, "rb");
    if (!f) {
        fprintf(stderr, "Couldn't open file '%s': %s\n", filename, strerror(errno));
        exit(EXIT_FAILURE);
    }
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    if (sz < 0) { fclose(f); fprintf(stderr, "ftell error\n"); exit(EXIT_FAILURE); }
    rewind(f);
    char* buf = (char*)xmalloc((size_t)sz + 1);
    size_t rd = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    if (rd != (size_t)sz) {
        fprintf(stderr, "Read error reading '%s'\n", filename);
        free(buf);
        exit(EXIT_FAILURE);
    }
    buf[sz] = 0;
    if (out_size) *out_size = sz;
    return buf;
}

char* path_dirname(const char* path) {
    size_t len = strlen(path);
    if (len == 0) return str_dup(".");
    const char* last = strrchr(path, '/');
    if (!last) return str_dup(".");
    size_t dlen = (size_t)(last - path);
    if (dlen == 0) dlen = 1;
    return str_slice(path, 0, dlen);
}

char* path_basename(const char* path) {
    const char* b = strrchr(path, '/');
    if (!b)
        return str_dup(path);
    else
        return str_dup(b + 1);
}

typedef struct {
    void* data;
    size_t elem_size;
    size_t len, cap;
} Vec;

void vec_init(Vec* v, size_t elsize) {
    v->data = NULL;
    v->len = 0;
    v->cap = 0;
    v->elem_size = elsize;
}

void vec_reserve(Vec* v, size_t want_cap) {
    if (v->cap < want_cap) {
        size_t newcap = (v->cap ? v->cap * 2 : 8);
        if (newcap < want_cap) newcap = want_cap;
        v->data = xrealloc(v->data, newcap * v->elem_size);
        v->cap = newcap;
    }
}

void vec_push(Vec* v, const void* item) {
    if (v->len == v->cap) vec_reserve(v, v->len + 1);
    memcpy((char*)v->data + v->len * v->elem_size, item, v->elem_size);
    v->len += 1;
}

void* vec_at(Vec* v, size_t i) {
    if (i >= v->len) return NULL;
    return (char*)v->data + i * v->elem_size;
}

void vec_free(Vec* v) {
    free(v->data);
    v->data = NULL;
    v->len = v->cap = v->elem_size = 0;
}

#define VEC_INIT(T, name) Vec name; vec_init(&name, sizeof(T))
#define VEC_PUSH(vecptr, val) do { __typeof__(val) tmp = (val); vec_push((vecptr), &tmp); } while(0)
#define VEC_AT(type, vecptr, idx) ((type*)((vecptr)->data) + (idx))

typedef struct {
    char* key;
    void* value;
    bool in_use;
} MapEntry;

typedef struct {
    MapEntry* entries;
    size_t cap, len;
} HashMap;

static uint64_t hash_str(const char* s) {
    uint64_t h = 14695981039346656037ULL;
    for (; *s; s++) {
        h ^= (unsigned char)(*s);
        h *= 1099511628211ULL;
    }
    return h;
}

void map_init(HashMap* m, size_t init_cap) {
    m->entries = xcalloc(init_cap, sizeof(MapEntry));
    m->cap = init_cap;
    m->len = 0;
}

void map_free(HashMap* m) {
    for (size_t i = 0; i < m->cap; ++i)
        free(m->entries[i].key);
    free(m->entries);
    m->entries = NULL;
    m->cap = m->len = 0;
}

void map_rehash(HashMap* m);

void map_put(HashMap* m, const char* key, void* value) {
    if (m->len * 2 >= m->cap) {
        map_rehash(m);
    }
    uint64_t h = hash_str(key);
    size_t mask = m->cap - 1;
    for (size_t i = 0;; ++i) {
        size_t pos = (h + i) & mask;
        MapEntry* ent = &m->entries[pos];
        if (!ent->in_use) {
            ent->key = str_dup(key);
            ent->value = value;
            ent->in_use = true;
            m->len++;
            return;
        } else if (strcmp(ent->key, key) == 0) {
            ent->value = value;
            return;
        }
    }
}

void* map_get(HashMap* m, const char* key) {
    uint64_t h = hash_str(key);
    size_t mask = m->cap - 1;
    for (size_t i = 0; i < m->cap; ++i) {
        size_t pos = (h + i) & mask;
        MapEntry* ent = &m->entries[pos];
        if (!ent->in_use)
            return NULL;
        if (strcmp(ent->key, key) == 0)
            return ent->value;
    }
    return NULL;
}

void map_rehash(HashMap* m) {
    size_t newcap = m->cap * 2;
    MapEntry* old_entries = m->entries;
    size_t oldcap = m->cap;
    m->entries = xcalloc(newcap, sizeof(MapEntry));
    m->cap = newcap;
    m->len = 0;
    for (size_t i = 0; i < oldcap; ++i) {
        if (old_entries[i].in_use) {
            map_put(m, old_entries[i].key, old_entries[i].value);
            free(old_entries[i].key);
        }
    }
    free(old_entries);
}