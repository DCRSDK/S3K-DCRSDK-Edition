
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <sys/types.h>
#include "vmu_art.h"
#define S3K_SRAM_SIZE 1024
#define S3K_BAD_ARGUMENT -1
#define S3K_OK 0
#define O_RDONLY 0
#define O_WRONLY 1
#define O_CREAT 0x200
#define O_TRUNC 0x400
#define O_META 0x2000
#define VMUPKG_EC_NONE 0
#define dbgio_printf(...) ((void)0)
typedef int file_t;
typedef int S3kResult;
typedef struct {char desc_short[20],desc_long[36],app_id[20];int icon_cnt,icon_anim_speed,eyecatch_type,data_len;uint16_t icon_pal[16];uint8_t *icon_data;const uint8_t *data;} vmu_pkg_t;
static uint8_t disk[4][2048], fixture[2048];static int exists[4],mode[4],writes,failclose;
static unsigned u16(const uint8_t *p){return p[0]|p[1]<<8;}
static uint16_t crc(const uint8_t *p,int n){unsigned v=0;for(int i=0;i<n;i++){unsigned t=(v>>8)^p[i];t^=t>>4;v=((v<<8)^(t<<12)^(t<<5)^t)&65535;}return v;}
static int slot(const char *p){if(strstr(p,"a1"))return 0;if(strstr(p,"b1"))return 1;if(strstr(p,"a2"))return 2;return 3;}
static int fs_open(const char *p,int m){int i=slot(p);assert(m&O_META);mode[i]=m;if(!(m&O_WRONLY)&&!exists[i])return -1;return i;}
static ssize_t fs_read(int i,void *p,size_t n){memcpy(p,disk[i],n);return n;}
static ssize_t fs_write(int i,const void *p,size_t n){assert(mode[i]&O_TRUNC);memset(disk[i],0,2048);memcpy(disk[i],p,n);exists[i]=1;writes++;return n;}
static int fs_close(int i){return (mode[i]&O_WRONLY)&&failclose?-1:0;}
static int vmu_pkg_parse(uint8_t *p,size_t n,vmu_pkg_t *q){unsigned icons=u16(p+64),sz=p[72]|p[73]<<8;unsigned total=128+512*icons+sz;assert(total<=n);unsigned old=u16(p+70);p[70]=p[71]=0;unsigned actual=crc(p,total);p[70]=old;p[71]=old>>8;if(old!=actual)return -1;q->data=p+128+512*icons;q->data_len=sz;return 0;}
static int vmu_pkg_build(vmu_pkg_t *q,uint8_t **p,int *n){*n=1664;*p=malloc(*n);memcpy(*p,fixture,*n);memcpy(*p+640,q->data,1024);(*p)[70]=(*p)[71]=0;unsigned c=crc(*p,*n);(*p)[70]=c;(*p)[71]=c>>8;return 0;}
static uint8_t sram_image[S3K_SRAM_SIZE];
static volatile int sram_dirty;
static int vmu_write_blocked, vmu_loaded_slot=-1;
static const char *vmu_paths[]={"/vmu/a1/S3KC.SAV","/vmu/b1/S3KC.SAV","/vmu/a2/S3KC.SAV","/vmu/b2/S3KC.SAV"};
static S3kResult sram_read(void *user,uint32_t o,uint8_t *d,size_t n) {(void)user;if (o+n>S3K_SRAM_SIZE) return S3K_BAD_ARGUMENT;memcpy(d,sram_image+o,n);return S3K_OK;}
static S3kResult sram_write(void *user,uint32_t o,const uint8_t *d,size_t n) {(void)user;if (o+n>S3K_SRAM_SIZE) return S3K_BAD_ARGUMENT;if(memcmp(sram_image+o,d,n)) {memcpy(sram_image+o,d,n);sram_dirty=1;}return S3K_OK;}


static void vmu_save(void) {
    if (!sram_dirty || vmu_write_blocked) return;
    vmu_pkg_t pkg;memset(&pkg,0,sizeof pkg);
    strcpy(pkg.desc_short,"S3K-C save");strcpy(pkg.desc_long,"Sonic 3 & Knuckles");strcpy(pkg.app_id,"S3KC");
    pkg.icon_cnt=1;pkg.icon_anim_speed=0;
    memcpy(pkg.icon_pal,s3k_vmu_palette,sizeof pkg.icon_pal);
    pkg.icon_data=(uint8_t *)s3k_vmu_icon;
    pkg.eyecatch_type=VMUPKG_EC_NONE;pkg.data_len=(int)S3K_SRAM_SIZE;pkg.data=sram_image;
    uint8_t *out=NULL;int size=0;
    if (vmu_pkg_build(&pkg,&out,&size)!=0) return;
    for (unsigned i=0;i<sizeof vmu_paths/sizeof *vmu_paths;i++) {
        if(vmu_loaded_slot>=0 && i!=(unsigned)vmu_loaded_slot) continue;
        /* We build the complete package ourselves: never ask VMUFS to wrap it. */
        file_t f=fs_open(vmu_paths[i],O_WRONLY|O_CREAT|O_TRUNC|O_META);
        if (f>=0) {
            ssize_t wrote=fs_write(f,out,(size_t)size);
            int closed=fs_close(f); /* VMUFS commits to flash on close. */
            if(wrote==size && closed==0) {sram_dirty=0;vmu_loaded_slot=(int)i;}
            else dbgio_printf("S3K-C: VMU write failed: %s\n",vmu_paths[i]);
            break;
        }
    }
    free(out);
}
static void vmu_load(void) {
    static uint8_t buf[2048] __attribute__((aligned(4)));
    for (unsigned i=0;i<sizeof vmu_paths/sizeof *vmu_paths;i++) {
        /* O_META exposes the package header instead of only its payload. */
        file_t f=fs_open(vmu_paths[i],O_RDONLY|O_META);if (f<0) continue;
        ssize_t got=fs_read(f,buf,sizeof buf);fs_close(f);
        vmu_pkg_t pkg;
        /* Bound untrusted metadata before calling KOS's package parser. */
        unsigned icons=got>=128?(unsigned)buf[64]|((unsigned)buf[65]<<8):0;
        unsigned eye=got>=128?(unsigned)buf[68]|((unsigned)buf[69]<<8):0;
        uint32_t bytes=got>=128?(uint32_t)buf[72]|((uint32_t)buf[73]<<8)|((uint32_t)buf[74]<<16)|((uint32_t)buf[75]<<24):0;
        if(got>=128 && icons<=1 && eye==VMUPKG_EC_NONE && bytes==S3K_SRAM_SIZE &&
           128u+512u*icons+bytes<=(unsigned)got && !memcmp(buf+48,"S3KC",4) &&
           vmu_pkg_parse(buf,(size_t)got,&pkg)==0) {
            memcpy(sram_image,pkg.data,S3K_SRAM_SIZE);
            vmu_loaded_slot=(int)i;vmu_write_blocked=0;
            dbgio_printf("S3K-C: VMU loaded %s (%u SRAM bytes)\n",vmu_paths[i],(unsigned)S3K_SRAM_SIZE);
            return;
        }
        vmu_write_blocked=1;
        dbgio_printf("S3K-C: invalid VMU package %s; preserving file, checking other slots\n",vmu_paths[i]);
    }
    if(vmu_write_blocked) dbgio_printf("S3K-C: VMU saving disabled to protect unreadable existing save\n");
}

static void reset(void){memset(exists,0,sizeof exists);memset(disk,0,sizeof disk);memset(sram_image,0,sizeof sram_image);sram_dirty=0;vmu_write_blocked=0;vmu_loaded_slot=-1;writes=failclose=0;}
int main(int argc,char **argv){assert(argc==2);FILE *f=fopen(argv[1],"rb");assert(f);assert(fread(fixture,1,2048,f)==2048);fclose(f);
reset();exists[0]=1;memcpy(disk[0],fixture,2048);vmu_load();assert(!memcmp(sram_image,fixture+640,1024));assert(vmu_loaded_slot==0&&!vmu_write_blocked);uint8_t same=sram_image[0];sram_write(0,0,&same,1);assert(!sram_dirty);vmu_save();assert(writes==0);
uint8_t changed=same^1;sram_write(0,0,&changed,1);vmu_save();assert(writes==1&&!sram_dirty);vmu_pkg_t q;assert(!vmu_pkg_parse(disk[0],2048,&q));assert(!memcmp(q.data,sram_image,1024));
reset();exists[0]=1;memcpy(disk[0],fixture,2048);disk[0][700]^=1;vmu_load();assert(vmu_write_blocked);sram_write(0,0,&changed,1);vmu_save();assert(writes==0);
exists[2]=1;memcpy(disk[2],fixture,2048);vmu_load();assert(vmu_loaded_slot==2&&!vmu_write_blocked);sram_write(0,0,&changed,1);vmu_save();assert(writes==1&&disk[0][700]!=(fixture[700]));assert(!vmu_pkg_parse(disk[2],2048,&q));
sram_write(0,0,&same,1);failclose=1;vmu_save();assert(sram_dirty);
reset();exists[0]=1;memcpy(disk[0],fixture,128);disk[0][64]=0;memcpy(disk[0]+128,fixture+640,1024);disk[0][70]=disk[0][71]=0;unsigned c=crc(disk[0],1152);disk[0][70]=c;disk[0][71]=c>>8;vmu_load();assert(vmu_loaded_slot==0&&!memcmp(sram_image,fixture+640,1024));
reset();exists[0]=1;memcpy(disk[0],fixture,2048);disk[0][72]=255;disk[0][75]=255;vmu_load();assert(vmu_write_blocked);
puts("VMU load/save checks passed: raw flags, exact imported payload, old iconless saves, no-op writes, round-trip, corrupt-save protection, alternate slot and failed commit");return 0;}
