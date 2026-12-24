#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
typedef struct {int unused;} kthread_t;
kthread_t *thd_create(bool,void *(*)(void *),void *);
int thd_join(kthread_t *,void **);
void thd_sleep(int);
