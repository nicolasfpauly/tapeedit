/* TAPEEDIT, the tape clip editor as a feature file (op1r 81, pcppcp's tape/te.c and te_fw.c; kennel's platform side):
 * hold TAPE and press the scissors on the tape screen. The clip under the selected track's head opens full screen, the
 * tape stops. Keys and screen: te.c's header. Everything is done through kennel's services: the tape file by
 * op1_tape_read / op1_tape_restore, the clip rows by op1_tape_clips_get / _set, every edit reported around its work
 * (op1_tape_tool_edit, so tape undo: TAPE + left keeps it), working memory from heap 0 only while open
 * (op1_heap_alloc / free), the clip's sound through the second output hook (op1_out_post_set2).
 * Copyright (C) 2026 pcppcp (op1r-src); platform side Copyright (C) 2026 Hundekraft. GPL-3.0-or-later with the OP-1
 * firmware permission (see LICENSE and NOTICE). */
#pragma GCC optimize("Os", "no-tree-loop-distribute-patterns")
#include "../../op1_synth.h"
#include "../../op1_feature.h"
#include "../../op1_feature_tape.h"
#define SF_SHARED
#include "../../screens/stroke_font.h"
#ifndef OP1_HOST
#include "../../seq/seq_text.h"
#endif
#include "te.h"
#include "te.c"

#ifndef OP1_HOST
#define KEY_DISPATCH ((void (*)(int, int))0x019B6C74)    /* KeyHandler::dispatch_key: the stock key, no filters */
#define CYCLES() op1_cycles()
#else
#define KEY_DISPATCH(c, p) ((void)(c), (void)(p))
#define CYCLES() host_cycles
static uint32_t host_cycles;
#endif
#define KEY_TAPE 0x04
#define KEY_SHIFT 0x26
#define KEY_SCISSORS 0x0C

/* Loop Tools is a read-only view; only Save Copy creates a file. */
#define EDIT_TRACK 4
static int edit_fd=-1,edit_failed;
static volatile int edit_phase;
static int32_t edit_len;
static te_span edit_rows[64]; static int edit_n;
static volatile uint8_t edit_request, edit_return;
static op1_tape_clip stage[512]; static int nstage, staging, rows_dirty;
int te_io_read(int t, int32_t pos, int16_t *d, int n) {
    if(t!=EDIT_TRACK)return t>=0&&t<4&&op1_tape_read(t,pos,n,d)==n;
    if(edit_fd<0||pos<0||n<0){edit_failed=1;return 0;}
    int m=pos<edit_len?edit_len-pos:0;if(m>n)m=n;
    if(m&&(op1_file_seek(edit_fd,pos*2,0)!=pos*2||op1_file_read(edit_fd,d,m*2)!=m*2)){edit_failed=1;for(int i=0;i<n;i++)d[i]=0;return 0;}
    for(int i=m;i<n;i++)d[i]=0;
    return 1;
}
int te_io_write(int t, int32_t pos, const int16_t *d, int n) {
    if(t!=EDIT_TRACK)return t>=0&&t<4&&op1_tape_restore(t,pos,n,d)==n;
    edit_failed=1;return 0;
}
int te_clips(int t, te_span *out, int max)
{
    if(t==EDIT_TRACK&&!staging){int n=edit_n<max?edit_n:max;for(int i=0;i<n;i++)out[i]=edit_rows[i];return n;}
    if (!staging) nstage = op1_tape_clips_get(t, stage, 512);
    int n = nstage < max ? nstage : max;
    for (int i = 0; i < n; i++) { out[i].a = stage[i].start; out[i].b = stage[i].stop; }
    return n < 0 ? 0 : n;
}
static void stage_sort(void)
{
    for (int i = 1; i < nstage; i++) for (int k = i; k > 0 && stage[k].start < stage[k - 1].start; k--) { op1_tape_clip x = stage[k]; stage[k] = stage[k - 1]; stage[k - 1] = x; }
}
int te_clip_add(int t, int32_t a, int32_t b)
{
    (void)t;
    if (!staging || b-a < (t==EDIT_TRACK?1:0xDC8) || nstage >= (t==EDIT_TRACK?64:512)) return 1;           /* (R246's shortest clip) */
    stage[nstage].start = a; stage[nstage].stop = b; nstage++; rows_dirty = 1; stage_sort();
    return 0;
}
int te_clip_del(int t, int32_t a, int32_t b)
{
    (void)t;
    for (int i = 0; staging && i < nstage; i++) if (stage[i].start == a && stage[i].stop == b) { stage[i] = stage[--nstage]; rows_dirty = 1; stage_sort(); return 0; }
    return 1;
}
void te_edit(int before, int t, int32_t a, int32_t b)
{
    if(t==EDIT_TRACK){
        if(before){nstage=edit_n;for(int i=0;i<edit_n;i++){stage[i].start=edit_rows[i].a;stage[i].stop=edit_rows[i].b;}staging=1;rows_dirty=0;}
        else{if(rows_dirty){edit_n=nstage;for(int i=0;i<edit_n;i++){edit_rows[i].a=stage[i].start;edit_rows[i].b=stage[i].stop;}}staging=0;rows_dirty=0;}
        return;
    }
    if (before) {
        op1_tape_tool_edit(t, a, b, 1);
        nstage = op1_tape_clips_get(t, stage, 512); if (nstage < 0) nstage = 0;
        staging = 1; rows_dirty = 0;
    } else {
        if (rows_dirty && op1_tape_clips_set(t, stage, nstage) < 0) op1_toast("clips not saved");
        if (rows_dirty) op1_tape_notes_stale(1 << t);
        staging = 0; rows_dirty = 0;
        op1_tape_tool_edit(t, a, b, 0);
    }
}
void *te_alloc(unsigned n) { return op1_heap_alloc(n); }
void te_free(void *p) { op1_heap_free(p); }

static void out_post(int16_t *l, int16_t *r);
static volatile uint8_t shift_held;
#include "loop.c"
#include "inbox.h"
#include "lib.c"

static void edit_cleanup(void)
{
    lt_release();
    if(te.t==EDIT_TRACK)te_close();
    if(edit_fd>=0){op1_file_close(edit_fd);edit_fd=-1;}
    edit_phase=0;edit_failed=0;edit_request=0;edit_return=0;staging=0;
}
static void edit_back(void)
{
    edit_cleanup();lib_direct=1;lib.on=1;lib.page=LP_LIST;reset_source();lib_show_size=1;lib.pv=0;lib_refresh();op1_screen_redraw();
}
static void edit_start(void)
{
    if(edit_phase||lib.job||lib.dropping||!lib.on||lib.sel>=lib.n||op1_tape_transport()!=OP1_TAPE_STOPPED){op1_toast("stop tape first");return;}
    edit_len=lib.e[lib.sel].len;
    if(edit_len<2||edit_len>LIB_CB_MAX){op1_toast("invalid length");return;}
    lib_cat(opened_name,lib.e[lib.sel].name);
    lib_pv_stop();lib_pv_service();
    edit_fd=read_entry(lib.e[lib.sel].idx);
    if(edit_fd<0){op1_toast("file unavailable");return;}
    if(op1_file_seek(edit_fd,0,2)!=edit_len*2){
        op1_file_close(edit_fd);edit_fd=-1;op1_toast("clip size changed");return;
    }
    if(te.t>=0)te_close();
    edit_failed=0;edit_n=1;edit_rows[0]=(te_span){0,edit_len};
    int e=te_open(EDIT_TRACK,0);
    if(e){edit_cleanup();lib_direct=1;op1_toast(e==1?"empty clip":"no memory");return;}
    lt_reset();lib_direct_close();edit_phase=2;op1_screen_redraw();
}
static void edit_service(void)
{
    if(edit_request){edit_request=0;edit_start();}
    if(edit_return){edit_back();return;}
    if(edit_phase&&edit_failed&&!lib.job&&!lib_save_pending){
        edit_back();op1_toast("clip read failed");
    }
}
/* ---- key side (KeyHandler) ---- */
static volatile uint8_t req;                            /* main loop: 1 editor open, 2 close, 3 direct library */
static volatile uint8_t pend;                           /* main loop: a tool: 1 trim, 2 cut, 0x10 + job */
static uint8_t tape_held, hooked, taken[0x40];
static volatile uint8_t save_hold_armed;
static volatile uint32_t stale_at;                      /* tape + left / right (undo) was pressed: look again */
static int32_t acc[4];
static int32_t col(void) { int32_t c = te.vlen / 300; return c < 1 ? 1 : c; }
static void follow(int32_t s)                           /* keep s in view */
{
    if (s < te.v0) te.v0 = s; else if (s >= te.v0 + te.vlen) te.v0 = s - te.vlen + 1;
    if (te.v0 < te.a0) te.v0 = te.a0;
    if (te.v0 + te.vlen > te.a1) te.v0 = te.a1 - te.vlen;
}
static void fit_markers(void)
{
    int width=te.s1-te.s0, full=te.a1-te.a0;
    if(width<1||full<1)return;
    int minimum=full<300?full:300;
    if(te.manual_max && width>minimum){
        follow(te.last?te.s1-1:te.s0);
        return;
    }
    te.vlen=width<minimum?minimum:width;
    int pos=te.s0-(te.vlen-width)/2;
    te.v0=pos<te.a0?te.a0:pos>te.a1-te.vlen?te.a1-te.vlen:pos;
}
static int is_ours(int c) { return (c >= 0x06 && c <= 0x0C) || (c >= 0x21 && c <= 0x25) || (c >= 0x3B && c <= 0x3E); }
static void key_open(int code, int sh)
{
    switch (code) {
    case 0x22: case 0x3E: te_play_key(); break;                  /* PLAY / red push */
    case 0x23: te_stop_key(); break;
    case 0x24: case 0x25: {                                      /* < / >: the head (Shift: the last marker) to a detected peak */
        const int dir = code == 0x25 ? 1 : -1;
        if (!sh) { const int32_t p = te_next_peak(te.head, dir); if (p >= 0) { te.head = p; te.play_from = p; follow(p); } }
        else {
            if (te.s1 <= te.s0) { te.s0 = te.a0; te.s1 = te.a1; }
            const int32_t cur = te.last ? te.s1 : te.s0, p = te_next_peak(cur, dir);
            if (p >= 0) { te_marker(te.last, p - cur); fit_markers(); }
        }
        break;
    }
    case 0x3B: /* Blue press cycles pages, markers and zoom remain untouched. */
        te.mode=(te.mode==TE_M_EDIT?TE_M_GAIN:te.mode==TE_M_GAIN?TE_M_FADE:te.mode==TE_M_FADE?TE_M_DUP:TE_M_EDIT);
        if(!te.dup_n)te.dup_n=1;op1_screen_redraw();break;
    case 0x06: case 0x07: case 0x08: case 0x09: {
        if(!sh)break;
        const int k=code-0x06;
        if(te.mode==TE_M_EDIT){if(k==0)pend=1;else if(k==1)pend=2;else if(k==2)pend=0x10+TE_J_ZERO;else pend=0x10+TE_J_REV;}
        else if(te.mode==TE_M_GAIN){if(k==0)pend=0x10+TE_J_GAIN;else if(k==1)pend=0x10+TE_J_NORM;else if(k==2)te.inv^=1;else pend=0x10+TE_J_DC;}
        else if(te.mode==TE_M_FADE){if(k==0)pend=0x10+TE_J_FADE;else if(k==1)te.fd_shape=(te.fd_shape+1)%3;else if(k==2)te.fd_curve=(te.fd_curve+1)%3;else te.fd_pct=100;}
        else if(te.mode==TE_M_DUP){if(k==0)pend=0x10+TE_J_DUP;else if(k==1)te.dup_n=1;else if(k==3&&!(te.t==EDIT_TRACK&&edit_failed))lib_open_req(LC_SAVE);}
        break;
    }
    case 0x21: if(te.t!=EDIT_TRACK)lib_open_req(LC_PRESET);break;
    case 0x0A: if(te.t!=EDIT_TRACK)lib_open_req(LC_LIFT);else op1_toast("save copy first");break;
    case 0x0B: if(te.t!=EDIT_TRACK){if(!sh)lib_open_req(LC_DROP);else{te.mode=TE_M_DUP;if(!te.dup_n)te.dup_n=1;}}break;
    default: break;                                              /* scissors, the other pushes: swallowed */
    }
}
static int knob_open(int knob, int delta, int sh)
{
    if(te.t==EDIT_TRACK){
        if(lib.job||lib.cmd||lib_save_pending||edit_return)return 1;
        if(!sh&&knob==0){lt_coast_cancel();lt_blue(delta);return 1;}
        lt_encoder(knob,delta,sh);return 1;
    }
    if (knob == 3 && te.t!=EDIT_TRACK && !sh && te.mode != TE_M_GAIN && te.mode != TE_M_DUP) { te_scrub_turn(delta); return 1; }   /* scrub: the raw turn */
    if ((acc[knob] > 0 && delta < 0) || (acc[knob] < 0 && delta > 0)) acc[knob] = 0;
    acc[knob] += delta;
    const int st = acc[knob] / 1024;                             /* a step per hardware click */
    acc[knob] -= st * 1024;
    if (!st) return 1;

    const int32_t fine = col() / 8 > 0 ? col() / 8 : 1;
    switch (knob) {
    case 0:
        if (te.mode == TE_M_FADE && sh) { int p = te.fd_pct + st * 5; te.fd_pct = (uint8_t)(p < 5 ? 5 : p > 100 ? 100 : p); break; }
        te_marker(0, st * (sh ? fine : col())); fit_markers(); break;
    case 1: te_marker(1, st * (sh ? fine : col())); fit_markers(); break;
    case 2:
        if (sh && te.s1 > te.s0) {                               /* move the selection, length kept */
            int32_t d = st * col();
            if (te.s0 + d < te.a0) d = te.a0 - te.s0;
            if (te.s1 + d > te.a1) d = te.a1 - te.s1;
            te.s0 += d; te.s1 += d; fit_markers();
        } else te_zoom(st);
        break;
    case 3:
        if (te.mode == TE_M_GAIN) { int g = te.gain_db2 + st; te.gain_db2 = (int16_t)(g < -48 ? -48 : g > 48 ? 48 : g); }
        else if (te.mode == TE_M_DUP) { int c = te.dup_n + st; te.dup_n = (uint8_t)(c < 1 ? 1 : c > TE_DUP_FILL ? TE_DUP_FILL : c); }
        else { te.v0 += st * (te.vlen / 10 > 0 ? te.vlen / 10 : 1); follow(te.v0); if (te.v0 + te.vlen > te.a1) te.v0 = te.a1 - te.vlen; if (te.v0 < te.a0) te.v0 = te.a0; }
        break;
    }
    return 1;
}
static int input(const op1_input *in)
{
    const int open = te.t >= 0;
    const int direct = lib_direct && lib.on;
    if (in->type == OP1_IN_KNOB && ((lib_save_direct && lib.job))) return 1;
    if(in->type==OP1_IN_KNOB&&in->code==0&&opening_list)return lib_knob(0,in->delta);
    if(in->type==OP1_IN_KNOB&&lib.on&&in->code<4)
        return lib_knob(in->code,in->delta);
    if (in->type == OP1_IN_KNOB && tape_held) save_hold_armed = 0;
    if (in->type == OP1_IN_KNOB) return (open || direct) && in->code < 4 && !tape_held ? (lib.on ? lib_knob(in->code, in->delta) : knob_open(in->code, in->delta, shift_held || in->shift)) : 0;
    if (in->code >= 0x40) return 0;
    const int code = in->code, sh = in->shift || shift_held;
    if(edit_phase==2){
        if(in->pressed&&code!=KEY_SHIFT)lt_coast_cancel();
        if(code==KEY_TAPE||code==KEY_SCISSORS){
            if(in->pressed&&!lib.job&&!lib_save_pending)edit_return=1;
            return 1;
        }
        if(code==KEY_SHIFT){shift_held=in->pressed;if(!shift_held)lt.focus=0;return 0;}
        if(code==0x3B){
            lt.blue=in->pressed;lt.acc=0;
            if(lt.blue){te.scrub=0;lt.tail=lt.resume=0;}
            return 1;
        }
        if(code==0x24||code==0x25){
            if(!in->pressed||(!lib.job&&!lib_save_pending&&!te_busy()))lt_arrow(code==0x24?-1:1,in->pressed,sh);
            return 1;
        }
        if(is_ours(code)||(code>=0x2D&&code<=0x2F)||code==0x11){
            if(!in->pressed||lib.job||lib.cmd||lib_save_pending||edit_return)return 1;
            switch(code){
            case 0x22: if(!te_busy()&&!edit_failed)lt_start();break;
            case 0x23: lt_stop();break;
            case 0x2F: lt.loop^=1;break;
            case 0x2D: lt_trim(0,0,1);break;
            case 0x2E: lt_trim(1,0,1);break;
            case 0x11: lt.reverse^=1;te.last=lt.reverse?2:0;break;
            case 0x3E: if(!sh)lt.metro^=1;break;
            case 0x3D: if(sh)lt_reset();else lt.stretch^=1;break;
            case 0x3C: if(sh&&!te_busy()&&!edit_failed){lt_release();te_stop_key();lib_open_req(LC_SAVE);}break;
            }
            return 1;
        }
    }
    if(code==0x3E&&!in->pressed&&(lib_red_held||lib_red_completed||lib_red_popup)){lib_red_release();taken[code]=0;return 1;}
    if(code!=0x3E&&in->pressed&&lib_red_held)lib_red_stop();
    if (code != KEY_TAPE && in->pressed) save_hold_armed = 0;
    if (lib_save_direct && (lib.job || lib_save_pending) && in->pressed && code != KEY_TAPE) {
        taken[code] = 1; return 1;
    }
    if (code == KEY_TAPE) {
        if (in->pressed && lib_save_direct && lib.job) { taken[code]=1; return 1; }
        if (!in->pressed) {save_hold_armed = 0;tape_held=0;}
        if (in->pressed) save_hold_armed = !sh && !open && !direct && in->mode == 2 &&
            !lib.job && !lib_save_pending && op1_tape_transport() == OP1_TAPE_STOPPED && !op1_tape_stefan();
        if (in->pressed && in->mode == 2 && (sh || direct)) {
            taken[code] = 1;
            if (lib.job || lib.dropping || pend || te_busy()) { op1_toast("busy"); return 1; }
            if (direct) lib_open_req(LC_CLOSE);
            else if (open) {lib_prepare_list();lib_open_req(LC_LIST);}
            else if (op1_tape_transport() != OP1_TAPE_STOPPED || op1_tape_stefan()) op1_toast("stop tape first");
            else {lib_prepare_list();req = 3;}
            return 1;
        }
        if (!in->pressed && taken[code]) { taken[code] = 0; return 1; }
        tape_held = in->pressed; return 0;
    }
    if (code == KEY_SHIFT) { shift_held = in->pressed; return 0; }
    if (!open && !in->pressed && taken[code]) { taken[code] = 0; return 1; }
    if (lib.on) {
        if (in->pressed && code >= 0x02 && code <= 0x05) {
            if (lib.job || lib.dropping) { taken[code] = 1; return 1; }
            lib_open_req(LC_CLOSE); return 0;
        }
        if (!in->pressed && taken[code]) { taken[code] = 0; return 1; }
        /* Scissors enters the tape editor, without cutting the tape. */
        if(in->pressed && code==KEY_SCISSORS && !lib.job && !lib.dropping && lib.page==LP_LIST){
            if(blue_cursor==lib_source&&!lib.cmd&&!navigating&&lib.sel<lib.n&&lib.e[lib.sel].len>0){lib_pv_stop();edit_request=1;}taken[code]=1;return 1;
        }
        const int handled = lib_input(code, in->pressed, sh);
        if (handled && in->pressed) taken[code] = 1;
        return handled;
    }
    if (code == KEY_SCISSORS && tape_held) {                     /* TAPE + scissors: open / close */
        if (!in->pressed) { if (taken[code]) { taken[code] = 0; return 1; } return 0; }
        if (!open && op1_tape_transport() == OP1_TAPE_RECORDING) { op1_toast("recording"); taken[code] = 1; return 1; }
        if (!open && op1_tape_stefan()) { op1_toast("not in stefan"); taken[code] = 1; return 1; }
        req = open ? 2 : 1; taken[code] = 1;
        return 1;
    }
    if (!open) return 0;
    if (code >= 0x2D && code <= 0x2F) {                          /* S1 / S2 / S3 (also with TAPE held): the clip library */
        if (!in->pressed) { if (taken[code]) { taken[code] = 0; return 1; } return 0; }
        taken[code] = 1;
        if (te.job != TE_J_NONE && !lib.on) { op1_toast("working"); return 1; }
        return lib_s_key(code);
    }
    if (in->pressed && code >= 0x02 && code <= 0x05) { if(edit_phase&&lib.job)return 1;req = 2; return 0; }   /* a mode key: close, act as usual */
    if (tape_held && te.t!=EDIT_TRACK) {                                             /* TAPE + left / right is tape undo: not ours, look again after it */
        if (in->pressed && (code == 0x24 || code == 0x25)) stale_at = CYCLES() | 1;
        return 0;
    }
    if (lib.on) return lib_input(code, in->pressed, sh);
    if (!is_ours(code)) return 0;
    if (!in->pressed) return 1;
    if ((te.job != TE_J_NONE || lib.job || lib.dropping) && code != 0x22 && code != 0x23) return 1;   /* working: transport only */
    te.msg = 0;
    key_open(code, sh);
    return 1;
}

/* ---- main loop ---- */
static void service(void)
{
    if (req == 3) {
        req = 0;
        if (op1_tape_transport() != OP1_TAPE_STOPPED || op1_tape_stefan()) op1_toast("stop tape first");
        else {
            if (!hooked) hooked = op1_out_post_set2(out_post) == 0;
            if (!hooked) op1_toast("preview unavailable");
            else { lib_direct = 1; lib_open_req(LC_LIST); }
        }
    }
    lib_service();
    if(opening_list&&!lib.on&&!req)opening_list=0;
    edit_service();
    
    if(edit_phase==2){
        speed_tick();
        if(!lib.job&&!lib.cmd&&!lib_save_pending&&!edit_return&&!te_busy()&&!edit_failed)lt_coast_tick();
        else lt_coast_cancel();
        int bpm=op1_tape_bpm10();
        if(bpm>=300&&bpm<=3000)lt.beat=(26460000+bpm/2)/bpm;
    }
    if (req == 1) {
        req = 0;
        if (te.t < 0) {
            if (op1_tape_transport() != OP1_TAPE_STOPPED) { KEY_DISPATCH(0x23, 1); KEY_DISPATCH(0x23, 0); }   /* the tape stops (STOP) */
            const int t = op1_tape_track(), e = te_open(t, op1_tape_pos_get());
            if (e) op1_toast(e == 1 ? "no clip here" : "no memory");
            else if (!hooked) hooked = op1_out_post_set2(out_post) == 0;
        }
    }
    if (req == 2) { req = 0; lib.on = 0; lib.pv = 0; if(edit_phase)edit_cleanup();else if (te.t >= 0) te_close(); }
    if (te.t < 0 || lib.dropping) return;                      /* (a drop in R246's queue: the file is not ours yet) */
    if (op1_tape_transport() != OP1_TAPE_STOPPED) return;      /* the file is busy while the tape runs */
    if (stale_at && CYCLES() - stale_at > 600000000u) { stale_at = 0; te_rescan(); }
    if (pend && edit_phase==2 && edit_failed){pend=0;op1_toast("edit read/write failed");}
    if (pend && !te_busy()) {
        const int p = pend; pend = 0;te_stop_key();
        if (p == 1) te_trim(); else if (p == 2) te_cut(); else {if(te_tool(p-0x10)&&p==0x10+TE_J_FADE)te.mode=TE_M_EDIT;}
    }
    for (int k = 0; k < 4 && te_service(); k++) {}               /* a few steps per pass (64 KB) */
}
static void event(int id, int32_t arg)
{
    if (id == OP1_EV_KEY_HOLD && arg == KEY_TAPE && save_hold_armed && tape_held) {
        save_hold_armed = 0;
        lib_save_prompt_range(1);
    }
    if (id == OP1_EV_SERVICE) service();
    if (id == OP1_EV_TRANSPORT && op1_tape_transport() != OP1_TAPE_STOPPED) { save_hold_armed = 0; lib_save_abort_direct(); }
    if (id == OP1_EV_TRANSPORT && lib_direct && op1_tape_transport() != OP1_TAPE_STOPPED) { lib_pv_stop(); if (!lib.job) lib_direct_close(); }
    if (id == OP1_EV_TAPE_EDIT) lib_edit(OP1_TAPE_EDIT_OP(arg) == OP1_TAPE_DROP, OP1_TAPE_EDIT_BEFORE(arg));
    if (id == OP1_EV_TAPE_DRAINED) lib_drained();
    if ((id == OP1_EV_MODE && arg != 2) || id == OP1_EV_TAPE_SWITCH || id == OP1_EV_DISK) { edit_request=0;save_hold_armed = 0; lib_save_abort_direct(); opening_list=0;if (req == 3) req = 0; if (lib_direct) lib_direct_close(); }
    if(edit_phase&&((id==OP1_EV_MODE&&arg!=2)||id==OP1_EV_TAPE_SWITCH||id==OP1_EV_DISK)){
        if(lib.job==LJ_SAVE){if(lib.fd>=0){char p[64];op1_file_close(lib.fd);lib.fd=-1;lib_path(p,lib.idx);op1_file_unlink(p);}lib.job=LJ_NONE;lib_save_reset();}
        if(lib_save_pending){lib_save_reset();op1_text_entry_close(0);}
        edit_cleanup();
    }
    if (id == OP1_EV_MODE && te.t >= 0 && te.t!=EDIT_TRACK) { lib.on = 0; lib.pv = 0; te_close(); }
    if (id == OP1_EV_TAPE_SWITCH || id == OP1_EV_DISK) { if (te.t >= 0) { lib.on = 0; lib.pv = 0; te_close(); } }
    if(id==OP1_EV_DISK&&!arg){
        inbox_read(&kn_img_dev);
        if(refused)op1_toast("library: skipped files");
        else if(added)op1_toast("library imported");
        else if(existing)op1_toast("already in library");
    }
    (void)arg;
}

/* ---- audio: the clip replaces the output while it plays / scrubs ---- */
static void out_post(int16_t *l, int16_t *r) { if (lib_hooked()) { lib_block(l, r); return; } if(te.t==EDIT_TRACK){if(lt.wind||te.scrub)lt_shuttle(l,r);else if(te.play==1)lt_block(l,r);return;} if (te.t >= 0 && (te.play == 1 || te.scrub)) te_block(l, r); }

/* ---- screen (Gfx thread): a black cover over the tape screen, then the clip ---- */
static const uint8_t c_bg[4] = { 0x01, 0x01, 0x01, 255 }, c_white[4] = { 0xFF, 0xFF, 0xFF, 255 },
    c_blue[4] = { 0x4D, 0x9E, 0xFF, 255 }, c_green[4] = { 0x00, 0xED, 0x95, 255 }, c_grey[4] = { 0x6F, 0x71, 0x73, 255 },
    c_red[4] = { 0xFF, 0x3A, 0x5D, 255 }, c_lilac[4] = { 0xAE, 0xB1, 0xDC, 255 };
#define X0 10
#define X1 310
#define COLS (X1 - X0)
#define YT 26
#define YB 104
#define YM 65
static void ln(void *r, int32_t x0, int32_t y0, int32_t x1, int32_t y1, int32_t w, const uint8_t *c) { sf_line(r, x0, y0, x1, y1, w, c); }
static char *put_u(char *p, uint32_t v, int digits) { char d[12]; int n = 0; do { d[n++] = (char)('0' + v % 10); v /= 10; } while (v || n < digits); while (n) *p++ = d[--n]; *p = 0; return p; }
static char *put_s(char *p, const char *s) { while (*s) { char c = *s++; *p++ = c >= 'a' && c <= 'z' ? (char)(c - 32) : c; } *p = 0; return p; }
static char *put_time(char *p, int32_t s)                         /* m:ss.cc */
{
    uint32_t cs = (uint32_t)((int64_t)s * 100 / 44100);
    p = put_u(p, cs / 6000, 1); *p++ = ':'; p = put_u(p, cs / 100 % 60, 2); *p++ = '.'; return put_u(p, cs % 100, 2);
}
static void txt(void *r, int x, int y, const char *s, const uint8_t *c) { sf_text(r, x << 10, y << 10, 0x600, s, 0x300, c); }
static int32_t xq(int32_t s) {
    if(s<te.v0)return OP1_Q10(X0-1);
    if(s>te.v0+te.vlen)return OP1_Q10(X1+1);
    return OP1_Q10(X0)+(int32_t)(((int64_t)(s-te.v0)*COLS*1024)/te.vlen);
}
#include "assets/ear_native.h"
static const uint8_t cl_blue[4] = {0x4d,0x9e,0xff,255}, cl_green[4] = {0x00,0xed,0x95,255},
    cl_sel[4] = {0x00,0x59,0x3a,255}, cl_dimblue[4] = {0x26,0x5e,0x6e,255},
    cl_dimgreen[4] = {0x16,0x6c,0x46,255}, cl_black[4] = {0,0,0,255};
#include "assets/glyphs.h"
/* The overlay uses the documented panel framebuffer mapping (op1_plugin.h).
 * Only this browser uses pixel drawing; the original editor remains untouched.
 * At 320,376,400 panel rows each logical pixel maps to one or two hardware
 * pixels. All coordinates are clamped to the 320 x 160 design. */
#ifdef OP1_HOST
static uint16_t cl_host_frame[400*256];
static int cl_host_rows=320,cl_host_cols=160;
#endif
static uint16_t *cl_fb;
static int cl_rows, cl_cols;
static uint16_t cl_xedge[321],cl_yedge[161];
static uint16_t cl_565(const uint8_t *c) {return (uint16_t)((c[0]>>3)<<11 | (c[1]>>2)<<5 | (c[2]>>3));}
static int cl_init(void *r)
{
#ifdef OP1_HOST
    (void)r;cl_fb=cl_host_frame;cl_rows=cl_host_rows;cl_cols=cl_host_cols;
#else
    const uint32_t *d=r;
    if(!d || !op1_raster_live(d))return 0;
    int rows=op1_panel_rows(d);
    if((rows!=320 && rows!=376 && rows!=400)||d[2]!=512||d[1]<(150*rows+319)/320||d[1]>256||d[3]<rows||!d[0])return 0;
    cl_fb=(uint16_t *)(uintptr_t)d[0];
    cl_rows=rows;cl_cols=(int)d[1];
#endif
    static int old;
    if(old!=cl_rows){
        for(int i=0;i<=320;i++)cl_xedge[i]=(uint16_t)(i*cl_rows/320);
        for(int i=0;i<=160;i++)cl_yedge[i]=(uint16_t)(i*cl_rows/320);
        old=cl_rows;
    }
    return 1;
}
static void cl_rect(void *r,int x,int y,int w,int h,const uint8_t *c)
{
    (void)r;
    if(x<0||y<0||w<1||h<1||x+w>320||y+h>160)return;
    const uint16_t v=cl_565(c);
    for(int px=cl_xedge[x];px<cl_xedge[x+w];px++){
        uint16_t *dst=cl_fb+(cl_rows-1-px)*256;
        for(int py=cl_yedge[y];py<cl_yedge[y+h] && py<cl_cols;py++)dst[py]=v;
    }
}
static void cl_text(void *r,int x,int y,const char *str,int small,int right,int maxw,const uint8_t *fg,const uint8_t *bg)
{
    const cl_glyph *gs=small?cl_small_glyphs:cl_big_glyphs;
    const uint8_t *alpha=small?cl_small_alpha:cl_big_alpha;
    int w=0,n=0;
    for(;str[n] && n<19;n++){unsigned k=(unsigned char)str[n];if(k<32||k>=96)k='?';int a=gs[k-32].advance;if(w+a>maxw)break;w+=a;}
    if(right)x-=w;
    for(int i=0;i<n;i++){
        unsigned k=(unsigned char)str[i];if(k<32||k>=96)k='?';
        const cl_glyph *g=gs+k-32;
        for(int yy=0;yy<g->h;yy++)for(int xx=0;xx<g->w;xx++){
            unsigned a=alpha[g->offset+yy*g->w+xx];if(!a)continue;
            uint8_t c[4];
            for(int j=0;j<3;j++)c[j]=(uint8_t)((fg[j]*a+bg[j]*(255-a)+127)/255);
            c[3]=255;cl_rect(r,x+xx,y+yy,1,1,c);
        }
        x+=g->advance;
    }
}
/* HK's native text service (the same one used by sbrowse and naming).
 * Separate fixed objects for each label: no per-frame constructors or allocation.
 * Host screenshots use our own existing atlas only, not the firmware font. */
#ifndef OP1_HOST
#define CL_TX_N 40
static uint32_t cl_tx[CL_TX_N][OP1_TEXT_SIZE/4];
static char cl_shown[CL_TX_N][20];
static uint8_t cl_made[CL_TX_N];
static void cl_native(void *r,int id,int x,int y,int sz,int right,const char *text,const uint8_t *fg,const uint8_t *bg,int maxw)
{
    (void)bg;(void)maxw;
    if(!text[0])return;
    if(!cl_made[id]){op1_text_ctor_a(cl_tx[id],OP1_Q10(x),y,sz,fg,right?2:0);cl_made[id]=1;}
    int i=0;while(text[i]&&i<19&&cl_shown[id][i]==text[i])i++;
    if(text[i]!=cl_shown[id][i]){op1_text_set(cl_tx[id],text);for(i=0;i<19&&text[i];i++)cl_shown[id][i]=text[i];cl_shown[id][i]=0;}
    static const int32_t m[9]={1024,0,0,0,1024,0,0,0,1024};op1_text_draw(cl_tx[id],r,m);
}
#else
static void cl_native(void*r,int id,int x,int y,int sz,int right,const char*text,const uint8_t*fg,const uint8_t*bg,int maxw)
{(void)id;(void)sz;char upper[20];put_s(upper,text);cl_text(r,x,y,upper,1,right,maxw,fg,bg);}
#endif
static void lib_draw(void *r)
{
    char s[40], *p;
    if (!cl_init(r)) return;
    /* Draws pixels outside the firmware's SVG tree: feed HK's frame-skip hash.
       Include every visible value, including the inline name and cursor. */
    uint32_t h=0x434c0300u;
    h=h*33+blue_cursor;h=h*33+lib_source;h=h*33+lib.sel;h=h*33+lib.n;h=h*33+lib.page;h=h*33+lib_show_size;
    for(int i=0;i<lib.n&&i<LIB_MAX;i++){h=h*33+(uint32_t)lib.e[i].len;for(int k=0;k<LIB_NAME&&lib.e[i].name[k];k++)h=h*33+(uint8_t)lib.e[i].name[k];}
    if(lib.page==LP_RENAME){h=h*33+lib_ren_cursor;for(int k=0;k<LIB_NAME&&lib_edit_name[k];k++)h=h*33+(uint8_t)lib_edit_name[k];}
    op1_screen_hash(0,h);
    cl_rect(r,0,0,320,160,cl_black);
    const uint16_t *ear=cl_rows==400?ear_400:cl_rows==376?ear_376:ear_320;
    const int ew=cl_rows==400?EAR_W_400:cl_rows==376?EAR_W_376:EAR_W_320;
    const int eh=cl_rows==400?EAR_H_400:cl_rows==376?EAR_H_376:EAR_H_320;
    const int ex=cl_xedge[14],ey=cl_yedge[9];
    for(int yy=0;yy<eh&&ey+yy<cl_cols;yy++)for(int xx=0;xx<ew&&ex+xx<cl_rows;xx++)
        cl_fb[(cl_rows-1-ex-xx)*256+ey+yy]=ear[yy*ew+xx];
    const char *const names[4]={"clips","library","sampler","drum"};
    const int src=blue_cursor;
    cl_rect(r,50,8+22*src,126,19,cl_dimblue);
    for(int i=0;i<4;i++)cl_native(r,i,55,12+22*i,13,0,names[i],cl_blue,i==src?cl_dimblue:cl_black,100);
    cl_rect(r,180,9,1,132,cl_blue);

    if(src!=lib_source)return;
    int n=lib.n,sel=lib.sel;
    if(!n){cl_native(r,4,194,12,13,0,src?"empty":"no clips",c_grey,cl_black,110);return;}
    if(sel>=n)sel=n-1;
    int first=sel-2;if(first>n-6)first=n-6;if(first<0)first=0;
    // Adapt the sbrowse.c scroll indicator to six rows.
    if(n>6){
        int y0=8+129*first/n, y1=8+129*(first+6)/n;
        cl_rect(r,311,8,1,129,c_grey);
        cl_rect(r,310,y0,2,y1-y0,c_green);
    }
    for(int k=0;k<6&&first+k<n;k++){
        int i=first+k;const uint8_t*bg=i==sel?cl_sel:cl_black;
        if(i==sel)cl_rect(r,185,8+22*k,120,19,cl_sel);
        char nm[LIB_NAME+1];int j=0;
        int ren=lib.page==LP_RENAME&&i==sel;
        const char*name=ren?lib_edit_name:lib.e[i].name;
        int offset=ren&&lib_ren_cursor>=10?lib_ren_cursor-9:0;
        for(;j<(ren?10:lib_show_size==2?7:lib_show_size==1?8:14)&&name[j+offset];j++)nm[j]=name[j+offset];nm[j]=0;
        cl_native(r,5+k,190,12+22*k,13,0,nm,cl_green,bg,ren||!lib_show_size?112:76);
        if(ren){
            int c=lib_ren_cursor-offset;
            cl_rect(r,190+c*7,25+22*k,6,1,c_white);
        }else if(lib_show_size&&lib.e[i].len>0){
            // Composite white at 40% before applying glyph coverage.
            uint8_t info[4]={102,102,102,255};
            for(int channel=0;channel<3;channel++)info[channel]+=(3*bg[channel]+2)/5;
            if(lib_show_size==2){
                uint32_t kb=(uint32_t)lib.e[i].len*2/1000;
                if(kb>=1000){p=put_u(s,kb/1000,1);*p++='.';p=put_u(p,(kb%1000)*10/1000,1);}
                else{p=put_u(s,kb,1);}
                cl_text(r,282,13+22*k,s,1,1,31,info,bg);
                cl_text(r,301,13+22*k,kb>=1000?"MB":"KB",1,1,17,info,bg);
                continue;
            }else{uint32_t sec=(uint32_t)lib.e[i].len/44100;p=put_u(s,sec/60,1);*p++=':';put_u(p,sec%60,2);}
            cl_text(r,301,13+22*k,s,1,1,46,info,bg);
        }
    }
    if(lib.page==LP_DELETE){
        cl_rect(r,0,141,320,19,cl_black);cl_native(r,17,12,144,12,0,"delete clip?",c_red,cl_black,110);
        cl_native(r,18,190,144,12,0,"green: yes",c_green,cl_black,70);
        cl_native(r,19,302,144,12,1,"red: no",c_red,cl_black,55);

    }
}
// Native-panel coverage, Q4 positions. Values below 16 soften the stroke edges.
static void contour_pixel(int x,int y,const uint8_t *ink,int coverage){
    if((unsigned)x>=(unsigned)cl_rows||(unsigned)y>=(unsigned)cl_cols)return;
    if(coverage<0)coverage=0;
    if(coverage>16)coverage=16;
    uint8_t rgb[4];
    for(int k=0;k<3;k++)rgb[k]=(ink[k]*coverage+8)>>4;
    cl_fb[(cl_rows-1-x)*256+y]=cl_565(rgb);
}
static void contour_ring(int x,int y,const uint8_t *ink){
    int radius=6*cl_rows/20;
    int dot=2*cl_rows/20;
    for(int j=-9;j<=9;j++)for(int i=-9;i<=9;i++){
        int d=(i*i+j*j)*256;
        if(d>(radius+24)*(radius+24))continue;
        int delta=d-radius*radius;
        if(delta<0)delta=-delta;
        int alpha=22-delta/(2*radius);
        int center=8+(dot*dot-d)/(2*dot);
        contour_pixel(x+i,y+j,ink,alpha>center?alpha:center);
    }
}
#include "head.c"
static void overlay(void *r, int32_t screen)
{
    (void)screen;
    static int was_lib; if(was_lib && !lib.on)op1_screen_redraw(); was_lib=lib.on;
    if (te.t < 0 && !lib.on) return;
    static const char *shown; static uint32_t t0;                  /* a message stays 1 s (from its first frame) */
    if (te.msg != shown) { shown = te.msg; t0 = CYCLES(); }
    else if (te.msg && CYCLES() - t0 > 400000000u) te.msg = shown = 0;
    if (lib.on) { lib_draw(r); if(lib_red_popup||lib_red_completed)op1_save_clock_word("DELETING"); return; }
    if(!cl_init(r))return;
    if(te.a1<=te.a0||!te.pk||te.vlen<1)return;
    if(te.t==EDIT_TRACK){lt_draw(r);return;}
    cl_rect(r,0,0,320,160,cl_black);
    char s[40], *p;
    int32_t a,b;te_sel_range(&a,&b);
    const int sel=te.s1>te.s0;
    const int32_t start=te.t==EDIT_TRACK?0:te.a0;
    // Timecodes at opposing edges, in the firmware's native text service.
    put_time(s,a-start);cl_native(r,23,10,5,13,0,s,c_white,cl_black,110);
    put_time(s,b-start);cl_native(r,24,310,5,13,1,s,c_white,cl_black,110);
    const char *pg=te.mode==TE_M_EDIT?"edit":te.mode==TE_M_GAIN?"level":te.mode==TE_M_FADE?"fade":"repeat";
    if(shift_held||te.mode!=TE_M_EDIT)cl_native(r,25,137,5,13,0,pg,c_blue,cl_black,66);
    else {
        // Whole clip overview, independent of zoom. Highlight the selected range.
        int peak0=4096;
        static int16_t mini[128];
        for(int k=0;k<128;k++){
            int lo=k*te.npk/128,hi=((k+1)*te.npk+127)/128,v=0;
            for(int j=lo;j<hi&&j*TE_PK<te.pk_done;j++)if(te.pk[j]>v)v=te.pk[j];
            mini[k]=v;if(v>peak0)peak0=v;
        }
        int last=0;
        for(int k=0;k<128;k++){
            int y=19-(mini[k?k-1:0]+2*mini[k]+mini[k<127?k+1:127])*13/(4*peak0);
            int t=te.a0+(int64_t)(te.a1-te.a0)*k/128;
            if(!k)last=y;
            cl_rect(r,96+k,y<last?y:last,1,1+(y<last?last-y:y-last),t>=a&&t<b?cl_green:cl_dimblue);
            last=y;
        }
    }
    uint32_t h=0xED040000u;h=h*33+te.v0;h=h*33+te.vlen;h=h*33+a;h=h*33+b;h=h*33+te.head;h=h*33+te.pk_done;
    h=h*33+te.mode;h=h*33+shift_held;h=h*33+te.job;h=h*33+te.fd_pct;h=h*33+te.fd_shape;h=h*33+te.fd_curve;h=h*33+te.gain_db2;h=h*33+te.inv;h=h*33+te.dup_n;
    // HK sampler overview: maximum positive sample per bucket. Use a short symmetric smoothing window.
    static uint16_t amp[COLS+4];
    static uint16_t edge[COLS+1];
    int base=shift_held?85:(te.mode==TE_M_EDIT&&!te.msg&&!te.job?139:110), span=base-34;
    int left=xq(a)>>10,right=xq(b)>>10;
    int peak=4096;
    for(int c=0;c<COLS;c++){
        int32_t s0=te.v0+(int32_t)((int64_t)te.vlen*c/COLS),s1=te.v0+(int32_t)((int64_t)te.vlen*(c+1)/COLS);
        int v=0;
        if(te_covered(s0)&&s0>=te.a0&&s0-te.a0<te.pk_done){
            int i0=(s0-te.a0)/TE_PK,i1=(s1-te.a0+TE_PK-1)/TE_PK;
            if(i1<=i0)i1=i0+1;
            for(int i=i0;i<i1&&i<te.npk&&i*TE_PK<te.pk_done;i++){
                if(te.pk[i]>v)v=te.pk[i];
            }
            if(te.mode==TE_M_FADE&&s0>=a&&s0<b)v=(int32_t)((int64_t)v*te_fade_gain(s0,a,b,te.fd_shape,te.fd_curve,te.fd_pct)>>15);
        }
        amp[c+2]=v;if(v>peak)peak=v;h=h*33u+v;
    }
    cl_rect(r,X0,base,COLS,1,cl_dimblue);
    // Peak holds with rounded transitions. Avoid reducing detail at deep zoom.
    int step=te.vlen>COLS*TE_PK/2?5:1;
    int previous=0;
    for(int c=0;c<COLS;c+=step){
        int v=0;
        for(int k=0;k<step;k++)if(amp[c+2+k]>v)v=amp[c+2+k];
        int y=(base*16-(v*span*16+peak/2)/peak)*cl_rows/320;
        if(!c)previous=y;
        for(int k=0;k<step;k++){
            int f=step==1?256:k==0?0:k==1?12:k==2?244:256;
            edge[c+k]=(previous*(256-f)+y*f+128)>>8;
        }
        previous=y;
    }
    edge[COLS]=edge[COLS-1];
    int prev=edge[0];
    for(int px=cl_xedge[X0];px<cl_xedge[X1];px++){
        int u=(px-cl_xedge[X0])*COLS*256/(cl_xedge[X1]-cl_xedge[X0]);
        int c=u>>8, f=u&255;
        int y=(edge[c]*(256-f)+edge[c+1]*f+128)>>8;
        int top=prev<y?prev:y,bot=prev>y?prev:y;
        int x=X0+c;
        const uint8_t *ink=x>=left&&x<right&&y<base*cl_rows/20?cl_green:cl_dimblue;
        for(int py=(top-22)>>4;py<=(bot+22)>>4;py++){
            int d=py*16;
            int dist=d<top?top-d:d>bot?d-bot:0;
            contour_pixel(px,py,ink,22-dist);
        }
        prev=y;
    }
    int cursor=xq(te.head)>>10;
    if(cursor>X0&&cursor<X1&&cursor!=left&&cursor!=right)cl_rect(r,cursor,26,1,base-25,c_red);
    for(int i=0;i<2;i++){
        int x=i?right:left;
        if(x<X0||x>X1)continue;
        for(int y=26;y<base;y+=5)cl_rect(r,x,y,1,3,cl_dimblue);
        contour_ring(cl_xedge[x],(edge[x-X0]+8)>>4,i?c_white:cl_blue);
    }
    if(te.mode==TE_M_DUP&&sel){
        int x0=xq(te.s1)>>10,x1=xq(te_dup_end())>>10;if(x0<10)x0=10;if(x1>310)x1=310;
        if(x1>x0)cl_rect(r,x0,base+3,x1-x0,2,c_lilac);
    }
    // Context functions only while Shift is held; otherwise uncluttered parameter readout.
    static const char *const edit_labels[4]={"trim","cut","zero","reverse"};
    static const char *const gain_labels[4]={"apply","norm","invert","dc"};
    static const char *const fade_labels[4]={"apply","shape","curve","reset"};
    static const char *const dup_labels[4]={"apply","reset","","save"};
    const char *const *labels=te.mode==TE_M_EDIT?edit_labels:te.mode==TE_M_GAIN?gain_labels:te.mode==TE_M_FADE?fade_labels:dup_labels;
    static const uint8_t*const colors[4]={c_blue,c_green,c_white,c_red};
    if(shift_held){
        for(int k=0;k<4;k++){cl_rect(r,8+78*k,114,70,2,colors[k]);put_s(s,labels[k]);cl_text(r,8+78*k,121,s,0,0,70,colors[k],cl_black);}
    }
    {
        if(te.mode==TE_M_GAIN&&!te.msg&&!te.job){int g=te.gain_db2;p=s;if(g<0){*p++='-';g=-g;}else *p++='+';p=put_u(p,g/2,1);*p++='.';p=put_u(p,(g&1)*5,1);lib_cat(p,te.inv?" dB inv":" dB");cl_native(r,shift_held?35:30,310,shift_held?94:121,12,1,s,c_red,cl_black,100);}
        else if(te.mode==TE_M_FADE&&!te.msg&&!te.job){static const char*const shp[]={"in","out","both"};static const char*const crv[]={"linear","power","log"};p=lib_cat(s,shp[te.fd_shape%3]);*p++=' ';p=put_u(p,te.fd_pct,1);p=lib_cat(p,"% ");lib_cat(p,crv[te.fd_curve%3]);cl_native(r,shift_held?36:31,10,shift_held?94:121,12,0,s,c_blue,cl_black,150);}
        else if(te.mode==TE_M_DUP&&!te.msg&&!te.job){if(te.dup_n>=TE_DUP_FILL)lib_cat(s,"fill");else{p=lib_cat(s,"x");put_u(p,te.dup_n,1);}cl_native(r,shift_held?37:32,310,shift_held?94:121,12,1,s,c_red,cl_black,100);}
    }
    if(te.job!=TE_J_NONE){cl_native(r,shift_held?38:33,10,shift_held?94:121,10,0,te.job==TE_J_SCAN?"reading":"working",c_grey,cl_black,90);}
    else if(te.msg){cl_native(r,shift_held?39:34,10,shift_held?94:121,10,0,te.msg,c_grey,cl_black,100);for(int k=0;te.msg[k]&&k<19;k++)h=h*33+te.msg[k];}
    op1_screen_hash(0,h);

}

static const char *const claims[] = { "key:tape:tape+scissors", "key:tape:shift+tape", 0 };
const op1_feature_t FEATURE_tapeedit = { .api = OP1_FEATURE_API, .priority = 605, .name = "tapeedit",
    .event = event, .input = input, .overlay = overlay, .claims = claims };
