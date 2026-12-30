#define _POSIX_C_SOURCE 200809L

#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/keysym.h>
#include <pulse/simple.h>
#include <pulse/error.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdint.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <math.h>

#define SCENE_W 640
#define SCENE_H 360
#define AUDIO_RATE 44100
#define AUDIO_CHUNK 512

// Lock-free audio state controlled from Blood (starts muted by default).
static _Atomic float g_lvl_campfire = 0.0f;
static _Atomic float g_lvl_rain = 0.0f;
static _Atomic float g_lvl_wind = 0.0f;
static _Atomic float g_lvl_brown = 0.0f;
static _Atomic float g_master = 0.55f;
static _Atomic int g_muted = 1;
static _Atomic int g_bell_req = 0;
static _Atomic int g_click_req = 0;
static _Atomic int g_audio_stop = 0;

static pthread_t g_audio_thread;
static int g_audio_started = 0;

typedef struct {
    int16_t *samples;
    size_t len;
    size_t pos;
} PcmStem;

static PcmStem g_campfire = {0};
static PcmStem g_rain = {0};
static PcmStem g_wind = {0};
static PcmStem g_brown = {0};
static PcmStem g_bell = {0};

static void load_pcm(PcmStem *stem, const char *rel_path) {
    FILE *f = fopen(rel_path, "rb");
    if (!f) {
        const char *home = getenv("HOME");
        if (home && home[0] != '\0') {
            char alt[1024];
            int n = snprintf(alt, sizeof(alt), "%s/.local/share/vigil/%s", home, rel_path);
            if (n > 0 && (size_t)n < sizeof(alt)) {
                f = fopen(alt, "rb");
            }
        }
    }
    if (!f) {
        return;
    }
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
    stem->pos = 0;
}

static inline float stem_next(PcmStem *s) {
    if (!s->samples || s->len == 0) {
        return 0.0f;
    }
    float v = (float)s->samples[s->pos] / 32768.0f;
    s->pos++;
    if (s->pos >= s->len) {
        s->pos = 0;
    }
    return v;
}

static void *audio_main(void *arg) {
    (void)arg;
    pa_sample_spec ss;
    ss.format = PA_SAMPLE_S16LE;
    ss.rate = AUDIO_RATE;
    ss.channels = 2;

    int err = 0;
    pa_simple *pa = pa_simple_new(NULL, "VIGIL", PA_STREAM_PLAYBACK, NULL, "Ambient Focus", &ss, NULL, NULL, &err);
    if (!pa) {
        return NULL;
    }

    int16_t out[AUDIO_CHUNK * 2];
    int bell_active = 0;
    size_t bell_pos = 0;
    int click_left = 0;

    while (!atomic_load(&g_audio_stop)) {
        if (atomic_exchange(&g_bell_req, 0)) {
            bell_active = 1;
            bell_pos = 0;
        }
        if (atomic_exchange(&g_click_req, 0)) {
            click_left = 480; // ~11ms soft wooden click at 44.1 kHz
        }

        int muted = atomic_load(&g_muted);
        float master = muted ? 0.0f : atomic_load(&g_master);
        float lc = atomic_load(&g_lvl_campfire);
        float lr = atomic_load(&g_lvl_rain);
        float lw = atomic_load(&g_lvl_wind);
        float lb = atomic_load(&g_lvl_brown);

        for (int i = 0; i < AUDIO_CHUNK; i++) {
            float sc = stem_next(&g_campfire) * lc;
            float sr = stem_next(&g_rain) * lr;
            float sw = stem_next(&g_wind) * lw;
            float sb = stem_next(&g_brown) * lb;
            float base = (sc + sr + sw + sb) * 0.62f;

            float bell_v = 0.0f;
            if (bell_active && g_bell.samples && bell_pos < g_bell.len) {
                bell_v = ((float)g_bell.samples[bell_pos] / 32768.0f) * 0.55f;
                bell_pos++;
                if (bell_pos >= g_bell.len) {
                    bell_active = 0;
                }
            }

            float click_v = 0.0f;
            if (click_left > 0) {
                float env = (float)click_left / 480.0f;
                click_v = sinf((float)(480 - click_left) * 0.18f) * env * env * 0.16f;
                click_left--;
            }

            float v = (base + bell_v + click_v) * master;
            if (v > 0.98f) v = 0.98f;
            if (v < -0.98f) v = -0.98f;

            int16_t s16 = (int16_t)(v * 32767.0f);
            out[i * 2] = s16;
            out[i * 2 + 1] = s16;
        }

        if (pa_simple_write(pa, out, sizeof(out), &err) < 0) {
            break;
        }
    }

    pa_simple_drain(pa, &err);
    pa_simple_free(pa);
    return NULL;
}

int32_t vigil_audio_init(void) {
    if (g_audio_started) {
        return 1;
    }
    load_pcm(&g_campfire, "assets/audio/campfire.pcm");
    load_pcm(&g_rain, "assets/audio/rain.pcm");
    load_pcm(&g_wind, "assets/audio/wind.pcm");
    load_pcm(&g_brown, "assets/audio/brown.pcm");
    load_pcm(&g_bell, "assets/audio/bell.pcm");
    atomic_store(&g_audio_stop, 0);
    if (pthread_create(&g_audio_thread, NULL, audio_main, NULL) == 0) {
        g_audio_started = 1;
        return 1;
    }
    return 0;
}

void vigil_audio_shutdown(void) {
    if (!g_audio_started) {
        return;
    }
    atomic_store(&g_audio_stop, 1);
    pthread_join(g_audio_thread, NULL);
    g_audio_started = 0;
    free(g_campfire.samples); g_campfire.samples = NULL; g_campfire.len = 0;
    free(g_rain.samples); g_rain.samples = NULL; g_rain.len = 0;
    free(g_wind.samples); g_wind.samples = NULL; g_wind.len = 0;
    free(g_brown.samples); g_brown.samples = NULL; g_brown.len = 0;
    free(g_bell.samples); g_bell.samples = NULL; g_bell.len = 0;
}

void vigil_audio_set_levels(float campfire, float rain, float wind, float brown, float master, int32_t muted) {
    atomic_store(&g_lvl_campfire, campfire);
    atomic_store(&g_lvl_rain, rain);
    atomic_store(&g_lvl_wind, wind);
    atomic_store(&g_lvl_brown, brown);
    atomic_store(&g_master, master);
    atomic_store(&g_muted, muted ? 1 : 0);
}

void vigil_audio_bell(void) {
    atomic_store(&g_bell_req, 1);
}

void vigil_audio_click(void) {
    atomic_store(&g_click_req, 1);
}

// X11 Window state
static Display *g_dpy = NULL;
static Window g_win = 0;
static GC g_gc = 0;
static Atom g_wm_delete = 0;
static int g_win_w = 960;
static int g_win_h = 540;
static int g_fullscreen = 0;
static uint32_t *g_scaled = NULL;
static size_t g_scaled_cap = 0;
static XImage *g_ximg = NULL;

// Event queue (packed uint32: type<<24 | arg)
// Types: 1=quit, 2=key(ascii/code), 3=mouse_move(x<<12|y), 4=mouse_click(x<<12|y)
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
    if (!g_dpy || !g_win || g_fullscreen == want) return;
    g_fullscreen = want;
    Atom wm_state = XInternAtom(g_dpy, "_NET_WM_STATE", False);
    Atom wm_fs = XInternAtom(g_dpy, "_NET_WM_STATE_FULLSCREEN", False);
    XEvent xev;
    memset(&xev, 0, sizeof(xev));
    xev.type = ClientMessage;
    xev.xclient.window = g_win;
    xev.xclient.message_type = wm_state;
    xev.xclient.format = 32;
    xev.xclient.data.l[0] = g_fullscreen ? 1 : 0;
    xev.xclient.data.l[1] = (long)wm_fs;
    xev.xclient.data.l[2] = 0;
    XSendEvent(g_dpy, DefaultRootWindow(g_dpy), False, SubstructureNotifyMask | SubstructureRedirectMask, &xev);
    XFlush(g_dpy);
}

static void toggle_fullscreen_x11(void) {
    set_fullscreen_x11(!g_fullscreen);
}

int32_t vigil_win_open(int32_t w, int32_t h) {
    g_dpy = XOpenDisplay(NULL);
    if (!g_dpy) {
        return 0;
    }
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
    if (target_w < SCENE_W) target_w = SCENE_W;
    if (target_h < SCENE_H) target_h = SCENE_H;
    int pos_x = scr_w > target_w ? (scr_w - target_w) / 2 : 0;
    int pos_y = scr_h > target_h ? (scr_h - target_h) / 2 : 0;

    g_win_w = target_w;
    g_win_h = target_h;
    g_win = XCreateSimpleWindow(
        g_dpy,
        RootWindow(g_dpy, screen),
        pos_x, pos_y, (unsigned)target_w, (unsigned)target_h, 0,
        BlackPixel(g_dpy, screen),
        BlackPixel(g_dpy, screen)
    );
    XStoreName(g_dpy, g_win, "VIGIL");
    XClassHint *class_hint = XAllocClassHint();
    if (class_hint) {
        class_hint->res_name = (char *)"vigil";
        class_hint->res_class = (char *)"VIGIL";
        XSetClassHint(g_dpy, g_win, class_hint);
        XFree(class_hint);
    }
    XSizeHints *hints = XAllocSizeHints();
    if (hints) {
        hints->flags = PMinSize | PPosition | PSize;
        hints->x = pos_x;
        hints->y = pos_y;
        hints->width = target_w;
        hints->height = target_h;
        hints->min_width = SCENE_W;
        hints->min_height = SCENE_H;
        XSetWMNormalHints(g_dpy, g_win, hints);
        XFree(hints);
    }
    g_wm_delete = XInternAtom(g_dpy, "WM_DELETE_WINDOW", False);
    XSetWMProtocols(g_dpy, g_win, &g_wm_delete, 1);
    XSelectInput(g_dpy, g_win, ExposureMask | StructureNotifyMask | KeyPressMask | ButtonPressMask | PointerMotionMask);
    g_gc = XCreateGC(g_dpy, g_win, 0, NULL);
    XMapWindow(g_dpy, g_win);
    XFlush(g_dpy);
    return 1;
}

void vigil_win_close(void) {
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

void vigil_win_set_fullscreen(int32_t enable) {
    set_fullscreen_x11(enable);
}

void vigil_win_toggle_fullscreen(void) {
    toggle_fullscreen_x11();
}

static inline void map_to_scene(int mx, int my, int *sx, int *sy) {
    float scale_x = (float)g_win_w / (float)SCENE_W;
    float scale_y = (float)g_win_h / (float)SCENE_H;
    float scale = scale_x > scale_y ? scale_x : scale_y;
    float draw_w = (float)SCENE_W * scale;
    float draw_h = (float)SCENE_H * scale;
    float ox = ((float)g_win_w - draw_w) * 0.5f;
    float oy = ((float)g_win_h - draw_h) * 0.5f;
    int x = (int)(((float)mx - ox) / scale);
    int y = (int)(((float)my - oy) / scale);
    if (x < 0) x = 0;
    if (x >= SCENE_W) x = SCENE_W - 1;
    if (y < 0) y = 0;
    if (y >= SCENE_H) y = SCENE_H - 1;
    *sx = x;
    *sy = y;
}

uint64_t vigil_today_ymd(void) {
    time_t now = time(NULL);
    struct tm lt;
    localtime_r(&now, &lt);
    return (uint64_t)(lt.tm_year + 1900) * 10000ULL +
           (uint64_t)(lt.tm_mon + 1) * 100ULL +
           (uint64_t)lt.tm_mday;
}

uint32_t vigil_win_poll_event(void) {
    if (!g_dpy) return (1u << 24);
    while (XPending(g_dpy) > 0) {
        XEvent ev;
        XNextEvent(g_dpy, &ev);
        if (ev.type == ClientMessage && (Atom)ev.xclient.data.l[0] == g_wm_delete) {
            push_ev(1u << 24);
        } else if (ev.type == ConfigureNotify) {
            if (ev.xconfigure.width > 0 && ev.xconfigure.height > 0) {
                g_win_w = ev.xconfigure.width;
                g_win_h = ev.xconfigure.height;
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
            } else if (ks == XK_F11) {
                toggle_fullscreen_x11();
            } else if (n == 1 && (unsigned char)kbuf[0] >= 32 && (unsigned char)kbuf[0] < 127) {
                push_ev((2u << 24) | (uint32_t)(unsigned char)kbuf[0]);
            }
        } else if (ev.type == MotionNotify) {
            int sx = 0, sy = 0;
            map_to_scene(ev.xmotion.x, ev.xmotion.y, &sx, &sy);
            push_ev((3u << 24) | ((uint32_t)sx << 12) | (uint32_t)sy);
        } else if (ev.type == ButtonPress) {
            if (ev.xbutton.button == Button1) {
                int sx = 0, sy = 0;
                map_to_scene(ev.xbutton.x, ev.xbutton.y, &sx, &sy);
                push_ev((4u << 24) | ((uint32_t)sx << 12) | (uint32_t)sy);
            } else if (ev.xbutton.button == Button4) {
                push_ev((2u << 24) | (uint32_t)'+');
            } else if (ev.xbutton.button == Button5) {
                push_ev((2u << 24) | (uint32_t)'-');
            }
        }
    }
    if (g_ev_head == g_ev_tail) {
        return 0;
    }
    uint32_t e = g_evq[g_ev_head];
    g_ev_head = (g_ev_head + 1) % EV_CAP;
    return e;
}

void vigil_win_present(const uint32_t *pixels, size_t count) {
    if (!g_dpy || !g_win || count < (size_t)(SCENE_W * SCENE_H)) return;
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

    // Aspect-fill crisp nearest-neighbor blit
    float sx_f = (float)ww / (float)SCENE_W;
    float sy_f = (float)wh / (float)SCENE_H;
    float scale = sx_f > sy_f ? sx_f : sy_f;
    float ox = ((float)ww - (float)SCENE_W * scale) * 0.5f;
    float oy = ((float)wh - (float)SCENE_H * scale) * 0.5f;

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
        const uint32_t *src_row = pixels + sy * SCENE_W;
        for (int x = 0; x < lim_w; x++) {
            dst_row[x] = src_row[x_lut[x]];
        }
    }

    XPutImage(g_dpy, g_win, g_gc, g_ximg, 0, 0, 0, 0, (unsigned)ww, (unsigned)wh);
    XFlush(g_dpy);
}

void vigil_sleep_ms(int32_t ms) {
    if (ms <= 0) return;
    struct timespec ts;
    ts.tv_sec = ms / 1000;
    ts.tv_nsec = (long)(ms % 1000) * 1000000L;
    nanosleep(&ts, NULL);
}

uint64_t vigil_now_ms(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000ULL + (uint64_t)(ts.tv_nsec / 1000000L);
}
