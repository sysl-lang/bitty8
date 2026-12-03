/* Character classes in the "C" locale, which is ASCII (C99 §7.4, docs/libc.md). An argument is EOF
   or the value of an unsigned char; every byte from 128 up is in no class. Each function is its
   own member of libc.b8a. */
#ifndef _CTYPE_H
#define _CTYPE_H

int isalpha(int c);
int isdigit(int c);
int isalnum(int c);
int isspace(int c);
int isupper(int c);
int islower(int c);
int isxdigit(int c);
int ispunct(int c);
int isblank(int c);
int iscntrl(int c);
int isgraph(int c);
int isprint(int c);
int toupper(int c);
int tolower(int c);

#endif
