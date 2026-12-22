/* TAPEEDIT clip library: clips saved as /yaffs2/user/cliplib/<n>.raw (16-bit mono, n 1..LIB_MAX), their names in the
 * settings "tapeedit.clip.<n>", the clip loaded last in "tapeedit.cliplib.last". Inside the editor: S1 loads the clip
 * loaded last, S2 saves the selection (or the clip) under a name, S3 shows the list (blue picks, PLAY previews, T1 loads
 * into the clipboard, T2 renames, T4 deletes). op1r 81's clip library (pcppcp, tape/te_fw.c) on kennel's services:
 * op1_file_*, op1_setting_*_str, op1_text_entry, op1_clipboard_write / _slot, the preview through the second output hook.
 * Copyright (C) 2026 pcppcp (op1r-src); kennel side Copyright (C) 2026 Hundekraft. GPL-3.0-or-later with the OP-1
 * firmware permission (see LICENSE and NOTICE).
 * Included by tapeedit.c (and harness/tapelib_test.c). Threads: the key thread only sets `cmd` and the shown state; every
 * file, setting and clipboard call runs on the main loop (lib_service). */
#define LIB_MAX 64
#define LIB_NAME 14
#define LIB_CB_MAX 3969000                   /* the clipboard's 90 s */
#define LIB_DIR "/yaffs2/user/cliplib"
#define LIB_FEATURE "tapeedit"
enum { LC_NONE, LC_LIST, LC_SAVE, LC_LAST, LC_LOAD, LC_DEL, LC_REN, LC_CLOSE, LC_PRESET, LC_LIFT, LC_DROP, LC_DUP, LC_REN_COMMIT, LC_BROWSE };
enum { LP_LIST, LP_DELETE, LP_RENAME };
enum { LJ_NONE, LJ_SAVE, LJ_LOAD, LJ_PRESET, LJ_LIFT, LJ_DUP };
#define LIB_PRESET_DIR "/yaffs2/user/audio/preset_synth/sampler"   /* the folder the sampler entry lists */
#define LIB_SAMPLE_MAX 264592                /* the sampler buffer (6 s) */

typedef struct {
    volatile uint8_t on, page, sel, n, cmd, job;
    volatile uint8_t pv;                     /* preview: 0 off, 1 playing, 2 paused */
    struct { uint8_t idx; char name[LIB_NAME + 1]; int32_t len; } e[LIB_MAX];
    int fd, idx, ch; int32_t pos, len, sa, sb; int16_t *slot;
    volatile uint8_t dropping;               /* a drop queued in R246's clipboard: 1 until its after report, 2 until the tape is drained */
    uint8_t dtrack, nkeep; int32_t dpos, dlen; uint32_t drop_t0; te_span keep[2];   /* the drop; the clip parts the drop would take off the tape */
    int pvfd; int pv_idx;   /* pvfd: handle + 1, 0 = none (lib starts zeroed) */
     int32_t pv_len; volatile int32_t pv_pos, pv_blk[2]; uint8_t pv_new, rb_dirty;
} lib_t;
static lib_t lib;
/* Direct browser: independent of a clip under the head. The fixed buffer is
 * never freed while the audio callback might still be reading it. */
static volatile uint8_t lib_direct, lib_source, blue_cursor;
static int blue_remainder;
static void reset_source(void){blue_cursor=0;blue_remainder=0;lib_source=0;}
static volatile uint8_t lib_show_size=1,opening_list;
static void lib_prepare_list(void){
    reset_source();lib_show_size=1;opening_list=1;
    op1_screen_redraw();
}
static int lib_dup_fd = -1;
static int lib_ren_idx, lib_ren_cursor;
static char lib_edit_name[LIB_NAME + 1];
static uint8_t lib_save_direct, lib_save_pending;
static int lib_save_track, lib_save_tape;
static int32_t lib_save_head;
static char lib_suggest[LIB_NAME + 1];

static int16_t *lib_preview_buffer(void) { return lib_direct ? lib_direct_rb : te.t >= 0 ? te.rb : 0; }
static void lib_direct_close(void) { opening_list=0;lib.pv = 0; lib.on = 0; lib_direct = 0; reset_source(); lib.page = LP_LIST; }
static char lib_nm[LIB_NAME + 1];            /* the name being typed */

static char *lib_cat(char *p, const char *s) { while (*s) *p++ = *s++; *p = 0; return p; }
static char *lib_u(char *p, uint32_t v) { char d[12]; int n = 0; do { d[n++] = (char)('0' + v % 10); v /= 10; } while (v); while (n) *p++ = d[--n]; *p = 0; return p; }
static void lib_path(char *p, int idx) { p = lib_cat(p, LIB_DIR "/"); p = lib_u(p, (uint32_t)idx); lib_cat(p, ".raw"); }
static void lib_key(char *k, int idx) { lib_u(lib_cat(k, "clip."), (uint32_t)idx); }
static int32_t lib_size(int idx)                         /* samples in the file, -1: none */
{
    char p[64]; lib_path(p, idx);
    const int fd = op1_file_open(p, OP1_FILE_READ);
    if (fd < 0) return -1;
    const int32_t n = op1_file_seek(fd, 0, 2); op1_file_close(fd);
    return n < 0 ? -1 : n / 2;
}
static void lib_refresh(void)
{
    int n = 0;
    for (int i = 1; i <= LIB_MAX; i++) {
        char k[16], nm[LIB_NAME + 2]; lib_key(k, i);
        if (op1_setting_get_str(LIB_FEATURE, k, nm, (int)sizeof nm) <= 0) continue;
        const int32_t len = lib_size(i);
        if (len < 0) continue;
        lib.e[n].idx = (uint8_t)i; lib.e[n].len = len;
        int c = 0; for (; nm[c] && c < LIB_NAME; c++) lib.e[n].name[c] = nm[c];
        lib.e[n].name[c] = 0; n++;
    }
    // Descending insertion order, including reuse of free slots.
    int32_t rank[LIB_MAX];
    for(int i=0;i<n;i++){
        char key[16];lib_u(lib_cat(key,"added."),lib.e[i].idx);
        int32_t a=op1_setting_get(LIB_FEATURE,key,0);
        int j=i;
        while(j&&rank[j-1]<a){
            for(unsigned b=0;b<sizeof lib.e[0];b++){
                uint8_t*x=(uint8_t*)&lib.e[j],*y=(uint8_t*)&lib.e[j-1];
                uint8_t v=x[b];x[b]=y[b];y[b]=v;
            }
            rank[j]=rank[j-1];j--;
        }
        rank[j]=a;
    }
    lib.n = (uint8_t)n;
    if (lib.sel >= n) lib.sel = (uint8_t)(n ? n - 1 : 0);
}
static void mark_added(int id){
    char key[16];lib_u(lib_cat(key,"added."),id);
    int32_t seq=op1_setting_get(LIB_FEATURE,"addseq",0);
    if(seq<0||seq>=2147483646)seq=0;
    op1_setting_set(LIB_FEATURE,"addseq",seq+1);
    op1_setting_set(LIB_FEATURE,key,seq+1);
}
#include "browse.c"
static int lib_taken(const char *name, int except)
{
    for (int i = 0; i < lib.n; i++) {
        if (lib.e[i].idx == except) continue;
        const char *a = lib.e[i].name, *b = name; while (*a && *a == *b) a++, b++;
        if (!*a && !*b) return 1;
    }
    return 0;
}
static int lib_trim(char *s)                             /* trailing blanks off; the length */
{
    int k = 0; while (s[k]) k++;
    while (k > 0 && (s[k - 1] == ' ' || s[k - 1] == '.')) s[--k] = 0;
    return k;
}
static void lib_pv_stop(void) { lib.pv = 0; }

/* ---- save ---- */
static int lib_clip_at(int track, int32_t head, int32_t *a, int32_t *b)
{
    if (track < 0 || track > 3) return 0;
    int n = op1_tape_clips_get(track, stage, 512);
    if (n > 512) n = 512;
    for (int i = 0; i < n; ++i) if (stage[i].start <= head && head < stage[i].stop) {
        *a = stage[i].start; *b = stage[i].stop; return *b > *a;
    }
    return 0;
}
static int lib_save_valid(void)
{
    if (op1_tape_transport() != OP1_TAPE_STOPPED || op1_tape_stefan() || op1_tape_current() != lib_save_tape) return 0;
    if (!lib_save_direct) return te.t >= 0 && te.t == lib_save_track && (te.t!=EDIT_TRACK||!edit_failed);
    int32_t a, b;
    return lib_clip_at(lib_save_track, lib_save_head, &a, &b) && a == lib.sa && b == lib.sb;
}
static void lib_save_reset(void) { lib_save_direct = 0; lib_save_pending = 0; }
static void lib_save_abort_direct(void)
{
    if (!lib_save_direct) return;
    if (lib_save_pending) { lib_save_reset(); op1_text_entry_close(0); return; }
    if (lib.job == LJ_SAVE) {
        if (lib.fd >= 0) { char p[64]; op1_file_close(lib.fd); lib.fd = -1; lib_path(p,lib.idx); op1_file_unlink(p); }
        lib.job = LJ_NONE; lib_save_reset(); op1_toast("save cancelled");
    }
}

static void lib_save_done(const char *text, int ok)
{
    if (!lib_save_pending) return;
    lib_save_pending = 0;
    if (!ok || !lib_save_valid()) { if (ok) op1_toast("clip changed"); lib_save_reset(); return; }
    int k = 0; for (; text[k] && k < LIB_NAME; k++) lib_nm[k] = text[k];
    lib_nm[k] = 0;
    if (!lib_trim(lib_nm)) { op1_toast("name?"); lib_save_reset(); return; }
    lib_refresh();
    if (lib_taken(lib_nm, -1)) { op1_toast("name taken"); lib_save_reset(); return; }
    char key[16]; int idx = 0;                           /* a free number: no name and no file */
    for (int i = 1; i <= LIB_MAX && !idx; i++) {
        char nm[4]; lib_key(key, i);
        if (op1_setting_get_str(LIB_FEATURE, key, nm, (int)sizeof nm) <= 0 && lib_size(i) < 0) idx = i;
    }
    if (!idx) { op1_toast("library full"); lib_save_reset(); return; }
    int frames=lib_save_track==EDIT_TRACK?lt_length():lib.sb-lib.sa;
    if(frames<2||frames>LIB_CB_MAX){op1_toast("length error");lib_save_reset();return;}
    if (op1_flash_free() < (uint32_t)frames * 2 + 0x40000u) { op1_toast("no room"); lib_save_reset(); return; }
    /* Commit the clip name only after the complete raw file is closed. */
    {                                                    /* the next suggestion: this name without its trailing number */
        char base[LIB_NAME + 1]; int b = 0; while (lib_nm[b]) b++;
        const int whole = b;
        while (b > 0 && lib_nm[b - 1] >= '0' && lib_nm[b - 1] <= '9') b--;
        while (b > 0 && lib_nm[b - 1] == ' ') b--;
        if (!b) b = whole;
        for (int i = 0; i < b; i++) base[i] = lib_nm[i];
        base[b] = 0; op1_setting_set_str(LIB_FEATURE, "cliplib.base", base);
    }
    lib.idx = idx; lib.pos = 0; lib.len = frames; lib.fd = -1; lib.job = LJ_SAVE;
}
static op1_text_entry_t lib_te;
static const char lib_chars[] = "abcdefghijklmnopqrstuvwxyz0123456789 -._";
static int lib_name_open(const char *title, const char *initial, void (*done)(const char *, int))
{
    lib_te.title = title; lib_te.initial = initial; lib_te.charset = lib_chars; lib_te.max = LIB_NAME; lib_te.cols = 10;
    lib_te.done = done; lib_te.key = 0;
    if (op1_text_entry(&lib_te) < 0) { op1_toast("busy"); return 0; }
    return 1;
}
static void lib_save_prompt_range(int direct)
{
    if (lib.job || lib_save_pending || lib.dropping || te_busy() || (te.t==EDIT_TRACK&&edit_failed) ||
        op1_tape_transport() != OP1_TAPE_STOPPED || op1_tape_stefan()) {
        op1_toast("stop tape first"); return;
    }
    int32_t a, b;
    int track = direct ? op1_tape_track() : te.t;
    if (direct) {
        lib_save_head = op1_tape_pos_get();
        if (!lib_clip_at(track, lib_save_head, &a, &b)) { op1_toast("no clip here"); return; }
    } else {
        if (te.t < 0) return;
        te_sel_range(&a, &b);
        if (te.s1 <= te.s0) { a = te.a0; b = te.a1; }
    }
    if (b <= a) return;
    if (b - a > LIB_CB_MAX) { op1_toast("max 90 s"); return; }
    lib_refresh();
    if (lib.n >= LIB_MAX) { op1_toast("library full"); return; }
    if (op1_flash_free() < (uint32_t)(b - a) * 2 + 0x40000u) { op1_toast("no room"); return; }
    lib.sa = a; lib.sb = b; lib_save_track = track; lib_save_tape = op1_tape_current();
    lib_save_direct = (uint8_t)direct; lib_save_pending = 1;
    char base[LIB_NAME + 1]; 
    if(te.t==EDIT_TRACK)lib_cat(base,opened_name);
    else if (op1_setting_get_str(LIB_FEATURE, "cliplib.base", base, (int)sizeof base) <= 0) lib_cat(base, "clip");
    for (int i = 1; i < 1000; i++) {
        int c = 0; while (base[c] && c < LIB_NAME - 4) { lib_suggest[c] = base[c]; c++; }
        lib_suggest[c++] = ' '; lib_u(lib_suggest + c, (uint32_t)i);
        if (!lib_taken(lib_suggest, -1)) break;
    }
    if (op1_setting_value("naming", "save") == 1) lib_save_done(lib_suggest, 1);
    else if (!lib_name_open("save clip", lib_suggest, lib_save_done)) lib_save_reset();
}
static void lib_save_prompt(void) { if(te.t==EDIT_TRACK)te_stop_key();lib_save_prompt_range(0); }

/* ---- save the selection as a sampler preset (REC): name, then <sampler dir>/<name>.raw and the synth_user row ---- */
static void lib_preset_path(char *p, const char *name) { p = lib_cat(p, LIB_PRESET_DIR "/"); p = lib_cat(p, name); lib_cat(p, ".raw"); }
static int lib_preset_file(const char *name)
{
    char p[96]; lib_preset_path(p, name);
    const int fd = op1_file_open(p, OP1_FILE_READ);
    if (fd < 0) return 0;
    op1_file_close(fd); return 1;
}
static void lib_preset_done(const char *text, int ok)
{
    if (!ok || te.t < 0) return;
    int k = 0; for (; text[k] && k < LIB_NAME; k++) lib_nm[k] = text[k];
    lib_nm[k] = 0;
    if (!lib_trim(lib_nm) || lib_nm[0] == ' ') { op1_toast("name?"); return; }
    if (te_busy() || lib.job) { op1_toast("busy"); return; }
    if (lib_preset_file(lib_nm)) { op1_toast("name taken"); return; }
    if (!op1_sampler_preset_room()) { op1_toast("no room (sampler)"); return; }   /* kn_preset_cap(1) */
    lib.pos = 0; lib.len = lib.sb - lib.sa; lib.fd = -1; lib.job = LJ_PRESET;
}
static void lib_preset_prompt(void)
{
    if (te.t < 0 || te_busy()) { op1_toast("busy"); return; }
    int32_t a, b; te_sel_range(&a, &b);
    if (b <= a) return;
    if (b - a > LIB_SAMPLE_MAX) { op1_toast("max 6 s"); return; }
    if (!op1_sampler_preset_room()) { op1_toast("no room (sampler)"); return; }
    if (op1_flash_free() < (uint32_t)(b - a) * 2 + 0x40000u) { op1_toast("no room"); return; }
    lib.sa = a; lib.sb = b;
    char nm[LIB_NAME + 1];                               /* a free default name: tape 1, tape 2 ... */
    for (int i = 1; i < 100; i++) { lib_u(lib_cat(nm, "tape "), (uint32_t)i); if (!lib_preset_file(nm)) break; }
    lib_name_open("sampler preset", nm, lib_preset_done);
}

/* ---- rename, delete, load ---- */
static void lib_ren_done(const char *text, int ok)
{
    if (!ok || lib.sel >= lib.n || lib.e[lib.sel].idx != lib_ren_idx) return;
    int k = 0; for (; text[k] && k < LIB_NAME; k++) lib_nm[k] = text[k];
    lib_nm[k] = 0;
    if (!lib_trim(lib_nm)) { op1_toast("name?"); return; }
    const int self = lib.e[lib.sel].idx;
    if (lib_taken(lib_nm, self)) { op1_toast("name taken"); return; }
    char key[16]; lib_key(key, self); op1_setting_set_str(LIB_FEATURE, key, lib_nm);
    lib_refresh(); op1_toast("renamed");
}
static int lib_delete(void)
{
    if (lib_source || lib.sel >= lib.n || lib.e[lib.sel].idx>64 || !lib.e[lib.sel].idx) return 0;
    char p[64], key[16]; const int idx = lib.e[lib.sel].idx;
    lib_path(p, idx); if (op1_file_unlink(p) < 0) { op1_toast("not deleted"); return 0; }
    lib_key(key, idx); op1_setting_set_str(LIB_FEATURE, key, "");
    lib_refresh(); lib.page = LP_LIST; op1_toast("deleted"); return 1;
}
static void lib_pv_service(void);
static void lib_dup_start(void)
{
    if (lib.sel >= lib.n || lib.job || lib.e[lib.sel].len<=0) return;
    lib_pv_stop();
    int i, free_id = 0;
    for (i = 1; i <= LIB_MAX; i++) {
        char key[16], nm[4]; lib_key(key,i);
        if (op1_setting_get_str(LIB_FEATURE,key,nm,sizeof nm)<=0 && lib_size(i)<0) { free_id=i; break; }
    }
    if (!free_id) { op1_toast("library full"); return; }
    const int32_t len=lib.e[lib.sel].len;
    if (len<=0 || len>LIB_CB_MAX || op1_flash_free()<(uint32_t)len*2+0x40000u) { op1_toast("no room"); return; }
    for (i=2;i<1000;i++) {
        int c=0; while(lib.e[lib.sel].name[c] && c<LIB_NAME-4) {lib_nm[c]=lib.e[lib.sel].name[c];c++;}
        lib_nm[c++]=' ';lib_u(lib_nm+c,i);
        if (!lib_taken(lib_nm,-1)){
            int used=0;
            if(lib_source)for(int j=1;j<=64;j++){
                char key[16],v[16];lib_key(key,j);
                if(op1_setting_get_str(LIB_FEATURE,key,v,sizeof v)<=0)continue;
                int k=0;while(v[k]&&v[k]==lib_nm[k])k++;
                if(!v[k]&&!lib_nm[k]){used=1;break;}
            }
            if(!used)break;
        }
    }
    if (i==1000) return;
    lib_pv_service();
    lib_dup_fd=read_entry(lib.e[lib.sel].idx);
    if (lib_dup_fd<0) {op1_toast("not duplicated");return;}
    lib.idx=free_id;lib.len=len;lib.pos=0;lib.fd=-1;lib.job=LJ_DUP;
}
static void lib_load_start(int e)
{
    if (e < 0 || e >= lib.n) return;
    if (lib.job) { op1_toast("busy"); return; }
    if (lib_direct && op1_tape_transport() != OP1_TAPE_STOPPED) { op1_toast("stop tape first"); return; }
    lib_pv_stop();
    if (lib.e[e].len > LIB_CB_MAX) { op1_toast("max 90 s"); return; }
    if (lib.e[e].len <= 0) { op1_toast("empty"); return; }
    lib.idx = lib.e[e].idx; lib.pos = 0; lib.len = lib.e[e].len; lib.fd = -1; lib.slot = 0;
    lib.ch = te.t >= 0 ? te.t : op1_tape_track();
    if (lib.ch < 0 || lib.ch > 3) { op1_toast("no track"); return; }
    lib.job = LJ_LOAD;
}

/* ---- preview: the file streamed through two of the editor's playback buffers, 1x into the output ---- */
static void lib_pv_service(void)
{
    if (!lib.pv || !lib.on || !lib_preview_buffer()) { lib.pv = 0; if (lib.pvfd) { op1_file_close(lib.pvfd - 1); lib.pvfd = 0; } return; }
    if (lib.pv_new) {                                    /* PLAY on an entry: from its start */
        lib.pv_new = 0;
        if (lib.pvfd) { op1_file_close(lib.pvfd - 1); lib.pvfd = 0; }
    }
    if (!lib.pvfd) { const int f = read_entry(lib.pv_idx); if (f < 0) { lib.pv = 0; return; } lib.pvfd = f + 1; }
    const int32_t cur = lib.pv_pos / TE_STEP;
    for (int w = 0; w < 2; w++) {                        /* the current block and the next */
        const int32_t blk = cur + w;
        if (blk * TE_STEP >= lib.pv_len || lib.pv_blk[0] == blk || lib.pv_blk[1] == blk) continue;
        const int k = lib.pv_blk[0] == cur ? 1 : 0;      /* never the one being played */
        lib.pv_blk[k] = -1;
        const int32_t n = lib.pv_len - blk * TE_STEP < TE_STEP ? lib.pv_len - blk * TE_STEP : TE_STEP;
        op1_file_seek(lib.pvfd - 1, blk * TE_STEP * 2, 0);
        if (op1_file_read(lib.pvfd - 1, lib_preview_buffer() + k * TE_STEP, n * 2) != n * 2) { lib.pv = 0; return; }
        lib.pv_blk[k] = blk;
        if (!lib_direct) lib.rb_dirty = 1;
        return;
    }
}
static void lib_pv_start(void)                           /* key thread */
{
    if (lib.job || lib.sel >= lib.n || lib.e[lib.sel].len<=0) return;
    lib.pv = 0;
    lib.pv_idx = lib.e[lib.sel].idx; lib.pv_len = lib.e[lib.sel].len; lib.pv_pos = 0;
    lib.pv_blk[0] = lib.pv_blk[1] = -1; lib.pv_new = 1; lib.pv = 1;
}
void lib_block(int16_t *l, int16_t *r)                   /* the output hook: 64 samples while previewing */
{
    int16_t *rb = lib_preview_buffer();
    if (!rb) return;
    for (int i = 0; i < 64; i++) {
        if (lib.pv_pos >= lib.pv_len) { lib.pv = 0; for (; i < 64; i++) l[i] = r[i] = 0; return; }
        const int32_t blk = lib.pv_pos / TE_STEP;
        const int k = lib.pv_blk[0] == blk ? 0 : lib.pv_blk[1] == blk ? 1 : -1;
        if (k < 0) { for (; i < 64; i++) l[i] = r[i] = 0; return; }    /* (not read yet: wait) */
        l[i] = r[i] = rb[k * TE_STEP + (lib.pv_pos - blk * TE_STEP)];
        lib.pv_pos++;
    }
}
static int lib_hooked(void) { return lib.on && lib.pv == 1 && lib_preview_buffer(); }

/* ---- keys (key thread): 1 = taken ---- */
static volatile uint8_t lib_red_held, lib_red_cancel, lib_red_completed;
static uint8_t lib_red_popup;
static volatile uint32_t lib_red_at;
static int lib_red_idx;
static void lib_red_stop(void) {lib_red_held=0;lib_red_cancel=1;}
static void lib_red_press(void)
{
    lib_red_at=CYCLES();lib_red_held=1;lib_red_cancel=0;lib_red_completed=0;
    lib_red_idx=(!lib_source&&lib.sel<lib.n)?lib.e[lib.sel].idx:-1;
}
static void lib_red_release(void)
{
    if(lib_red_held&&!lib_red_cancel&&!lib_red_completed&&CYCLES()-lib_red_at<160000000u)lib.cmd=LC_CLOSE;
    lib_red_stop();lib_red_completed=0;
}
static void lib_red_service(void)
{
    if(!lib.on||lib.page!=LP_LIST||lib.job||lib.dropping||(lib_red_idx>=0&&(lib_source||lib.sel>=lib.n||lib.e[lib.sel].idx!=lib_red_idx)))lib_red_stop();
    if(!lib_red_held||lib_red_cancel){if(lib_red_popup){op1_save_clock_show(0,-1,-1);lib_red_popup=0;}return;}
    uint32_t elapsed=CYCLES()-lib_red_at;
    if(elapsed<160000000u||lib_red_idx<0)return;
    if(elapsed>=800000000u){
        lib_red_held=0;lib_red_completed=1;lib_red_popup=0;op1_save_clock_word("DELETING");
        op1_save_clock_show(0,-1,lib_delete()?-2:-3);return;
    }
    lib_red_popup=1;op1_save_clock_word("DELETING");
    op1_save_clock_show(0,-1,320-(int)((elapsed-160000000u)/2000000u));
}
static void lib_open_req(int cmd) { lib.cmd = (uint8_t)cmd; }
static int lib_input(int code, int pressed, int sh)
{
    const int ours=(code>=0x06&&code<=0x0C)||(code>=0x21&&code<=0x25)||(code>=0x2D&&code<=0x2F)||(code>=0x3B&&code<=0x3E);
    if (!ours) return 0;
    if (!pressed || blue_cursor!=lib_source || navigating || edit_request || lib.job || lib.cmd || lib.dropping) return 1;
    if (lib.page==LP_DELETE) {
        if (code==0x3C || code==0x06) lib_open_req(LC_DEL);
        else if(code==0x3E || code==0x09) lib.page=LP_LIST;
        return 1;
    }
    if (lib.page==LP_RENAME) {
        if (code==0x3C) lib_open_req(LC_REN_COMMIT);
        else if (code==0x3E || code==0x09) lib.page=LP_LIST;
        else if (code==0x3D) {lib_edit_name[0]=0;lib_ren_cursor=0;}
        return 1;
    }
    if(code==0x3E&&!sh){lib_red_press();return 1;}
    if (code==0x2F || code==0x09) {lib_pv_stop();lib_open_req(LC_CLOSE);return 1;}
    if (code==0x3B) {lib_show_size=(lib_show_size+1)%3;op1_screen_redraw();return 1;}
    if (code==0x3D) {request_source(0);return 1;}
    if (code==0x0B) {lib_pv_stop();lib_open_req(LC_DROP);return 1;}
    if (code==0x0C) return 1;
    if (!lib.n || lib.sel>=lib.n) return 1;
    if(lib_source){
        if(lib.e[lib.sel].len<=0){
            if(code==0x3C&&!sh)request_source(4);
            return 1;
        }
        if(code==0x3C&&sh){lib_pv_stop();lib_open_req(LC_DUP);return 1;}
        if(code!=0x22&&code!=0x23&&code!=0x0A&&code!=0x06)return 1;
    }
    if (code==0x22) { if(!lib.pv)lib_pv_start();else lib.pv=lib.pv==1?2:1;return 1;}
    if (code==0x23) {lib_pv_stop();return 1;}
    if (code==0x0A || code==0x06) lib_open_req(LC_LOAD);
    else if(code==0x3C || code==0x07) lib_open_req(sh?LC_DUP:LC_REN);
    else if(code==0x3E && sh) {lib_pv_stop();lib.page=LP_DELETE;}
    return 1;
}
static int lib_knob(int knob, int delta)
{
    static int32_t acc[4];
    if (knob<0 || knob>3) return 0;
    if(lib_red_held)lib_red_stop();
    // The cursor belongs to the encoder. A slow file scan can only
    // publish its own list, never overwrite a newer encoder selection.
    if(knob==0&&(opening_list||lib.page==LP_LIST)&&!edit_request&&!lib.job&&!lib.dropping){
        if(!delta)return 1;
        // Respond to the first partial turn. Suppress the remaining
        // packets of that detent, but never suppress a reversal.
        static uint32_t lastBlue;
        uint32_t now=CYCLES();
        int n=delta/1024;
        if(n||delta==1||delta==-1){
            if(!n)n=delta;
            blue_remainder=0;
        }else{
            int dir=delta>0?1:-1;
            if(now-lastBlue>40000000u||dir*blue_remainder<0)blue_remainder=0;
            int available=lt_distance(delta)-lt_distance(blue_remainder);
            if(available>0){n=dir;blue_remainder=dir*(1024-available);}
            else blue_remainder=-dir*available;
        }
        lastBlue=now;
        if(n){
            int dest=clampi((int)blue_cursor+n,0,3);
            if(dest!=blue_cursor){lib.pv=0;blue_cursor=(uint8_t)dest;op1_screen_redraw();}
        }
        return 1;
    }
    if ((acc[knob]>0&&delta<0)||(acc[knob]<0&&delta>0)) acc[knob]=0;
    acc[knob]+=delta;int st=acc[knob]/1024;acc[knob]-=st*1024;
    if (!st || blue_cursor!=lib_source || navigating || edit_request || lib.job || lib.cmd || lib.dropping) return 1;
    if (lib.page==LP_RENAME) {
        int n=0;while(lib_edit_name[n])n++;
        int c=lib_ren_cursor;
        if(knob==0){c+=st;int hi=n<LIB_NAME?n:LIB_NAME-1;lib_ren_cursor=c<0?0:c>hi?hi:c;}
        else if(knob==1){
            const int count=sizeof lib_chars-1;int j=-1;
            if(c<n){j=0;while(j<count-1&&lib_chars[j]!=lib_edit_name[c])j++;}
            j+=st;if(j<0)j=c<n?0:-1;if(j>=count)j=count-1;
            if(j>=0&&c<LIB_NAME){lib_edit_name[c]=lib_chars[j];if(c==n)lib_edit_name[c+1]=0;}
        }else if(knob==3){while(st<0&&c>0){for(int i=c;i<=n;i++)lib_edit_name[i-1]=lib_edit_name[i];c--;n--;st++;}lib_ren_cursor=c;}
        return 1;
    }
    if(lib.page!=LP_LIST)return 1;

    if(knob!=1||!lib.n)return 1;
    int k=lib.sel+st;lib.sel=(uint8_t)(k<0?0:k>=lib.n?lib.n-1:k);lib_pv_stop();lib_pv_start();return 1;
}
static int lib_s_key(int code)                           /* S1 / S2 / S3 with the editor open: 1 */
{
    if (lib.on && lib.page == LP_LIST && !lib.job) return lib_input(code, 1, 0);
    if (lib.job) return 1;
    lib_open_req(code == 0x2D ? LC_LAST : code == 0x2E ? LC_SAVE : LC_LIST);
    return 1;
}

/* ---- lift / drop inside the editor (owner 2026-12-17; op1r's te_fw.c lift / drop, kennel's services underneath) ----
 * Lift: the selection (or the clip as opened) into R246's clipboard through op1_clipboard_write, filled from the tape file over
 * the next passes like a library load; the tape is not touched (op1r's lift was made non-destructive by writing the audio
 * back; here nothing is taken, so there is no undo step either). Drop: R246's own drop (queued, as the tape screen's key
 * does: the kennel hooks report it as OP1_TAPE_DROP, so tape undo keeps it and TAPE + left takes it back, with the stereo
 * link's rules for a pair clipboard; this clipboard is one track, so it lands on this track), at the blue marker (selection)
 * or the head. R246's drop removes the clips it lands on whole: the parts outside the dropped range are put back inside the
 * drop's after report (one undo step). When the tape is drained the window is looked at again, or the editor reopens on the
 * dropped clip when the drop reaches past the window. Only one track: it works on the track the editor was opened on. */
#ifndef OP1_HOST
#define LIB_CLIP_DROP(t, h) ((void (*)(int, int32_t, int))0x0191BEA8)((t), (h), 0)   /* audio_clipboard drop(track, pos, 0) */
#else
int32_t host_lib_drop[3];
#define LIB_CLIP_DROP(t, h) (host_lib_drop[0] = (t), host_lib_drop[1] = (h), host_lib_drop[2]++)
#endif
#define LIB_MINCLIP 0xDC8                    /* R246's shortest clip */
static void lib_lift_start(void)
{
    if (te.t < 0 || te.t==EDIT_TRACK || te_busy() || lib.job || lib.dropping) { op1_toast("busy"); return; }
    int32_t a, b; te_sel_range(&a, &b);
    if (b <= a) return;
    if (b - a >= 0x3C8FE8) { op1_toast("max 90 s"); return; }   /* (the clipboard's 90 s) */
    lib.sa = a; lib.len = b - a; lib.pos = 0; lib.fd = -1; lib.slot = 0; lib.ch = te.t; lib.job = LJ_LIFT;
}
static void lib_drop_done(void)                          /* the tape is drained (or the queue never answered) */
{
    lib.dropping = 0;
    if (te.t < 0) { lib_direct_close(); op1_toast("dropped"); return; }
    op1_toast("dropped");
    if (lib.dpos >= te.a0 && lib.dpos + lib.dlen <= te.a1) te_rescan();
    else { const int t = te.t; lib.on = 0; lib.pv = 0; te_close(); if (te_open(t, lib.dpos)) op1_toast("editor closed"); }
}
static void lib_drop_start(void)
{
    int mask = 0; int32_t len = 0;
    if ((!lib_direct && te.t < 0) || te_busy() || lib.job || lib.dropping || op1_tape_transport()!=OP1_TAPE_STOPPED || op1_tape_stefan()) { op1_toast("busy"); return; }
    int track=lib_direct?op1_tape_track():te.t; if(track<0||track>3)return;
    if (op1_clipboard_info(&mask, &len) != 1 || len <= 0) { op1_toast("nothing to drop"); return; }
    if (mask & (mask - 1)) { op1_toast("all tracks: use the tape"); return; }
    const int32_t pos = lib_direct ? op1_tape_pos_get() : te.s1 > te.s0 ? te.s0 : te.head;
    if (pos < 0 || pos + len > TE_MAXLEN) { op1_toast("no room"); return; }
    lib.nkeep = 0;
    int n = op1_tape_clips_get(track, stage, 512);
    if(n<0){op1_toast("tape busy");return;}if(n>512)n=512;
    for (int i = 0; i < n && lib.nkeep<2; i++) {                        /* only the clips across the two ends keep a part */
        const int32_t a = stage[i].start, b = stage[i].stop;
        if (a < pos && b > pos && pos - a >= LIB_MINCLIP) { lib.keep[lib.nkeep].a = a; lib.keep[lib.nkeep].b = pos; lib.nkeep++; }
        if (lib.nkeep<2 && a < pos + len && b > pos + len && b - pos - len >= LIB_MINCLIP) { lib.keep[lib.nkeep].a = pos + len; lib.keep[lib.nkeep].b = b; lib.nkeep++; }
        
    }
    lib.dtrack = (uint8_t)track; lib.dpos = pos; lib.dlen = len; lib.drop_t0 = CYCLES() | 1; lib.dropping = 1;
    LIB_CLIP_DROP(track, pos);
}
static void lib_edit(int drop, int before)               /* OP1_EV_TAPE_EDIT, main loop: the drop's after report */
{
    if (!drop || before || lib.dropping != 1) return;
    lib.dropping = 2;
    int n = op1_tape_clips_get(lib.dtrack, stage, 512), add = 0;
    if (n < 0) return;
    for (int k = 0; k < lib.nkeep; k++) {
        const te_span p = lib.keep[k]; int hit = 0;
        for (int i = 0; i < n; i++) if (stage[i].start < p.b && stage[i].stop > p.a) hit = 1;
        if (!hit && n < 512) { stage[n].start = p.a; stage[n].stop = p.b; n++; add = 1; }
    }
    if (!add) return;
    for (int i = 1; i < n; i++) for (int k = i; k > 0 && stage[k].start < stage[k - 1].start; k--) { op1_tape_clip x = stage[k]; stage[k] = stage[k - 1]; stage[k - 1] = x; }
    if (op1_tape_clips_set(lib.dtrack, stage, n) < 0) op1_toast("clips not kept");
    else op1_tape_notes_stale(1 << lib.dtrack);
}
static void lib_drained(void) { if (lib.dropping == 2) lib_drop_done(); }

/* ---- main loop ---- */
static void lib_service(void)
{
    lib_red_service();
    navigating=1;
    const int c=lib.cmd;lib.cmd=0;
    const int target=blue_cursor;
    if(lib.on&&lib.page==LP_LIST&&!lib.job&&!lib.dropping&&
       (c==LC_BROWSE||(!c&&target!=lib_source))){
        lib_pv_stop();lib_pv_service();
        browse_scan(target,c==LC_BROWSE&&nav_target==4&&target==lib_source);
        op1_screen_redraw();
    }
    if (lib.dropping && CYCLES() - lib.drop_t0 > 3200000000u) { lib.dropping=0;op1_toast("drop unconfirmed"); }   /* (8 s: the queue never answered) */
    if (c == LC_LIFT) lib_lift_start(); else if (c == LC_DROP) lib_drop_start();
    if (c == LC_LIST || c == LC_LAST) {
        lib_refresh();
        const int last = (int)op1_setting_get(LIB_FEATURE, "cliplib.last", 0);
        int hit = -1; for (int i = 0; i < lib.n; i++) if (lib.e[i].idx == last) hit = i;
        if (c == LC_LAST && hit >= 0) { lib.sel = (uint8_t)hit; lib_load_start(hit); }
        else if (te.t >= 0 || lib_direct) { lib.sel=0; te_stop_key(); lib.page = LP_LIST; lib.pv = 0;
            if(!opening_list)reset_source();
            lib_show_size=1;lib.on=1;opening_list=0;op1_screen_redraw(); }
    } else if (c == LC_SAVE) lib_save_prompt();
    else if (c == LC_PRESET) lib_preset_prompt();
    else if (c == LC_LOAD) lib_load_start(lib.sel);
    else if (c == LC_DEL) lib_delete();
    else if (c == LC_DUP) lib_dup_start();
    else if(c==LC_REN) {
        if(lib.sel<lib.n){lib_pv_stop();lib_ren_idx=lib.e[lib.sel].idx;int k=0;while((lib_edit_name[k]=lib.e[lib.sel].name[k]))k++;lib_ren_cursor=k?k-1:0;lib.page=LP_RENAME;}
    } else if(c==LC_REN_COMMIT){lib.page=LP_LIST;lib_ren_done(lib_edit_name,1);}
    else if (c == LC_CLOSE) { if (lib_direct) lib_direct_close(); else { lib.on = 0; lib.pv = 0; reset_source(); } }
    navigating=0;
    lib_pv_service();
    if (!lib.on && lib.rb_dirty && te.t >= 0 && te.rb) { for (int i = 0; i < TE_RB; i++) te.rb_at[i] = -1; lib.rb_dirty = 0; }
    if (!lib.on && lib.pvfd) { op1_file_close(lib.pvfd - 1); lib.pvfd = 0; }
    if (!lib.job) return;
    int limit=lib.job==LJ_SAVE&&lib_save_track==EDIT_TRACK?2048:TE_STEP;
    const int32_t n = lib.len - lib.pos < limit ? lib.len - lib.pos : limit;
    char p[64];
    if(lib.job==LJ_DUP){
        int ok=1;lib_path(p,lib.idx);
        if(lib.fd<0){op1_file_mkdir(LIB_DIR);lib.fd=op1_file_open(p,OP1_FILE_WRITE|OP1_FILE_CREATE|OP1_FILE_TRUNC);if(lib.fd<0)ok=0;}
        if(ok&&n>0){ok=op1_file_read(lib_dup_fd,lib_direct_rb,n*2)==n*2&&op1_file_write(lib.fd,lib_direct_rb,n*2)==n*2;if(ok)lib.pos+=n;}
        if(!ok||lib.pos>=lib.len){
            op1_file_close(lib_dup_fd);lib_dup_fd=-1;
            if(lib.fd>=0){if(op1_file_close(lib.fd)<0)ok=0;lib.fd=-1;}
            if(ok){char key[16];lib_key(key,lib.idx);op1_setting_set_str(LIB_FEATURE,key,lib_nm);mark_added(lib.idx);reset_source();lib_refresh();for(int i=0;i<lib.n;i++)if(lib.e[i].idx==lib.idx)lib.sel=i;}
            else op1_file_unlink(p);
            lib.job=LJ_NONE;op1_toast(ok?"duplicated":"not duplicated");
        }return;
    }
    if (lib.job == LJ_SAVE) {
        int ok = lib_save_valid();
        if (ok && lib.pos == 0 && lib.fd < 0) {
            op1_file_mkdir(LIB_DIR); lib_path(p, lib.idx);
            lib.fd = op1_file_open(p, OP1_FILE_WRITE | OP1_FILE_CREATE | OP1_FILE_TRUNC);
            if (lib.fd < 0) ok = 0;
        }
        if (ok && n > 0) {
            int16_t *buf = lib_save_direct ? lib_direct_rb : te.buf;
            ok = buf && (lib_save_track==EDIT_TRACK ? lt_render(buf,lib.pos,n)
                : te_io_read(lib_save_track,lib.sa+lib.pos,buf,n));
            ok=ok&&op1_file_write(lib.fd,buf,(int)n*2)==(int)n*2;
            if (ok) lib.pos += n;
        }
        if (!ok || lib.pos >= lib.len) {
            if (lib.fd >= 0) { if (op1_file_close(lib.fd) < 0) ok = 0; lib.fd = -1; }
            if (!ok) { lib_path(p, lib.idx); op1_file_unlink(p); }
            else { char key[16]; lib_key(key, lib.idx); op1_setting_set_str(LIB_FEATURE, key, lib_nm);
                   op1_setting_set(LIB_FEATURE, "cliplib.last", lib.idx); mark_added(lib.idx);lib_refresh(); }
            lib.job = LJ_NONE; lib_save_reset(); op1_toast(ok ? "clip saved" : "not saved");
        }
        return;
    }
    if (lib.job == LJ_LIFT) {                            /* the selection into the clipboard, 32 KB a pass (the tape is not touched) */
        if (lib.pos == 0 && !lib.slot) {
            if (op1_clipboard_write(1 << lib.ch, lib.len) < 0 || !(lib.slot = op1_clipboard_slot(lib.ch))) { lib.job = LJ_NONE; op1_toast("clipboard busy, try again"); return; }
        }
        int ok = 1;
        if (n > 0) {
            ok = te_io_read(lib.ch, lib.sa + lib.pos, lib.slot + lib.pos, (int)n);
            if (ok && te.t >= 0 && ncl > 1) for (int i = 0; i < n; i++) if (!te_covered(lib.sa + lib.pos + i)) lib.slot[lib.pos + i] = 0;   /* cut gaps silent */
            lib.pos += n;
        }
        if (!ok || n <= 0) { lib.job = LJ_NONE; lib.slot = 0; op1_toast(ok ? "lifted" : "not lifted"); }
        return;
    }
    if (lib.job == LJ_PRESET) {                          /* the selection into the sampler's folder, cut gaps silent, then the row */
        char pp[96]; lib_preset_path(pp, lib_nm);
        if (te.t < 0) {
            if (lib.fd >= 0) { op1_file_close(lib.fd); lib.fd = -1; }
            op1_file_unlink(pp); lib.job = LJ_NONE; return;
        }
        if (lib.pos == 0 && lib.fd < 0) {
            op1_file_mkdir("/yaffs2/user/audio"); op1_file_mkdir("/yaffs2/user/audio/preset_synth"); op1_file_mkdir(LIB_PRESET_DIR);
            lib.fd = op1_file_open(pp, OP1_FILE_WRITE | OP1_FILE_CREATE | OP1_FILE_TRUNC);
            if (lib.fd < 0) { lib.job = LJ_NONE; op1_toast("no room"); return; }
        }
        int ok = 1;
        if (n > 0) {
            ok = te_io_read(te.t, lib.sa + lib.pos, te.buf, (int)n);
            for (int i = 0; i < n; i++) if (!te_covered(lib.sa + lib.pos + i)) te.buf[i] = 0;
            ok = ok && op1_file_write(lib.fd, te.buf, (int)n * 2) == (int)n * 2;
            lib.pos += n;
        }
        if (!ok || n <= 0) {
            op1_file_close(lib.fd); lib.fd = -1; lib.job = LJ_NONE;
            const int e = ok ? op1_sampler_preset_add(lib_nm, lib.len) : -1;
            if (e) op1_file_unlink(pp);                  /* (no row: no file) */
            op1_toast(!e ? "saved" : e == 2 ? "no room (sampler)" : e == 5 ? "name taken" : e > 0 ? "not saved" : "no room");
        }
        return;
    }
    /* load: the file into the clipboard (a one-track lift's content). The content is claimed on the first pass and filled
     * 32 KB a pass; the editor swallows lift / drop meanwhile. */
    if (lib.pos == 0 && lib.fd < 0) {
        lib.fd = read_entry(lib.idx);
        if (lib.fd < 0) { lib.job = LJ_NONE; op1_toast("not loaded"); return; }
        if (op1_clipboard_write(1 << lib.ch, lib.len) < 0 || !(lib.slot = op1_clipboard_slot(lib.ch))) {
            op1_file_close(lib.fd); lib.fd = -1; lib.job = LJ_NONE; op1_toast("clipboard busy, try again"); return;
        }
    }
    int ok = 1;
    if (n > 0) { ok = op1_file_read(lib.fd, lib.slot + lib.pos, (int)n * 2) == (int)n * 2; lib.pos += n; }
    if (!ok || n <= 0) {
        op1_file_close(lib.fd); lib.fd = -1; lib.job = LJ_NONE;
        if (ok && lib.idx<=64) { op1_setting_set(LIB_FEATURE, "cliplib.last", lib.idx); }
        op1_toast(ok ? "lifted" : "not loaded");
    }
}
