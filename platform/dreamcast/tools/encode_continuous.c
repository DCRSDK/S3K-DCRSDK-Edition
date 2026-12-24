#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
extern void s3k_encode_state(uint8_t *,int16_t *,size_t,int16_t *,int16_t *);
extern void s3k_reference_state(int16_t *,uint8_t *,size_t,int16_t,int16_t);
int main(int c,char **v){if(c!=4)return 2;FILE*f=fopen(v[1],"rb");if(!f)return 2;fseek(f,0,SEEK_END);long n=ftell(f);rewind(f);if(n<=0||n%128)return 2;int16_t*p=malloc(n),*d=malloc(n);uint8_t*b=malloc(n/4);if(!p||!d||!b||fread(p,1,n,f)!=n)return 2;fclose(f);int16_t h=0,s=127;s3k_encode_state(b,p,n,&h,&s);s3k_reference_state(d,b,n/4,0,127);f=fopen(v[2],"wb");if(!f)return 2;fwrite(b,1,n/4,f);fclose(f);f=fopen(v[3],"wb");if(!f)return 2;fwrite(d,1,n,f);fclose(f);return 0;}
