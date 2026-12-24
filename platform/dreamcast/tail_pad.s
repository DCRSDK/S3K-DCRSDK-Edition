! TONGARA-EXTRAS: room before KallistiOS's own code, TAIL_PAD bytes (the Makefile), so that it, and the constants after all
! the code, lie where they do not share places in the caches with the game's busiest routines and tables (see layout.ld,
! which places those). The three routines named are kept only so that KallistiOS's part stays the size it was measured at.
    .section .text.zz_tail_pad,"ax"
    .align 2
    .global _dc_tail_pad
_dc_tail_pad:
    .long _perf_cntr_stop
    .long _perf_cntr_resume
    .long _thd_set_label
    .long _dc_data_pad
    .space TAIL_PAD - 16
! And DATA_PAD bytes after the drawn characters' pictures (cold_art.h), so that the variables that start with a value,
! which come next, lie where they were measured too.
    .section .rodata1,"a"
    .align 2
    .global _dc_data_pad
_dc_data_pad:
    .space DATA_PAD
