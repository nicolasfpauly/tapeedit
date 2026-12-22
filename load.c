#include "S/kennel/kn_load.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
int main(int argc,char**argv){
 static unsigned char buf[500000],dst[500000];
 static kn_export syms[512];kn_info info;const char *err=0;
 FILE *f=fopen(argv[1],"rb");int size=fread(buf,1,sizeof buf,f);fclose(f);
 for(int i=4;i<argc;i++){
  char *p=strchr(argv[i],'=');*p++=0;
  syms[i-4]=(kn_export){argv[i],strtoul(p,0,0)};
 }
 if(kn_parse(buf,size,atoi(getenv("KN_API")),&info,&err)||
    kn_relocate(buf,&info,dst,strtoul(argv[2],0,0),sizeof dst,syms,argc-4,&err)){
  fprintf(stderr,"%s",err);return 1;
 }
 f=fopen(argv[3],"wb");fwrite(dst,1,info.load_size,f);fclose(f);
}
