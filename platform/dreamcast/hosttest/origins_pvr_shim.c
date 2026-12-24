/* Exposes pvr_test.c's PVR-vs-oracle compare() to origins_pvr_check.c. */
#define main pvr_test_main
#include "pvr_test.c"
#undef main
void origins_pvr_init(void) {s3k_pvr_init(&state);verbose=getenv("VERBOSE")!=NULL;}
int origins_pvr_compare(const S3kVdp *v) {return compare(v,NULL,0);}
void origins_pvr_report(void) {printf("pvr: %u compared, %u rendered, %u refused, %u uploads checked, %u mismatches\n",cases_run,rendered,refused,upload_checks,failures);}
unsigned origins_pvr_failures(void) {return failures;}
unsigned origins_pvr_sprite_pixels(void) {unsigned n=0;for (size_t i=0;i<(size_t)frame.width*frame.height;i++) n+=(ref_pixels[i]&15u)!=0;return n;}
