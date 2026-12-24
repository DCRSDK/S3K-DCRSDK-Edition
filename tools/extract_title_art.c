#include "s3k.h"
#include <stdio.h>
#include <stdlib.h>
uint16_t s3k_be16(const uint8_t*p){return (uint16_t)(p[0]*256u+p[1]);}
void s3k_put32(uint8_t*p,uint32_t v){p[0]=(uint8_t)(v>>24);p[1]=(uint8_t)(v>>16);p[2]=(uint8_t)(v>>8);p[3]=(uint8_t)v;}
int main(int c,char**v){if(c!=3)return 2;FILE*f=fopen(v[1],"rb");if(!f)return 3;uint8_t*r=malloc(0x400000),out[0x8000];fread(r,1,0x400000,f);fclose(f);size_t used,n;if(s3k_nemesis(r+0x35026c,0x400000-0x35026c,out,sizeof out,&used,&n)!=S3K_OK)return 4;f=fopen(v[2],"wb");fwrite(out,1,n,f);fclose(f);free(r);return 0;}
