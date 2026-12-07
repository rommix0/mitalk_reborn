/* A minimal C library for the freestanding WebAssembly build: no files,
 * no output except the last error message, a bump allocator. */
#include "include/libc.h"

/* ------------------------------------------------------------ memory */
extern unsigned char __heap_base;
static size_t heap_top = (size_t)&__heap_base;

/* ponytail: bump allocator, free() is a no-op; web.c resets the heap to a
 * mark after each utterance.  Swap in a real allocator if anything starts
 * keeping heap memory across utterances (besides the lexicon and the LTS
 * tables, which are allocated before the mark). */
size_t heap_mark(void) { return heap_top; }
void heap_reset(size_t mark) { heap_top = mark; }

void *malloc(size_t n)
{
    size_t p = (heap_top + 15) & ~(size_t)15;   /* 16-byte header, 16-byte aligned data */
    size_t end = p + 16 + n;
    size_t have = __builtin_wasm_memory_size(0) * 65536;
    if (end > have && __builtin_wasm_memory_grow(0, (end - have + 65535) / 65536) == (size_t)-1)
        return NULL;
    *(size_t *)p = n;
    heap_top = end;
    return (void *)(p + 16);
}

void *calloc(size_t n, size_t size)
{
    void *p = malloc(n * size);    /* fresh memory is not always zero after a reset */
    return p ? memset(p, 0, n * size) : NULL;
}

void *realloc(void *old, size_t n)
{
    void *p = malloc(n);
    if (p && old) {
        size_t had = *(size_t *)((char *)old - 16);
        memcpy(p, old, had < n ? had : n);
    }
    return p;
}

void free(void *p) { (void)p; }

/* ------------------------------------------------------------ errors */
char web_error[256];

void exit(int status) { (void)status; __builtin_trap(); }

int vsnprintf(char *buf, size_t n, const char *fmt, va_list ap)
{
    size_t k = 0;
#define PUT(c) do { if (k + 1 < n) buf[k] = (c); k++; } while (0)
    for (; *fmt; fmt++) {
        if (*fmt != '%') { PUT(*fmt); continue; }
        int prec = -1;
        if (fmt[1] == '.' && fmt[2] == '*') { prec = va_arg(ap, int); fmt += 2; }
        switch (*++fmt) {
        case 's': {
            const char *s = va_arg(ap, const char *);
            for (int i = 0; s[i] && (prec < 0 || i < prec); i++) PUT(s[i]);
            break;
        }
        case 'd': {
            int v = va_arg(ap, int);
            char d[12]; int m = 0;
            unsigned u = v < 0 ? 0u - (unsigned)v : (unsigned)v;
            do d[m++] = (char)('0' + u % 10); while (u /= 10);
            if (v < 0) PUT('-');
            while (m) PUT(d[--m]);
            break;
        }
        case 'c': PUT((char)va_arg(ap, int)); break;
        case '%': PUT('%'); break;
        default: return -1;    /* not needed by the port */
        }
    }
    if (n) buf[k < n ? k : n - 1] = 0;
#undef PUT
    return (int)k;
}

int snprintf(char *buf, size_t n, const char *fmt, ...)
{
    va_list ap;
    va_start(ap, fmt);
    int r = vsnprintf(buf, n, fmt, ap);
    va_end(ap);
    return r;
}

/* Only stderr messages reach here; the last one is kept for the page. */
int fprintf(FILE *f, const char *fmt, ...)
{
    (void)f;
    va_list ap;
    va_start(ap, fmt);
    int r = vsnprintf(web_error, sizeof web_error, fmt, ap);
    va_end(ap);
    return r;
}

FILE *fopen(const char *path, const char *mode) { (void)path; (void)mode; return NULL; }
int fclose(FILE *f) { (void)f; return -1; }
int fseek(FILE *f, long off, int whence) { (void)f; (void)off; (void)whence; return -1; }
long ftell(FILE *f) { (void)f; return -1; }
size_t fread(void *p, size_t s, size_t n, FILE *f) { (void)p; (void)s; (void)n; (void)f; return 0; }
size_t fwrite(const void *p, size_t s, size_t n, FILE *f) { (void)p; (void)s; (void)n; (void)f; return 0; }
int fputc(int c, FILE *f) { (void)f; return c; }
int fputs(const char *s, FILE *f) { (void)s; (void)f; return 0; }

/* ----------------------------------------------------------- strings */
/* This file is built with -fno-builtin so these loops do not turn into
 * calls to themselves. */
void *memcpy(void *d, const void *s, size_t n)
{
    unsigned char *x = d;
    const unsigned char *y = s;
    while (n--) *x++ = *y++;
    return d;
}

void *memmove(void *d, const void *s, size_t n)
{
    unsigned char *x = d;
    const unsigned char *y = s;
    if (x < y)
        while (n--) *x++ = *y++;
    else
        while (n--) x[n] = y[n];
    return d;
}

void *memset(void *d, int c, size_t n)
{
    unsigned char *x = d;
    while (n--) *x++ = (unsigned char)c;
    return d;
}

int memcmp(const void *a, const void *b, size_t n)
{
    const unsigned char *x = a, *y = b;
    for (; n; n--, x++, y++)
        if (*x != *y)
            return *x - *y;
    return 0;
}

size_t strlen(const char *s) { const char *e = s; while (*e) e++; return (size_t)(e - s); }

int strcmp(const char *a, const char *b)
{
    while (*a && *a == *b) a++, b++;
    return (unsigned char)*a - (unsigned char)*b;
}

char *strcpy(char *d, const char *s) { return memcpy(d, s, strlen(s) + 1); }
char *strcat(char *d, const char *s) { strcpy(d + strlen(d), s); return d; }

char *strchr(const char *s, int c)
{
    for (;; s++) {
        if (*s == (char)c) return (char *)s;
        if (!*s) return NULL;
    }
}

char *strrchr(const char *s, int c)
{
    const char *r = NULL;
    for (;; s++) {
        if (*s == (char)c) r = s;
        if (!*s) return (char *)r;
    }
}

char *strstr(const char *h, const char *n)
{
    size_t k = strlen(n);
    for (; *h; h++)
        if (!memcmp(h, n, k)) return (char *)h;
    return *n ? NULL : (char *)h;
}

size_t strcspn(const char *s, const char *reject)
{
    size_t i = 0;
    while (s[i] && !strchr(reject, s[i])) i++;
    return i;
}

/* ------------------------------------------------------------- ctype */
int isdigit(int c) { return c >= '0' && c <= '9'; }
int isupper(int c) { return c >= 'A' && c <= 'Z'; }
int isalpha(int c) { return isupper(c) || (c >= 'a' && c <= 'z'); }
int isalnum(int c) { return isalpha(c) || isdigit(c); }
int toupper(int c) { return c >= 'a' && c <= 'z' ? c - 32 : c; }
int abs(int x) { return x < 0 ? -x : x; }

/* ----------------------------------------------------- qsort, bsearch */
/* ponytail: shell sort; only runs if lexicon.tsv is not already sorted. */
void qsort(void *base, size_t n, size_t size, int (*cmp)(const void *, const void *))
{
    char *a = base, tmp[64];          /* the port sorts 12-byte entries */
    if (size > sizeof tmp) __builtin_trap();
    for (size_t gap = n / 2; gap; gap /= 2)
        for (size_t i = gap; i < n; i++) {
            memcpy(tmp, a + i * size, size);
            size_t j = i;
            for (; j >= gap && cmp(a + (j - gap) * size, tmp) > 0; j -= gap)
                memcpy(a + j * size, a + (j - gap) * size, size);
            memcpy(a + j * size, tmp, size);
        }
}

void *bsearch(const void *key, const void *base, size_t n, size_t size,
              int (*cmp)(const void *, const void *))
{
    const char *a = base;
    while (n) {
        const char *mid = a + (n / 2) * size;
        int c = cmp(key, mid);
        if (!c) return (void *)mid;
        if (c > 0) { a = mid + size; n -= n / 2 + 1; }
        else n /= 2;
    }
    return NULL;
}
