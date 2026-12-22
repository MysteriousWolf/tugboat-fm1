/* SPDX-License-Identifier: GPL-3.0-only */
/* The few C library names the test harness (tests/hostsim.c, tests/editor_host.c) uses, for WebAssembly: the math comes
 * from the browser, files and processes do nothing (only the tests' own main() asks for them, and it never runs). */
#ifndef PLAY_LIBC_H
#define PLAY_LIBC_H
#include <stddef.h>
#include <stdint.h>
#include <stdarg.h>
double sin(double), cos(double), exp(double), tanh(double), pow(double, double), log(double);
static inline double sqrt(double x) { return __builtin_sqrt(x); }
static inline double floor(double x) { return __builtin_floor(x); }
static inline double fabs(double x) { return __builtin_fabs(x); }
void *memset(void *, int, size_t);
void *memcpy(void *, const void *, size_t);
void *memmove(void *, const void *, size_t);
int memcmp(const void *, const void *, size_t);
size_t strlen(const char *);
int strcmp(const char *, const char *);
char *strncpy(char *, const char *, size_t);
char *strchr(const char *, int);
char *strstr(const char *, const char *);
typedef struct play_file FILE;
typedef long clock_t;
#define CLOCKS_PER_SEC 1000000L
static inline clock_t clock(void) { return 0; }
static inline int remove(const char *p) { (void)p; return 0; }
#define sscanf(...) 0
typedef int pid_t;
typedef long ssize_t;
static inline int pipe(int *p) { p[0] = p[1] = 0; return -1; }
static inline ssize_t write(int f, const void *p, size_t n) { (void)f; (void)p; return (ssize_t)n; }
static inline ssize_t read(int f, void *p, size_t n) { (void)f; (void)p; (void)n; return 0; }
static inline int close(int f) { (void)f; return 0; }
static inline int abs(int x) { return x < 0 ? -x : x; }
#define stdout ((FILE *)0)
#define stderr ((FILE *)0)
#define printf(...) ((void)0)
#define fprintf(...) ((void)0)
#define snprintf(...) ((void)0)
#define puts(s) ((void)0)
static inline FILE *fopen(const char *a, const char *b) { (void)a; (void)b; return 0; }
static inline int fclose(FILE *f) { (void)f; return 0; }
static inline int fflush(FILE *f) { (void)f; return 0; }
static inline int fseek(FILE *f, long o, int w) { (void)f; (void)o; (void)w; return 0; }
static inline size_t fwrite(const void *p, size_t s, size_t n, FILE *f) { (void)p; (void)s; (void)f; return n; }
static inline size_t fread(void *p, size_t s, size_t n, FILE *f) { (void)p; (void)s; (void)n; (void)f; return 0; }
#define SEEK_SET 0
static inline char *getenv(const char *n) { (void)n; return 0; }
static inline int atoi(const char *s) { (void)s; return 0; }
static inline double atof(const char *s) { (void)s; return 0; }
static inline unsigned long strtoul(const char *s, char **e, int b) { (void)s; (void)e; (void)b; return 0; }
_Noreturn static inline void exit(int c) { (void)c; __builtin_trap(); }
_Noreturn static inline void _exit(int c) { (void)c; __builtin_trap(); }
_Noreturn static inline void abort(void) { __builtin_trap(); }
static inline void *malloc(size_t n) { (void)n; return 0; }
static inline void *calloc(size_t n, size_t s) { (void)n; (void)s; return 0; }
static inline void free(void *p) { (void)p; }
#define assert(x) ((x) ? (void)0 : __builtin_trap())
struct timespec { long tv_sec, tv_nsec; };
#define CLOCK_MONOTONIC 0
static inline int clock_gettime(int c, struct timespec *t) { (void)c; t->tv_sec = t->tv_nsec = 0; return 0; }
static inline int usleep(unsigned u) { (void)u; return 0; }
static inline int fork(void) { return -1; }
static inline int waitpid(int p, int *s, int o) { (void)p; (void)o; *s = 0; return 0; }
static inline int wait(int *s) { *s = 0; return -1; }
#define WIFEXITED(s) 1
#define WEXITSTATUS(s) (s)
#define _SC_NPROCESSORS_ONLN 0
static inline long sysconf(int n) { (void)n; return 1; }
typedef int pthread_t, pthread_mutex_t, pthread_cond_t;
#define pthread_create(...) 0
#define pthread_detach(...) 0
#define pthread_mutex_init(...) 0
#define pthread_cond_init(...) 0
#define pthread_mutex_lock(m) ((void)(m))
#define pthread_mutex_unlock(m) ((void)(m))
#define pthread_cond_wait(c, m) ((void)(c))
#define pthread_cond_signal(c) ((void)(c))
#endif
