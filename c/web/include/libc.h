/* The few C library declarations the MITalk C port needs, for the
 * freestanding WebAssembly build (implemented in ../libc.c). */
#ifndef MITALK_WEB_LIBC_H
#define MITALK_WEB_LIBC_H
#include <stddef.h>
#include <stdarg.h>

typedef struct FILE FILE;
#define stdout ((FILE *)1)
#define stderr ((FILE *)2)
#define SEEK_SET 0
#define SEEK_END 2
FILE *fopen(const char *path, const char *mode);     /* always NULL: no files */
int fclose(FILE *f);
int fseek(FILE *f, long off, int whence);
long ftell(FILE *f);
size_t fread(void *p, size_t size, size_t n, FILE *f);
size_t fwrite(const void *p, size_t size, size_t n, FILE *f);
int fputc(int c, FILE *f);
int fputs(const char *s, FILE *f);
int fprintf(FILE *f, const char *fmt, ...);            /* to the browser console */
int snprintf(char *buf, size_t n, const char *fmt, ...);
int vsnprintf(char *buf, size_t n, const char *fmt, va_list ap);

void *malloc(size_t n);
void *calloc(size_t n, size_t size);
void *realloc(void *p, size_t n);
void free(void *p);
void exit(int status) __attribute__((noreturn));
int abs(int x);
void qsort(void *base, size_t n, size_t size, int (*cmp)(const void *, const void *));
void *bsearch(const void *key, const void *base, size_t n, size_t size,
              int (*cmp)(const void *, const void *));

void *memcpy(void *d, const void *s, size_t n);
void *memmove(void *d, const void *s, size_t n);
void *memset(void *d, int c, size_t n);
int memcmp(const void *a, const void *b, size_t n);
size_t strlen(const char *s);
int strcmp(const char *a, const char *b);
char *strcpy(char *d, const char *s);
char *strcat(char *d, const char *s);
char *strchr(const char *s, int c);
char *strrchr(const char *s, int c);
char *strstr(const char *h, const char *n);
size_t strcspn(const char *s, const char *reject);

/* Exact WebAssembly instructions. */
#define fabs __builtin_fabs
#define sqrt __builtin_sqrt
#define floor __builtin_floor
#define ceil __builtin_ceil
#define rint __builtin_rint
/* From the page's JavaScript Math object. */
#define MATH_IMPORT(f) __attribute__((import_module("Math"), import_name(#f)))
MATH_IMPORT(exp) double exp(double);
MATH_IMPORT(sin) double sin(double);
MATH_IMPORT(cos) double cos(double);
MATH_IMPORT(pow) double pow(double, double);

int isdigit(int c);
int isalpha(int c);
int isalnum(int c);
int isupper(int c);
int toupper(int c);
#endif
