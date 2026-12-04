/* Streams, formatted output and input, temporary files (C99 §7.19, docs/libc.md § Streams). */
#ifndef _STDIO_H
#define _STDIO_H

#include <@CONFIG_HEADER@>

#ifndef __MICA_SIZE_T
#define __MICA_SIZE_T
typedef @SIZE_TYPE@ size_t;
#endif

#define NULL ((void *)0)

#define EOF (-1)

/* BUFSIZ, FOPEN_MAX and FILENAME_MAX are the sysroot's, written in by b8cc --make-sysroot (docs/libc.md
   § Configuration). */

/* The size of the buffer setbuf is handed; by default C99's least (§7.19.2). The library's own
   buffers are its stream_buffer (docs/libc.md § Buffering). */
#define BUFSIZ @BUFSIZ@

/* Streams open at once, the three standard ones among them: by default the emulator's limit on
   descriptors. */
#define FOPEN_MAX @FOPEN_MAX@

/* The longest path; by default the emulator's, 127 bytes, and its NUL (docs/abi.md § The sandbox). */
#define FILENAME_MAX @FILENAME_MAX@

/* tmpnam's names, tmp000 to tmp999, and its NUL (docs/libc.md § Temporary files). */
#define L_tmpnam 7
#define TMP_MAX 1000

#define _IOFBF 0
#define _IOLBF 1
#define _IONBF 2

#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2

/* wchar.h's mbstate_t: the bits of a character mbrtowc has read part of and the continuation bytes it
   still needs, none in the initial state. */
#ifndef __MICA_MBSTATE
#define __MICA_MBSTATE
struct __mica_mbstate {
    unsigned short __wc;
    unsigned char __need;
};
#endif

/* A stream. Its buffer holds input, buf[pos..len), while the stream is reading and output,
   buf[0..len), otherwise; `one` is the one-byte buffer of an unbuffered stream and `back` ungetc's
   byte. `state` is a wide-oriented stream's conversion state (C99 §7.19.2p6), and its __wc the wide
   character ungetwc pushed back. A slot of the table whose flags allow neither reading nor writing is
   free. */
typedef struct __mica_file {
    unsigned char *buf;
    size_t size;
    size_t pos;
    size_t len;
    int fd;
    unsigned flags;
    unsigned char one;
    unsigned char back;
    struct __mica_mbstate state;
} FILE;

/* Every stream, stdin, stdout and stderr in the first three slots. */
extern FILE __mica_files[FOPEN_MAX];

#define stdin (&__mica_files[0])
#define stdout (&__mica_files[1])
#define stderr (&__mica_files[2])

/* A file position for fgetpos and fsetpos: the byte offset ftell answers. */
typedef long fpos_t;

/* stdarg.h's va_list, which stdio.h may not define under that name (C99 §7.19.1p1). */
#ifndef __MICA_VA_LIST
#define __MICA_VA_LIST
typedef char *__mica_va_list;
#endif

int remove(const char *filename);
int rename(const char *old, const char *new);
FILE *tmpfile(void);
char *tmpnam(char *s);
FILE *fopen(const char *filename, const char *mode);
FILE *freopen(const char *filename, const char *mode, FILE *stream);
int fclose(FILE *stream);
int fflush(FILE *stream);
void setbuf(FILE *stream, char *buf);
int setvbuf(FILE *stream, char *buf, int mode, size_t size);
int fgetc(FILE *stream);
int getc(FILE *stream);
int getchar(void);
char *fgets(char *s, int n, FILE *stream);
char *gets(char *s);
int ungetc(int c, FILE *stream);
int fputc(int c, FILE *stream);
int putc(int c, FILE *stream);
int putchar(int c);
int fputs(const char *s, FILE *stream);
int puts(const char *s);
size_t fread(void *ptr, size_t size, size_t nmemb, FILE *stream);
size_t fwrite(const void *ptr, size_t size, size_t nmemb, FILE *stream);
int fgetpos(FILE *stream, fpos_t *pos);
int fseek(FILE *stream, long offset, int whence);
int fsetpos(FILE *stream, const fpos_t *pos);
long ftell(FILE *stream);
void rewind(FILE *stream);
int feof(FILE *stream);
int ferror(FILE *stream);
void clearerr(FILE *stream);
void perror(const char *s);
int fprintf(FILE *stream, const char *format, ...);
int printf(const char *format, ...);
int sprintf(char *s, const char *format, ...);
int snprintf(char *s, size_t n, const char *format, ...);
int vfprintf(FILE *stream, const char *format, __mica_va_list arg);
int vprintf(const char *format, __mica_va_list arg);
int vsprintf(char *s, const char *format, __mica_va_list arg);
int vsnprintf(char *s, size_t n, const char *format, __mica_va_list arg);
int fscanf(FILE *stream, const char *format, ...);
int scanf(const char *format, ...);
int sscanf(const char *s, const char *format, ...);
int vfscanf(FILE *stream, const char *format, __mica_va_list arg);
int vscanf(const char *format, __mica_va_list arg);
int vsscanf(const char *s, const char *format, __mica_va_list arg);

#endif
