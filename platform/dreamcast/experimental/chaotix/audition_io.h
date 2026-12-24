#ifndef SONIC_AUDITION_IO_H
#define SONIC_AUDITION_IO_H
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
void s3k_audition_console(void);
void s3k_audition_log(const char *format,...) __attribute__((format(printf,1,2)));
void s3k_audition_stage(const char *stage);
bool s3k_audition_read(const char *path,void *destination,size_t bytes);
FILE *s3k_audition_bank_open(void);
void s3k_audition_bank_close(FILE *file);
#endif
