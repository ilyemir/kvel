#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <mmsystem.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdatomic.h>

#define SCENE_W 640
#define SCENE_H 360
#define AUDIO_RATE 44100
#define AUDIO_CHUNK 512
#define FADE_LEN ((AUDIO_RATE * 420) / 1000)
#define HALF_PI 1.5707963267948966f

static _Atomic float g_tgt_campfire = 0.0f;
static _Atomic float g_tgt_rain = 0.0f;
static _Atomic float g_tgt_wind = 0.0f;
static _Atomic float g_tgt_brown = 0.0f;
static _Atomic float g_master = 0.55f;
static _Atomic float g_duck = 1.0f;
static _Atomic int g_muted = 1;
static _Atomic int g_bell_req = 0;
static _Atomic int g_sfx_req = 0;
static _Atomic int g_audio_stop = 0;

static HANDLE g_audio_thread = NULL;
static int g_audio_started = 0;
static int g_status_owned = 0;

typedef struct {
    int16_t *samples;
    size_t len;
    size_t pos;
    size_t r_off;
} PcmStem;

static PcmStem g_campfire = {0};
static PcmStem g_rain = {0};
static PcmStem g_wind = {0};
static PcmStem g_brown = {0};
static PcmStem g_bell = {0};

static void exe_dir(char *out, size_t out_sz) {
    DWORD n = GetModuleFileNameA(NULL, out, (DWORD)out_sz);
    if (n == 0 || n >= out_sz) {
        out[0] = '\0';
        return;
    }
    char *slash = strrchr(out, '\\');
    if (slash) *slash = '\0';
}

static void build_ipc_paths(char *status_buf, size_t status_sz, char *cmd_buf, size_t cmd_sz) {
    char tmp[MAX_PATH];
    DWORD n = GetTempPathA(sizeof(tmp), tmp);
    if (n == 0 || n >= sizeof(tmp)) {
        strcpy(tmp, ".\\");
    }
    if (status_buf && status_sz > 0) {
        snprintf(status_buf, status_sz, "%skvel-status.json", tmp);
    }
    if (cmd_buf && cmd_sz > 0) {
        snprintf(cmd_buf, cmd_sz, "%skvel.cmd", tmp);
    }
}

static int read_status_pid(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) return -1;
    char buf[1024];
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    buf[n] = '\0';
    const char *p = strstr(buf, "\"pid\"");
    if (!p) return -1;
    p = strchr(p, ':');
    if (!p) return -1;
    return atoi(p + 1);
}

static int is_pid_alive(int pid) {
    if (pid <= 0) return 0;
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, (DWORD)pid);
    if (!h) return 0;
    DWORD code = 0;
    int alive = GetExitCodeProcess(h, &code) && code == STILL_ACTIVE;
    CloseHandle(h);
    return alive;
}

static void cleanup_owned_ipc(void) {
    if (!g_status_owned) return;
    char sp[MAX_PATH], cp[MAX_PATH];
    build_ipc_paths(sp, sizeof(sp), cp, sizeof(cp));
    if (read_status_pid(sp) == (int)GetCurrentProcessId()) {
        DeleteFileA(sp);
        DeleteFileA(cp);
    }
    g_status_owned = 0;
}

static void load_pcm(PcmStem *stem, const char *rel_path, int start_pct) {
    FILE *f = fopen(rel_path, "rb");
    if (!f) {
        char base[MAX_PATH], full[MAX_PATH * 2];
        exe_dir(base, sizeof(base));
        if (base[0] != '\0') {
            snprintf(full, sizeof(full), "%s\\%s", base, rel_path);
            f = fopen(full, "rb");
        }
    }
    if (!f) return;
    fseek(f, 0, SEEK_END);
    long sz = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (sz <= 1) {
        fclose(f);
        return;
    }
    size_t count = (size_t)sz / sizeof(int16_t);
    int16_t *buf = (int16_t *)malloc(count * sizeof(int16_t));
    if (!buf) {
        fclose(f);
        return;
    }
    size_t got = fread(buf, sizeof(int16_t), count, f);
    fclose(f);
    stem->samples = buf;
    stem->len = got;
    stem->pos = got > 0 ? ((got * (size_t)(start_pct % 100)) / 100) : 0;
    stem->r_off = got > 0 ? ((got * 43) / 100) : 0;
}

static inline void stem_next_stereo(PcmStem *s, float *out_l, float *out_r) {
    if (!s->samples || s->len == 0) {
        *out_l = 0.0f;
        *out_r = 0.0f;
        return;
    }
    size_t pos_l = s->pos;
    size_t pos_r = pos_l + s->r_off;
    if (pos_r >= s->len) pos_r -= s->len;
    *out_l = (float)s->samples[pos_l] / 32768.0f;
    *out_r = (float)s->samples[pos_r] / 32768.0f;
    pos_l++;
    if (pos_l >= s->len) pos_l = 0;
    s->pos = pos_l;
}

static inline float stem_fade_val(float a, float b, float t) {
    if (a <= 0.001f && b <= 0.001f) return 0.0f;
    if (a <= 0.001f) return b * sinf(t * HALF_PI);
    if (b <= 0.001f) return a * cosf(t * HALF_PI);
    float s = t * t * (3.0f - 2.0f * t);
    return a + (b - a) * s;
}

#define WO_BUFS 4
static DWORD WINAPI audio_main(LPVOID arg) {
    (void)arg;
    WAVEFORMATEX wf;
    memset(&wf, 0, sizeof(wf));
    wf.wFormatTag = WAVE_FORMAT_PCM;
    wf.nChannels = 2;
    wf.nSamplesPerSec = AUDIO_RATE;
    wf.wBitsPerSample = 16;
    wf.nBlockAlign = 4;
    wf.nAvgBytesPerSec = AUDIO_RATE * 4;

    HWAVEOUT hwo = NULL;
    WAVEHDR hdrs[WO_BUFS];
    int16_t bufs[WO_BUFS][AUDIO_CHUNK * 2];
    memset(hdrs, 0, sizeof(hdrs));
    int next_buf = 0;

    float cur_c = 0.0f, cur_r = 0.0f, cur_w = 0.0f, cur_b = 0.0f;
    float f_from_c = 0.0f, f_from_r = 0.0f, f_from_w = 0.0f, f_from_b = 0.0f;
    float f_to_c = 0.0f, f_to_r = 0.0f, f_to_w = 0.0f, f_to_b = 0.0f;
    int fade_pos = FADE_LEN;
    float cur_amb_gate = 0.0f;

    int bell_active = 0;
    size_t bell_pos = 0;
    int sfx_kind = 0;
    int sfx_pos = 0;
    int sfx_len = 0;
    float sfx_lp = 0.0f;

    while (!atomic_load(&g_audio_stop)) {
        if (atomic_exchange(&g_bell_req, 0)) {
            bell_active = 1;
            bell_pos = 0;
        }
        int new_sfx = atomic_exchange(&g_sfx_req, 0);
        if (new_sfx > 0) {
            sfx_kind = new_sfx;
            sfx_pos = 0;
            sfx_lp = 0.0f;
            if (sfx_kind == 1) sfx_len = 420;
            else if (sfx_kind == 2) sfx_len = 660;
            else if (sfx_kind == 3) sfx_len = 620;
            else if (sfx_kind == 4) sfx_len = 3600;
            else sfx_len = 0;
        }

        int muted = atomic_load(&g_muted);
        float master = atomic_load(&g_master);
        float duck = atomic_load(&g_duck);
        float tc = atomic_load(&g_tgt_campfire);
        float tr = atomic_load(&g_tgt_rain);
        float tw = atomic_load(&g_tgt_wind);
        float tb = atomic_load(&g_tgt_brown);

        if (fabsf(tc - f_to_c) > 0.005f || fabsf(tr - f_to_r) > 0.005f ||
            fabsf(tw - f_to_w) > 0.005f || fabsf(tb - f_to_b) > 0.005f) {
            f_from_c = cur_c; f_from_r = cur_r; f_from_w = cur_w; f_from_b = cur_b;
            f_to_c = tc; f_to_r = tr; f_to_w = tw; f_to_b = tb;
            fade_pos = 0;
        }

        float tgt_gate = muted ? 0.0f : duck;
        int amb_needed = (cur_amb_gate > 0.0005f || tgt_gate > 0.0005f) &&
                         ((cur_c + cur_r + cur_w + cur_b) > 0.0005f ||
                          (f_to_c + f_to_r + f_to_w + f_to_b) > 0.0005f);
        int sfx_needed = (sfx_pos < sfx_len) && (!muted || sfx_kind == 4) && master > 0.001f;
        int bell_needed = bell_active && master > 0.001f;

        if (!amb_needed && !sfx_needed && !bell_needed && fade_pos >= FADE_LEN) {
            cur_amb_gate = 0.0f;
            if (hwo) {
                waveOutReset(hwo);
                for (int b = 0; b < WO_BUFS; b++) {
                    if (hdrs[b].dwFlags & WHDR_PREPARED) {
                        waveOutUnprepareHeader(hwo, &hdrs[b], sizeof(WAVEHDR));
                    }
                }
                waveOutClose(hwo);
                hwo = NULL;
                memset(hdrs, 0, sizeof(hdrs));
                next_buf = 0;
            }
            if (sfx_pos < sfx_len) sfx_pos = sfx_len;
            Sleep(25);
            continue;
        }

        if (!hwo) {
            if (waveOutOpen(&hwo, WAVE_MAPPER, &wf, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) {
                Sleep(120);
                continue;
            }
            memset(hdrs, 0, sizeof(hdrs));
            next_buf = 0;
        }

        WAVEHDR *h = &hdrs[next_buf];
        while ((h->dwFlags & WHDR_PREPARED) && !(h->dwFlags & WHDR_DONE)) {
            if (atomic_load(&g_audio_stop)) break;
            Sleep(4);
        }
        if (atomic_load(&g_audio_stop)) break;
        if (h->dwFlags & WHDR_PREPARED) {
            waveOutUnprepareHeader(hwo, h, sizeof(WAVEHDR));
        }

        int16_t *out = bufs[next_buf];
        for (int i = 0; i < AUDIO_CHUNK; i++) {
            if (fade_pos < FADE_LEN) {
                float t = (float)fade_pos / (float)FADE_LEN;
                cur_c = stem_fade_val(f_from_c, f_to_c, t);
                cur_r = stem_fade_val(f_from_r, f_to_r, t);
                cur_w = stem_fade_val(f_from_w, f_to_w, t);
                cur_b = stem_fade_val(f_from_b, f_to_b, t);
                fade_pos++;
                if (fade_pos >= FADE_LEN) {
                    cur_c = f_to_c; cur_r = f_to_r; cur_w = f_to_w; cur_b = f_to_b;
                }
            }
            cur_amb_gate += (tgt_gate - cur_amb_gate) * 0.00018f;

            float cl, cr, rl, rr, wl, wr, bl, br;
            stem_next_stereo(&g_campfire, &cl, &cr);
            stem_next_stereo(&g_rain, &rl, &rr);
            stem_next_stereo(&g_wind, &wl, &wr);
            stem_next_stereo(&g_brown, &bl, &br);

            float amb_l = (cl * cur_c + rl * cur_r + wl * cur_w + bl * cur_b) * 0.62f * cur_amb_gate;
            float amb_r = (cr * cur_c + rr * cur_r + wr * cur_w + br * cur_b) * 0.62f * cur_amb_gate;

            float bell_v = 0.0f;
            if (bell_active && g_bell.samples && bell_pos < g_bell.len) {
                bell_v = ((float)g_bell.samples[bell_pos] / 32768.0f) * 0.56f;
                bell_pos++;
                if (bell_pos >= g_bell.len) bell_active = 0;
            }

            float sfx_v = 0.0f;
            if (sfx_pos < sfx_len && (!muted || sfx_kind == 4)) {
                float u = (float)sfx_pos / (float)sfx_len;
                float raw = 0.0f;
                float dt = (float)sfx_pos / (float)AUDIO_RATE;
                if (sfx_kind == 1) {
                    float env = (1.0f - u) * (1.0f - u);
                    raw = (sinf(dt * 2136.0f) * 0.7f + sinf(dt * 4900.0f) * 0.3f) * env * 0.14f;
                } else if (sfx_kind == 2) {
                    float e1 = (u < 0.45f) ? sinf((u / 0.45f) * 3.14159265f) : 0.0f;
                    float e2 = (u > 0.32f) ? (1.0f - (u - 0.32f) / 0.68f) : 0.0f;
                    raw = (sinf(dt * 2638.0f) * e1 * 0.7f + sinf(dt * 4021.0f) * e2 * e2) * 0.13f;
                } else if (sfx_kind == 3) {
                    float env = (1.0f - u) * (1.0f - u);
                    float f = 220.0f - 70.0f * u;
                    raw = sinf(dt * f * 6.2831853f) * env * 0.16f;
                } else if (sfx_kind == 4) {
                    float e1 = expf(-dt * 28.0f);
                    float d2 = dt - 0.022f;
                    float e2 = (d2 > 0.0f) ? expf(-d2 * 24.0f) : 0.0f;
                    raw = (sinf(dt * 3317.5f) * e1 * 0.62f + sinf(d2 * 4976.3f) * e2 * 0.52f) * 0.14f;
                }
                sfx_lp += 0.22f * (raw - sfx_lp);
                sfx_v = sfx_lp;
                sfx_pos++;
            }

            float vl = (amb_l + bell_v + sfx_v) * master;
            float vr = (amb_r + bell_v + sfx_v) * master;
            if (vl > 0.98f) vl = 0.98f;
            if (vl < -0.98f) vl = -0.98f;
            if (vr > 0.98f) vr = 0.98f;
            if (vr < -0.98f) vr = -0.98f;
            out[i * 2] = (int16_t)(vl * 32767.0f);
            out[i * 2 + 1] = (int16_t)(vr * 32767.0f);
        }

        memset(h, 0, sizeof(WAVEHDR));
        h->lpData = (LPSTR)out;
        h->dwBufferLength = sizeof(bufs[0]);
        waveOutPrepareHeader(hwo, h, sizeof(WAVEHDR));
        waveOutWrite(hwo, h, sizeof(WAVEHDR));
        next_buf = (next_buf + 1) % WO_BUFS;
    }

    if (hwo) {
        waveOutReset(hwo);
        for (int b = 0; b < WO_BUFS; b++) {
            if (hdrs[b].dwFlags & WHDR_PREPARED) {
                waveOutUnprepareHeader(hwo, &hdrs[b], sizeof(WAVEHDR));
            }
        }
        waveOutClose(hwo);
    }
    return 0;
}

int32_t kvel_audio_init(void) {
    if (g_audio_started) return 1;
    load_pcm(&g_campfire, "assets\\audio\\campfire.pcm", 17);
    load_pcm(&g_rain, "assets\\audio\\rain.pcm", 31);
    load_pcm(&g_wind, "assets\\audio\\wind.pcm", 53);
    load_pcm(&g_brown, "assets\\audio\\brown.pcm", 71);
    load_pcm(&g_bell, "assets\\audio\\bell.pcm", 0);
    atomic_store(&g_audio_stop, 0);
    g_audio_thread = CreateThread(NULL, 0, audio_main, NULL, 0, NULL);
    if (g_audio_thread) {
        g_audio_started = 1;
        return 1;
    }
    return 0;
}

void kvel_audio_shutdown(void) {
    if (!g_audio_started) return;
    atomic_store(&g_audio_stop, 1);
    WaitForSingleObject(g_audio_thread, 2000);
    CloseHandle(g_audio_thread);
    g_audio_thread = NULL;
    g_audio_started = 0;
    free(g_campfire.samples); g_campfire.samples = NULL; g_campfire.len = 0;
    free(g_rain.samples); g_rain.samples = NULL; g_rain.len = 0;
    free(g_wind.samples); g_wind.samples = NULL; g_wind.len = 0;
    free(g_brown.samples); g_brown.samples = NULL; g_brown.len = 0;
    free(g_bell.samples); g_bell.samples = NULL; g_bell.len = 0;
}

void kvel_audio_set_levels(float campfire, float rain, float wind, float brown, float master, int32_t muted, float duck) {
    atomic_store(&g_tgt_campfire, campfire);
    atomic_store(&g_tgt_rain, rain);
    atomic_store(&g_tgt_wind, wind);
    atomic_store(&g_tgt_brown, brown);
    atomic_store(&g_master, master);
    atomic_store(&g_muted, muted ? 1 : 0);
    atomic_store(&g_duck, duck);
}

void kvel_audio_bell(void) { atomic_store(&g_bell_req, 1); }
void kvel_audio_sfx(int32_t kind) { atomic_store(&g_sfx_req, kind); }
void kvel_audio_click(void) { atomic_store(&g_sfx_req, 1); }
void kvel_dnd_set(int32_t active) { (void)active; }

uint64_t kvel_os_idle_ms(void) {
    LASTINPUTINFO lii;
    memset(&lii, 0, sizeof(lii));
    lii.cbSize = sizeof(lii);
    if (GetLastInputInfo(&lii)) {
        return (uint64_t)((DWORD)GetTickCount() - lii.dwTime);
    }
    return 0;
}

void kvel_status_write(const uint8_t *json, size_t len) {
    if (!json || len == 0) return;
    char sp[MAX_PATH], tmp[MAX_PATH + 32];
    build_ipc_paths(sp, sizeof(sp), NULL, 0);
    snprintf(tmp, sizeof(tmp), "%s.tmp.%lu", sp, (unsigned long)GetCurrentProcessId());
    FILE *f = fopen(tmp, "wb");
    if (!f) return;
    size_t w = fwrite(json, 1, len, f);
    fclose(f);
    if (w == len && MoveFileExA(tmp, sp, MOVEFILE_REPLACE_EXISTING)) {
        g_status_owned = 1;
    } else {
        DeleteFileA(tmp);
    }
}

void kvel_status_clear(void) { cleanup_owned_ipc(); }
int32_t kvel_get_pid(void) { return (int32_t)GetCurrentProcessId(); }

static HWND g_hwnd = NULL;
static int g_win_w = 960;
static int g_win_h = 540;
static int g_fullscreen = 0;
static int g_win_visible = 1;
static int g_win_dirty = 1;
static WINDOWPLACEMENT g_prev_wp = { sizeof(WINDOWPLACEMENT) };
static uint32_t *g_scaled = NULL;
static size_t g_scaled_cap = 0;
static int g_scaled_w = 0;
static int g_scaled_h = 0;
static int g_has_frame = 0;

static inline int ui_scale_for(int ww, int wh) {
    int sw = ww / 440;
    int sh = wh / 340;
    int s = sw < sh ? sw : sh;
    if (s < 1) s = 1;
    if ((ww + s - 1) / s > 4095) s = (ww + 4094) / 4095;
    if ((wh + s - 1) / s > 4095) s = (wh + 4094) / 4095;
    return s;
}

#define EV_CAP 64
static uint32_t g_evq[EV_CAP];
static int g_ev_head = 0;
static int g_ev_tail = 0;

static void push_ev(uint32_t ev) {
    int next = (g_ev_tail + 1) % EV_CAP;
    if (next != g_ev_head) {
        g_evq[g_ev_tail] = ev;
        g_ev_tail = next;
    }
}

int32_t kvel_win_width(void) { return (int32_t)g_win_w; }
int32_t kvel_win_height(void) { return (int32_t)g_win_h; }

static void map_to_hud(int mx, int my, int *hx, int *hy) {
    int s = ui_scale_for(g_win_w, g_win_h);
    int vw = (g_win_w + s - 1) / s;
    int vh = (g_win_h + s - 1) / s;
    int x = mx / s;
    int y = my / s;
    if (x < 0) x = 0;
    if (x >= vw) x = vw - 1;
    if (y < 0) y = 0;
    if (y >= vh) y = vh - 1;
    *hx = x;
    *hy = y;
}

static void set_fullscreen_win(int enable) {
    int want = enable ? 1 : 0;
    if (!g_hwnd || g_fullscreen == want) return;
    g_fullscreen = want;
    DWORD style = (DWORD)GetWindowLongA(g_hwnd, GWL_STYLE);
    if (g_fullscreen) {
        MONITORINFO mi = { sizeof(mi) };
        if (GetWindowPlacement(g_hwnd, &g_prev_wp) &&
            GetMonitorInfoA(MonitorFromWindow(g_hwnd, MONITOR_DEFAULTTOPRIMARY), &mi)) {
            SetWindowLongA(g_hwnd, GWL_STYLE, style & ~WS_OVERLAPPEDWINDOW);
            SetWindowPos(g_hwnd, HWND_TOP,
                mi.rcMonitor.left, mi.rcMonitor.top,
                mi.rcMonitor.right - mi.rcMonitor.left,
                mi.rcMonitor.bottom - mi.rcMonitor.top,
                SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
        }
    } else {
        SetWindowLongA(g_hwnd, GWL_STYLE, style | WS_OVERLAPPEDWINDOW);
        SetWindowPlacement(g_hwnd, &g_prev_wp);
        SetWindowPos(g_hwnd, NULL, 0, 0, 0, 0,
            SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER | SWP_FRAMECHANGED);
    }
    g_win_dirty = 1;
}

int32_t kvel_ipc_poll_cmd(void) {
    char cp[MAX_PATH];
    build_ipc_paths(NULL, 0, cp, sizeof(cp));
    FILE *f = fopen(cp, "rb");
    if (!f) return 0;
    int ch = fgetc(f);
    fclose(f);
    DeleteFileA(cp);
    int code = (ch >= '1' && ch <= '7') ? (ch - '0') : 0;
    if (code == 6 && g_hwnd) {
        ShowWindow(g_hwnd, SW_RESTORE);
        SetForegroundWindow(g_hwnd);
        g_win_visible = 1;
        g_win_dirty = 1;
    }
    return code;
}

int32_t kvel_ipc_send_cmd(int32_t cmd_code) {
    if (cmd_code < 1 || cmd_code > 7) return 0;
    char sp[MAX_PATH], cp[MAX_PATH], tmp[MAX_PATH + 32];
    build_ipc_paths(sp, sizeof(sp), cp, sizeof(cp));
    int pid = read_status_pid(sp);
    if (!is_pid_alive(pid)) {
        if (pid > 0) DeleteFileA(sp);
        return 0;
    }
    snprintf(tmp, sizeof(tmp), "%s.tmp.%lu", cp, (unsigned long)GetCurrentProcessId());
    FILE *f = fopen(tmp, "wb");
    if (!f) return 0;
    fputc('0' + cmd_code, f);
    fclose(f);
    if (MoveFileExA(tmp, cp, MOVEFILE_REPLACE_EXISTING)) return 1;
    DeleteFileA(tmp);
    return 0;
}

int32_t kvel_cli_print_status(int32_t waybar_json) {
    (void)waybar_json;
    char sp[MAX_PATH];
    build_ipc_paths(sp, sizeof(sp), NULL, 0);
    FILE *f = fopen(sp, "rb");
    if (!f) {
        puts("OFFLINE");
        return 0;
    }
    char buf[2048];
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    buf[n] = '\0';
    int pid = read_status_pid(sp);
    if (!is_pid_alive(pid)) {
        DeleteFileA(sp);
        puts("OFFLINE");
        return 0;
    }
    puts(buf);
    return 1;
}

void kvel_notify(const uint8_t *title, size_t tlen, const uint8_t *body, size_t blen) {
    (void)title; (void)tlen; (void)body; (void)blen;
    MessageBeep(MB_OK);
}

static void blit_dib(HDC hdc) {
    if (!g_has_frame || !g_scaled || g_scaled_w <= 0 || g_scaled_h <= 0 || g_win_w <= 0 || g_win_h <= 0) return;
    BITMAPINFO bmi;
    memset(&bmi, 0, sizeof(bmi));
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = g_scaled_w;
    bmi.bmiHeader.biHeight = -g_scaled_h;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    SetStretchBltMode(hdc, COLORONCOLOR);
    StretchDIBits(hdc, 0, 0, g_win_w, g_win_h, 0, 0, g_scaled_w, g_scaled_h,
        g_scaled, &bmi, DIB_RGB_COLORS, SRCCOPY);
}

static LRESULT CALLBACK wnd_proc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch (msg) {
        case WM_CLOSE:
        case WM_DESTROY:
            push_ev(1u << 24);
            return 0;
        case WM_SIZE:
            g_win_visible = (wp != SIZE_MINIMIZED);
            if (g_win_visible) {
                g_win_w = LOWORD(lp);
                g_win_h = HIWORD(lp);
                g_win_dirty = 1;
            }
            return 0;
        case WM_PAINT: {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            blit_dib(hdc);
            EndPaint(hwnd, &ps);
            return 0;
        }
        case WM_GETMINMAXINFO: {
            MINMAXINFO *mm = (MINMAXINFO *)lp;
            mm->ptMinTrackSize.x = 380;
            mm->ptMinTrackSize.y = 260;
            return 0;
        }
        case WM_KEYDOWN:
            if (wp == VK_F11) set_fullscreen_win(!g_fullscreen);
            else if (wp == VK_ESCAPE) push_ev((2u << 24) | 27u);
            else if (wp == VK_BACK) push_ev((2u << 24) | 8u);
            else if (wp == VK_RETURN) push_ev((2u << 24) | 13u);
            else if (wp == VK_TAB) push_ev((2u << 24) | 9u);
            else if (wp == VK_RIGHT) push_ev((2u << 24) | 128u);
            else if (wp == VK_LEFT) push_ev((2u << 24) | 129u);
            else if (wp == VK_F1) push_ev((2u << 24) | 130u);
            return 0;
        case WM_CHAR:
            if (wp >= 32 && wp < 127) {
                push_ev((2u << 24) | (uint32_t)wp);
            }
            return 0;
        case WM_MOUSEMOVE: {
            int hx = 0, hy = 0;
            map_to_hud((short)LOWORD(lp), (short)HIWORD(lp), &hx, &hy);
            push_ev((3u << 24) | ((uint32_t)hx << 12) | (uint32_t)hy);
            return 0;
        }
        case WM_LBUTTONDOWN: {
            int hx = 0, hy = 0;
            map_to_hud((short)LOWORD(lp), (short)HIWORD(lp), &hx, &hy);
            push_ev((4u << 24) | ((uint32_t)hx << 12) | (uint32_t)hy);
            return 0;
        }
        case WM_MOUSEWHEEL: {
            short delta = GET_WHEEL_DELTA_WPARAM(wp);
            push_ev((2u << 24) | (uint32_t)(delta > 0 ? '+' : '-'));
            return 0;
        }
        default:
            return DefWindowProcW(hwnd, msg, wp, lp);
    }
}

int32_t kvel_win_open(int32_t w, int32_t h) {
    atexit(cleanup_owned_ipc);
    HINSTANCE hi = GetModuleHandleW(NULL);
    WNDCLASSW wc;
    memset(&wc, 0, sizeof(wc));
    wc.lpfnWndProc = wnd_proc;
    wc.hInstance = hi;
    wc.lpszClassName = L"KVELWindowClass";
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)GetStockObject(BLACK_BRUSH);
    wc.hIcon = LoadIconW(hi, MAKEINTRESOURCEW(1));
    RegisterClassW(&wc);

    int scr_w = GetSystemMetrics(SM_CXSCREEN);
    int scr_h = GetSystemMetrics(SM_CYSCREEN);
    int tw = (scr_w * 75) / 100;
    int th = (tw * 9) / 16;
    if (th > (scr_h * 75) / 100) {
        th = (scr_h * 75) / 100;
        tw = (th * 16) / 9;
    }
    if (tw < w) tw = w;
    if (th < h) th = h;
    if (tw < 380) tw = 380;
    if (th < 260) th = 260;

    RECT rc = { 0, 0, tw, th };
    AdjustWindowRect(&rc, WS_OVERLAPPEDWINDOW, FALSE);
    int ow = rc.right - rc.left;
    int oh = rc.bottom - rc.top;
    int px = scr_w > ow ? (scr_w - ow) / 2 : 0;
    int py = scr_h > oh ? (scr_h - oh) / 2 : 0;

    g_win_w = tw;
    g_win_h = th;
    g_win_visible = 1;
    g_win_dirty = 1;
    g_hwnd = CreateWindowExW(
        0, L"KVELWindowClass", L"KVEL",
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        px, py, ow, oh,
        NULL, NULL, hi, NULL
    );
    if (!g_hwnd) return 0;
    ShowWindow(g_hwnd, SW_SHOW);
    UpdateWindow(g_hwnd);
    return 1;
}

void kvel_win_close(void) {
    free(g_scaled);
    g_scaled = NULL;
    g_scaled_cap = 0;
    g_scaled_w = 0;
    g_scaled_h = 0;
    g_has_frame = 0;
    if (g_hwnd) {
        DestroyWindow(g_hwnd);
        g_hwnd = NULL;
    }
}

void kvel_win_set_fullscreen(int32_t enable) { set_fullscreen_win(enable); }
void kvel_win_toggle_fullscreen(void) { set_fullscreen_win(!g_fullscreen); }
int32_t kvel_win_is_visible(void) { return (g_hwnd && !IsIconic(g_hwnd) && g_win_visible) ? 1 : 0; }
int32_t kvel_win_take_expose(void) {
    int d = g_win_dirty;
    g_win_dirty = 0;
    return d ? 1 : 0;
}

uint32_t kvel_win_poll_event(void) {
    MSG msg;
    while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    if (g_ev_head == g_ev_tail) return 0;
    uint32_t e = g_evq[g_ev_head];
    g_ev_head = (g_ev_head + 1) % EV_CAP;
    return e;
}

void kvel_win_present(
    const uint32_t *scene_px,
    size_t scene_count,
    const uint32_t *hud_px,
    size_t hud_count,
    int32_t hud_w,
    int32_t hud_h
) {
    if (!g_hwnd || !g_win_visible || scene_count < (size_t)(SCENE_W * SCENE_H)) return;
    int ww = g_win_w;
    int wh = g_win_h;
    if (ww <= 0 || wh <= 0) return;

    size_t need = (size_t)ww * (size_t)wh;
    if (need > g_scaled_cap) {
        free(g_scaled);
        g_scaled = (uint32_t *)malloc(need * sizeof(uint32_t));
        g_scaled_cap = g_scaled ? need : 0;
    }
    if (!g_scaled) return;
    g_scaled_w = ww;
    g_scaled_h = wh;

    float sx_f = (float)ww / (float)SCENE_W;
    float sy_f = (float)wh / (float)SCENE_H;
    float scale = sx_f > sy_f ? sx_f : sy_f;
    float ox = ((float)ww - (float)SCENE_W * scale) * 0.5f;
    float oy = ((float)wh - (float)SCENE_H * scale) * 0.62f;

    int x_lut[8192];
    int lim_w = ww < 8192 ? ww : 8192;
    for (int x = 0; x < lim_w; x++) {
        int sx = (int)(((float)x - ox) / scale);
        if (sx < 0) sx = 0;
        if (sx >= SCENE_W) sx = SCENE_W - 1;
        x_lut[x] = sx;
    }

    int prev_sy = -1;
    for (int y = 0; y < wh; y++) {
        int sy = (int)(((float)y - oy) / scale);
        if (sy < 0) sy = 0;
        if (sy >= SCENE_H) sy = SCENE_H - 1;
        uint32_t *dst_row = g_scaled + (size_t)y * (size_t)ww;
        if (sy == prev_sy && y > 0) {
            memcpy(dst_row, dst_row - ww, (size_t)lim_w * sizeof(uint32_t));
            continue;
        }
        prev_sy = sy;
        const uint32_t *src_row = scene_px + sy * SCENE_W;
        for (int x = 0; x < lim_w; x++) {
            dst_row[x] = src_row[x_lut[x]];
        }
    }

    int s = ui_scale_for(ww, wh);
    if (hud_px && hud_w > 0 && hud_h > 0 && hud_count >= (size_t)hud_w * (size_t)hud_h) {
        int lim_hw = hud_w;
        if (lim_hw * s > lim_w) lim_hw = (lim_w + s - 1) / s;
        for (int y = 0; y < wh; y++) {
            int hy = y / s;
            if (hy >= hud_h) break;
            const uint32_t *hrow = hud_px + (size_t)hy * (size_t)hud_w;
            uint32_t *drow = g_scaled + (size_t)y * (size_t)ww;
            for (int hx = 0; hx < lim_hw; hx++) {
                uint32_t hp = hrow[hx];
                if (!hp) continue;
                uint32_t a = hp >> 24;
                if (a == 0) continue;
                int x0 = hx * s;
                int x1 = x0 + s;
                if (x1 > lim_w) x1 = lim_w;
                if (a == 255) {
                    uint32_t col = hp & 0x00FFFFFFu;
                    for (int x = x0; x < x1; x++) drow[x] = col;
                } else {
                    uint32_t ia = 255u - a;
                    uint32_t sr = ((hp >> 16) & 0xFFu) * a;
                    uint32_t sg = ((hp >> 8) & 0xFFu) * a;
                    uint32_t sb = (hp & 0xFFu) * a;
                    for (int x = x0; x < x1; x++) {
                        uint32_t dp = drow[x];
                        uint32_t r = (sr + ((dp >> 16) & 0xFFu) * ia) >> 8;
                        uint32_t g = (sg + ((dp >> 8) & 0xFFu) * ia) >> 8;
                        uint32_t b = (sb + (dp & 0xFFu) * ia) >> 8;
                        drow[x] = (r << 16) | (g << 8) | b;
                    }
                }
            }
        }
    }

    g_has_frame = 1;
    HDC hdc = GetDC(g_hwnd);
    if (hdc) {
        blit_dib(hdc);
        ReleaseDC(g_hwnd, hdc);
    }
}

void kvel_sleep_ms(int32_t ms) {
    if (ms > 0) Sleep((DWORD)ms);
}

uint64_t kvel_now_ms(void) {
    return (uint64_t)GetTickCount64();
}

uint64_t kvel_today_ymd(void) {
    SYSTEMTIME st;
    GetLocalTime(&st);
    return (uint64_t)st.wYear * 10000ULL + (uint64_t)st.wMonth * 100ULL + (uint64_t)st.wDay;
}
