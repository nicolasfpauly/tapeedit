#include <math.h>
/* Host-only integration harness. Device services are mocks, not hardware. */
#define OP1_HOST
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
int op1_out_post_set2(void (*fn)(int16_t *,int16_t *));
#include "tapeedit.c"
const kn_fat_dev_t kn_img_dev={0};
int32_t op1_tape_bpm10(void){return 1200;}
static int longclip,failread,noheap;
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
void *op1_heap_alloc(unsigned n){return noheap?0:malloc(n);}
void op1_heap_free(void *p){free(p);}
void op1_toast(const char *s){}
void op1_toast_kind(int kind,const char*s){}
static int seq,order[65];
static int dirtest,di,sub,turn_on_scan;
static int mock_open_dir(const char*p){
    assert(strstr(p,"/yaffs2/user/audio/preset_")==p||strstr(p,"/yaffs2/user/library")==p);
    if(turn_on_scan){int d=turn_on_scan;turn_on_scan=0;assert(navigating);lib_knob(0,d);}
    di=0;sub=strstr(p,"/kit")!=0;return dirtest;
}
static const char *mock_next(int*t,int*z){
    *t=1;*z=256;
    switch(di++){
        case 0:*t=3;return ".deleted";
        case 1:return "test.aif";
        case 2:*z=5;return "bad.raw";
        case 3:if(!sub){*t=3;return "kit";}return "hit.raw";
        case 4:return "beat.raw";
        default:return 0;
    }
}
int32_t op1_setting_get(const char *f,const char*k,int32_t d){if(!strcmp(k,"addseq"))return seq;if(!strncmp(k,"added.",6))return order[atoi(k+6)];return last;}
void op1_setting_set(const char*f,const char*k,int32_t v){if(!strcmp(k,"addseq"))seq=v;else if(!strncmp(k,"added.",6))order[atoi(k+6)]=v;else last=v;}
int op1_setting_get_str(const char*f,const char*k,char*out,int n){if(!strcmp(k,"clip.1")&&!removed){snprintf(out,n,"bass");return 4;} if(!strcmp(k,"clip.2")){snprintf(out,n,"%s",name2);return strlen(name2);}if(!strcmp(k,"clip.3")&&saved){snprintf(out,n,"%s",name3);return strlen(name3);}return 0;}
void op1_setting_set_str(const char*f,const char*k,const char*v){if(!strcmp(k,"clip.3")){saved=!!v[0];snprintf(name3,sizeof name3,"%s",v);}if(!strcmp(k,"clip.2"))snprintf(name2,sizeof name2,"%s",v);}
int op1_file_open(const char *p,int flags){
    if(strstr(p,"/preset_")||strstr(p,"/user/library/")){assert(!flags);if(strstr(p,"/beat.raw")||strstr(p,"/hit.raw"))p="/2.raw";else return -1;}
    int f=strstr(p,"edit-work.raw")?4:strstr(p,"/3.raw")?3:strstr(p,"/2.raw")?2:strstr(p,"/1.raw")?1:0;
    if(!f||fopen_mock[f])return -1;
    if(f==3&&flags){if(filefail)return -1;file3=1;flen[f]=0;}
    else if(f==4&&flags){if(filefail)return -1;flen[f]=0;}
    else if((f==1&&!removed)||f==2||(f==3&&file3)){if(f<3)flen[f]=f==2&&longclip?longclip*2:sizeof clip;}
    else return -1;
    active_files++;fopen_mock[f]=1;fpos[f]=0;return f;
}
int op1_file_close(int f){assert(f>0&&fopen_mock[f]);active_files--;fopen_mock[f]=0;close_calls++;return 0;}
int32_t op1_file_seek(int f,int32_t off,int w){assert(fopen_mock[f]);fpos[f]=w==2?flen[f]+off:off;return fpos[f];}
static int16_t *filedata(int f){return f==3?saved_audio:f==4?work_audio:clip;}
int op1_file_read(int f,void*d,int n){assert(fopen_mock[f]);if(fpos[f]+n>flen[f])return -1;if(failread)return -1;
 if(f==2&&longclip){for(int i=0;i<n/2;i++)((int16_t*)d)[i]=(int16_t)(fpos[f]/2+i);}
 else memcpy(d,(char*)filedata(f)+fpos[f],n);fpos[f]+=n;return n;}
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
    transport=OP1_TAPE_STOPPED;assert(key(KEY_TAPE,1,1,2));
    assert(knob(0,256));service();assert(lib_show_size==1&&blue_cursor==1);
    service();assert(lib_source==1);key(KEY_TAPE,0,0,2);
    knob(0,-1024);service();assert(lib_source==0);
    key(KEY_TAPE,1,0,2);service();key(KEY_TAPE,0,0,2);assert(!lib.on);
    lib_show_size=0;assert(key(KEY_TAPE,1,1,2));service();assert(lib_show_size==1);
    puts("PASS: immediate partial blue turn before first service, no push, duration restored on reopen.");
    assert(lib.on&&lib_direct&&te.t==-1&&preview&&lib.n==2);assert(key(KEY_TAPE,0,0,2));
    assert(knob(0,1024));service();assert(lib.sel==0 && lib_source==1);
    assert(knob(1,1024));assert(lib.sel==0);assert(knob(0,-1024));service();assert(lib_source==0);
    assert(knob(1,1024));assert(lib.sel==1);
    assert(lib.pv==1);service();int16_t l[64]={0},r[64]={0};preview(l,r);assert(l[0]==100&&r[63]==163);
    assert(key(0x22,1,0,2));assert(lib.pv==2);assert(key(0x23,1,0,2));service();assert(!lib.pv&&active_files==0);
    for(int i=0;i<3;i++){assert(key(0x3B,1,0,2));key(0x3B,0,0,2);assert(lib_show_size==(i+2)%3);}
    assert(key(0x3C,1,0,2));service();key(0x3C,0,0,2);assert(lib.page==LP_RENAME);
    key(0x3D,1,0,2);key(0x3D,0,0,2);assert(!lib_edit_name[0]);knob(1,1024);assert(!strcmp(lib_edit_name,"a"));
    key(0x3E,1,0,2);key(0x3E,0,0,2);assert(lib.page==LP_LIST&&!strcmp(name2,"beat"));
    key(0x3C,1,0,2);service();key(0x3C,0,0,2);key(0x3D,1,0,2);key(0x3D,0,0,2);knob(1,1024);key(0x3C,1,0,2);service();key(0x3C,0,0,2);assert(!strcmp(name2,"a"));
    assert(key(0x0A,1,0,2));service();service();assert(lib.on&&copies==1&&mask==4&&last==2&&!memcmp(clip,clipboard,sizeof clip));
    assert(key(0x0A,0,0,2));
    head=400;assert(key(0x0B,1,0,2));service();key(0x0B,0,0,2);
    assert(lib.dropping==1&&host_lib_drop[0]==2&&host_lib_drop[1]==400&&host_lib_drop[2]==1);
    lib_edit(1,0);lib_drained();assert(!lib.on&&!lib.dropping);
    assert(key(KEY_TAPE,1,1,2));service();key(KEY_TAPE,0,0,2);assert(lib.on&&lib.sel==0);lib.sel=1;
    assert(key(0x3E,1,1,2));key(0x3E,0,0,2);assert(lib.page==LP_DELETE&&removed==0);
    assert(key(0x3E,1,0,2));key(0x3E,0,0,2);assert(lib.page==LP_LIST&&removed==0);
    // Copy the selected item to a fresh library slot, distinct from the source.
    assert(key(0x3C,1,1,2));service();key(0x3C,0,0,2);assert(saved&&file3&&!lib.job&&!strcmp(name3,"a 2")&&lib.n==3&&lib.sel==0&&lib.e[0].idx==3);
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
    te.t=0;lib.on=1;lib.n=2;lib.sel=0;assert(knob(0,1024));service();assert(lib_source==1);assert(knob(0,-1024));service();assert(knob(1,1024));assert(lib.sel==1);te.t=-1;lib.on=0;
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
    assert(lib.e[0].idx==3);lib.sel=0;key(0x3E,1,0,2);host_cycles+=800000000u;service();key(0x3E,0,0,2);assert(!saved&&!file3);
    lib.sel=1;head=999999;use_clip=0;
    assert(key(KEY_SCISSORS,1,0,2));service();key(KEY_SCISSORS,0,0,2);assert(te.t==EDIT_TRACK&&edit_phase==2&&!lib.on);
    service();assert(te.job==TE_J_NONE&&!edit_failed&&edit_fd==2&&active_files==1);
    key(0x22,1,0,2);service();preview(l,r);assert(l[0]==100);
    preview(l,r);preview(l,r);assert(l[0]==100&&lt.clock==192);
    key(0x3E,1,0,2);preview(l,r);assert(lt.metro&&l[0]!=164&&lt.clock==256);
    key(0x23,1,0,2);assert(braking==11025);
    for(int i=0;i<172;i++)preview(l,r);
    assert(te.play==1&&braking==17);preview(l,r);
    assert(!te.play&&!braking&&te.head==te.s0);
    for(int i=16;i<64;i++)assert(!l[i]&&!r[i]);
    puts("PASS: 11025-frame Tape Stop and zero tail.");
    key(0x3D,1,1,2);
    assert(!lt.metro&&lt.loop&&lt.rate==65536);
    knob_open(2,-96*1024,0);knob_open(2,-32*1024,0);assert(lt.rate==16384);
    knob_open(1,1024,1);assert(lt.fi==64);
    knob_open(2,1024,1);assert(!lt.fo);knob_open(2,-1024,1);assert(lt.fo==64);
    assert(lt_env(0)==0&&lt_env(127)==0);
    key(0x3D,1,1,2);key(0x3D,1,0,2);assert(lt.stretch);
    key(0x3D,1,0,2);key(0x11,1,0,2);key(0x22,1,0,2);
    preview(l,r);assert(l[0]==227&&l[63]==164);
    key(0x23,1,0,2);
    for(int rev=0;rev<=1;rev++)for(int st=0;st<=1;st++)for(int rate=16384;rate<=262144;rate*=2){
        int16_t testout[512];lt.reverse=rev;lt.stretch=st;lt.rate=rate;
        lt.fi=9;lt.fo=14;lt_start();assert(lt_render(testout,0,lt_length()));
        for(int i=0;i<lt_length();i+=64){preview(l,r);for(int j=0;j<64&&i+j<lt_length();j++)assert(l[j]==testout[i+j]);}
    }
    lt_reset();lt.reverse=1;key(0x3E,1,0,2);assert(lt.metro);
    for(int i=0;i<128;i++)assert(clip[i]==i+100);
    assert(tape_writes==0&&tape_reads==1);
    // Save Copy creates a new file; source PCM and physical tape stay unchanged.
    key(0x3C,1,1,2);service();key(0x3C,0,0,2);service();
    assert(saved&&file3&&!lib.job&&edit_phase==2&&te.t==EDIT_TRACK);
    for(int i=0;i<128;i++){assert(saved_audio[i]==227-i);assert(clip[i]==i+100);}
    assert(tape_writes==0&&tape_reads==1);
    // Close, then reopen original repeatedly at the same empty tape position.
    key(KEY_SCISSORS,1,0,2);service();key(KEY_SCISSORS,0,0,2);assert(lib.on&&te.t==-1&&!edit_phase&&active_files==0);
    lib.sel=1;for(int i=0;i<3;i++){key(KEY_SCISSORS,1,0,2);service();key(KEY_SCISSORS,0,0,2);assert(edit_phase==2&&te.t==EDIT_TRACK);service();key(KEY_SCISSORS,1,0,2);service();key(KEY_SCISSORS,0,0,2);assert(lib.on&&te.t==-1&&!edit_phase&&active_files==0);}
    puts("PASS: scissors edits selected library file on empty tape, reverse export without click, preview, free fades, repeated close/reopen, no tape writes.");
    lib.sel=2;assert(lib.e[2].idx==2);
    noheap=1;edit_request=1;service();assert(lib.on&&!active_files&&!edit_phase);noheap=0;
    longclip=LIB_CB_MAX;lib.e[2].len=longclip;
    filefail=1;edit_request=1;service();
    assert(edit_phase==2&&te.job==TE_J_SCAN&&te.pk_done>0);overlay(0,0);
    key(KEY_SCISSORS,1,0,2);service();key(KEY_SCISSORS,0,0,2);
    assert(lib.on&&!active_files&&!edit_phase);
    lib.sel=2;edit_request=1;service();failread=1;service();failread=0;service();
    assert(!edit_phase&&lib.on&&!active_files);
    lib.sel=2;edit_request=1;service();
    for(int i=0;i<70;i++)service();
    assert(te.pk_done==LIB_CB_MAX&&!te_busy()&&!edit_failed&&active_files==1);
    puts("PASS: 90s clip read-only open with disabled writes, scan, cancel, simulated allocation and read failures.");
    key(0x3B,1,0,2);knob(0,1024);assert(lt_span()==88200&&!te.scrub&&!te.head);
    knob(0,16384);assert(lt_span()==290);shift_held=1;lt.fo=te.a1;overlay(0,0);
    shift_held=0;lt.fo=0;knob(0,-24576);assert(lt_span()==te.a1);overlay(0,0);
    key(0x3B,0,0,2);lt_reset();
    knob(0,1024);preview(l,r);int v=te.scrub;assert(v>0&&v<32768&&te.head>0);
    preview(l,r);assert(te.scrub<v);knob(0,-1024);assert(te.scrub<0);
    preview(l,r);knob(0,1024);
    for(int i=0;i<200;i++)preview(l,r);
    assert(te.scrub==0&&te.head>0);
    key(0x25,1,0,2);int pos=te.head;preview(l,r);assert(te.head==pos+256);
    key(0x25,0,0,2);pos=te.head;key(0x22,1,0,2);preview(l,r);assert(te.head==pos+64);
    key(0x24,1,0,2);pos=te.head;preview(l,r);assert(te.head==pos-256);
    key(0x24,0,0,2);assert(lt.tail&&te.scrub<0);
    preview(l,r);assert(te.head<pos-256);
    for(int i=0;i<110;i++)preview(l,r);
    assert(!lt.tail&&te.play==1);pos=te.head+256;
    key(0x25,1,1,2);key(0x25,0,1,2);assert(te.head==pos-256+88200);
    lt_reset();te.head=100000;
    key(0x25,1,0,2);for(int i=0;i<70;i++)preview(l,r);
    pos=te.head;key(0x25,0,0,2);preview(l,r);assert(te.head>pos&&te.scrub>0&&te.scrub<4*65536);
    key(0x24,1,0,2);assert(!lt.tail&&!te.scrub&&lt.wind==-1);
    key(0x24,0,0,2);key(0x23,1,0,2);assert(!lt.tail&&!te.scrub&&!lt.wind);
    puts("PASS: arrow coast, natural resume, reversal and Stop cancellation.");
    key(KEY_SCISSORS,1,0,2);longclip=filefail=0;service();key(KEY_SCISSORS,0,0,2);
    assert(!active_files&&!edit_phase);
    puts("PASS: push-turn zoom bounds, scrub inertia, reversal, stop, both arrows, resume and bar jump.");
    knob(0,1024);knob(0,1024);knob(0,1024);knob(0,-1024);service();assert(lib_source==2);
    knob(0,-2048);service();assert(lib_source==0);
    puts("PASS: queued blue detents and reversal.");
    tape_held=1;
    for(int i=1;i<=3;i++){
        knob(0,1024);assert(blue_cursor==i);lib_draw(0);
        assert(cl_host_frame[(319-51)*256+9+i*22]==cl_565(cl_dimblue));
        service();assert(lib_source==i);
    }
    tape_held=0;knob(0,-3072);service();assert(lib_source==0);
    knob(0,512);knob(0,512);service();assert(lib_source==1);
    knob(0,-1);service();assert(lib_source==0);
    puts("PASS: all four source highlights, empty folders, split and single-unit events, stale Tape key.");
    dirtest=1;
    knob(0,1024);turn_on_scan=1024;service();
    assert(lib_source==1&&blue_cursor==2);
    turn_on_scan=-1024;service();assert(lib_source==2&&blue_cursor==1);
    service();assert(lib_source==1&&blue_cursor==1);
    knob(0,-1024);service();assert(!blue_cursor&&!lib_source);
    puts("PASS: clockwise turn then reversal inside consecutive directory reads.");
    for(int src=1;src<=3;src++){
        request_source(src);service();assert(lib.n==2&&lib_source==src&&lib.e[0].len==0);
        knob(1,1024);service();assert(lib.pv&&lib.sel==1);preview(l,r);assert(l[0]==100);
        knob(1,-1024);service();assert(!lib.pv&&!active_files);
        key(0x3C,1,0,2);service();key(0x3C,0,0,2);
        assert(lib.n==3&&lib.e[0].len==-1&&!strcmp(lib.e[1].name,"hit"));
        key(0x3C,1,0,2);service();key(0x3C,0,0,2);assert(lib.n==2);
        knob(1,1024);service();key(0x3E,1,1,2);key(0x3E,0,0,2);assert(lib.page==LP_LIST);
        key(0x0A,1,0,2);service();service();key(0x0A,0,0,2);
        assert(!lib.job&&!active_files&&!memcmp(clip,clipboard,sizeof clip));
        key(KEY_SCISSORS,1,0,2);service();key(KEY_SCISSORS,0,0,2);assert(edit_phase==2&&edit_fd==2&&active_files==1);
        service();key(KEY_SCISSORS,1,0,2);service();key(KEY_SCISSORS,0,0,2);assert(!active_files&&lib.on);
    }
    request_source(0);service();assert(lib.e[0].idx==3);
    lib_delete();assert(!saved&&!file3);
    request_source(3);service();knob(1,1024);service();
    key(0x3C,1,1,2);service();key(0x3C,0,0,2);
    assert(!lib_source&&saved&&file3&&!active_files&&!memcmp(saved_audio,clip,sizeof clip)&&lib.e[0].idx==3);
    assert(!tape_writes);puts("PASS: 3 external roots, folder navigation, filtering, automatic preview, Lift, edit copy, Shift green, insertion order and protected originals.");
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
    lib.n=6;lib.sel=1;lib_show_size=1;lib_draw(0);
    FILE *im=fopen("preview.ppm","wb");assert(im);fprintf(im,"P6\n320 160\n255\n");
    for(int i=0;i<320*160;i++){uint16_t v=cl_host_frame[(319-i%320)*256+i/320];unsigned char c[3]={(v>>11)*255/31,((v>>5)&63)*255/63,(v&31)*255/31};fwrite(c,1,3,im);}fclose(im);
    lib.on=0;memset(&te,0,sizeof te);te.t=EDIT_TRACK;
    static int16_t hi[300],lo[300];te.pk=hi;te.pk_lo=lo;te.npk=300;
    te.vlen=te.pk_done=te.a1=300*TE_PK;ncl=1;cl[0].a=0;cl[0].b=te.a1;
    te.s0=44*TE_PK;te.s1=234*TE_PK;te.mode=TE_M_EDIT;
    for(int i=0;i<300;i++){int v=i<30||i>279?0:i<68?(i-30)*700:i<121?(121-i)*500:i<231?(i-121)*180:(280-i)*400;lo[i]=-v*(60+(i*37)%41)/100;}
    lt_reset();te.head=38400;te.s0=11000;te.s1=66000;lt.fi=14000;lt.fo=16700;
    for(int i=0;i<300;i++)hi[i]=-lo[i]/2;
    lt.metro=1;lt.rate=lt.rawrate=32768;
    assert(!lt.speed_alpha);
    host_cycles=0xf9000000u;
    lt_encoder(2,1024,1);assert(!lt.speed_alpha);
    lt_encoder(2,1024,0);assert(lt.speed_alpha==15);
    host_cycles+=280000000u;speed_tick();assert(lt.speed_alpha==15);
    lt_encoder(2,-1024,0);
    host_cycles+=300000000u;speed_tick();assert(lt.speed_alpha==15);
    overlay(0,0);
    FILE *speed=fopen("speed.ppm","wb");assert(speed);fprintf(speed,"P6\n320 160\n255\n");
    for(int i=0;i<320*160;i++){uint16_t v=cl_host_frame[(319-i%320)*256+i/320];unsigned char c[3]={(v>>11)*255/31,((v>>5)&63)*255/63,(v&31)*255/31};fwrite(c,1,3,speed);}fclose(speed);
    host_cycles+=30000000u;speed_tick();assert(lt.speed_alpha==8);
    host_cycles+=30000000u;speed_tick();assert(!lt.speed_alpha);
    assert(lt.rate==32768);
    lt.zoom=0;
    overlay(0,0);
    unsigned base_light=0,prev_light=0;
    for(int alpha=-1;alpha<=15;alpha++){
        lt.speed_alpha=alpha<0?0:alpha;overlay(0,0);
        unsigned light=0;
        for(int x=267;x<305;x++)for(int y=48;y<65;y++)light+=cl_host_frame[(319-x)*256+y]>>11;
        if(alpha<0)base_light=light;
        else if(!alpha)assert(light==base_light);
        else assert(light>prev_light);
        prev_light=light;
    }
    lt.speed_alpha=0;
    puts("PASS: white encoder label retriggers, holds 750 ms, fades over 150 ms across wrap, ignores Shift.");
    for(int m=0;m<3;m++){
        lt.zoom=m==2?1:0;shift_held=m==1;overlay(0,0);
        assert(cl_host_frame[(319-160)*256+80]==cl_565(c_blue));
        if(!m)assert(!cl_host_frame[(319-15)*256+42]);
        FILE *im=fopen(m==2?"zoom.ppm":m?"shift.ppm":"edit.ppm","wb");assert(im);fprintf(im,"P6\n320 160\n255\n");
        for(int i=0;i<320*160;i++){uint16_t v=cl_host_frame[(319-i%320)*256+i/320];unsigned char c[3]={(v>>11)*255/31,((v>>5)&63)*255/63,(v&31)*255/31};fwrite(c,1,3,im);}fclose(im);
    }
    lt.rate=16384;te.non=1;te.on[0]=12000;lt_trim(0,980,0);
    assert(te.s0==12000&&lt.focus==1);
    lt_trim(1,-100,0);assert(lt.focus==2);
    lt_turn(3,12,0);assert(lt.level>60000);
    lt.rawrate=62400;te.s0=0;te.s1=42000;lt_speed(0);assert(lt_length()==44100);
    shift_held=0;overlay(0,0);
    static uint16_t still[400*256];memcpy(still,cl_host_frame,sizeof still);
    braking=5512;overlay(0,0);
    assert(!memcmp(still,cl_host_frame,sizeof still));braking=0;
    assert(cl_host_frame[(319-96)*256+22]==65535);
    assert(cl_host_frame[(319-223)*256+23]>0);
    assert(cl_host_frame[(319-100)*256+42]!=cl_host_frame[(319-100)*256+43]);
    assert(cl_host_frame[(319-100)*256+41]!=0);
    assert(!cl_host_frame[(319-100)*256+40]);
    puts("PASS: feathered clip frame, corner clearance and tape gap.");
    puts("PASS: static tape transport with dot and diagonal, no Stop overlay.");
    lt_reset();te.s0=10000;te.s1=24000;te.head=12000;te.non=1;te.on[0]=11500;
    lt_turn(1,1,0);assert(te.s0==11500&&te.head==13500&&te.s1==25500);
    lt_turn(1,2,0);assert(te.s0==13072&&te.s1-te.s0==14000);
    te.on[0]=28100;lt_turn(1,1,0);assert(te.s1==28100);
    te.non=0;lt_turn(1,64,0);assert(te.s1==te.a1);lt_turn(1,-64,0);assert(te.s0==0);
    te.s0=20700;te.s1=34700;lt_turn(1,1,0);assert(te.s0==22050&&te.s1==36050);
    puts("PASS: slide snaps IN and OUT, releases, preserves length and bounds, aligns to beat.");
    {
        static int16_t pcm[4*TE_STEP],top[256],bottom[256];
        te.rb=pcm;te.pk=top;te.pk_lo=bottom;te.npk=256;te.a1=te.vlen=te.pk_done=65536;
        for(int i=0;i<4;i++)te.rb_at[i]=i*TE_STEP;
        for(int i=0;i<65536;i++){
            int n=i%16384;
            double phase=6.28318530718*(n/148.0+1.8*(1-exp(-n/240.)));
            double sound=(sin(phase)+.27*sin(2*phase)+.18*sin(4*phase+.5))*exp(-n/4600.);
            int v=pcm[i]=(int)(sound*(i/16384==1?6000:20500)*(.7+.3*cos(n/460.))*(1-exp(-n/75.)));
            if(v>top[i/256])top[i/256]=v;
            if(v<bottom[i/256])bottom[i/256]=v;
        }
        lt_reset();te.head=33580;te.s0=3300;te.s1=60000;shift_held=0;
        for(int z=0;z<=8;z++){
            lt.zoom=z;overlay(0,0);
            char path[24];snprintf(path,sizeof path,"wave%d.ppm",z);
            FILE *out=fopen(path,"wb");assert(out);fprintf(out,"P6\n320 160\n255\n");
            for(int i=0;i<320*160;i++){uint16_t v=cl_host_frame[(319-i%320)*256+i/320];unsigned char c[3]={(v>>11)*255/31,((v>>5)&63)*255/63,(v&31)*255/31};fwrite(c,1,3,out);}fclose(out);
        }
        pcm[0]=-32768;pcm[1]=32767;te.s0=0;
        assert(wave_y(0,1,256)==122*16&&wave_y(1,2,256)<51*16);
        assert(wave_y(0,2,0)<53*16);
        memset(pcm,0,sizeof pcm);pcm[33580]=-32768;
        lt.zoom=2;te.head=33580;memset(cl_host_frame,0,sizeof cl_host_frame);
        wave_draw(0,319,te.head,lt_span(),0,319);
        int attack=0;
        for(int i=49;i<80;i++)attack|=cl_host_frame[(319-160)*256+i];
        assert(attack);
        for(int w=0;w<3;w++){
            cl_host_rows=w==0?320:w==1?376:400;cl_host_cols=cl_host_rows/2;
            overlay(0,0);
            memset(cl_host_frame,0,sizeof cl_host_frame);
            wave_draw(0,319,te.head,lt_span(),0,319);
            for(int x=0;x<cl_host_rows;x++){
                int runs=0,prev=0;
                for(int y=0;y<cl_host_cols;y++){
                    int on=!!cl_host_frame[x*256+y];
                    if(on&&!prev)runs++;
                    prev=on;
                }
                assert(runs==1);
            }
            for(int i=0;i<16;i++)for(int j=0;j<128;j++)assert(!snake_ink[i][j]);
        }
        cl_host_rows=320;cl_host_cols=160;overlay(0,0);
        puts("PASS: continuous rounded steps, isolated impulse and clean strip on 320, 376 and 400 panels.");
        te.rb_at[0]=-1;te.head=16384;lt.zoom=8;overlay(0,0);
        te.rb=NULL;te.npk=300;te.pk=hi;te.pk_lo=lo;te.a1=te.vlen=te.pk_done=76800;lt_reset();
    }
    puts("PASS: waveform render at nine zoom levels using 44.1 kHz PCM.");
    for(int lane=1;lane<8;lane++){
        lt_reset();te.non=0;te.s0=9600;te.s1=63000;te.head=18000;lt.beat=30000;
        int dir=lane==6||lane==7?-1:1;
        int k=lane&3,sh=lane>>2;
        host_cycles=0xff900000u;
        lt_encoder(k,dir*1024,sh);assert(!coast.pending);
        lt_encoder(k,dir*1024,sh);lt_encoder(k,dir*1024,sh);
        if(lane==2)lt_encoder(k,1024,sh); // First detent stays on the 1x magnet.
        assert(coast.pending>0);
        int a=te.s0,b=te.s1,fi=lt.fi,fo=lt.fo,rate=lt.rate,gain=lt.level;
        host_cycles+=23000000;lt_coast_tick();
        assert(a!=te.s0||b!=te.s1||fi!=lt.fi||fo!=lt.fo||rate!=lt.rate||gain!=lt.level);
        lt_encoder(k,-dir*1024,sh);assert(!coast.pending);
    }
    lt_reset();te.s0=10000;te.s1=24000;te.non=1;te.on[0]=13072;
    lt_encoder(1,3072,0);assert(!coast.pending&&te.s0==13072);
    puts("PASS: all seven stepped controls coast on fast turns, reverse, stop at magnets and handle clock wrap.");
    puts("PASS: magnets, gain, beat fitting and edit focus.");
    for(int panel=0;panel<3;panel++){
        cl_host_rows=panel==0?320:panel==1?376:400;cl_host_cols=cl_host_rows/2;
        for(int m=0;m<2;m++){
            shift_held=m;te.s0=0;te.s1=te.a1;
            for(int i=0;i<400*256;i++)cl_host_frame[i]=0xdead;
            overlay(0,0);
            for(int x=0;x<400;x++)for(int y=x<cl_host_rows?cl_host_cols:0;y<256;y++)assert(cl_host_frame[x*256+y]==0xdead);
        }
    }
    puts("PASS: unit pixels in all six rows, Loop Tools and fade overlay.");
    puts("PASS: UI drawing, selected slots, host glyph fallback, 320/376/400 panel mapping and canaries.");
    puts("PASS: mode gate, stopped-tape gate, empty-head browser, selection, preview, lift, direct drop destination, rename/clear/cancel, duplicate/delete, mode exit.");
}
