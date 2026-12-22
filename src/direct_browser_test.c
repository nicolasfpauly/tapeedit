/* Host-only integration harness. Device services are mocks, not hardware. */
#define OP1_HOST
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
int op1_out_post_set2(void (*fn)(int16_t *,int16_t *));
#include "tapeedit.c"
static int transport, selected_track=2, active_files, pos, copies, mask, close_calls, last, removed;
static int tape_id=1, use_clip, name_auto, saved, file3, writing, filefail, names, tape_reads, tape_writes;
static int32_t head, read_start, read_len;
static int16_t saved_audio[128];
static char name2[15]="beat",name3[15];
static void (*name_done)(const char*,int);
static int16_t clip[128], clipboard[128],work_audio[128];
static int fpos[5],flen[5],fopen_mock[5],clock_count=-1;
static const char *clock_word;
void op1_save_clock_show(int kind,int slot,int count){clock_count=count;}
void op1_save_clock_word(const char*word){clock_word=word;}
static void (*preview)(int16_t *,int16_t *);
int op1_out_post_set2(void (*fn)(int16_t *,int16_t *)){preview=fn;return 0;}
int op1_tape_transport(void){return transport;}
int op1_tape_stefan(void){return 0;}
int op1_tape_track(void){return selected_track;}
int32_t op1_tape_pos_get(void){return head;}
int op1_tape_current(void){return tape_id;}
int32_t op1_setting_value(const char*f,const char*k){return name_auto;}
int op1_tape_clips_get(int t,op1_tape_clip *o,int n){
    if(!use_clip || t!=selected_track) return 0;
    if(n>1){o[0]=(op1_tape_clip){100,228};o[1]=(op1_tape_clip){500,628};}
    return 2;
}
int op1_tape_clips_set(int t,const op1_tape_clip *o,int n){assert(0);return -1;}
int op1_tape_tool_edit(int t,int32_t a,int32_t b,int before){assert(0);return 0;}
void op1_tape_notes_stale(int mask){assert(0);}
int op1_tape_read(int t,int32_t a,int32_t n,int16_t *d){
    assert(t==selected_track && n==128);tape_reads++;read_start=a;read_len=n;memcpy(d,clip,n*2);return n;
}
int op1_tape_restore(int t,int32_t a,int32_t n,const int16_t *d){tape_writes++;return -1;}
void *op1_heap_alloc(unsigned n){return malloc(n);}
void op1_heap_free(void *p){free(p);}
void op1_toast(const char *s){}
void op1_toast_kind(int kind,const char*s){}
int32_t op1_setting_get(const char *f,const char*k,int32_t d){return last;}
void op1_setting_set(const char*f,const char*k,int32_t v){last=v;}
int op1_setting_get_str(const char*f,const char*k,char*out,int n){if(!strcmp(k,"clip.1")&&!removed){snprintf(out,n,"bass");return 4;} if(!strcmp(k,"clip.2")){snprintf(out,n,"%s",name2);return strlen(name2);}if(!strcmp(k,"clip.3")&&saved){snprintf(out,n,"%s",name3);return strlen(name3);}return 0;}
void op1_setting_set_str(const char*f,const char*k,const char*v){if(!strcmp(k,"clip.3")){saved=!!v[0];snprintf(name3,sizeof name3,"%s",v);}if(!strcmp(k,"clip.2"))snprintf(name2,sizeof name2,"%s",v);}
int op1_file_open(const char *p,int flags){
    int f=strstr(p,"edit-work.raw")?4:strstr(p,"/3.raw")?3:strstr(p,"/2.raw")?2:strstr(p,"/1.raw")?1:0;
    if(!f||fopen_mock[f])return -1;
    if(f==3&&flags){if(filefail)return -1;file3=1;flen[f]=0;}
    else if(f==4&&flags){if(filefail)return -1;flen[f]=0;}
    else if((f==1&&!removed)||f==2||(f==3&&file3)){if(f<3)flen[f]=sizeof clip;}
    else return -1;
    active_files++;fopen_mock[f]=1;fpos[f]=0;return f;
}
int op1_file_close(int f){assert(f>0&&fopen_mock[f]);active_files--;fopen_mock[f]=0;close_calls++;return 0;}
int32_t op1_file_seek(int f,int32_t off,int w){assert(fopen_mock[f]);fpos[f]=w==2?flen[f]+off:off;return fpos[f];}
static int16_t *filedata(int f){return f==3?saved_audio:f==4?work_audio:clip;}
int op1_file_read(int f,void*d,int n){assert(fopen_mock[f]);if(fpos[f]+n>flen[f])return -1;memcpy(d,(char*)filedata(f)+fpos[f],n);fpos[f]+=n;return n;}
int op1_file_write(int f,const void*d,int n){assert(fopen_mock[f]&&f>=3&&fpos[f]+n<=sizeof clip);memcpy((char*)filedata(f)+fpos[f],d,n);fpos[f]+=n;if(fpos[f]>flen[f])flen[f]=fpos[f];return n;}
int op1_file_unlink(const char*p){if(strstr(p,"edit-work.raw")){flen[4]=0;return 0;}if(strstr(p,"/3.raw")){file3=0;flen[3]=0;return 0;}removed++;return 0;}
int op1_file_mkdir(const char*p){return 0;}
uint32_t op1_flash_free(void){return 16000000;}
int op1_sampler_preset_room(void){return 0;}
int op1_sampler_preset_add(const char*n,int32_t s){return -1;}
int op1_text_entry(const op1_text_entry_t *te){names++;name_done=te->done;return 0;}
void op1_text_entry_close(int ok){if(name_done){void(*cb)(const char*,int)=name_done;name_done=0;cb("",ok);}}
int op1_clipboard_info(int *ch,int32_t *n){if(!copies)return 0;*ch=mask;*n=128;return 1;}
int op1_clipboard_write(int ch,int32_t n){assert(n==128);copies++;mask=ch;return 0;}
int16_t *op1_clipboard_slot(int ch){assert(ch==selected_track);return clipboard;}
static int key(int code,int press,int sh,int mode){op1_input e={.type=OP1_IN_KEY,.code=code,.pressed=press,.shift=sh,.mode=mode};return input(&e);}
static int knob(int code,int delta){op1_input e={.type=OP1_IN_KNOB,.code=code,.delta=delta,.mode=2};return input(&e);}
int main(void){
    for(int i=0;i<128;i++)clip[i]=i+100;
    assert(key(KEY_TAPE,1,1,0)==0);key(KEY_TAPE,0,0,0);
    transport=OP1_TAPE_PLAYING;assert(key(KEY_TAPE,1,1,2));service();assert(!lib.on);key(KEY_TAPE,0,0,2);
    transport=OP1_TAPE_STOPPED;assert(key(KEY_TAPE,1,1,2));service();
    assert(lib.on&&lib_direct&&te.t==-1&&preview&&lib.n==2);assert(key(KEY_TAPE,0,0,2));
    assert(knob(0,1024));assert(lib.sel==0 && lib_source==1);
    assert(knob(1,1024));assert(lib.sel==0);assert(knob(0,-1024));assert(lib_source==0);
    assert(knob(1,1024));assert(lib.sel==1);
    assert(key(0x22,1,0,2));service();int16_t l[64]={0},r[64]={0};preview(l,r);assert(l[0]==100&&r[63]==163);
    assert(key(0x22,1,0,2));assert(lib.pv==2);assert(key(0x23,1,0,2));service();assert(!lib.pv&&active_files==0);
    assert(key(0x3B,1,0,2));key(0x3B,0,0,2);assert(lib_show_size==1);key(0x3B,1,0,2);key(0x3B,0,0,2);assert(lib_show_size==2);key(0x3B,1,0,2);key(0x3B,0,0,2);assert(!lib_show_size);
    assert(key(0x3C,1,0,2));service();key(0x3C,0,0,2);assert(lib.page==LP_RENAME);
    key(0x3D,1,0,2);key(0x3D,0,0,2);assert(!lib_edit_name[0]);knob(1,1024);assert(!strcmp(lib_edit_name,"a"));
    key(0x3E,1,0,2);key(0x3E,0,0,2);assert(lib.page==LP_LIST&&!strcmp(name2,"beat"));
    key(0x3C,1,0,2);service();key(0x3C,0,0,2);key(0x3D,1,0,2);key(0x3D,0,0,2);knob(1,1024);key(0x3C,1,0,2);service();key(0x3C,0,0,2);assert(!strcmp(name2,"a"));
    assert(key(0x0A,1,0,2));service();service();assert(lib.on&&copies==1&&mask==4&&last==2&&!memcmp(clip,clipboard,sizeof clip));
    assert(key(0x0A,0,0,2));
    head=400;assert(key(0x0B,1,0,2));service();key(0x0B,0,0,2);
    assert(lib.dropping==1&&host_lib_drop[0]==2&&host_lib_drop[1]==400&&host_lib_drop[2]==1);
    lib_edit(1,0);lib_drained();assert(!lib.on&&!lib.dropping);
    assert(key(KEY_TAPE,1,1,2));service();key(KEY_TAPE,0,0,2);assert(lib.on&&lib.sel==1);
    assert(key(0x3E,1,1,2));key(0x3E,0,0,2);assert(lib.page==LP_DELETE&&removed==0);
    assert(key(0x3E,1,0,2));key(0x3E,0,0,2);assert(lib.page==LP_LIST&&removed==0);
    // Copy the selected item to a fresh library slot, distinct from the source.
    assert(key(0x3C,1,1,2));service();key(0x3C,0,0,2);assert(saved&&file3&&!lib.job&&!strcmp(name3,"a 2")&&lib.n==3&&lib.sel==2);
    assert(!memcmp(saved_audio,clip,sizeof clip));assert(active_files==0);
    assert(key(0x3E,1,0,2));host_cycles+=200000000;service();assert(clock_count>=0&&saved&&!strcmp(clock_word,"DELETING"));key(0x3E,0,0,2);service();assert(saved&&clock_count==-1);
    assert(key(0x3E,1,0,2));host_cycles+=799999999;service();assert(saved);host_cycles+=1;service();assert(!saved&&!file3&&lib.n==2&&clock_count==-2);key(0x3E,0,0,2);
    assert(key(0x3E,1,0,2));key(0x3E,0,0,2);service();assert(!lib.on);
    assert(key(KEY_TAPE,1,1,2));service();key(KEY_TAPE,0,0,2);
    event(OP1_EV_MODE,0);assert(!lib.on&&!lib_direct);
    assert(key(KEY_TAPE,1,1,2));service();key(KEY_TAPE,0,0,2);
    transport=OP1_TAPE_PLAYING;event(OP1_EV_TRANSPORT,1);assert(!lib.on&&!lib_direct);transport=0;
    assert(key(KEY_TAPE,1,0,2)==0);assert(key(KEY_SCISSORS,1,0,2));service();
    assert(!lib.on&&te.t==-1);key(KEY_SCISSORS,0,0,2);key(KEY_TAPE,0,0,2);
    te.t=0;lib.on=1;lib.n=2;lib.sel=0;assert(knob(0,1024));assert(lib_source==1);assert(knob(0,-1024));assert(knob(1,1024));assert(lib.sel==1);te.t=-1;lib.on=0;
    /* exact hold routing: short tap, chord, gap, recording and successful save */
    use_clip=1;head=160;
    key(KEY_TAPE,1,0,2);key(KEY_TAPE,0,0,2);event(OP1_EV_KEY_HOLD,KEY_TAPE);assert(names==0);
    key(KEY_TAPE,1,0,2);key(0x06,1,0,2);event(OP1_EV_KEY_HOLD,KEY_TAPE);key(KEY_TAPE,0,0,2);assert(names==0);
    head=229;key(KEY_TAPE,1,0,2);event(OP1_EV_KEY_HOLD,KEY_TAPE);key(KEY_TAPE,0,0,2);assert(names==0 && !lib.job);
    head=160;transport=OP1_TAPE_RECORDING;key(KEY_TAPE,1,0,2);event(OP1_EV_KEY_HOLD,KEY_TAPE);key(KEY_TAPE,0,0,2);assert(names==0);transport=0;
    key(KEY_TAPE,1,0,2);event(OP1_EV_KEY_HOLD,KEY_TAPE);key(KEY_TAPE,0,0,2);assert(names==1 && lib_save_pending && lib_save_track==2);
    name_done("clip 1",0);assert(!saved&&!lib.job&&!lib_save_pending);
    key(KEY_TAPE,1,0,2);event(OP1_EV_KEY_HOLD,KEY_TAPE);key(KEY_TAPE,0,0,2);assert(names==2);tape_id=2;name_done("clip 1",1);assert(!saved&&!lib.job);tape_id=1;
    key(KEY_TAPE,1,0,2);event(OP1_EV_KEY_HOLD,KEY_TAPE);key(KEY_TAPE,0,0,2);assert(names==3);name_done("clip 1",1);assert(!saved&&lib.job==LJ_SAVE);
    filefail=1;service();assert(!saved&&!file3&&!lib.job&&tape_reads==0);filefail=0;
    name_auto=1;key(KEY_TAPE,1,0,2);event(OP1_EV_KEY_HOLD,KEY_TAPE);key(KEY_TAPE,0,0,2);assert(names==3&&lib.job==LJ_SAVE);
    service();assert(saved&&!lib.job&&file3&&read_start==100&&read_len==128&&tape_reads==1&&tape_writes==0&&!memcmp(saved_audio,clip,sizeof clip));
    assert(active_files==0);
    puts("PASS: exact playhead clip, chord cancellation, empty gap, recording guard, cancel, changed tape guard, committed audio and name, no tape writes.");
    // Selected library item is edited independently of tape playhead, including repeat open after playback.
    assert(key(KEY_TAPE,1,1,2));service();key(KEY_TAPE,0,0,2);
    // Free the test destination from the previous Tape-save test.
    lib.sel=2;key(0x3E,1,0,2);host_cycles+=800000000u;service();key(0x3E,0,0,2);assert(!saved&&!file3);
    lib.sel=1;head=999999;use_clip=0;
    assert(key(KEY_SCISSORS,1,0,2));service();key(KEY_SCISSORS,0,0,2);assert(te.t==EDIT_TRACK&&edit_phase==2&&!lib.on);
    service();assert(te.job==TE_J_NONE&&!edit_failed&&!memcmp(work_audio,clip,sizeof clip));
    key(0x3B,1,0,2);key(0x3B,0,0,2);assert(te.mode==TE_M_GAIN);
    key(0x3B,1,0,2);key(0x3B,0,0,2);assert(te.mode==TE_M_FADE);
    key(0x3B,1,0,2);key(0x3B,0,0,2);assert(te.mode==TE_M_DUP);
    key(0x3B,1,0,2);key(0x3B,0,0,2);assert(te.mode==TE_M_EDIT);
    key(0x22,1,0,2);service();preview(l,r);assert(l[0]==100);key(0x23,1,0,2);
    // Zero applies only to the working file.
    key(0x08,1,1,2);service();key(0x08,0,0,2);assert(te.job==TE_J_NONE&&!edit_failed);
    for(int i=0;i<128;i++){assert(work_audio[i]==0);assert(clip[i]==i+100);}
    assert(tape_writes==0&&tape_reads==1);
    // Save Copy creates a new file; source PCM and physical tape stay unchanged.
    key(0x2E,1,0,2);service();key(0x2E,0,0,2);service();
    assert(saved&&file3&&!lib.job&&edit_phase==2&&te.t==EDIT_TRACK);
    for(int i=0;i<128;i++){assert(saved_audio[i]==0);assert(clip[i]==i+100);}
    assert(tape_writes==0&&tape_reads==1);
    // Close, then reopen original repeatedly at the same empty tape position.
    key(KEY_SCISSORS,1,0,2);service();key(KEY_SCISSORS,0,0,2);assert(lib.on&&te.t==-1&&!edit_phase&&active_files==0);
    lib.sel=1;for(int i=0;i<3;i++){key(KEY_SCISSORS,1,0,2);service();key(KEY_SCISSORS,0,0,2);assert(edit_phase==2&&te.t==EDIT_TRACK);service();key(KEY_SCISSORS,1,0,2);service();key(KEY_SCISSORS,0,0,2);assert(lib.on&&te.t==-1&&!edit_phase&&active_files==0);}
    puts("PASS: scissors edits selected library file on empty tape, four pages, audio preview, tool modifies scratch only, repeated close/reopen, no tape writes.");
    lib.on=1;lib_source=0;lib.page=LP_LIST;lib.n=6;lib.sel=1;
    const char *demo[]={"DRUMS 01","BASS LP","GUITAR01","DUB STAB","CHORDS","HATS"};
    int secs[]={4,8,12,6,10,2};
    for(int i=0;i<6;i++){strcpy(lib.e[i].name,demo[i]);lib.e[i].len=44100*secs[i];}
    lib_draw(0);
    assert(cl_host_frame[(319-50)*256+10]==cl_565(cl_dimblue));
    assert(cl_host_frame[(319-185)*256+31]==cl_565(cl_sel));
    assert(cl_host_frame[(319-310)*256+40]==0);
    for(int mode=0;mode<2;mode++){
        cl_host_rows=mode?400:376;cl_host_cols=mode?198:188;
        for(int i=0;i<400*256;i++)cl_host_frame[i]=0xdead;
        lib_draw(0);
        assert(cl_host_frame[(cl_host_rows-1-50*cl_host_rows/320)*256+10*cl_host_rows/320]==cl_565(cl_dimblue));
        for(int x=0;x<cl_host_rows;x++)for(int y=cl_host_cols;y<256;y++)assert(cl_host_frame[x*256+y]==0xdead);
        for(int x=cl_host_rows;x<400;x++)for(int y=0;y<256;y++)assert(cl_host_frame[x*256+y]==0xdead);
    }
    cl_host_rows=320;cl_host_cols=160;lib_draw(0);
    lib_show_size=2;lib.e[0].len=290500;lib_draw(0);
    for(int row=0;row<6;row++){
        int lit=0;for(int x=285;x<301;x++)for(int y=13+22*row;y<24+22*row;y++)lit+=cl_host_frame[(319-x)*256+y]>>11;
        assert(lit);
    }
    for(int mode=1;mode<=2;mode++){
        lib_show_size=mode;lib_draw(0);
        for(int row=0;row<6;row++){
            int brightest=0;
            for(int x=258;x<302;x++)for(int y=13+22*row;y<24+22*row;y++){
                int red=cl_host_frame[(319-x)*256+y]>>11;
                if(red>brightest)brightest=red;
            }
            assert(brightest>0&&brightest<=12);
        }
    }
    puts("PASS: duration and size respect 40% white ceiling including selected row.");
    assert(!cl_host_frame[(319-311)*256+8]);
    for(int n=7;n<=64;n++){
        lib.n=n;lib.sel=0;lib_draw(0);
        assert(cl_host_frame[(319-311)*256+8]==cl_565(c_green));
        assert(cl_host_frame[(319-311)*256+136]==cl_565(c_grey));
        lib.sel=n-1;lib_draw(0);
        assert(cl_host_frame[(319-311)*256+8]==cl_565(c_grey));
        assert(cl_host_frame[(319-311)*256+136]==cl_565(c_green));
    }
    puts("PASS: scrollbar hidden for six, first/last for 7 through 64.");
    lib.n=10;lib.sel=1;lib_draw(0);
    FILE *im=fopen("preview.ppm","wb");assert(im);fprintf(im,"P6\n320 160\n255\n");
    for(int i=0;i<320*160;i++){uint16_t v=cl_host_frame[(319-i%320)*256+i/320];unsigned char c[3]={(v>>11)*255/31,((v>>5)&63)*255/63,(v&31)*255/31};fwrite(c,1,3,im);}fclose(im);
    lib.on=0;memset(&te,0,sizeof te);te.t=EDIT_TRACK;
    static int16_t hi[300],lo[300];te.pk=hi;te.pk_lo=lo;te.npk=300;
    te.vlen=te.pk_done=te.a1=300*TE_PK;ncl=1;cl[0].a=0;cl[0].b=te.a1;
    te.s0=44*TE_PK;te.s1=234*TE_PK;te.mode=TE_M_EDIT;
    for(int i=0;i<300;i++){int v=i<30||i>279?0:i<68?(i-30)*700:i<121?(121-i)*500:i<231?(i-121)*180:(280-i)*400;lo[i]=-v*(60+(i*37)%41)/100;}
    // Negative-only buckets remain at the baseline in the HK overview.
    shift_held=0;overlay(0,0);
    assert(!cl_host_frame[(319-78)*256+60]);
    for(int i=0;i<300;i++)hi[i]=-lo[i]/2;
    overlay(0,0);
    int visible=0;
    for(int y=30;y<90;y++)visible+=!!cl_host_frame[(319-78)*256+y];
    assert(visible);
    puts("PASS: positive-only HK sampler overview with larger negative peaks.");
    for(int m=0;m<2;m++){
        key(KEY_SHIFT,m,0,2);overlay(0,0);
        assert(shift_held==m);
        if(m)for(int k=0;k<4;k++){int lit=0;for(int x=10+80*k;x<80+80*k;x++)for(int y=121;y<140;y++)lit+=!!cl_host_frame[(319-x)*256+y];assert(lit);}
    FILE *im=fopen(m?"shift.ppm":"edit.ppm","wb");assert(im);fprintf(im,"P6\n320 160\n255\n");
    for(int i=0;i<320*160;i++){uint16_t v=cl_host_frame[(319-i%320)*256+i/320];unsigned char c[3]={(v>>11)*255/31,((v>>5)&63)*255/63,(v&31)*255/31};fwrite(c,1,3,im);}fclose(im);
    }
    shift_held=0;
    knob_open(0,1024,0);assert(te.v0==te.s0&&te.v0+te.vlen==te.s1);
    knob_open(1,-1024,0);assert(te.v0==te.s0&&te.v0+te.vlen==te.s1);
    knob_open(0,-1024,0);knob_open(1,1024,0);
    assert((xq(te.s0)>>10)==X0&&(xq(te.s1)>>10)==X1);
    overlay(0,0);
    {
    FILE *im=fopen("fit.ppm","wb");assert(im);fprintf(im,"P6\n320 160\n255\n");
    for(int i=0;i<320*160;i++){uint16_t v=cl_host_frame[(319-i%320)*256+i/320];unsigned char c[3]={(v>>11)*255/31,((v>>5)&63)*255/63,(v&31)*255/31};fwrite(c,1,3,im);}fclose(im);

    }
    te_zoom(32);assert(te.manual_max&&te.vlen==300);
    knob_open(0,1024,0);assert(te.vlen==300&&te.v0==te.s0);
    knob_open(1,-1024,0);assert(te.vlen==300&&te.v0+te.vlen==te.s1);
    te_zoom(-1);knob_open(0,1024,0);assert(te.vlen==te.s1-te.s0);
    te.s1=te.s0+5;fit_markers();assert(te.vlen==300&&te.v0<=te.s0&&te.v0+300>=te.s1);
    te.s0=0;te.s1=te.a1;fit_markers();
    puts("PASS: automatic selection fit, edge alignment, maximum zoom lock, tiny range.");
    for(int panel=0;panel<3;panel++){
        cl_host_rows=panel==0?320:panel==1?376:400;cl_host_cols=cl_host_rows/2;
        for(int m=0;m<2;m++){
            shift_held=m;te.s0=0;te.s1=te.a1;
            for(int i=0;i<400*256;i++)cl_host_frame[i]=0xdead;
            overlay(0,0);
            for(int x=0;x<400;x++)for(int y=x<cl_host_rows?cl_host_cols:0;y<256;y++)assert(cl_host_frame[x*256+y]==0xdead);
        }
    }
    puts("PASS: unit pixels in all six rows, Shift labels inside visible area, positive peak waveform.");
    puts("PASS: UI drawing, selected slots, host glyph fallback, 320/376/400 panel mapping and canaries.");
    puts("PASS: mode gate, stopped-tape gate, empty-head browser, selection, preview, lift, direct drop destination, rename/clear/cancel, duplicate/delete, mode exit.");
}
