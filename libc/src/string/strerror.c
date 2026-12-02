/* strerror: the message of the error number n (C99 §7.21.6.2, docs/libc.md § Errors): one for each
   number of errno.h, in the host C library's words, and "Unknown error" for any other. */
#include <errno.h>
#include <string.h>

/* Each message after the byte of its number; the last, after 255, answers every number not listed. */
static const char messages[] =
    "\001" "Operation not permitted\0"
    "\002" "No such file or directory\0"
    "\005" "Input/output error\0"
    "\011" "Bad file descriptor\0"
    "\014" "Cannot allocate memory\0"
    "\015" "Permission denied\0"
    "\021" "File exists\0"
    "\024" "Not a directory\0"
    "\025" "Is a directory\0"
    "\026" "Invalid argument\0"
    "\030" "Too many open files\0"
    "\031" "Inappropriate ioctl for device\0"
    "\034" "No space left on device\0"
    "\035" "Illegal seek\0"
    "\041" "Numerical argument out of domain\0"
    "\042" "Result too large\0"
    "\044" "File name too long\0"
    "\046" "Function not implemented\0"
    "\047" "Directory not empty\0"
    "\124" "Illegal byte sequence\0"
    "\377" "Unknown error";

char *strerror(int n)
{
    const unsigned char *p = (const unsigned char *)messages;

    while (*p != n && *p != 0xFF)
        while (*p++)
            ;
    return (char *)p + 1;
}
