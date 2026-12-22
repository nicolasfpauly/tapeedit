/* 1.9.1. R246 read-only directory walk, ABI from Hundekraft kn_storage.c.
   Use the file services for PCM. Never pass a browser path to a writer. */
static char folder[120], leaf[LIB_MAX][48];
static int rootlen, depthlen, page_skip;
static volatile int nav_target;
static volatile uint8_t navigating;
static char opened_name[LIB_NAME+1];
static int blen(const char*s){int i=0;while(s[i])i++;return i;}
static int eligible(const char *s){
    if(!*s||*s=='.')return 0;
    int i=0;for(;s[i];i++){
        int c=s[i];
        if(i>=47||!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c==' '||c=='_'||c=='-'||c=='.'))return 0;
    }
    return i;
}
static int raw_ext(const char*s,int n){
    return n>4&&s[n-4]=='.'&&(s[n-3]|32)=='r'&&(s[n-2]|32)=='a'&&(s[n-1]|32)=='w';
}
#ifdef OP1_HOST
static int mock_open_dir(const char*);
static const char *mock_next(int*,int*);
#define BOPEN(p) ((void*)(uintptr_t)mock_open_dir(p))
#define BCLOSE(d) ((void)(d))
#define BNEXT(d,t,z) mock_next(t,z)
#else
#define BOPEN(p) (((void*(*)(const char*))0x01A9B450)(p))
#define BCLOSE(d) (((int(*)(void*))0x01A9B74C)(d))
static const char *BNEXT(void*d,int*t,int*z){
    const uint8_t *e=((const uint8_t*(*)(void*))0x01A9B648)(d);
    if(!e)return 0;
    const uint8_t *o=*(const uint8_t*const*)(e+0x10c);
    *t=o?*(const int32_t*)(o+0x64):0;
    *z=*t==1?*(const int32_t*)(o+0x68):0;
    return (const char*)e+11;
}
#endif
static void row_add(int i,const char*s,int n,int len){
    lib.e[i].idx=65+i;lib.e[i].len=len;lib_cat(leaf[i],s);
    char *p=lib.e[i].name;
    if(!len)*p++='/';
    while(n-->0&&p<lib.e[i].name+LIB_NAME)*p++=*s++;
    *p=0;
}
static void browse_scan(int src,int action){
    int i=lib.sel;
    if(!src){lib_source=0;lib.sel=0;lib_refresh();return;}
    if(!action){
        lib_cat(folder,src==1?"/yaffs2/user/library":src==2?"/yaffs2/user/audio/preset_synth":"/yaffs2/user/audio/preset_drum");
        rootlen=depthlen=blen(folder);page_skip=0;
    }else if(i<lib.n){
        int len=lib.e[i].len;
        if(len==-2)page_skip+=60;
        else if(len==-3){if(page_skip>=60)page_skip-=60;}
        else if(len==-1){
            while(depthlen>rootlen&&folder[depthlen-1]!='/')depthlen--;
            if(depthlen>rootlen)depthlen--;
            folder[depthlen]=0;page_skip=0;
        }else if(!len&&depthlen+1+blen(leaf[i])<120){
            lib_cat(lib_cat(folder+depthlen,"/"),leaf[i]);depthlen=blen(folder);page_skip=0;
        }
    }
    lib.n=0;lib.sel=0;lib_source=src;
    int n=0;
    if(depthlen>rootlen)row_add(n++,"..",2,-1);
    if(page_skip)row_add(n++,"< prev",6,-3);
    void*d=BOPEN(folder);
    if(d){
        int count=0,t,z;const char*s;
        while((s=BNEXT(d,&t,&z))){
            int l=eligible(s);
            if(!l||depthlen+1+l>=120)continue;
            if(t==1){
                if(!raw_ext(s,l)||z<4||(z&1)||z>2*LIB_CB_MAX)continue;
            }else if(t!=3)continue;
            if(count++<page_skip)continue;
            if(count>page_skip+60){row_add(n++,"> next",6,-2);break;}
            row_add(n++,s,l-(t==1?4:0),t==1?z/2:0);
        }
        BCLOSE(d);
    }
    lib.n=n;
}
static int read_entry(int id){
    char path[120];
    if(id<=64)lib_path(path,id);
    else{
        int i=id-65;
        if(i>=lib.n||lib.e[i].len<=0||depthlen+1+blen(leaf[i])>=120)return -1;
        lib_cat(lib_cat(lib_cat(path,folder),"/"),leaf[i]);
    }
    return op1_file_open(path,OP1_FILE_READ);
}
static void request_source(int src){
    if(src!=4)blue_cursor=src;
    lib.pv=0;nav_target=src;lib.cmd=LC_BROWSE;
}
