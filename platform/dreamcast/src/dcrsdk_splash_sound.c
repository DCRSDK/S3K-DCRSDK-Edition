/* TONGARA-EXTRAS: the splash screen's sound (dcrsdk_splash_screen, src/dcrsdk_credits_screen.c): on the Dreamcast
 * streamed from the disc as a song is (music_control.c); elsewhere (the host tests) silent. */
#include "dcrsdk_internal.h"
#if S3K_TONGARA_EXTRAS && DCRSDK_SPLASH_SCREEN
#if defined(_arch_dreamcast) && defined(S3K_MUSIC_STREAM)
void s3k_platform_splash_sound(int on);
void dcrsdk_splash_sound(int on) { s3k_platform_splash_sound(on); }
int s3k_platform_fall_sound(int on);
int dcrsdk_fall_sound(int on) { return s3k_platform_fall_sound(on); }   /* the Death Egg's fall and landing (sk_title.c) */
#else
void dcrsdk_splash_sound(int on) { (void)on; }
int dcrsdk_fall_sound(int on) { (void)on; return 0; }
#endif
#else
typedef int dcrsdk_splash_sound_unused;
#endif
