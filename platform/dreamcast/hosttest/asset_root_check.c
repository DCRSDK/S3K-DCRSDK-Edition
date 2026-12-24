
#include <stdio.h>
#include <string.h>
#include <assert.h>
static unsigned available,partial,opens,closes;
static FILE *fake_open(const char *p,const char *mode){assert(!strcmp(mode,"rb"));opens++;unsigned bit=!strncmp(p,"/pc/",4)?1:!strncmp(p,"/cd/",4)?2:4;if((available&bit)&&!((partial&bit)&&strstr(p,"music/")))return (FILE *)1;return NULL;}
static int fake_close(FILE *f){assert(f==(FILE *)1);closes++;return 0;}
#define fopen fake_open
#define fclose fake_close
#include "asset_root.h"
int main(void){for(unsigned mask=0;mask<8;mask++){available=mask;partial=0;const char *want=mask&1?"/pc":mask&2?"/cd":mask&4?"/sd":"/cd";assert(!strcmp(s3k_assets_find_root(),want));}available=3;partial=1;assert(!strcmp(s3k_assets_find_root(),"/cd"));available=5;partial=1;assert(!strcmp(s3k_assets_find_root(),"/sd"));puts("Asset selection passed: all eight availability combinations and incomplete /pc fallback");}
