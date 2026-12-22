#include <stdint.h>
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>
#include "../../kennel/kn_fat.h"
#define OP1_FILE_WRITE 1
#define OP1_FILE_READ 0
#define OP1_FILE_CREATE 64
static unsigned space=48000000;
static unsigned op1_flash_free(void){return space;}
static int fail_write;
static int op1_file_open(const char *path,int flags){
 assert(!strncmp(path,"/yaffs2/user/library/",21)&&!strstr(path,"../"));
 return open(path+12+1,flags?O_CREAT|O_EXCL|O_WRONLY:O_RDONLY,0600);
}
static int op1_file_mkdir(const char *p){return mkdir(p+13,0700);}
static int op1_file_close(int f){return close(f);}
static int op1_file_unlink(const char *p){return unlink(p+13);}
static int op1_file_write(int f,const void*p,int n){return fail_write?-1:(int)write(f,p,n);}
#include "inbox.h"
static unsigned char image[8192*512];
static int writable=1;
static int get(void*x,uint32_t l,uint32_t n,uint8_t*b){assert(l+n<=8192);memcpy(b,image+l*512,n*512);return 0;}
static int put(void*x,uint32_t l,uint32_t n,const uint8_t*b){assert(writable&&l+n<=8192);memcpy(image+l*512,b,n*512);return 0;}
const kn_fat_dev_t kn_img_dev={get,put,0};
static void add(const char*filename,const char*src){
 FILE*f=fopen(src,"rb");assert(f);static uint8_t buf[65536];unsigned n=fread(buf,1,sizeof buf,f);fclose(f);
 kn_fat_file_t out;assert(!kn_fat_create(&iv,filename,&out));
 assert(kn_fat_write(&iv,&out,buf,n)==n);assert(!kn_fat_close(&iv,&out));
}
int main(){
 image[0]=0xeb;image[510]=0x55;image[511]=0xaa;image[12]=2;image[13]=1;image[14]=1;
 image[16]=1;image[17]=128;image[20]=32;image[22]=32;memset(image+512,255,4);
 assert(!kn_fat_mount(&iv,&kn_img_dev));
 assert(!kn_fat_mkdir(&iv,"/library"));assert(!kn_fat_mkdir(&iv,"/library/Drums"));
 assert(!kn_fat_mkdir(&iv,"/library/Drums/Tonic"));
 add("/library/Drums/Tonic/tonic-kick-1.wav","kick.wav");
 add("/library/Pad.AIFF","pad.aif");
 add("/library/Bad.wav","bad.wav");add("/library/Trunc.aif","trunc.aif");
 add("/library/._Mac.wav","kick.wav");
 assert(!kn_fat_flush(&iv));writable=0;
 space=1024;inbox_read(&kn_img_dev);assert(!added&&refused==4);
 space=48000000;fail_write=1;inbox_read(&kn_img_dev);assert(!added&&refused==4);
 fail_write=0;inbox_read(&kn_img_dev);assert(added==2&&refused==2&&!existing);
 inbox_read(&kn_img_dev);assert(!added&&existing==2&&refused==2);
 puts("PASS: FAT16, nested WAV/AIFF, low space, short writes, hidden and invalid files, repeat import, read-only image.");
}
