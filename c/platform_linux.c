#define _POSIX_C_SOURCE 200809L

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/keysym.h>
#include <pulse/simple.h>
#include <pulse/error.h>
#include <dlfcn.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <signal.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <math.h>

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

static pthread_t g_audio_thread;
static int g_audio_started = 0;

static volatile sig_atomic_t g_sig_quit = 0;
static int g_status_owned = 0;

static int g_dnd_active = 0;
static int g_prev_gnome_banners = -1;
static int g_prev_dunst_paused = -1;
static int g_prev_mako_dnd = -1;

typedef struct {
    Window window;
    int state;
    int kind;
    unsigned long til_or_since;
    unsigned long idle;
    unsigned long eventMask;
} KvelXssInfo;

typedef int (*xss_query_ext_fn)(Display *, int *, int *);
typedef KvelXssInfo *(*xss_alloc_info_fn)(void);
typedef int (*xss_query_info_fn)(Display *, Drawable, KvelXssInfo *);

static int g_xss_init = 0;
static int g_xss_ok = 0;
static void *g_xss_lib = NULL;
static xss_query_info_fn g_xss_query_info = NULL;
static KvelXssInfo *g_xss_info = NULL;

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

static void build_ipc_paths(char *status_buf, size_t status_sz, char *cmd_buf, size_t cmd_sz) {
    const char *rt = getenv("XDG_RUNTIME_DIR");
    if (rt && rt[0] != '\0') {
        if (status_buf && status_sz > 0) {
            snprintf(status_buf, status_sz, "%s/kvel-status.json", rt);
        }
        if (cmd_buf && cmd_sz > 0) {
            snprintf(cmd_buf, cmd_sz, "%s/kvel.cmd", rt);
        }
    } else {
        unsigned long uid = (unsigned long)getuid();
        if (status_buf && status_sz > 0) {
            snprintf(status_buf, status_sz, "/tmp/kvel-%lu-status.json", uid);
        }
        if (cmd_buf && cmd_sz > 0) {
            snprintf(cmd_buf, cmd_sz, "/tmp/kvel-%lu.cmd", uid);
        }
    }
}

static int cmd_in_path(const char *bin) {
    const char *path = getenv("PATH");
    if (!path || !bin || bin[0] == '\0') return 0;
    const char *p = path;
    char full[1024];
    while (*p) {
        const char *sep = strchr(p, ':');
        size_t len = sep ? (size_t)(sep - p) : strlen(p);
        if (len > 0 && len + strlen(bin) + 2 < sizeof(full)) {
            memcpy(full, p, len);
            full[len] = '/';
            strcpy(full + len + 1, bin);
            if (access(full, X_OK) == 0) return 1;
        }
        if (!sep) break;
        p = sep + 1;
    }
    return 0;
}

static int run_capture(char *const argv[], char *out, size_t out_sz) {
    if (out && out_sz > 0) out[0] = '\0';
    int pfd[2];
    if (pipe(pfd) != 0) return -1;
    pid_t pid = fork();
    if (pid < 0) {
        close(pfd[0]);
        close(pfd[1]);
        return -1;
    }
    if (pid == 0) {
        close(pfd[0]);
        dup2(pfd[1], 1);
        close(pfd[1]);
        int nfd = open("/dev/null", O_RDWR);
        if (nfd >= 0) {
            dup2(nfd, 0);
            dup2(nfd, 2);
            if (nfd > 2) close(nfd);
        }
        execvp(argv[0], argv);
        _exit(127);
    }
    close(pfd[1]);
    size_t got = 0;
    if (out && out_sz > 1) {
        while (got + 1 < out_sz) {
            ssize_t r = read(pfd[0], out + got, out_sz - 1 - got);
            if (r <= 0) break;
            got += (size_t)r;
        }
        out[got] = '\0';
    }
    close(pfd[0]);
    int status = 0;
    if (waitpid(pid, &status, 0) < 0) return -1;
    return WIFEXITED(status) ? WEXITSTATUS(status) : -1;
}

static void run_quiet(char *const argv[]) {
    pid_t pid = fork();
    if (pid < 0) return;
    if (pid == 0) {
        int nfd = open("/dev/null", O_RDWR);
        if (nfd >= 0) {
            dup2(nfd, 0);
            dup2(nfd, 1);
            dup2(nfd, 2);
            if (nfd > 2) close(nfd);
        }
        execvp(argv[0], argv);
        _exit(127);
    }
    waitpid(pid, NULL, 0);
}

void kvel_dnd_set(int32_t active) {
    if (active) {
        if (g_dnd_active) return;
        g_prev_gnome_banners = -1;
        g_prev_dunst_paused = -1;
        g_prev_mako_dnd = -1;
        char buf[256];

        if (cmd_in_path("dunstctl")) {
            char *q[] = {"dunstctl", "is-paused", NULL};
            if (run_capture(q, buf, sizeof(buf)) == 0) {
                g_prev_dunst_paused = (strstr(buf, "true") != NULL) ? 1 : 0;
                if (g_prev_dunst_paused == 0) {
                    char *s[] = {"dunstctl", "set-paused", "true", NULL};
                    run_quiet(s);
                }
            }
        }
        if (cmd_in_path("makoctl")) {
            char *q[] = {"makoctl", "mode", NULL};
            if (run_capture(q, buf, sizeof(buf)) == 0) {
                g_prev_mako_dnd = (strstr(buf, "do-not-disturb") != NULL) ? 1 : 0;
                if (g_prev_mako_dnd == 0) {
                    char *s[] = {"makoctl", "mode", "-a", "do-not-disturb", NULL};
                    run_quiet(s);
                }
            }
        }
        if (cmd_in_path("gsettings")) {
            char *q[] = {"gsettings", "get", "org.gnome.desktop.notifications", "show-banners", NULL};
            if (run_capture(q, buf, sizeof(buf)) == 0 &&
                (strstr(buf, "true") != NULL || strstr(buf, "false") != NULL)) {
                g_prev_gnome_banners = (strstr(buf, "true") != NULL) ? 1 : 0;
                if (g_prev_gnome_banners == 1) {
                    char *s[] = {"gsettings", "set", "org.gnome.desktop.notifications", "show-banners", "false", NULL};
                    run_quiet(s);
                }
            }
        }
        g_dnd_active = 1;
    } else {
        if (!g_dnd_active) return;
        if (g_prev_dunst_paused == 0) {
            char *r[] = {"dunstctl", "set-paused", "false", NULL};
            run_quiet(r);
        }
        if (g_prev_mako_dnd == 0) {
            char *r[] = {"makoctl", "mode", "-r", "do-not-disturb", NULL};
            run_quiet(r);
        }
        if (g_prev_gnome_banners == 1) {
            char *r[] = {"gsettings", "set", "org.gnome.desktop.notifications", "show-banners", "true", NULL};
            run_quiet(r);
        }
        g_prev_gnome_banners = -1;
        g_prev_dunst_paused = -1;
        g_prev_mako_dnd = -1;
        g_dnd_active = 0;
    }
}

static void on_sig_term(int sig) {
    (void)sig;
    g_sig_quit = 1;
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

static void cleanup_owned_ipc(void) {
    if (!g_status_owned) return;
    char sp[512], cp[512];
    build_ipc_paths(sp, sizeof(sp), cp, sizeof(cp));
    int pid = read_status_pid(sp);
    if (pid == (int)getpid()) {
        unlink(sp);
        unlink(cp);
    }
    g_status_owned = 0;
}

static void cleanup_on_exit(void) {
    kvel_dnd_set(0);
    cleanup_owned_ipc();
}

static void install_signal_handlers(void) {
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = on_sig_term;
    sa.sa_flags = SA_RESTART;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
    sigaction(SIGHUP, &sa, NULL);
    sigaction(SIGQUIT, &sa, NULL);
    atexit(cleanup_on_exit);
}

static void load_pcm(PcmStem *stem, const char *rel_path, int start_pct) {
    FILE *f = fopen(rel_path, "rb");
    if (!f) {
        const char *home = getenv("HOME");
        if (home && home[0] != '\0') {
            char alt[1024];
            int n = snprintf(alt, sizeof(alt), "%s/.local/share/kvel/%s", home, rel_path);
            if (n > 0 && (size_t)n < sizeof(alt)) {
                f = fopen(alt, "rb");
            }
        }
    }
    if (!f) {
        char sys_alt[1024];
        int n = snprintf(sys_alt, sizeof(sys_alt), "/usr/share/kvel/%s", rel_path);
        if (n > 0 && (size_t)n < sizeof(sys_alt)) {
            f = fopen(sys_alt, "rb");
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

static void sleep_ms_internal(int ms) {
    if (ms <= 0) return;
    struct timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (long)(ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
}

static void *audio_main(void *arg) {
    (void)arg;
    pa_sample_spec ss;
    ss.format = PA_SAMPLE_S16LE;
    ss.rate = AUDIO_RATE;
    ss.channels = 2;

    pa_simple *pa = NULL;
    int err = 0;
    int16_t out[AUDIO_CHUNK * 2];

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
            f_from_c = cur_c;
            f_from_r = cur_r;
            f_from_w = cur_w;
            f_from_b = cur_b;
            f_to_c = tc;
            f_to_r = tr;
            f_to_w = tw;
            f_to_b = tb;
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
            if (pa) {
                pa_simple_drain(pa, &err);
                pa_simple_free(pa);
                pa = NULL;
            }
            if (sfx_pos < sfx_len) sfx_pos = sfx_len;
            sleep_ms_internal(25);
            continue;
        }

        if (!pa) {
            pa = pa_simple_new(NULL, "KVEL", PA_STREAM_PLAYBACK, NULL, "Ambient Focus", &ss, NULL, NULL, &err);
            if (!pa) {
                sleep_ms_internal(120);
                continue;
            }
        }

        for (int i = 0; i < AUDIO_CHUNK; i++) {
            if (fade_pos < FADE_LEN) {
                float t = (float)fade_pos / (float)FADE_LEN;
                cur_c = stem_fade_val(f_from_c, f_to_c, t);
                cur_r = stem_fade_val(f_from_r, f_to_r, t);
                cur_w = stem_fade_val(f_from_w, f_to_w, t);
                cur_b = stem_fade_val(f_from_b, f_to_b, t);
                fade_pos++;
                if (fade_pos >= FADE_LEN) {
                    cur_c = f_to_c;
                    cur_r = f_to_r;
                    cur_w = f_to_w;
                    cur_b = f_to_b;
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

        if (pa_simple_write(pa, out, sizeof(out), &err) < 0) {
            pa_simple_free(pa);
            pa = NULL;
            sleep_ms_internal(120);
        }
    }

    if (pa) {
        pa_simple_drain(pa, &err);
        pa_simple_free(pa);
    }
    return NULL;
}

int32_t kvel_audio_init(void) {
    if (g_audio_started) return 1;
    load_pcm(&g_campfire, "assets/audio/campfire.pcm", 17);
    load_pcm(&g_rain, "assets/audio/rain.pcm", 31);
    load_pcm(&g_wind, "assets/audio/wind.pcm", 53);
    load_pcm(&g_brown, "assets/audio/brown.pcm", 71);
    load_pcm(&g_bell, "assets/audio/bell.pcm", 0);
    atomic_store(&g_audio_stop, 0);
    if (pthread_create(&g_audio_thread, NULL, audio_main, NULL) == 0) {
        g_audio_started = 1;
        return 1;
    }
    return 0;
}

void kvel_audio_shutdown(void) {
    if (!g_audio_started) return;
    atomic_store(&g_audio_stop, 1);
    pthread_join(g_audio_thread, NULL);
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

void kvel_audio_bell(void) {
    atomic_store(&g_bell_req, 1);
}

void kvel_audio_sfx(int32_t kind) {
    atomic_store(&g_sfx_req, kind);
}

void kvel_audio_click(void) {
    atomic_store(&g_sfx_req, 1);
}

void kvel_status_write(const uint8_t *json, size_t len) {
    if (!json || len == 0) return;
    char sp[512], tmp[528];
    build_ipc_paths(sp, sizeof(sp), NULL, 0);
    snprintf(tmp, sizeof(tmp), "%s.tmp.%d", sp, (int)getpid());
    int fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd < 0) return;
    size_t off = 0;
    while (off < len) {
        ssize_t w = write(fd, json + off, len - off);
        if (w <= 0) break;
        off += (size_t)w;
    }
    close(fd);
    if (off == len && rename(tmp, sp) == 0) {
        g_status_owned = 1;
    } else {
        unlink(tmp);
    }
}

void kvel_status_clear(void) {
    cleanup_owned_ipc();
}

int32_t kvel_get_pid(void) {
    return (int32_t)getpid();
}

static Display *g_dpy = NULL;
static Window g_win = 0;
static GC g_gc = 0;
static Atom g_wm_delete = 0;
static int g_win_w = 960;
static int g_win_h = 540;
static int g_fullscreen = 0;
static int g_win_visible = 1;
static int g_win_dirty = 1;
static uint32_t *g_scaled = NULL;
static size_t g_scaled_cap = 0;
static XImage *g_ximg = NULL;

static void raise_window_x11(void) {
    if (!g_dpy || !g_win) return;
    XMapRaised(g_dpy, g_win);
    Atom net_active = XInternAtom(g_dpy, "_NET_ACTIVE_WINDOW", False);
    XEvent xev;
    memset(&xev, 0, sizeof(xev));
    xev.type = ClientMessage;
    xev.xclient.window = g_win;
    xev.xclient.message_type = net_active;
    xev.xclient.format = 32;
    xev.xclient.data.l[0] = 1;
    xev.xclient.data.l[1] = CurrentTime;
    xev.xclient.data.l[2] = 0;
    XSendEvent(g_dpy, DefaultRootWindow(g_dpy), False, SubstructureNotifyMask | SubstructureRedirectMask, &xev);
    XFlush(g_dpy);
    g_win_visible = 1;
    g_win_dirty = 1;
}

uint64_t kvel_os_idle_ms(void) {
    if (!g_dpy) return 0;
    if (!g_xss_init) {
        g_xss_init = 1;
        g_xss_lib = dlopen("libXss.so.1", RTLD_LAZY);
        if (g_xss_lib) {
            xss_query_ext_fn qext = (xss_query_ext_fn)dlsym(g_xss_lib, "XScreenSaverQueryExtension");
            xss_alloc_info_fn alloc_fn = (xss_alloc_info_fn)dlsym(g_xss_lib, "XScreenSaverAllocInfo");
            xss_query_info_fn qinfo = (xss_query_info_fn)dlsym(g_xss_lib, "XScreenSaverQueryInfo");
            int evb = 0, errb = 0;
            if (qext && alloc_fn && qinfo && qext(g_dpy, &evb, &errb)) {
                g_xss_info = alloc_fn();
                if (g_xss_info) {
                    g_xss_query_info = qinfo;
                    g_xss_ok = 1;
                }
            }
        }
    }
    if (!g_xss_ok || !g_xss_query_info || !g_xss_info) return 0;
    if (g_xss_query_info(g_dpy, DefaultRootWindow(g_dpy), g_xss_info)) {
        return (uint64_t)g_xss_info->idle;
    }
    return 0;
}

int32_t kvel_ipc_poll_cmd(void) {
    char cp[512];
    build_ipc_paths(NULL, 0, cp, sizeof(cp));
    FILE *f = fopen(cp, "rb");
    if (!f) return 0;
    int ch = fgetc(f);
    fclose(f);
    unlink(cp);
    int code = 0;
    if (ch >= '1' && ch <= '7') {
        code = ch - '0';
    }
    if (code == 6) {
        raise_window_x11();
    }
    return code;
}

int32_t kvel_ipc_send_cmd(int32_t cmd_code) {
    if (cmd_code < 1 || cmd_code > 7) return 0;
    char sp[512], cp[512], tmp[528];
    build_ipc_paths(sp, sizeof(sp), cp, sizeof(cp));
    int pid = read_status_pid(sp);
    if (pid <= 1 || kill((pid_t)pid, 0) != 0) {
        if (pid > 0) unlink(sp);
        return 0;
    }
    snprintf(tmp, sizeof(tmp), "%s.tmp.%d", cp, (int)getpid());
    int fd = open(tmp, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (fd < 0) return 0;
    char b = (char)('0' + cmd_code);
    ssize_t w = write(fd, &b, 1);
    close(fd);
    if (w == 1 && rename(tmp, cp) == 0) {
        return 1;
    }
    unlink(tmp);
    return 0;
}

static int json_get_str(const char *json, const char *key, char *out, size_t out_sz) {
    if (out_sz == 0) return 0;
    out[0] = '\0';
    char pat[64];
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    const char *p = strstr(json, pat);
    if (!p) return 0;
    p = strchr(p + strlen(pat), ':');
    if (!p) return 0;
    p++;
    while (*p == ' ' || *p == '\t') p++;
    if (*p != '"') return 0;
    p++;
    size_t i = 0;
    while (*p && *p != '"' && i + 1 < out_sz) {
        if (*p == '\\' && p[1]) p++;
        out[i++] = *p++;
    }
    out[i] = '\0';
    return 1;
}

static long json_get_int(const char *json, const char *key, long def_v) {
    char pat[64];
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    const char *p = strstr(json, pat);
    if (!p) return def_v;
    p = strchr(p + strlen(pat), ':');
    if (!p) return def_v;
    p++;
    while (*p == ' ' || *p == '\t') p++;
    return strtol(p, NULL, 10);
}

static int json_get_bool(const char *json, const char *key) {
    char pat[64];
    snprintf(pat, sizeof(pat), "\"%s\"", key);
    const char *p = strstr(json, pat);
    if (!p) return 0;
    p = strchr(p + strlen(pat), ':');
    if (!p) return 0;
    p++;
    while (*p == ' ' || *p == '\t') p++;
    return strncmp(p, "true", 4) == 0;
}

static void fmt_hm(long secs, char *out, size_t out_sz) {
    long h = secs / 3600;
    long m = (secs % 3600) / 60;
    if (h > 0) snprintf(out, out_sz, "%ldh %ldm", h, m);
    else snprintf(out, out_sz, "%ldm", m);
}

int32_t kvel_cli_print_status(int32_t waybar_json) {
    char sp[512];
    build_ipc_paths(sp, sizeof(sp), NULL, 0);
    FILE *f = fopen(sp, "rb");
    if (!f) {
        if (waybar_json) {
            printf("{\"text\":\"KVEL\",\"alt\":\"offline\",\"tooltip\":\"KVEL is offline (click to launch)\",\"class\":\"offline\",\"percentage\":0}\n");
        } else {
            printf("OFFLINE\n");
        }
        return 0;
    }
    char buf[2048];
    size_t n = fread(buf, 1, sizeof(buf) - 1, f);
    fclose(f);
    buf[n] = '\0';

    int pid = (int)json_get_int(buf, "pid", -1);
    if (pid <= 1 || kill((pid_t)pid, 0) != 0) {
        unlink(sp);
        if (waybar_json) {
            printf("{\"text\":\"KVEL\",\"alt\":\"offline\",\"tooltip\":\"KVEL is offline (click to launch)\",\"class\":\"offline\",\"percentage\":0}\n");
        } else {
            printf("OFFLINE\n");
        }
        return 0;
    }

    char state[32], mode[32], world[32], subj[32], disp[32];
    json_get_str(buf, "state", state, sizeof(state));
    json_get_str(buf, "mode", mode, sizeof(mode));
    json_get_str(buf, "world", world, sizeof(world));
    json_get_str(buf, "subject", subj, sizeof(subj));
    json_get_str(buf, "display", disp, sizeof(disp));
    long progress = json_get_int(buf, "progress", 0);
    long today_s = json_get_int(buf, "today_secs", 0);
    long goal_s = json_get_int(buf, "goal_secs", 10800);
    long streak = json_get_int(buf, "streak", 0);
    int eco = json_get_bool(buf, "eco");

    if (!waybar_json) {
        if (strcmp(state, "focus") == 0) printf("FLOW %s [%s]%s\n", disp, subj, eco ? " ECO" : "");
        else if (strcmp(state, "deep_flow") == 0) printf("DEEP %s [%s]%s\n", disp, subj, eco ? " ECO" : "");
        else if (strcmp(state, "overflow") == 0) printf("OVER %s [%s]%s\n", disp, subj, eco ? " ECO" : "");
        else if (strcmp(state, "break") == 0) printf("BRK %s%s\n", disp, eco ? " ECO" : "");
        else if (strcmp(state, "paused") == 0) printf("PAUSE %s [%s]%s\n", disp, subj, eco ? " ECO" : "");
        else printf("IDLE %s [%s]%s\n", disp, subj, eco ? " ECO" : "");
        return 1;
    }

    char today_hm[32], goal_hm[32];
    fmt_hm(today_s, today_hm, sizeof(today_hm));
    fmt_hm(goal_s, goal_hm, sizeof(goal_hm));

    const char *text_fmt = (strcmp(state, "idle") == 0) ? "KVEL %s" : "%s · %s";
    char text[96];
    if (strcmp(state, "idle") == 0) {
        snprintf(text, sizeof(text), text_fmt, disp);
    } else if (strcmp(state, "break") == 0) {
        snprintf(text, sizeof(text), "BRK %s", disp);
    } else {
        snprintf(text, sizeof(text), text_fmt, disp, subj);
    }
    char cls[64];
    snprintf(cls, sizeof(cls), "%s%s", state, eco ? " eco" : "");
    printf("{\"text\":\"%s\",\"alt\":\"%s\",\"tooltip\":\"KVEL · %s · %s\\nMode: %s · Today: %s / %s · Streak: %ldd%s\",\"class\":\"%s\",\"percentage\":%ld}\n",
           text, state, world, subj, mode, today_hm, goal_hm, streak, eco ? " · ECO" : "", cls, progress);
    return 1;
}

void kvel_notify(const uint8_t *title, size_t tlen, const uint8_t *body, size_t blen) {
    char tbuf[128], bbuf[256];
    size_t tn = tlen < sizeof(tbuf) - 1 ? tlen : sizeof(tbuf) - 1;
    size_t bn = blen < sizeof(bbuf) - 1 ? blen : sizeof(bbuf) - 1;
    if (title && tn > 0) memcpy(tbuf, title, tn);
    tbuf[tn] = '\0';
    if (body && bn > 0) memcpy(bbuf, body, bn);
    bbuf[bn] = '\0';

    pid_t pid = fork();
    if (pid < 0) return;
    if (pid == 0) {
        pid_t inner = fork();
        if (inner < 0) _exit(1);
        if (inner == 0) {
            int null_fd = open("/dev/null", O_RDWR);
            if (null_fd >= 0) {
                dup2(null_fd, 0);
                dup2(null_fd, 1);
                dup2(null_fd, 2);
                if (null_fd > 2) close(null_fd);
            }
            execlp("notify-send", "notify-send", "-a", "KVEL", "-i", "kvel", tbuf, bbuf, (char *)NULL);
            _exit(127);
        }
        _exit(0);
    }
    waitpid(pid, NULL, 0);
}

uint64_t kvel_today_ymd(void) {
    time_t now = time(NULL);
    struct tm lt;
    localtime_r(&now, &lt);
    return (uint64_t)(lt.tm_year + 1900) * 10000ULL +
           (uint64_t)(lt.tm_mon + 1) * 100ULL +
           (uint64_t)lt.tm_mday;
}

uint64_t kvel_ymd_to_epoch_day(uint64_t ymd) {
    int64_t y = (int64_t)(ymd / 10000ULL);
    int64_t m = (int64_t)((ymd / 100ULL) % 100ULL);
    int64_t d = (int64_t)(ymd % 100ULL);
    if (y < 1970 || m < 1 || m > 12 || d < 1 || d > 31) return 0;
    y -= (m <= 2) ? 1 : 0;
    int64_t era = (y >= 0 ? y : y - 399) / 400;
    int64_t yoe = y - era * 400;
    int64_t mp = m + (m > 2 ? -3 : 9);
    int64_t doy = (153 * mp + 2) / 5 + d - 1;
    int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    int64_t days = era * 146097 + doe - 719468;
    return days > 0 ? (uint64_t)days : 0;
}

static const uint32_t g_icon_16[16 * 16] = {
    0xFF242126, 0xFF242126, 0xFF242126, 0xFF242126, 0xFF242126, 0xFF242126, 0xFF242126, 0xFF242126, 0xFF242126, 0xFF242126, 0xFF242126, 0xFF242126, 0xFF242126, 0xFF242126, 0xFF242126, 0xFF242126,
    0xFF242126, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF242126,
    0xFF242126, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFFE85D3F, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF242126,
    0xFF242126, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFFE85D3F, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF242126,
    0xFF242126, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFFE85D3F, 0xFFE85D3F, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF242126,
    0xFF242126, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFFC93B2B, 0xFFE85D3F, 0xFFE85D3F, 0xFFC93B2B, 0xFF0A0A0C, 0xFF0A0A0C, 0xFFF4ECE1, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF242126,
    0xFF242126, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFFC93B2B, 0xFFE85D3F, 0xFFF5B84C, 0xFFF5B84C, 0xFFC93B2B, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF242126,
    0xFF242126, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFFC93B2B, 0xFFE85D3F, 0xFFE85D3F, 0xFFF5B84C, 0xFFF5B84C, 0xFFE85D3F, 0xFFC93B2B, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF242126,
    0xFF242126, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFFC93B2B, 0xFFE85D3F, 0xFFF5B84C, 0xFFF5B84C, 0xFFF5B84C, 0xFFF5B84C, 0xFFC93B2B, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF242126,
    0xFF242126, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFFC93B2B, 0xFFE85D3F, 0xFFF5B84C, 0xFFF4ECE1, 0xFFF5B84C, 0xFFF5B84C, 0xFFC93B2B, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF242126,
    0xFF242126, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFFC93B2B, 0xFFF5B84C, 0xFFF5B84C, 0xFFE85D3F, 0xFFC93B2B, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF242126,
    0xFF242126, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF5A413A, 0xFF0A0A0C, 0xFF0A0A0C, 0xFFC93B2B, 0xFFC93B2B, 0xFFC93B2B, 0xFFC93B2B, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF5A413A, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF242126,
    0xFF242126, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF5A413A, 0xFF3D2C28, 0xFF3D2C28, 0xFF3D2C28, 0xFF3D2C28, 0xFF3D2C28, 0xFF3D2C28, 0xFF5A413A, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF242126,
    0xFF242126, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF261B18, 0xFF261B18, 0xFF5A413A, 0xFF5A413A, 0xFF5A413A, 0xFF5A413A, 0xFF261B18, 0xFF261B18, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF242126,
    0xFF242126, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF0A0A0C, 0xFF242126,
    0xFF242126, 0xFF242126, 0xFF242126, 0xFF242126, 0xFF242126, 0xFF242126, 0xFF242126, 0xFF242126, 0xFF242126, 0xFF242126, 0xFF242126, 0xFF242126, 0xFF242126, 0xFF242126, 0xFF242126, 0xFF242126,
};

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

static void set_fullscreen_x11(int enable) {
    int want = enable ? 1 : 0;
    if (!g_dpy || !g_win) return;
    g_fullscreen = want;
    Atom wm_state = XInternAtom(g_dpy, "_NET_WM_STATE", False);
    Atom wm_fs = XInternAtom(g_dpy, "_NET_WM_STATE_FULLSCREEN", False);
    XEvent xev;
    memset(&xev, 0, sizeof(xev));
    xev.type = ClientMessage;
    xev.xclient.window = g_win;
    xev.xclient.message_type = wm_state;
    xev.xclient.format = 32;
    xev.xclient.data.l[0] = want ? 1 : 0;
    xev.xclient.data.l[1] = (long)wm_fs;
    xev.xclient.data.l[2] = 0;
    XSendEvent(g_dpy, DefaultRootWindow(g_dpy), False, SubstructureNotifyMask | SubstructureRedirectMask, &xev);
    XFlush(g_dpy);
    g_win_dirty = 1;
}

static void toggle_fullscreen_x11(void) {
    if (!g_dpy || !g_win) return;
    g_fullscreen = !g_fullscreen;
    Atom wm_state = XInternAtom(g_dpy, "_NET_WM_STATE", False);
    Atom wm_fs = XInternAtom(g_dpy, "_NET_WM_STATE_FULLSCREEN", False);
    XEvent xev;
    memset(&xev, 0, sizeof(xev));
    xev.type = ClientMessage;
    xev.xclient.window = g_win;
    xev.xclient.message_type = wm_state;
    xev.xclient.format = 32;
    xev.xclient.data.l[0] = 2;
    xev.xclient.data.l[1] = (long)wm_fs;
    xev.xclient.data.l[2] = 0;
    XSendEvent(g_dpy, DefaultRootWindow(g_dpy), False, SubstructureNotifyMask | SubstructureRedirectMask, &xev);
    XFlush(g_dpy);
    g_win_dirty = 1;
}

static inline int ui_scale_for(int ww, int wh) {
    int sw = ww / 440;
    int sh = wh / 340;
    int s = sw < sh ? sw : sh;
    if (s < 1) s = 1;
    if ((ww + s - 1) / s > 4095) s = (ww + 4094) / 4095;
    if ((wh + s - 1) / s > 4095) s = (wh + 4094) / 4095;
    return s;
}

int32_t kvel_win_open(int32_t w, int32_t h) {
    install_signal_handlers();
    g_dpy = XOpenDisplay(NULL);
    if (!g_dpy) return 0;

    int screen = DefaultScreen(g_dpy);
    int scr_w = DisplayWidth(g_dpy, screen);
    int scr_h = DisplayHeight(g_dpy, screen);
    int target_w = (scr_w * 75) / 100;
    int target_h = (target_w * 9) / 16;
    if (target_h > (scr_h * 75) / 100) {
        target_h = (scr_h * 75) / 100;
        target_w = (target_h * 16) / 9;
    }
    if (target_w < w) target_w = w;
    if (target_h < h) target_h = h;
    if (target_w < 380) target_w = 380;
    if (target_h < 260) target_h = 260;
    int pos_x = scr_w > target_w ? (scr_w - target_w) / 2 : 0;
    int pos_y = scr_h > target_h ? (scr_h - target_h) / 2 : 0;

    g_win_w = target_w;
    g_win_h = target_h;
    g_win_visible = 1;
    g_win_dirty = 1;
    g_win = XCreateSimpleWindow(
        g_dpy,
        RootWindow(g_dpy, screen),
        pos_x, pos_y, (unsigned)target_w, (unsigned)target_h, 0,
        BlackPixel(g_dpy, screen),
        BlackPixel(g_dpy, screen)
    );
    XStoreName(g_dpy, g_win, "KVEL");

    XClassHint *class_hint = XAllocClassHint();
    if (class_hint) {
        class_hint->res_name = (char *)"kvel";
        class_hint->res_class = (char *)"KVEL";
        XSetClassHint(g_dpy, g_win, class_hint);
        XFree(class_hint);
    }

    Atom net_pid = XInternAtom(g_dpy, "_NET_WM_PID", False);
    unsigned long my_pid = (unsigned long)getpid();
    XChangeProperty(g_dpy, g_win, net_pid, XA_CARDINAL, 32, PropModeReplace, (unsigned char *)&my_pid, 1);

    Atom net_icon = XInternAtom(g_dpy, "_NET_WM_ICON", False);
    unsigned long icon_prop[2 + 16 * 16];
    icon_prop[0] = 16;
    icon_prop[1] = 16;
    for (int i = 0; i < 16 * 16; i++) {
        icon_prop[2 + i] = (unsigned long)g_icon_16[i];
    }
    XChangeProperty(g_dpy, g_win, net_icon, XA_CARDINAL, 32, PropModeReplace, (unsigned char *)icon_prop, 2 + 16 * 16);

    XSizeHints *hints = XAllocSizeHints();
    if (hints) {
        hints->flags = PMinSize | PPosition | PSize;
        hints->x = pos_x;
        hints->y = pos_y;
        hints->width = target_w;
        hints->height = target_h;
        hints->min_width = 380;
        hints->min_height = 260;
        XSetWMNormalHints(g_dpy, g_win, hints);
        XFree(hints);
    }

    g_wm_delete = XInternAtom(g_dpy, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(g_dpy, g_win, &g_wm_delete, 1);
    XSelectInput(g_dpy, g_win,
        ExposureMask | StructureNotifyMask | VisibilityChangeMask |
        FocusChangeMask | KeyPressMask | ButtonPressMask | PointerMotionMask);
    g_gc = XCreateGC(g_dpy, g_win, 0, NULL);
    XMapWindow(g_dpy, g_win);
    XFlush(g_dpy);
    return 1;
}

void kvel_win_close(void) {
    if (g_xss_info) {
        XFree(g_xss_info);
        g_xss_info = NULL;
    }
    if (g_ximg) {
        g_ximg->data = NULL;
        XDestroyImage(g_ximg);
        g_ximg = NULL;
    }
    free(g_scaled);
    g_scaled = NULL;
    g_scaled_cap = 0;
    if (g_dpy) {
        if (g_gc) XFreeGC(g_dpy, g_gc);
        if (g_win) XDestroyWindow(g_dpy, g_win);
        XCloseDisplay(g_dpy);
        g_dpy = NULL;
    }
}

void kvel_win_set_fullscreen(int32_t enable) {
    set_fullscreen_x11(enable);
}

void kvel_win_toggle_fullscreen(void) {
    toggle_fullscreen_x11();
}

int32_t kvel_win_is_visible(void) {
    return g_win_visible ? 1 : 0;
}

int32_t kvel_win_take_expose(void) {
    int d = g_win_dirty;
    g_win_dirty = 0;
    return d ? 1 : 0;
}

int32_t kvel_win_width(void) {
    return (int32_t)g_win_w;
}

int32_t kvel_win_height(void) {
    return (int32_t)g_win_h;
}

static inline void map_to_hud(int mx, int my, int *hx, int *hy) {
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

uint32_t kvel_win_poll_event(void) {
    if (g_sig_quit) return (1u << 24);
    if (!g_dpy) return (1u << 24);
    while (XPending(g_dpy) > 0) {
        XEvent ev;
        XNextEvent(g_dpy, &ev);
        if (ev.type == ClientMessage && (Atom)ev.xclient.data.l[0] == g_wm_delete) {
            push_ev(1u << 24);
        } else if (ev.type == UnmapNotify) {
            g_win_visible = 0;
        } else if (ev.type == MapNotify) {
            g_win_visible = 1;
            g_win_dirty = 1;
        } else if (ev.type == VisibilityNotify) {
            if (ev.xvisibility.state == VisibilityFullyObscured) {
                g_win_visible = 0;
            } else {
                g_win_visible = 1;
                g_win_dirty = 1;
            }
        } else if (ev.type == Expose) {
            g_win_dirty = 1;
        } else if (ev.type == ConfigureNotify) {
            if (ev.xconfigure.width > 0 && ev.xconfigure.height > 0) {
                if (ev.xconfigure.width != g_win_w || ev.xconfigure.height != g_win_h) {
                    g_win_w = ev.xconfigure.width;
                    g_win_h = ev.xconfigure.height;
                    g_win_dirty = 1;
                }
            }
        } else if (ev.type == KeyPress) {
            char kbuf[8];
            KeySym ks = NoSymbol;
            int n = XLookupString(&ev.xkey, kbuf, (int)sizeof(kbuf) - 1, &ks, NULL);
            if (ks == XK_Escape) {
                push_ev((2u << 24) | 27u);
            } else if (ks == XK_BackSpace) {
                push_ev((2u << 24) | 8u);
            } else if (ks == XK_Return || ks == XK_KP_Enter) {
                push_ev((2u << 24) | 13u);
            } else if (ks == XK_Tab) {
                push_ev((2u << 24) | 9u);
            } else if (ks == XK_Right) {
                push_ev((2u << 24) | 128u);
            } else if (ks == XK_Left) {
                push_ev((2u << 24) | 129u);
            } else if (ks == XK_F1) {
                push_ev((2u << 24) | 130u);
            } else if (ks == XK_F11) {
                toggle_fullscreen_x11();
            } else if (n == 1 && (unsigned char)kbuf[0] >= 32 && (unsigned char)kbuf[0] < 127) {
                push_ev((2u << 24) | (uint32_t)(unsigned char)kbuf[0]);
            }
        } else if (ev.type == MotionNotify) {
            int hx = 0, hy = 0;
            map_to_hud(ev.xmotion.x, ev.xmotion.y, &hx, &hy);
            push_ev((3u << 24) | ((uint32_t)hx << 12) | (uint32_t)hy);
        } else if (ev.type == ButtonPress) {
            if (ev.xbutton.button == Button1) {
                int hx = 0, hy = 0;
                map_to_hud(ev.xbutton.x, ev.xbutton.y, &hx, &hy);
                push_ev((4u << 24) | ((uint32_t)hx << 12) | (uint32_t)hy);
            } else if (ev.xbutton.button == Button4) {
                push_ev((2u << 24) | (uint32_t)'+');
            } else if (ev.xbutton.button == Button5) {
                push_ev((2u << 24) | (uint32_t)'-');
            }
        }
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
    if (!g_dpy || !g_win || !g_win_visible || scene_count < (size_t)(SCENE_W * SCENE_H)) return;
    int ww = g_win_w;
    int wh = g_win_h;
    if (ww <= 0 || wh <= 0) return;

    size_t need = (size_t)ww * (size_t)wh;
    if (need > g_scaled_cap || !g_ximg || g_ximg->width != ww || g_ximg->height != wh) {
        if (g_ximg) {
            g_ximg->data = NULL;
            XDestroyImage(g_ximg);
            g_ximg = NULL;
        }
        if (need > g_scaled_cap) {
            free(g_scaled);
            g_scaled = (uint32_t *)malloc(need * sizeof(uint32_t));
            g_scaled_cap = g_scaled ? need : 0;
        }
        if (!g_scaled) return;
        int screen = DefaultScreen(g_dpy);
        g_ximg = XCreateImage(
            g_dpy,
            DefaultVisual(g_dpy, screen),
            (unsigned)DefaultDepth(g_dpy, screen),
            ZPixmap,
            0,
            (char *)g_scaled,
            (unsigned)ww,
            (unsigned)wh,
            32,
            0
        );
    }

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

    XPutImage(g_dpy, g_win, g_gc, g_ximg, 0, 0, 0, 0, (unsigned)ww, (unsigned)wh);
    XFlush(g_dpy);
}

void kvel_sleep_ms(int32_t ms) {
    sleep_ms_internal(ms);
}

uint64_t kvel_now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000ULL + (uint64_t)(ts.tv_nsec / 1000000L);
}
