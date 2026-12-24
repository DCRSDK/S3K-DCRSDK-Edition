/* TONGARA-EXTRAS: writes src/objects_dispatch_lists.inc: for each object code, the level-dispatch handlers that may take
   it (run by tools/make_dispatch_lists.sh on the build machine).

   A handler is given game memory that can't be touched (any read or write of it stops the call) and offered the code.
   One that turns the code down without touching the memory has nothing but the code to go by, so it turns it down
   whatever the game's state: it never needs to be asked. Any other is listed, in the chain's order. A code that is not
   in the lists is offered to every handler, as before. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include <signal.h>
#include <sys/mman.h>
#define S3K_DISPATCH_LIST_TOOL 1
#include "objects_common.c"
static sigjmp_buf out;
static void fault(int s) { (void)s; siglongjmp(out, 1); }
int main(int argc, char **argv)
{
    if (argc < 2) return 2;
    static unsigned char stack[65536];
    stack_t ss = { stack, 0, sizeof stack }; sigaltstack(&ss, NULL);
    struct sigaction sa; memset(&sa, 0, sizeof sa); sa.sa_handler = fault; sa.sa_flags = SA_ONSTACK | SA_NODEFER;
    sigaction(SIGSEGV, &sa, NULL); sigaction(SIGBUS, &sa, NULL); sigaction(SIGFPE, &sa, NULL); sigaction(SIGILL, &sa, NULL);
    S3kMemory *m = mmap(NULL, sizeof *m + 65536u, PROT_NONE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (m == MAP_FAILED) return 2;
    static uint32_t codes[60000]; static uint32_t from[60001]; static uint8_t list[2000000]; unsigned nc = 0, nl = 0, x;
    FILE *f = fopen(argv[1], "r"); if (!f) return 2;
    while (nc < 60000 && fscanf(f, "%x", &x) == 1) codes[nc++] = x;
    fclose(f);
    static unsigned often[LEVEL_CHAIN_N];
    unsigned long asked = 0; unsigned kept = 0, longest = 0, total = 0;
    for (unsigned c = 0; c < nc; c++) {
        const unsigned start = nl;
        for (unsigned i = 0; i < LEVEL_CHAIN_N; i++) {
            volatile int may = 1;
            if (!sigsetjmp(out, 1)) {
                int handled = 0;
                const S3kResult r = level_chain[i].fn(m, codes[c], 0xffffb200u, NULL, NULL, &handled);
                if (!handled && r == S3K_OK) may = 0;
            }
            asked++;
            if (may) { list[nl++] = (uint8_t)i; often[i]++; }
        }
        if (nl - start == LEVEL_CHAIN_N) { nl = start; continue; }
        list[nl++] = 255;                                /* the list's end */
        const unsigned n = nl - start; unsigned at = start;
        for (unsigned k = 0; k + n <= start; k++) if ((!k || list[k - 1] == 255) && !memcmp(list + k, list + start, n)) { at = k; nl = start; break; }   /* one written before: that one */
        if (nl > sizeof list - 512u) { fprintf(stderr, "lists too long\n"); return 1; }
        codes[kept] = codes[c]; from[kept++] = at;
        total += n - 1u; if (n - 1u > longest) longest = n - 1u;
    }
    if (nl > 65535u) { fprintf(stderr, "lists too long\n"); return 1; }
    printf("/* Written by tools/make_dispatch_lists.sh: do not edit. */\n#define DISPATCH_LIST_CHAIN %uu\n#define DISPATCH_LIST_CODES %uu\n", LEVEL_CHAIN_N, kept);
    printf("static const uint32_t dispatch_codes[DISPATCH_LIST_CODES]={");
    for (unsigned c = 0; c < kept; c++) printf("%s0x%06xu,", c % 10u ? "" : "\n    ", codes[c]);
    printf("\n};\nstatic const uint16_t dispatch_from[DISPATCH_LIST_CODES]={");
    for (unsigned c = 0; c < kept; c++) printf("%s%u,", c % 16u ? "" : "\n    ", from[c]);
    printf("\n};\nstatic const uint8_t dispatch_list[]={");
    for (unsigned k = 0; k < nl; k++) printf("%s%u,", k % 24u ? "" : "\n    ", list[k]);
    printf("\n};\n");
    for (unsigned i = 0; i < LEVEL_CHAIN_N; i++) if (often[i] > nc / 4u) fprintf(stderr, "handler %u looks at the game first (%u)\n", i, often[i]);
    fprintf(stderr, "%u codes, %u kept, %u bytes of lists (%.2f handlers a code, longest %u), %lu asked\n", nc, kept, nl, (double)total / kept, longest, asked);
    return 0;
}
