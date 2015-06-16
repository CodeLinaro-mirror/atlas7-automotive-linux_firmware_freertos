/******************************************************************************
 * misclib.h - Header for Misc Libary
 *
 * Copyright Cambridge Silicon Radio Limited 2015.
 *
 ******************************************************************************/
#ifndef __MISC_LIB_H__
#define __MISC_LIB_H__

void *memcpy(void *dst, const void *src, size_t n);
void *memset(void *m, int c, size_t n);
int memcmp (const void *s1, const void *s2, size_t n);
int strtoul (char *str, char **ptr, int base);
u32 strlen(const char *s);
char *strcpy(char *dest, const char *src);
char *strncpy(char *dest, const char *src, size_t count);
int strcmp(const char *cs, const char *ct);
int strncmp(const char *cs, const char *ct, size_t count);
char *strchr(const char *s, int c);
char *strcat(char *dest, const char *src);
char *strncat(char *dst, const char *src, size_t n);
char *stpcpy(char *dest, const char *src);

int xPrintf(const char *format, ...);
int sprintf(char *out, const char *format, ...);
int snprintf( char *buf, unsigned int count, const char *format, ... );

int my_rand(void);
#define rand32() ((unsigned int) my_rand() | ( (unsigned int) my_rand() << 16))
#define rand_ul() rand32()


#endif /* __MISC_LIB_H__ */
