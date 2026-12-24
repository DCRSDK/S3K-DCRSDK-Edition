/* Register-passing convention shared by all Blue Sphere (special stage) translations.
 * Subroutines that take inputs in registers or return values in registers use S3kSsRegs:
 * the caller fills the input registers, the callee reads/writes them as the 68k routine does.
 * d[] hold 32-bit values (use the low byte/word exactly as the asm does); a[] hold 32-bit
 * 68k addresses (RAM = 0xFF0000|offset, ROM addresses plain). ccr_z/ccr_n/ccr_c/ccr_v are set only
 * when the original routine returns a flag a caller branches on. */
#ifndef S3K_SS_REGS_H
#define S3K_SS_REGS_H
#include <stdint.h>
typedef struct S3kSsRegs { uint32_t d[8]; uint32_t a[8]; uint8_t ccr_z,ccr_n,ccr_c,ccr_v; } S3kSsRegs;
#endif
