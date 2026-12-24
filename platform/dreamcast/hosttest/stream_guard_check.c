#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../stream_guard.h"
static unsigned char ram[40000];static unsigned calls;
static void transfer(uintptr_t at,const void *p,size_t n){assert(at+n<=sizeof ram);memcpy(ram+at,p,n);calls++;}
int main(void){
 for(unsigned bytes=8192;bytes<=16384;bytes*=2){
  unsigned l=64,r=l+(unsigned)s3k_stream_stride(bytes),end=r+(unsigned)s3k_stream_stride(bytes);
  unsigned char left[32],right[32];
  for(unsigned i=0;i<32;i++){left[i]=(unsigned char)(i+1);right[i]=(unsigned char)(100+i);}
  memset(ram,0xcc,sizeof ram);calls=0;
  s3k_stream_guard_update(transfer,0,bytes/2,2,bytes,l,r,left,right);
  assert(calls==2&&!memcmp(ram+l+bytes,left,32)&&!memcmp(ram+r+bytes,right,32));
  assert(ram[r]==0xcc&&ram[end]==0xcc); /* adjacent samples remain untouched */
  s3k_stream_guard_update(transfer,bytes/2,bytes/2,2,bytes,l,r,left,right);assert(calls==2);
  memset(left,0,32);memset(right,0,32);
  s3k_stream_guard_update(transfer,0,bytes/2,2,bytes,l,r,left,right);
  for(unsigned i=0;i<32;i++)assert(ram[l+bytes+i]==0&&ram[r+bytes+i]==0);
  calls=0;s3k_stream_guard_update(transfer,0,bytes/2,1,bytes,l,r,left,NULL);assert(calls==1);
 }
 puts("Stream guards: both buffer sizes, stereo/mono, loop-head refresh, silence and adjacent allocation bounds OK");
}
