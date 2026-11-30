/* fh2-mods\BlowTaxi.dll - Blow Taxi, an FH2 Mod Platform mod (a fork of Horizon Transit, GPL-3.0).

   A courier game in Forza Horizon 2's free roam: take jobs on a burner phone, pick up packages from suppliers and
   drive them to buyers without drawing attention. The game's logic is in src/core/blow.c (no game calls); this
   file connects it to the game through the FH2 Mod Platform, with the same proven pieces as Horizon Transit:
   - the own car's position and speed: the game's car update (hooked through the platform, shared with other mods);
   - the GPS: the game's own sat-nav (navigate / clear, called on the game's thread from the sat-nav's update);
   - the phone: an own see-through window over the game (src/phone_window.c), the HUD layer as the fallback;
   - real game credits: the game's own award and spend functions (checked byte for byte first);
   - keys: the platform's hotkeys (F6 / F7 / F8, rebindable) and the arrow keys while the phone is open.
   Settings and career: <Azimuth folder>\BlowTaxi\BlowTaxi.ini. Every game address is checked against the game's
   bytes before it is used; if one differs, that part stays off and the log says so. */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include <stdlib.h>
#include <string.h>
#include <xmmintrin.h>
#include <math.h>
#include <mmsystem.h>

#include "../third_party/fh2mod/fh2mod.h"
#include "../third_party/fh2mod/fh2mod_hud.h"
#include "core/blow.h"
#include "core/stops.h"
#include "core/cars.h"
#include "core/map.h"
#include "core/gamemap.h"
#include "phone_window.h"
#include "trip_window.h"
#include "phone_draw.h"
#include "sounds.h" /* built in by build.py from sounds/ */

#define MOD_NAME "Blow Taxi"
#define MOD_VERSION "4.0.0"
#define MOD_FOLDER L"BlowTaxi"


/* ------------------------------------------------------------------ game addresses (checked below) */

#define RVA_FORZACAR_VTABLE 0x2C5CB80u
#define RVA_FORZACAR_UPDATE 0x2A9400u
#define CAR_KIND 0x4D08u         /* 0 = the local player's car (fh2game.h) */
#define CAR_DYNAMICS 0x4C08u     /* the car's physics body */
#define CAR_MEDIA_NAME 0x350u    /* the car's media name ("LAM_MiuraP400_67", maybe as a path), as Gripline's logbook
                                    found it in this game (its log: "LOGBOOK: car name found at +0x0350") */
#define RVA_DYNAMICS_VTABLE 0x2EB4BB8u
#define RVA_DYNAMICS_VTABLE_2 0x2EB5E18u
#define DYNAMICS_GET_STATE 0x1B8u /* vtable slot: (body, BodyState *out) */

#define RVA_SATNAV_VTABLE 0x2CC3188u
#define RVA_SATNAV_UPDATE 0x6B4D30u
#define RVA_NAVIGATE_TO_POSITION 0x6B58B0u
#define RVA_CLEAR_DESTINATION 0x6B4400u
#define SATNAV_ACTIVE 0x160u      /* byte: this sat-nav is in use */
#define SATNAV_CONTROL 0x150u

static const unsigned char CAR_UPDATE_BYTES[] = {0x48, 0x8B, 0xC4, 0x48, 0x89, 0x58, 0x18, 0x57, 0x48, 0x81, 0xEC, 0xA0};
static const unsigned char CAR_KIND_BYTES[] = {0x8B, 0x81, 0x08, 0x4D, 0x00, 0x00, 0xC3}; /* game+0xF62280 reads car+0x4D08 */
static const unsigned char SATNAV_UPDATE_BYTES[] = {0x40, 0x57, 0x48, 0x83, 0xEC, 0x40, 0x48, 0xC7, 0x44, 0x24, 0x20, 0xFE};
static const unsigned char NAVIGATE_BYTES[] = {0x80, 0xB9, 0x60, 0x01, 0x00, 0x00, 0x00, 0x74, 0x0C, 0x48, 0x8B,
                                               0x89, 0x50, 0x01, 0x00, 0x00, 0xE9, 0xCB, 0xCE, 0x39, 0x00};
static const unsigned char CLEAR_BYTES[] = {0x80, 0xB9, 0x60, 0x01, 0x00, 0x00, 0x00, 0x74, 0x0C, 0x48, 0x8B,
                                            0x89, 0x50, 0x01, 0x00, 0x00, 0xE9, 0xAB, 0x99, 0x39, 0x00};

/* 0.13: the game's own "award credits" (rcx unused, edx = amount) -> 1 if paid. It takes the active profile
   (global game+0x34B3E18 -> vtable slot 0x50), adds the amount to "Main/Credits" (AddCredits game+0x2CC550 ->
   SetCredits game+0x2F5EF0, capped at 999,999,999, no telemetry with a NULL reason) and to
   "Main/NumCreditsEarned", then has the profile saved (game+0x2F3820). The game's gift and reward handlers call it
   (game+0x9F4950, +0x9F5030, +0xA42780). Its first 64 bytes, calls included, pin it to this exe. */
#define RVA_AWARD_CREDITS 0x9E9120u
static const unsigned char AWARD_CREDITS_BYTES[] = {
    0x40, 0x57, 0x48, 0x83, 0xEC, 0x30, 0x48, 0xC7, 0x44, 0x24, 0x20, 0xFE, 0xFF, 0xFF, 0xFF, 0x48,
    0x89, 0x5C, 0x24, 0x40, 0x8B, 0xFA, 0xE8, 0x35, 0xE1, 0x93, 0xFF, 0x4C, 0x8B, 0x00, 0x48, 0x8B,
    0xC8, 0x41, 0xFF, 0x50, 0x50, 0x48, 0x8B, 0xD8, 0x48, 0x85, 0xC0, 0x74, 0x0A, 0x4C, 0x8B, 0x00,
    0x48, 0x8B, 0xC8, 0x41, 0xFF, 0x50, 0x10, 0x48, 0x89, 0x5C, 0x24, 0x50, 0x48, 0x85, 0xDB, 0x74};
typedef unsigned char (*AwardCreditsFn)(void *unused, int amount);
/* 0.13: the game's own "spend credits" (rcx unused, edx = amount): the profile (global game+0x34ABA60 ->
   game+0x21E070 -> game+0x2DDE80), GetCredits game+0x2DC820, SetCredits(profile, credits - amount, reason 13).
   It doesn't check the balance (the mod does, with the same calls) and doesn't save (the mod then calls the award
   with 0, which only saves). Both byte runs pin the calls to this exe. */
#define RVA_SPEND_CREDITS 0x564800u
#define RVA_PROFILE_GLOBAL 0x34ABA60u
#define RVA_PROFILE_HOLDER 0x21E070u
#define RVA_PROFILE_GET 0x2DDE80u
#define RVA_GET_CREDITS 0x2DC820u
static const unsigned char SPEND_CREDITS_BYTES[] = {
    0x48, 0x89, 0x5C, 0x24, 0x08, 0x57, 0x48, 0x83, 0xEC, 0x40, 0x48, 0x8B, 0x0D, 0x4F, 0x72, 0xF4,
    0x02, 0x8B, 0xFA, 0xE8, 0x58, 0x98, 0xCB, 0xFF, 0x48, 0x8B, 0x08, 0xE8, 0x60, 0x96, 0xD7, 0xFF,
    0x48, 0x8B, 0xD8, 0x48, 0x85, 0xC0, 0x74, 0x3F, 0x48, 0x8B, 0xC8, 0xC6, 0x44, 0x24, 0x20, 0x00,
    0x48, 0xC7, 0x44, 0x24, 0x28, 0xFF, 0xFF, 0xFF, 0xFF, 0xC7, 0x44, 0x24, 0x24, 0xFF, 0xFF, 0xFF};
static const unsigned char SPEND_CREDITS_BYTES_2[] = {
    0xFF, 0xC7, 0x44, 0x24, 0x30, 0x00, 0x00, 0x00, 0x00, 0xC7, 0x44, 0x24, 0x34, 0x0D, 0x00, 0x00,
    0x00, 0xE8, 0xCA, 0x7F, 0xD7, 0xFF, 0x4C, 0x8D, 0x44, 0x24, 0x20, 0x48, 0x8B, 0xCB, 0x2B, 0xC7,
    0x8B, 0xD0, 0xE8, 0x89, 0x16, 0xD9, 0xFF, 0x48};
static const unsigned char GET_CREDITS_BYTES[] = {0x40, 0x53, 0x48, 0x81, 0xEC, 0xA0, 0x00, 0x00, 0x00, 0x48, 0xC7, 0x44, 0x24, 0x20, 0xFE, 0xFF};
typedef void (*SpendCreditsFn)(void *unused, int amount);
typedef void **(*ProfileHolderFn)(void *global);
typedef void *(*ProfileGetFn)(void *holder);
typedef unsigned (*GetCreditsFn)(void *profile);

typedef struct {
    __m128 position, velocity, spin, right, up, forward;
} BodyState;
typedef void (*CarUpdateFn)(void *car, float dt, float frame_dt, unsigned frame);
typedef void *(*SatNavUpdateFn)(void *satnav, float dt);
typedef void *(*GetStateFn)(void *body, BodyState *out);
typedef void (*NavigateFn)(void *satnav, const void *points);
typedef void (*ClearFn)(void *satnav);


/* ------------------------------------------------------------------ state */

static const FH2ModApi *api;
static FH2Mod *mod;
static const FH2HudInterface *hud;
static int hud_added;
static unsigned char *game;

static SRWLOCK lock = SRWLOCK_INIT; /* guards core */
static BtCore core;

static CarUpdateFn original_car_update;
static SatNavUpdateFn original_satnav_update;
static int car_hook_on, nav_hook_on;
static volatile LONG car_samples;

static unsigned nav_applied_serial;
static int nav_we_set;

/* settings */
static wchar_t ini_path[MAX_PATH];
static int opt_siren = 1; /* 2.0: siren and police radio sounds */
static int opt_trip = 2;  /* 3.0: the high's screen effect: off, soft, normal, strong */
static int opt_tele = 1;  /* 3.0: telemetry CSV files for fh2_telemetrie.html */
static wchar_t log_csv_path[MAX_PATH], tele_folder[MAX_PATH]; /* 3.0 */
static int opt_nav = 1, opt_time_limit = 1, opt_language = 0, opt_police = 1, opt_pay = 2, opt_dash = 1, opt_sounds = 2, opt_speed_warn = 1;
static int opt_device = 0, opt_phone_style = TS_THEME_NARCO;
static int opt_dash_right = 410, opt_dash_bottom = 110;
static int opt_cr_scale = 5; /* unused by the core (it pays CR), kept for the copied credits text */
static const int opt_arrow_keys = 1;
static const int pay_percents[5] = {50, 75, 100, 150, 200};
static volatile LONG64 credits_owed, credits_paid, credits_toast, credits_balance = -1, credits_buy_cost;
static volatile LONG credits_dirty, credits_backup, credits_buy_item = -1, credits_buy_done = -1;
/* 3.1: every phone key can be bound to a keyboard key and a controller chord (Pause > MODS > Blow Taxi > keys) */
#define KEYS 8
/* 4.0: the phone opens with LB + D-pad up alone; "previous" moved to LB+RB + D-pad down; "Foot" = Gripline's walk key */
static uint32_t key_vk[KEYS] = {VK_F6, VK_F7, VK_F8, 0, 0, 0, 0, 'F'}, key_mod[KEYS], key_pad[KEYS] = {
    FH2_PAD_LB | FH2_PAD_DPAD_UP, FH2_PAD_LB | FH2_PAD_RB | FH2_PAD_Y, FH2_PAD_LB | FH2_PAD_RB | FH2_PAD_X,
    FH2_PAD_LB | FH2_PAD_RB | FH2_PAD_DPAD_DOWN, FH2_PAD_LB | FH2_PAD_RB | FH2_PAD_B, FH2_PAD_LB | FH2_PAD_RB | FH2_PAD_A,
    FH2_PAD_LB | FH2_PAD_RB | FH2_PAD_DPAD_RIGHT, FH2_PAD_LTHUMB | FH2_PAD_Y};
static const char *const key_names[KEYS] = {"Phone", "Next", "Accept", "Prev", "Back", "TabLeft", "TabRight", "Foot"};
static int opt_difficulty = 1, opt_limits = 2; /* 3.1 */

static volatile LONG want_steps; /* 3.1: clicks on the phone */
static volatile LONG want_tab, want_back, want_toggle, want_next, want_prev, want_accept, want_offer = -1, want_cancel, want_foot, want_wipe;
static volatile LONG phone_is_open;

static FILE *log_file;
static wchar_t empire_path[MAX_PATH]; /* 2.0: BlowTaxi-empire.txt: places, stock, talents, connections, the odometer */
static char empire_text[1024 * 1024]; /* 4.0: every car's career, the market, the dealer prices */


/* ------------------------------------------------------------------ log */

static void log_line(const char *format, ...) {
    char line[512];
    va_list args;
    va_start(args, format);
    vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    if (api && mod) api->log(mod, line);
    if (log_file) {
        SYSTEMTIME now;
        GetLocalTime(&now);
        fprintf(log_file, "%02d:%02d:%02d.%03d %s\n", now.wHour, now.wMinute, now.wSecond, now.wMilliseconds, line);
        fflush(log_file);
    }
}

/* ------------------------------------------------------------------ settings and stats (own INI) */

static int ini_int(const char *section, const char *key, int fallback) {
    char text[64];
    wchar_t wsection[64], wkey[64], wtext[64];
    MultiByteToWideChar(CP_UTF8, 0, section, -1, wsection, 64);
    MultiByteToWideChar(CP_UTF8, 0, key, -1, wkey, 64);
    if (!GetPrivateProfileStringW(wsection, wkey, L"", wtext, 64, ini_path)) return fallback;
    WideCharToMultiByte(CP_UTF8, 0, wtext, -1, text, sizeof(text), NULL, NULL);
    char *end;
    long long v = strtoll(text, &end, 10);
    return end == text ? fallback : (int)v;
}

static long long ini_ll(const char *section, const char *key, long long fallback) {
    wchar_t wsection[64], wkey[64], wtext[64];
    MultiByteToWideChar(CP_UTF8, 0, section, -1, wsection, 64);
    MultiByteToWideChar(CP_UTF8, 0, key, -1, wkey, 64);
    if (!GetPrivateProfileStringW(wsection, wkey, L"", wtext, 64, ini_path)) return fallback;
    wchar_t *end;
    long long v = wcstoll(wtext, &end, 10);
    return end == wtext ? fallback : v;
}

static void ini_put(const char *section, const char *key, const char *value) {
    wchar_t wsection[64], wkey[64], wvalue[128];
    MultiByteToWideChar(CP_UTF8, 0, section, -1, wsection, 64);
    MultiByteToWideChar(CP_UTF8, 0, key, -1, wkey, 64);
    MultiByteToWideChar(CP_UTF8, 0, value, -1, wvalue, 128);
    WritePrivateProfileStringW(wsection, wkey, wvalue, ini_path);
}

static void ini_put_int(const char *section, const char *key, long long value) {
    char text[32];
    snprintf(text, sizeof(text), "%lld", value);
    ini_put(section, key, text);
}


static void load_settings(void) {
    opt_nav = ini_int("Settings", "AutoNavigation", 1) != 0;
    opt_dash = ini_int("Settings", "RidePanel", 1) != 0;
    opt_dash_right = ini_int("Settings", "RidePanelRight", 410);
    opt_dash_bottom = ini_int("Settings", "RidePanelBottom", 110);
    opt_sounds = ini_int("Settings", "Sounds", 2);
    if (opt_sounds < 0 || opt_sounds > 3) opt_sounds = 2;
    opt_speed_warn = ini_int("Settings", "SpeedWarning", 1) != 0;
    opt_siren = ini_int("Settings", "Siren", 1) != 0;
    opt_trip = ini_int("Settings", "TripEffect", 2);
    if (opt_trip < 0 || opt_trip > 3) opt_trip = 2;
    opt_tele = ini_int("Settings", "TelemetryCsv", 1) != 0;
    opt_time_limit = ini_int("Settings", "TimeLimit", 1);
    if (opt_time_limit < 0 || opt_time_limit > 2) opt_time_limit = 1;
    opt_police = ini_int("Settings", "Police", 1);
    if (opt_police < 0 || opt_police > 2) opt_police = 1;
    opt_pay = ini_int("Settings", "Pay", 2);
    if (opt_pay < 0 || opt_pay > 4) opt_pay = 2;
    opt_device = ini_int("Settings", "Device", 0);
    if (opt_device < 0 || opt_device >= TS_DEVICES) opt_device = 0;
    opt_phone_style = ini_int("Settings", "PhoneStyle", TS_THEME_NARCO);
    if (opt_phone_style < 0 || opt_phone_style >= TS_THEMES) opt_phone_style = TS_THEME_NARCO;
    opt_language = ini_int("Settings", "Language", 0);
    if (opt_language < 0 || opt_language > 2) opt_language = 0;
    opt_difficulty = ini_int("Settings", "Difficulty", 1);
    if (opt_difficulty < 0 || opt_difficulty > 3) opt_difficulty = 1;
    opt_limits = ini_int("Settings", "SpeedLimits", 2);
    if (opt_limits < 0 || opt_limits > 3) opt_limits = 2;
    int keys_v4 = ini_int("Keys", "Version", 0) >= 4; /* 4.0: the old phone chord (LB+RB+left) and "previous" (LB+RB+up) move */
    for (int i = 0; i < KEYS; ++i) {
        char k[32];
        snprintf(k, sizeof(k), "%sKey", key_names[i]);
        key_vk[i] = (uint32_t)ini_int("Keys", k, (int)key_vk[i]);
        snprintf(k, sizeof(k), "%sModifiers", key_names[i]);
        key_mod[i] = (uint32_t)ini_int("Keys", k, (int)key_mod[i]);
        snprintf(k, sizeof(k), "%sPad", key_names[i]);
        uint32_t def = key_pad[i];
        key_pad[i] = (uint32_t)ini_int("Keys", k, (int)key_pad[i]);
        if (!keys_v4 && i == 0 && key_pad[i] == (FH2_PAD_LB | FH2_PAD_RB | FH2_PAD_DPAD_LEFT)) key_pad[i] = def;
        if (!keys_v4 && i == 3 && key_pad[i] == (FH2_PAD_LB | FH2_PAD_RB | FH2_PAD_DPAD_UP)) key_pad[i] = def;
    }
}

static void save_settings(void) {
    ini_put_int("Settings", "AutoNavigation", opt_nav);
    ini_put_int("Settings", "RidePanel", opt_dash);
    ini_put_int("Settings", "RidePanelRight", opt_dash_right);
    ini_put_int("Settings", "RidePanelBottom", opt_dash_bottom);
    ini_put_int("Settings", "Sounds", opt_sounds);
    ini_put_int("Settings", "SpeedWarning", opt_speed_warn);
    ini_put_int("Settings", "Siren", opt_siren);
    ini_put_int("Settings", "TripEffect", opt_trip);
    ini_put_int("Settings", "TelemetryCsv", opt_tele);
    ini_put_int("Settings", "TimeLimit", opt_time_limit);
    ini_put_int("Settings", "Police", opt_police);
    ini_put_int("Settings", "Pay", opt_pay);
    ini_put_int("Settings", "Device", opt_device);
    ini_put_int("Settings", "PhoneStyle", opt_phone_style);
    ini_put_int("Settings", "Language", opt_language);
    ini_put_int("Settings", "Difficulty", opt_difficulty);
    ini_put_int("Settings", "SpeedLimits", opt_limits);
    for (int i = 0; i < KEYS; ++i) {
        char k[32];
        snprintf(k, sizeof(k), "%sKey", key_names[i]);
        ini_put_int("Keys", k, key_vk[i]);
        snprintf(k, sizeof(k), "%sModifiers", key_names[i]);
        ini_put_int("Keys", k, key_mod[i]);
        snprintf(k, sizeof(k), "%sPad", key_names[i]);
        ini_put_int("Keys", k, key_pad[i]);
    }
    ini_put_int("Keys", "Version", 4);
}

/* under the lock: the career */
static void load_stats(void) {
    credits_owed = ini_ll("Credits", "Owed", 0);
    if (credits_owed < 0) credits_owed = 0;
    credits_paid = ini_ll("Credits", "Paid", 0);
    core.xp = ini_ll("Career", "XP", 0);
    if (core.xp < 0) core.xp = 0;
    core.level = bt_level_for_xp(core.xp);
    core.wanted = (float)ini_int("Career", "Wanted10", 0) / 10.0f;
    if (core.wanted < 0.0f || core.wanted > 6.0f) core.wanted = 0.0f;
    core.deliveries = ini_int("Career", "Deliveries", 0);
    core.busts = ini_int("Career", "Busts", 0);
    core.escapes = ini_int("Career", "Escapes", 0);
    core.stings_seen = ini_int("Career", "Stings", 0);
    core.clean_runs = ini_int("Career", "GhostRuns", 0);
    core.streak = ini_int("Career", "Streak", 0);
    core.best_streak = ini_int("Career", "BestStreak", 0);
    core.express_done = ini_int("Career", "Express", 0);
    core.cartel_done = ini_int("Career", "Cartel", 0);
    core.earned = ini_ll("Career", "Earned", 0);
    core.best_pay = ini_int("Career", "BestPay", 0);
    core.longest_m = (float)ini_int("Career", "LongestMetres", 0);
    core.km_total = (double)ini_ll("Career", "Metres", 0) / 1000.0;
    core.upgrades = (unsigned)ini_int("Career", "Upgrades", 0) & ((1u << BT_UPGRADES) - 1);
    for (int i = 0; i < BT_DRUGS; ++i) {
        char k[16];
        snprintf(k, sizeof(k), "Grams%d", i);
        core.grams[i] = ini_ll("Career", k, 0);
    }
    wchar_t trust[2 * BT_CONTACTS + 4];
    GetPrivateProfileStringW(L"Career", L"Trust", L"", trust, (DWORD)(sizeof(trust) / sizeof(trust[0])), ini_path);
    for (int i = 0; i < BT_CONTACTS && trust[2 * i] && trust[2 * i + 1]; ++i) {
        wchar_t two[3] = {trust[2 * i], trust[2 * i + 1], 0};
        core.trust[i] = (unsigned char)wcstoul(two, NULL, 16);
    }
}

static void save_stats(const BtCore *c) {
    ini_put_int("Career", "XP", c->xp);
    ini_put_int("Career", "Level", c->level);
    ini_put_int("Career", "Wanted10", (long long)(c->wanted * 10.0f + 0.5f));
    ini_put_int("Career", "Deliveries", c->deliveries);
    ini_put_int("Career", "Busts", c->busts);
    ini_put_int("Career", "Escapes", c->escapes);
    ini_put_int("Career", "Stings", c->stings_seen);
    ini_put_int("Career", "GhostRuns", c->clean_runs);
    ini_put_int("Career", "Streak", c->streak);
    ini_put_int("Career", "BestStreak", c->best_streak);
    ini_put_int("Career", "Express", c->express_done);
    ini_put_int("Career", "Cartel", c->cartel_done);
    ini_put_int("Career", "Earned", c->earned);
    ini_put_int("Career", "BestPay", c->best_pay);
    ini_put_int("Career", "LongestMetres", (long long)c->longest_m);
    ini_put_int("Career", "Metres", (long long)(c->km_total * 1000.0));
    ini_put_int("Career", "Upgrades", c->upgrades);
    for (int i = 0; i < BT_DRUGS; ++i) {
        char k[16];
        snprintf(k, sizeof(k), "Grams%d", i);
        ini_put_int("Career", k, c->grams[i]);
    }
    char trust[2 * BT_CONTACTS + 1];
    for (int i = 0; i < BT_CONTACTS; ++i) snprintf(trust + 2 * i, 3, "%02x", c->trust[i]);
    ini_put("Career", "Trust", trust);
}

static float time_factor(void) { return opt_time_limit == 0 ? 1.4f : opt_time_limit == 2 ? 0.8f : 1.0f; }


/* ------------------------------------------------------------------ the game: the own car */

/* The bytes at game+rva as the game's exe file on disk has them (the PE headers in memory map rva to the
   file offset). Needed because another mod (FH2 ANNA, Gripline, ...) may already have hooked the same
   function, and then memory starts with its jump instead of the game's code. */
static int file_code_is(unsigned rva, const unsigned char *bytes, size_t size) {
    if (!game || !api->game_dir || !api->game_dir[0]) return 0;
    IMAGE_DOS_HEADER *dos = (IMAGE_DOS_HEADER *)game;
    IMAGE_NT_HEADERS64 *nt = (IMAGE_NT_HEADERS64 *)(game + dos->e_lfanew);
    IMAGE_SECTION_HEADER *section = IMAGE_FIRST_SECTION(nt);
    DWORD offset = 0;
    for (unsigned i = 0; i < nt->FileHeader.NumberOfSections; ++i, ++section)
        if (rva >= section->VirtualAddress && rva + size <= section->VirtualAddress + section->SizeOfRawData) {
            offset = rva - section->VirtualAddress + section->PointerToRawData;
            break;
        }
    if (!offset) return 0;
    wchar_t path[MAX_PATH];
    if (_snwprintf(path, MAX_PATH, L"%ls\\forza_durango_release_final.exe", api->game_dir) <= 0) return 0;
    HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, NULL, OPEN_EXISTING, 0, NULL);
    if (file == INVALID_HANDLE_VALUE) return 0;
    unsigned char got[64];
    DWORD read = 0;
    LARGE_INTEGER at;
    at.QuadPart = offset;
    int ok = size <= sizeof(got) && SetFilePointerEx(file, at, NULL, FILE_BEGIN) && ReadFile(file, got, (DWORD)size, &read, NULL) &&
             read == size && memcmp(got, bytes, size) == 0;
    CloseHandle(file);
    return ok;
}

/* The game's code is the one this mod was made for: in memory, or (when another mod's hook jump already sits
   at the start) in the exe file. */
static int code_is(unsigned rva, const unsigned char *bytes, size_t size) {
    if (!game) return 0;
    if (memcmp(game + rva, bytes, size) == 0) return 1;
    int hooked = game[rva] == 0xE9 || (game[rva] == 0xFF && game[rva + 1] == 0x25);
    int ok = hooked && file_code_is(rva, bytes, size);
    log_line(ok ? "game+0x%X: another mod's hook is already there; the exe file has the expected code, so it's shared"
                : "game+0x%X: the code differs from what this mod expects (first byte %02X)", rva, game[rva]);
    return ok;
}

static int readable(const void *p, size_t size) {
    MEMORY_BASIC_INFORMATION info;
    if (!p || !VirtualQuery(p, &info, sizeof(info)) || info.State != MEM_COMMIT) return 0;
    if (info.Protect & (PAGE_NOACCESS | PAGE_GUARD)) return 0;
    return (const unsigned char *)p + size <= (const unsigned char *)info.BaseAddress + info.RegionSize;
}

/* the car's media name at p: plain text, or a pointer to it; a path and an extension are cut off */
static int media_text(const unsigned char *p, char *out, size_t size) {
    if (!readable(p, 48)) return 0;
    size_t n = 0;
    for (size_t k = 0; k < 48; ++k) {
        unsigned char ch = p[k];
        if (!ch) break;
        if (ch < 33 || ch > 126) return 0;
        if (ch == '/' || ch == '\\' || ch == ':') {
            n = 0;
            continue;
        }
        if (ch == '.') break;
        if (n + 1 >= size) return 0;
        out[n++] = (char)ch;
    }
    out[n] = 0;
    return n >= 5 && (out[2] == '_' || out[3] == '_');
}

static int car_media_name(unsigned char *car, char *out, size_t size) {
    if (media_text(car + CAR_MEDIA_NAME, out, size)) return 1;
    if (!readable(car + CAR_MEDIA_NAME, 8)) return 0;
    const unsigned char *p = *(const unsigned char **)(car + CAR_MEDIA_NAME);
    return (uintptr_t)p >= 0x10000 && media_text(p, out, size);
}


static void *named_car;

/* ------------------------------------------------------------------ the game: credits (0.13)

   All money is the game's credits (Marvin: "no fake money"). Every CR the core earns (c->wallet goes up: deliveries, bonuses;
   the core reports) is owed to the player; the game's thread pays it through the game's own
   award (RVA_AWARD_CREDITS) every second or two, so the game keeps the profile, its "total earned" and its save
   consistent. The shop takes the game's credits through the game's own spend (RVA_SPEND_CREDITS) after checking the
   balance. What's owed but not paid yet stays in the INI ([Credits] Owed) for the next start. The saves are backed
   up by the platform at every start (or by the mod into <Azimuth>\\BlowTaxi\\save-backups\\ if that fails). */

#define CREDITS_MAX_AT_ONCE 50000000
static int credits_code = -1;          /* game thread: -1 unchecked, 0 not this game's code, 1 ok */
static ULONGLONG credits_next_ms;
static long long credits_wallet_seen;
static int credits_wallet_known;

/* worker, under the lock: the core earned CR (c->wallet went up) -> credits owed */
static void credits_count(const BtCore *c) {
    if (!credits_wallet_known) {
        credits_wallet_seen = c->wallet;
        credits_wallet_known = 1;
        return;
    }
    long long d = c->wallet - credits_wallet_seen;
    credits_wallet_seen = c->wallet;
    if (d <= 0) return;
    InterlockedAdd64(&credits_owed, d); /* 0.13: the pay is in CR already */
    InterlockedExchange(&credits_dirty, 1);
    if (credits_backup == 0) InterlockedExchange(&credits_backup, 1);
}

static int copy_folder(const wchar_t *from, const wchar_t *to) {
    CreateDirectoryW(to, NULL);
    wchar_t pattern[MAX_PATH];
    if (_snwprintf(pattern, MAX_PATH, L"%ls\\*", from) <= 0) return 0;
    WIN32_FIND_DATAW f;
    HANDLE h = FindFirstFileW(pattern, &f);
    if (h == INVALID_HANDLE_VALUE) return 0;
    int ok = 1;
    do {
        if (!wcscmp(f.cFileName, L".") || !wcscmp(f.cFileName, L"..")) continue;
        wchar_t a[MAX_PATH], b[MAX_PATH];
        if (_snwprintf(a, MAX_PATH, L"%ls\\%ls", from, f.cFileName) <= 0 || _snwprintf(b, MAX_PATH, L"%ls\\%ls", to, f.cFileName) <= 0) {
            ok = 0;
            continue;
        }
        if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) ok &= copy_folder(a, b);
        else ok &= CopyFileW(a, b, FALSE) != 0;
    } while (FindNextFileW(h, &f));
    FindClose(h);
    return ok;
}

/* worker: the mod's own copy of the saves, when the switch went on during a session */
static void credits_backup_step(void) {
    if (credits_backup != 1) return;
    wchar_t from[MAX_PATH], to[MAX_PATH];
    SYSTEMTIME t;
    GetLocalTime(&t);
    int ok = api->azimuth_dir && _snwprintf(from, MAX_PATH, L"%ls\\data\\titles\\1A96545B\\saves", api->azimuth_dir) > 0 &&
             _snwprintf(to, MAX_PATH, L"%ls\\%ls\\save-backups", api->azimuth_dir, MOD_FOLDER) > 0;
    if (ok) {
        CreateDirectoryW(to, NULL);
        size_t n = wcslen(to);
        _snwprintf(to + n, MAX_PATH - n, L"\\%04u%02u%02u-%02u%02u%02u", t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
        ok = GetFileAttributesW(from) != INVALID_FILE_ATTRIBUTES && copy_folder(from, to);
    }
    log_line(ok ? "credits: the saves are backed up to BlowTaxi\\save-backups before the first payout"
                : "credits: the saves could NOT be backed up (no saves folder?) - paying anyway, the game's own save path is used");
    InterlockedExchange(&credits_backup, 2);
}

/* game thread: the game account's balance, -1 if there's no profile */
static long long credits_read(void) {
    void *global = *(void **)(game + RVA_PROFILE_GLOBAL);
    if (!global) return -1;
    void **holder = ((ProfileHolderFn)(game + RVA_PROFILE_HOLDER))(global);
    if (!holder || !*holder) return -1;
    void *profile = ((ProfileGetFn)(game + RVA_PROFILE_GET))(*holder);
    if (!profile) return -1;
    return (long long)((GetCreditsFn)(game + RVA_GET_CREDITS))(profile);
}

/* game thread (the own car's update): read the balance, pay a purchase, pay what's owed */
static void credits_step(void) {
    ULONGLONG now = GetTickCount64();
    if (now < credits_next_ms) return;
    credits_next_ms = now + 1000;
    if (credits_code < 0) {
        credits_code = code_is(RVA_AWARD_CREDITS, AWARD_CREDITS_BYTES, sizeof(AWARD_CREDITS_BYTES)) &&
                       code_is(RVA_SPEND_CREDITS, SPEND_CREDITS_BYTES, sizeof(SPEND_CREDITS_BYTES)) &&
                       code_is(RVA_SPEND_CREDITS + 0x40, SPEND_CREDITS_BYTES_2, sizeof(SPEND_CREDITS_BYTES_2)) &&
                       code_is(RVA_GET_CREDITS, GET_CREDITS_BYTES, sizeof(GET_CREDITS_BYTES));
        log_line(credits_code ? "credits: the game's award and spend (game+0x%X, +0x%X) are as expected - jobs pay credits, the shop takes them"
                              : "credits: the game's award or spend (game+0x%X, +0x%X) is NOT the code this mod knows - no credits, no shop",
                 RVA_AWARD_CREDITS, RVA_SPEND_CREDITS);
    }
    if (!credits_code) return;
    AwardCreditsFn award = (AwardCreditsFn)(game + RVA_AWARD_CREDITS);
    long long balance = credits_read();
    LONG item = credits_buy_item;
    if (item >= 0 && credits_backup == 2) { /* a shop purchase */
        long long cost = credits_buy_cost;
        int ok = balance >= 0 && cost > 0 && cost <= 999999999 && balance >= cost;
        if (ok) {
            ((SpendCreditsFn)(game + RVA_SPEND_CREDITS))(NULL, (int)cost);
            award(NULL, 0); /* only saves the profile */
            long long after = credits_read();
            ok = after >= 0 && after == balance - cost;
            log_line("credits: shop item %ld bought for %lld CR (%lld -> %lld)%s", item, cost, balance, after, ok ? "" : " - the balance isn't as expected");
            ok = after < balance; /* paid is paid */
            balance = after;
        } else log_line("credits: shop item %ld costs %lld CR, the game account has %lld - not bought", item, cost, balance);
        InterlockedExchange64(&credits_balance, balance);
        InterlockedExchange(&credits_buy_item, -1);
        InterlockedExchange(&credits_buy_done, item | (ok ? 1 << 16 : 0));
        return;
    }
    if (credits_owed > 0 && credits_backup == 2) {
        long long owed = credits_owed;
        int amount = owed > CREDITS_MAX_AT_ONCE ? CREDITS_MAX_AT_ONCE : (int)owed;
        if (award(NULL, amount)) {
            InterlockedAdd64(&credits_owed, -amount);
            InterlockedAdd64(&credits_paid, amount);
            InterlockedAdd64(&credits_toast, amount);
            InterlockedExchange(&credits_dirty, 1);
            log_line("credits: %d CR paid to the game's profile", amount);
            balance = credits_read();
            credits_next_ms = now + 2000;
        } else {
            static int said;
            if (!said++) log_line("credits: the game has no active profile yet - trying again");
            credits_next_ms = now + 10000;
        }
    }
    InterlockedExchange64(&credits_balance, balance);
}

/* "12.500" / "12,500" */
static void credits_text(long long v, int german, char *out, size_t size) {
    char digits[32], *o = out;
    snprintf(digits, sizeof(digits), "%lld", v < 0 ? -v : v);
    size_t n = strlen(digits);
    if (v < 0 && size > 1) *o++ = '-';
    for (size_t i = 0; i < n && (size_t)(o - out) + 2 < size; ++i) {
        if (i && (n - i) % 3 == 0) *o++ = german ? '.' : ',';
        *o++ = digits[i];
    }
    *o = 0;
}

/* worker: the pop-up, the INI */
static void credits_worker_step(int german) {
    if (credits_owed > 0 && credits_backup == 0) InterlockedExchange(&credits_backup, 1); /* owed from the last start */
    credits_backup_step();
    LONG64 shown = InterlockedExchange64(&credits_toast, 0);
    if (shown > 0 && api->api_version >= 10) {
        char num[32], sub[96];
        credits_text(shown, german, num, sizeof(num));
        snprintf(sub, sizeof(sub), german ? "+%s CR auf dein Spielkonto" : "+%s CR to your game account", num);
        FH2Toast t;
        memset(&t, 0, sizeof(t));
        t.size = sizeof(t);
        t.title = german ? "Credits gutgeschrieben" : "Credits paid";
        t.subtitle = sub;
        t.icon = FH2_ICON_PAYOUT;
        t.expire_s = 20;
        api->show_toast(mod, &t);
    }
    if (InterlockedExchange(&credits_dirty, 0)) {
        ini_put_int("Credits", "Owed", credits_owed);
        ini_put_int("Credits", "Paid", credits_paid);
    }
}


typedef BOOL(WINAPI *PlaySoundWFn)(LPCWSTR, HMODULE, DWORD);
typedef MMRESULT(WINAPI *WaveOutOpenFn)(LPHWAVEOUT, UINT, LPCWAVEFORMATEX, DWORD_PTR, DWORD_PTR, DWORD);
typedef MMRESULT(WINAPI *WaveOutHdrFn)(HWAVEOUT, LPWAVEHDR, UINT);
typedef MMRESULT(WINAPI *WaveOutFn)(HWAVEOUT);
#define TS_SND_ASYNC 0x0001u     /* mmsystem.h: SND_ASYNC, SND_NODEFAULT, SND_MEMORY */
#define TS_SND_NODEFAULT 0x0002u
#define TS_SND_MEMORY 0x0004u
static PlaySoundWFn play_sound;
static WaveOutOpenFn wo_open;
static WaveOutHdrFn wo_prepare, wo_unprepare, wo_write;
static WaveOutFn wo_reset, wo_close;
static wchar_t sound_folder[MAX_PATH];
static SRWLOCK sfx_lock = SRWLOCK_INIT;

typedef struct {
    unsigned char *wav;  /* the whole file, at its volume */
    WAVEFORMATEX fmt;
    const char *pcm;     /* its "data" chunk */
    DWORD bytes;
} Sfx;
static Sfx sfx[SFX_COUNT];

#define SFX_SLOTS 6
#define SFX_SLOT_WARN 0
typedef struct {
    HWAVEOUT h;
    WAVEFORMATEX fmt;
    WAVEHDR hdr;
    int busy;
} SfxSlot;
static SfxSlot sfx_slot[SFX_SLOTS];
static int sfx_next = 1;

/* a copy of a WAV at the volume (16-bit PCM samples in its "data" chunk scaled), or NULL if it isn't a WAV */
static unsigned char *wav_copy(const unsigned char *src, DWORD size, int volume) {
    if (size <= 44 || size >= 8u << 20 || memcmp(src, "RIFF", 4) || memcmp(src + 8, "WAVE", 4)) return NULL;
    unsigned char *data = (unsigned char *)malloc(size);
    if (!data) return NULL;
    memcpy(data, src, size);
    int format = 0, bits = 0;
    for (DWORD at = 12; at + 8 <= size;) {
        DWORD len = *(DWORD *)(data + at + 4);
        if (!memcmp(data + at, "fmt ", 4) && len >= 16 && at + 8 + 16 <= size) {
            format = *(uint16_t *)(data + at + 8);
            bits = *(uint16_t *)(data + at + 22);
        } else if (!memcmp(data + at, "data", 4) && format == 1 && bits == 16 && volume < 100) {
            int16_t *s = (int16_t *)(data + at + 8);
            DWORD count = (len < size - at - 8 ? len : size - at - 8) / 2;
            for (DWORD i = 0; i < count; ++i) s[i] = (int16_t)(s[i] * volume / 100);
        }
        at += 8 + len + (len & 1);
    }
    return data;
}

/* an own sound file instead of the built-in one (BlowTaxi\sounds\<name>.wav), if there is one */
static unsigned char *load_wav(const wchar_t *path, int volume, DWORD *out_size) {
    HANDLE file = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (file == INVALID_HANDLE_VALUE) return NULL;
    DWORD size = GetFileSize(file, NULL), read = 0;
    unsigned char *raw = size > 44 && size < 8u << 20 ? (unsigned char *)malloc(size) : NULL, *data = NULL;
    if (raw && ReadFile(file, raw, size, &read, NULL) && read == size) data = wav_copy(raw, size, volume);
    free(raw);
    CloseHandle(file);
    if (data) *out_size = size;
    return data;
}

/* the format and the samples of a loaded WAV (for waveOut); 0 if it has none */
static int sfx_parse(Sfx *x, DWORD size) {
    x->pcm = NULL, x->bytes = 0;
    memset(&x->fmt, 0, sizeof(x->fmt));
    int have_fmt = 0;
    for (DWORD at = 12; x->wav && at + 8 <= size;) {
        DWORD len = *(DWORD *)(x->wav + at + 4);
        if (!memcmp(x->wav + at, "fmt ", 4) && len >= 16 && at + 8 + 16 <= size) {
            memcpy(&x->fmt, x->wav + at + 8, 16);
            x->fmt.cbSize = 0;
            have_fmt = x->fmt.wFormatTag == WAVE_FORMAT_PCM;
        } else if (!memcmp(x->wav + at, "data", 4) && have_fmt) {
            x->pcm = (const char *)x->wav + at + 8;
            x->bytes = len < size - at - 8 ? len : size - at - 8;
            return 1;
        }
        at += 8 + len + (len & 1);
    }
    return 0;
}

static void slot_stop(SfxSlot *s) {
    if (s->h && s->busy) {
        wo_reset(s->h);
        wo_unprepare(s->h, &s->hdr, sizeof(WAVEHDR));
    }
    s->busy = 0;
}

/* the volume of a sound in percent: the doors have their own ([Doors] Volume), the rest follows "Sounds" */
static int sfx_volume(int id) {
    (void)id;
    static const int levels[4] = {0, 45, 75, 100};
    return levels[opt_sounds < 0 || opt_sounds > 3 ? 2 : opt_sounds];
}

/* (re)loads every sound at its volume; called at the start and when "Sounds" changes */
static void sounds_load(void) {
    if (!play_sound) {
        HMODULE winmm = LoadLibraryW(L"winmm.dll");
        if (winmm) {
            play_sound = (PlaySoundWFn)(void *)GetProcAddress(winmm, "PlaySoundW");
            wo_open = (WaveOutOpenFn)(void *)GetProcAddress(winmm, "waveOutOpen");
            wo_prepare = (WaveOutHdrFn)(void *)GetProcAddress(winmm, "waveOutPrepareHeader");
            wo_unprepare = (WaveOutHdrFn)(void *)GetProcAddress(winmm, "waveOutUnprepareHeader");
            wo_write = (WaveOutHdrFn)(void *)GetProcAddress(winmm, "waveOutWrite");
            wo_reset = (WaveOutFn)(void *)GetProcAddress(winmm, "waveOutReset");
            wo_close = (WaveOutFn)(void *)GetProcAddress(winmm, "waveOutClose");
            if (!wo_open || !wo_prepare || !wo_unprepare || !wo_write || !wo_reset || !wo_close) wo_open = NULL;
        }
    }
    AcquireSRWLockExclusive(&sfx_lock);
    if (play_sound) play_sound(NULL, NULL, 0); /* the fallback may still play an old copy */
    for (int k = 0; k < SFX_SLOTS; ++k) slot_stop(&sfx_slot[k]); /* nothing may play from a buffer about to be freed */
    for (int i = 0; i < SFX_COUNT; ++i) {
        wchar_t path[MAX_PATH];
        DWORD size = 0;
        Sfx *x = &sfx[i];
        free(x->wav);
        x->wav = NULL;
        int volume = sfx_volume(i);
        if (sound_folder[0] && _snwprintf(path, MAX_PATH, L"%ls\\%ls", sound_folder, ts_sounds[i].file) > 0)
            x->wav = load_wav(path, volume, &size);
        if (x->wav) log_line("sounds: own file %ls", path);
        else x->wav = wav_copy(ts_sounds[i].data, ts_sounds[i].size, volume), size = ts_sounds[i].size;
        sfx_parse(x, size);
    }
    ReleaseSRWLockExclusive(&sfx_lock);
}

/* plays a sound; slot SFX_SLOT_WARN for the speed warning, -1 any free one. Returns 0 if it can't. */
static int sfx_play(int id, int slot) {
    static int logged_fallback;
    int ok = 0;
    AcquireSRWLockExclusive(&sfx_lock);
    Sfx *x = &sfx[id];
    if (x->wav && wo_open && x->pcm) {
        if (slot < 0) { /* a slot that's done; else the next one in turn */
            for (int k = 1; k < SFX_SLOTS && slot < 0; ++k)
                if (!sfx_slot[k].busy || (sfx_slot[k].hdr.dwFlags & WHDR_DONE)) slot = k;
            if (slot < 0) slot = sfx_next, sfx_next = sfx_next % (SFX_SLOTS - 1) + 1;
        }
        SfxSlot *s = &sfx_slot[slot];
        slot_stop(s);
        if (s->h && memcmp(&s->fmt, &x->fmt, sizeof(WAVEFORMATEX))) wo_close(s->h), s->h = NULL;
        if (!s->h && wo_open(&s->h, WAVE_MAPPER, &x->fmt, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) s->h = NULL;
        if (s->h) {
            s->fmt = x->fmt;
            memset(&s->hdr, 0, sizeof(s->hdr));
            s->hdr.lpData = (LPSTR)x->pcm;
            s->hdr.dwBufferLength = x->bytes;
            if (wo_prepare(s->h, &s->hdr, sizeof(WAVEHDR)) == MMSYSERR_NOERROR) {
                if (wo_write(s->h, &s->hdr, sizeof(WAVEHDR)) == MMSYSERR_NOERROR) s->busy = 1, ok = 1;
                else wo_unprepare(s->h, &s->hdr, sizeof(WAVEHDR));
            }
        }
    }
    if (!ok && x->wav && play_sound) { /* one at a time, but it plays */
        if (!logged_fallback++) log_line("sounds: waveOut didn't open, PlaySound instead");
        ok = play_sound((LPCWSTR)x->wav, NULL, TS_SND_MEMORY | TS_SND_ASYNC | TS_SND_NODEFAULT) != 0;
    }
    ReleaseSRWLockExclusive(&sfx_lock);
    return ok;
}

static void sfx_stop(int slot) {
    AcquireSRWLockExclusive(&sfx_lock);
    slot_stop(&sfx_slot[slot]);
    ReleaseSRWLockExclusive(&sfx_lock);
}



/* ------------------------------------------------------------------ the game: the GPS */

/* the game's GPS says its destination is reached (as Gripline found it: route control +0x8A) */
static int gps_reached(unsigned char *satnav) {
    unsigned char *control, *route_control, *route;
    if (!readable(satnav + SATNAV_CONTROL, 8)) return 0;
    control = *(unsigned char **)(satnav + SATNAV_CONTROL);
    if (!readable(control, 8)) return 0;
    route_control = *(unsigned char **)control;
    if (!readable(route_control, 0x120)) return 0;
    route = *(unsigned char **)(route_control + 0x118);
    if (!readable(route, 16) || !route[8]) return 0;
    return route_control[0x8A] != 0;
}

static void *satnav_update(void *satnav, float dt) {
    void *result = original_satnav_update(satnav, dt);
    unsigned char *s = (unsigned char *)satnav;
    if (!s || *(void **)s != game + RVA_SATNAV_VTABLE || !s[SATNAV_ACTIVE]) return result;

    AcquireSRWLockShared(&lock);
    unsigned serial = core.nav_serial;
    int on = core.nav_on;
    float at[3] = {core.nav_target[0], core.nav_target[1], core.nav_target[2]};
    ReleaseSRWLockShared(&lock);

    if (serial != nav_applied_serial) {
        nav_applied_serial = serial;
        if (on && opt_nav) {
            _Alignas(16) __m128 point = _mm_setr_ps(at[0], at[1], at[2], 0.0f);
            struct {
                __m128 *first, *last, *end;
            } points = {&point, &point + 1, &point + 1}; /* std::vector<__m128> */
            ((NavigateFn)(game + RVA_NAVIGATE_TO_POSITION))(satnav, &points);
            nav_we_set = 1;
        } else if (nav_we_set) {
            ((ClearFn)(game + RVA_CLEAR_DESTINATION))(satnav);
            nav_we_set = 0;
        }
    }
    int reached = nav_we_set && gps_reached(s);
    AcquireSRWLockExclusive(&lock);
    core.gps_arrived = reached;
    ReleaseSRWLockExclusive(&lock);
    return result;
}


static void car_update(void *car, float dt, float frame_dt, unsigned frame);

static void install_hooks(void) {
    if (api->api_version < 3) {
        log_line("the platform is too old for hooks (API %u): nothing works", api->api_version);
        return;
    }
    if (code_is(RVA_FORZACAR_UPDATE, CAR_UPDATE_BYTES, sizeof(CAR_UPDATE_BYTES)) &&
        code_is(0xF62280u, CAR_KIND_BYTES, sizeof(CAR_KIND_BYTES))) {
        FH2Hook *hook = api->hook_function(mod, "ForzaCar::Update (Blow Taxi: own car)", game + RVA_FORZACAR_UPDATE,
                                           (void *)car_update, (void **)&original_car_update);
        car_hook_on = hook && original_car_update && api->enable_hooks(mod, hook);
    }
    log_line(car_hook_on ? "car update hooked: the own car's position and speed are read"
                         : "car update NOT hooked (game code differs or the platform refused, see above): jobs can't work");
    if (code_is(RVA_SATNAV_UPDATE, SATNAV_UPDATE_BYTES, sizeof(SATNAV_UPDATE_BYTES)) &&
        code_is(RVA_NAVIGATE_TO_POSITION, NAVIGATE_BYTES, sizeof(NAVIGATE_BYTES)) &&
        code_is(RVA_CLEAR_DESTINATION, CLEAR_BYTES, sizeof(CLEAR_BYTES))) {
        FH2Hook *hook = api->hook_function(mod, "SatNavComponent update (Blow Taxi: GPS target)", game + RVA_SATNAV_UPDATE,
                                           (void *)satnav_update, (void **)&original_satnav_update);
        nav_hook_on = hook && original_satnav_update && api->enable_hooks(mod, hook);
    }
    log_line(nav_hook_on ? "sat-nav hooked: the GPS is set to each supplier and buyer"
                         : "sat-nav NOT hooked: no GPS route (the HUD still shows the distance)");
}


/* ------------------------------------------------------------------ HUD */

static TsHud shown_hud;
static uint32_t shown_parts;
static int hud_was_set;

static uint32_t hud_ok(void) {
    return hud && hud_added ? hud->hud_status(mod) : 0;
}

static void push_hud(const TsHud *h) {
    uint32_t status = hud_ok(); /* also keeps the layer's lease */
    if (!(status & FH2_HUD_AVAILABLE)) return;
    uint32_t parts = (h->chips ? FH2_HUD_PART_CHIPS : 0) | (h->panel ? FH2_HUD_PART_PANEL : 0) |
                     (h->countdown ? FH2_HUD_PART_COUNTDOWN : 0);
    int changed = !hud_was_set || memcmp(h, &shown_hud, sizeof(*h)) != 0;
    if (!changed && parts == shown_parts) return;

    FH2HudState s;
    memset(&s, 0, sizeof(s));
    s.size = sizeof(s);
    s.chips[0].text = h->chip0;
    s.chips[1].text = h->chip1;
    s.chips[2].text = h->chip2;
    if (h->chip3[0]) s.chips[3].text = h->chip3; /* a wish or the timetable */
    s.corner.text = h->corner;
    if (h->stars) s.corner.dots = 5, s.corner.dots_filled = (uint8_t)h->stars;
    for (int i = 0; i < h->row_count && i < FH2_HUD_MAX_ROWS; ++i) {
        s.rows[i].label = h->row_label[i];
        s.rows[i].value = h->row_value[i];
        s.rows[i].style = h->row_heading[i] == 1 ? FH2_ROW_HEADING : h->row_heading[i] == 2 ? FH2_ROW_DIM : FH2_ROW_NORMAL;
    }
    s.row_count = (uint32_t)h->row_count;
    s.row_selected = h->row_selected < 0 ? FH2_HUD_MAX_ROWS : (uint32_t)h->row_selected;
    /* the bar under the phone: the app's name, its tabs, the keys */
    for (int i = 0; i < h->tab_count && i < FH2_HUD_MAX_TABS; ++i) s.tabs[i] = h->tabs[i];
    s.tab = (uint32_t)h->tab;
    static const char *const tab_keys[2] = {"Left", "Right"};
    if (h->tab_count > 1) s.tab_keys[0] = tab_keys[0], s.tab_keys[1] = tab_keys[1];
    s.line1 = h->line1;
    s.line2 = h->line2;
    if (h->panel) {
        int de = h->german;
        int job = h->tab_count == 1;
        FH2HudPrompt *pr = s.prompts;
        pr[0].glyph = FH2_GLYPH_DPAD_UP, pr[0].chord = 1, pr[0].key = "Backspace", pr[0].label = de ? "Schließen" : "Close";
        pr[1].glyph = FH2_GLYPH_A, pr[1].chord = 1, pr[1].key = "Enter",
        pr[1].label = job ? (de ? "Abbrechen" : "Cancel") : (de ? "Annehmen" : "Take");
        s.prompt_count = 2;
        if (!job) {
            pr[2].glyph = FH2_GLYPH_DPAD_RIGHT, pr[2].chord = 1, pr[2].key = "Up/Down", pr[2].label = de ? "Wählen" : "Choose";
            s.prompt_count = 3;
        }
    }
    s.panel_footer = h->footer;
    s.countdown = (uint32_t)h->countdown;
    s.countdown_label = h->countdown_label;

    if (parts != shown_parts && (shown_parts & ~parts)) { /* parts going out: hide first, then the new state */
        hud->show_hud_layer(mod, parts);
        hud->set_hud_state(mod, &s);
    } else {
        hud->set_hud_state(mod, &s);
        if (parts != shown_parts || (status & (FH2_HUD_TAKEN | FH2_HUD_LAPSED) && parts && changed))
            hud->show_hud_layer(mod, parts);
    }
    shown_parts = parts;
    shown_hud = *h;
    hud_was_set = 1;
}


/* Without the HUD layer: the job's status as a pop-up every 25 s */
static ULONGLONG fallback_next;
static void fallback_status(const TsHud *h, int job) {
    if (!job || api->api_version < 10 || (hud_ok() & FH2_HUD_AVAILABLE)) return;
    ULONGLONG now = GetTickCount64();
    if (now < fallback_next) return;
    fallback_next = now + 25000;
    char title[64], text[96];
    snprintf(title, sizeof(title), "%s · %s", h->chip0, h->chip1);
    snprintf(text, sizeof(text), "%s", h->corner);
    FH2Toast t;
    memset(&t, 0, sizeof(t));
    t.size = sizeof(t);
    t.key = "status";
    t.title = title;
    t.subtitle = text;
    t.expire_s = 20;
    api->show_toast(mod, &t);
}

/* Without the HUD layer: the phone as the game's pop-ups. Each F9 / F10 shows the selected entry; F11 takes it.
   (In a session where the game didn't read the platform's HUD page, the layer is off: platform.log says
   "the HUD page was shown without the layer's values".) */
static char phone_shown[256];
static void phone_popup(const TsHud *h, int de, int job) {
    if (api->api_version < 10 || (hud_ok() & FH2_HUD_AVAILABLE)) {
        phone_shown[0] = 0;
        return;
    }
    if (!h->panel) {
        if (phone_shown[0]) api->clear_toast(mod, "phone");
        phone_shown[0] = 0;
        return;
    }
    int sel = h->row_selected;
    if (sel < 0 || sel >= h->row_count) return;
    char key[256];
    snprintf(key, sizeof(key), "%d|%s|%s", sel, h->row_label[sel], h->row_value[sel]);
    if (!strcmp(key, phone_shown)) return;
    snprintf(phone_shown, sizeof(phone_shown), "%s", key);

    char title[64], text[128];
    int number = 0, total = 0;
    for (int i = 0; i < h->row_count; ++i)
        if (h->row_heading[i] == 0) total++, number += i <= sel;
    snprintf(title, sizeof(title), "%s", h->row_label[sel]);
    if (job)
        snprintf(text, sizeof(text), "%s", h->row_value[sel][0] ? (de ? "Enter = wirklich abbrechen" : "Enter = cancel for real")
                                                                : (de ? "Enter 2x = abbrechen, F6 = zu" : "Enter twice = cancel, F6 = close"));
    else
        snprintf(text, sizeof(text), "%s · %s (%d/%d)", h->row_value[sel], de ? "Enter nehmen" : "Enter take", number, total);
    FH2Toast t;
    memset(&t, 0, sizeof(t));
    t.size = sizeof(t);
    t.key = "phone";
    t.title = title;
    t.subtitle = text;
    t.expire_s = 15;
    api->show_toast(mod, &t);
    log_line("phone as pop-up: %s | %s", title, text);
}


/* ------------------------------------------------------------------ the phone's keys (arrows, Enter, Backspace)

   Wished for on 16.11.2026: navigate the phone with the arrow keys and Enter, and while it is open those keys
   must not do anything in the game. Every keyboard reader here asks Windows with GetAsyncKeyState: the
   platform's hotkeys, Gripline's keyboard driving and FH2 Mouse & Keyboard (both turn keys into the
   controller, the arrows are its turn signals / Gripline's camera, Enter is A / Interact). So
   user32!GetAsyncKeyState is hooked through the platform (shared with any other mod): while the phone is
   open and the game is in front, these keys read as up for everyone, and only this mod reads them, through
   the original. A key still held when the phone closes stays up for the others until it is let go, so the
   Enter that took a job doesn't also press A in the game. Nothing else is changed, no file of another mod. */

typedef SHORT(WINAPI *AsyncKeyFn)(int);
static AsyncKeyFn original_async_key;
static volatile LONG phone_keys_on;
static volatile LONG swallowed[256];
static const int phone_vks[] = {VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT, VK_RETURN, VK_BACK};

static int phone_vk(int vk) {
    for (unsigned i = 0; i < sizeof(phone_vks) / sizeof(phone_vks[0]); ++i)
        if (phone_vks[i] == vk) return 1;
    return 0;
}

static SHORT WINAPI async_key_detour(int vk) {
    SHORT state = original_async_key(vk);
    if (vk > 0 && vk < 256 && phone_vk(vk)) {
        if (phone_keys_on) return 0;
        if (swallowed[vk]) {
            if (state & 0x8000) return 0;
            InterlockedExchange(&swallowed[vk], 0);
            return 0; /* also hides "pressed since the last call" */
        }
    }
    return state;
}

static int game_in_front(void) {
    HWND window = GetForegroundWindow();
    DWORD pid = 0;
    if (window) GetWindowThreadProcessId(window, &pid);
    return pid == GetCurrentProcessId();
}

static void install_key_hook(void) {
    HMODULE user32 = GetModuleHandleW(L"user32.dll");
    void *target = user32 ? (void *)GetProcAddress(user32, "GetAsyncKeyState") : NULL;
    FH2Hook *hook = target ? api->hook_function(mod, "user32!GetAsyncKeyState (Blow Taxi: the phone's arrow keys)", target,
                                                (void *)async_key_detour, (void **)&original_async_key)
                           : NULL;
    if (hook && original_async_key && api->enable_hooks(mod, hook))
        log_line("arrow keys: while the phone is open, Up/Down/Left/Right/Enter/Backspace go to the phone only");
    else {
        original_async_key = NULL;
        log_line("arrow keys: GetAsyncKeyState NOT hooked: the phone still reads them, but the game sees them too");
    }
}

static DWORD WINAPI keys_thread(LPVOID unused) {
    (void)unused;
    int down[256] = {0};
    ULONGLONG repeat_at[256] = {0};
    for (;;) {
        Sleep(15);
        AsyncKeyFn read = original_async_key ? original_async_key : GetAsyncKeyState;
        LONG want = opt_arrow_keys && phone_is_open && game_in_front();
        if (phone_keys_on && !want && original_async_key) /* closing: held keys stay away from the game */
            for (unsigned i = 0; i < sizeof(phone_vks) / sizeof(phone_vks[0]); ++i)
                if (read(phone_vks[i]) & 0x8000) InterlockedExchange(&swallowed[phone_vks[i]], 1);
        if (original_async_key) InterlockedExchange(&phone_keys_on, want);
        ULONGLONG now = GetTickCount64();
        for (unsigned i = 0; i < sizeof(phone_vks) / sizeof(phone_vks[0]); ++i) {
            int vk = phone_vks[i];
            int is_down = want && (read(vk) & 0x8000) != 0;
            int press = 0;
            if (is_down && !down[vk]) press = 1, repeat_at[vk] = now + 400;
            else if (is_down && (vk == VK_UP || vk == VK_DOWN) && now >= repeat_at[vk]) press = 1, repeat_at[vk] = now + 150;
            down[vk] = is_down;
            if (!press) continue;
            if (vk == VK_UP) InterlockedExchange(&want_prev, 1);
            else if (vk == VK_DOWN) InterlockedExchange(&want_next, 1);
            else if (vk == VK_RETURN) InterlockedExchange(&want_accept, 1);
            else if (vk == VK_BACK) InterlockedExchange(&want_back, 1);
            else if (vk == VK_LEFT) InterlockedExchange(&want_tab, -1);
            else if (vk == VK_RIGHT) InterlockedExchange(&want_tab, 1);
        }
    }
}


/* 0.9.2 (Marvin: "like Gripline: German game, German mod; English or any other language, English"): German only when the
   game's language is German. Until the game has picked its language (its first seconds) the last one it had, English at
   first, never the Windows language. Only platforms before API 10, which can't tell the game's language, guess Windows'. */
static int language_german(void) {
#if defined(BT_LANG) && BT_LANG == 1
    return 1; /* 3.0: the German build */
#elif defined(BT_LANG) && BT_LANG == 2
    return 0; /* 3.0: the English build */
#endif
    static int game_de = 0;
    if (opt_language) return opt_language == 1;
    if (api->api_version < 10) return PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_GERMAN;
    char code[8] = {0};
    if (api->game_language(code, sizeof(code))) game_de = strcmp(code, "DE") == 0;
    return game_de;
}


/* Which speed unit the game shows. The game keeps a locale object (pointer at game+RVA_LOCALE): at +0x2C its
   Units option (-1 = as the language, 0 = English units, 2 = metric), at +0x28 the index of the language, and from the
   object's start one 0xE0-byte entry per language whose +0x98 is that language's unit system. 0 and 1 mean miles. -1: not readable. */
#define RVA_LOCALE 0x36629A0u
static int game_imperial(void) {
    if (!game) return -1;
    const unsigned char *const *slot = (const unsigned char *const *)(game + RVA_LOCALE);
    if (!readable(slot, sizeof(*slot))) return -1;
    const unsigned char *loc = *slot;
    if (!readable(loc + 0x28, 8)) return -1;
    int option = *(const int *)(loc + 0x2C);
    int units = option;
    if (option == -1) {
        int lang = *(const int *)(loc + 0x28);
        if (lang < 0 || lang > 64) return -1;
        const unsigned char *entry = loc + (size_t)lang * 0xE0u; /* the language entries lie in the object itself */
        if (!readable(entry + 0x98, 4)) return -1;
        units = *(const int *)(entry + 0x98);
    }
    if (units < 0 || units > 8) return -1;
    return units == 0 || units == 1;
}


static const char *TR(const char *key, const char *english) {
    if (api->api_version < 10 || api->size < offsetof(FH2ModApi, tr) + sizeof(api->tr) || !api->tr) return english;
    const char *t = api->tr(mod, key, english);
    return t ? t : english;
}


#include "l10n_de.h"


/* a whole file into memory (NULL if missing or bigger than `limit`) */
static void *read_whole(const wchar_t *path, size_t limit, size_t *size) {
    HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE) return NULL;
    LARGE_INTEGER sz;
    void *data = NULL;
    DWORD got = 0;
    if (GetFileSizeEx(f, &sz) && sz.QuadPart > 0 && (unsigned long long)sz.QuadPart <= limit) {
        data = malloc((size_t)sz.QuadPart);
        if (data && !ReadFile(f, data, (DWORD)sz.QuadPart, &got, NULL)) got = 0;
    }
    CloseHandle(f);
    if (!data || got != (DWORD)sz.QuadPart) return free(data), NULL;
    *size = (size_t)got;
    return data;
}

/* 0.9: the phone's map from the game's own files on this PC (gamemap.c: the pause menu's map picture, restyled dark,
   and the game's road network). Nothing of the game is in the mod. Made on its own thread (a second or two); the
   phone shows the plain map until it's there. A Karte.bmp in the mod's folder (0.7, tools/make_map.py) is only
   the fallback when the game's files can't be read. */
static wchar_t map_game_dir[MAX_PATH], map_folder[MAX_PATH];

static DWORD WINAPI map_thread(LPVOID arg) {
    (void)arg;
    DWORD t0 = GetTickCount();
    if (map_game_dir[0]) {
        wchar_t zp[MAX_PATH], np[MAX_PATH];
        size_t zn = 0, nn = 0;
        _snwprintf(zp, MAX_PATH, L"%ls\\media\\ui\\textures\\data_bound\\Anthem_Map.zip", map_game_dir);
        _snwprintf(np, MAX_PATH, L"%ls\\media\\tracks\\anthem\\ribbon_00\\anthem_00.nav", map_game_dir);
        void *zip = read_whole(zp, 256u << 20, &zn), *nav = read_whole(np, 64u << 20, &nn);
        int got = ts_gamemap_load((const uint8_t *)zip, zn, (const uint8_t *)nav, nn);
        free(zip), free(nav);
        log_line("map: from the game's files: picture %s, roads %s (%d lines), %dx%d, %lu ms", zip ? (got & TS_GAMEMAP_PICTURE ? "ok" : "unreadable") : "missing",
                 nav ? (got & TS_GAMEMAP_ROADS ? "ok" : "unreadable") : "missing", ts_map_road_count(), ts_map_width(), ts_map_height(),
                 (unsigned long)(GetTickCount() - t0));
        if (got & TS_GAMEMAP_PICTURE) return 0;
    } else log_line("map: the platform didn't say where the game is");
    if (map_folder[0]) {
        wchar_t path[MAX_PATH];
        size_t n = 0;
        _snwprintf(path, MAX_PATH, L"%ls\\Karte.bmp", map_folder);
        void *data = read_whole(path, 64u << 20, &n);
        if (data && ts_map_load_bmp(data, n)) log_line("map: Karte.bmp %dx%d (the game's map couldn't be read)", ts_map_width(), ts_map_height());
        else if (data) log_line("map: Karte.bmp could not be read (8-bit BMP from tools/make_map.py expected)");
        free(data);
    }
    if (!ts_map_ok()) log_line("map: none (the phone shows the places on a plain background)");
    return 0;
}

static void map_load(const wchar_t *folder) {
    if (api->game_dir) _snwprintf(map_game_dir, MAX_PATH, L"%ls", api->game_dir);
    if (folder) _snwprintf(map_folder, MAX_PATH, L"%ls", folder);
    HANDLE t = CreateThread(NULL, 0, map_thread, NULL, 0, NULL);
    if (t) CloseHandle(t);
}


static void add_hud(void) {
    hud = api->api_version >= 2 ? (const FH2HudInterface *)api->get_interface(FH2_HUD_INTERFACE, 1) : NULL;
    if (hud && hud->size < sizeof(FH2HudInterface) - sizeof(void *)) hud = NULL; /* v1 has no feed */
    if (!hud) {
        log_line("no HUD layer on this platform: status comes as pop-ups and on the page");
        return;
    }
    FH2HudLayer layer;
    memset(&layer, 0, sizeof(layer));
    layer.size = sizeof(layer);
    layer.parts = FH2_HUD_PART_BAR | FH2_HUD_PART_CHIPS | FH2_HUD_PART_PANEL | FH2_HUD_PART_COUNTDOWN |
                  (hud->version >= 2 ? FH2_HUD_PART_FEED : 0);
    layer.lease_ms = 3000;
    hud_added = hud->add_hud_layer(mod, &layer);
    log_line(hud_added ? "HUD layer added (version %u)" : "HUD layer refused (version %u, see above)", hud->version);
}


/* 0.13: the platform's copy of the saves before the game reads them, when the credits switch is on at the start */
static void credits_snapshot(void) {
    if (api->api_version >= 9 && api->request_save_snapshot(mod, "Blow Taxi: jobs pay game credits", 3)) {
        InterlockedExchange(&credits_backup, 2);
        log_line("credits: the pay goes to the game account (scale %d), the platform backs up the saves at this start", opt_cr_scale);
    } else log_line("credits: the pay goes to the game account (scale %d); the mod backs up the saves before the first payout", opt_cr_scale);
}


/* ------------------------------------------------------------------ the own car (game thread) */

static unsigned name_checks;
static char car_media[48];

static void car_update(void *car, float dt, float frame_dt, unsigned frame) {
    original_car_update(car, dt, frame_dt, frame);
    unsigned char *c = (unsigned char *)car;
    if (!c || *(void **)c != game + RVA_FORZACAR_VTABLE || *(int *)(c + CAR_KIND) != 0) return;
    void *body = *(void **)(c + CAR_DYNAMICS);
    if (!body) return;
    void *vtable = *(void **)body;
    if (vtable != game + RVA_DYNAMICS_VTABLE && vtable != game + RVA_DYNAMICS_VTABLE_2) return;
    GetStateFn get = *(GetStateFn *)((unsigned char *)vtable + DYNAMICS_GET_STATE);
    _Alignas(16) BodyState state;
    get(body, &state);
    TsCar sample;
    _Alignas(16) float p[4], v[4], f[4], r[4];
    _mm_store_ps(p, state.position);
    _mm_store_ps(v, state.velocity);
    _mm_store_ps(f, state.forward);
    _mm_store_ps(r, state.right);
    for (int i = 0; i < 3; ++i) sample.pos[i] = p[i], sample.vel[i] = v[i], sample.fwd[i] = f[i], sample.right[i] = r[i];
    int read_name = car != named_car || (++name_checks % 120) == 0;
    char media[48] = {0};
    if (read_name) {
        named_car = car;
        if (!car_media_name(c, media, sizeof(media))) media[0] = 0;
    }
    AcquireSRWLockExclusive(&lock);
    bt_car_sample(&core, dt, &sample);
    if (read_name) bt_set_car(&core, media);
    ReleaseSRWLockExclusive(&lock);
    credits_step();
    if (read_name && strcmp(media, car_media)) {
        snprintf(car_media, sizeof(car_media), "%s", media);
        const TsCarInfo *info = ts_car_find(media);
        if (!media[0]) log_line("driven car: its name wasn't found at car+0x%X", CAR_MEDIA_NAME);
        else log_line("driven car: %s (%s %s, group %d)", media, info ? info->make : "?", info ? info->model : "not in the game's table",
                      info ? info->group : -1);
    }
    InterlockedIncrement(&car_samples);
}

/* ------------------------------------------------------------------ sounds and events */

/* the core's sounds: the built-in WAV, or 0 if the game's own sound should play instead */
static int own_sound(int which) {
    if (!opt_siren && (which == BT_SOUND_SIREN || which == BT_SOUND_RADIO)) return 1; /* switched off: nothing plays */
    if (opt_sounds <= 0) return 0;
    int id = which == TS_SOUND_REQUEST ? SFX_REQUEST : which == TS_SOUND_PAYOUT ? SFX_PAYOUT : which == BT_SOUND_SIREN ? SFX_SIREN
           : which == BT_SOUND_BUST ? SFX_BUST : which == BT_SOUND_LEVELUP ? SFX_LEVELUP : which == BT_SOUND_HANDOFF ? SFX_HANDOFF
           : which == BT_SOUND_ESCAPE ? SFX_ESCAPE : which == BT_SOUND_RADIO ? SFX_RADIO : -1;
    return id >= 0 && sfx_play(id, -1);
}

static void play(int which) {
    if (own_sound(which)) return;
    if (which >= BT_SOUND_SIREN) which = which == BT_SOUND_BUST ? TS_SOUND_ERROR : TS_SOUND_NOTIFY;
    else if (which == TS_SOUND_REQUEST || which == TS_SOUND_PAYOUT) which = TS_SOUND_NOTIFY;
    uint32_t sound = which == TS_SOUND_NOTIFY ? FH2_SOUND_NOTIFY : which == TS_SOUND_TICK ? FH2_SOUND_TICK
                   : which == TS_SOUND_TICK_END ? FH2_SOUND_TICK_END : which == TS_SOUND_ERROR ? FH2_SOUND_ERROR : 0;
    if (sound && api->api_version >= 10) api->play_ui_sound(mod, sound);
}

static void deliver(const TsEvent *e) {
    if (e->kind == TS_EV_TOAST) {
        log_line("pop-up: %s | %s", e->title, e->text);
        if (e->sound) play(e->sound);
        if (api->api_version < 10) return;
        FH2Toast t;
        memset(&t, 0, sizeof(t));
        t.size = sizeof(t);
        t.title = e->title;
        t.subtitle = e->text;
        t.icon = e->icon == TS_ICON_PAYOUT ? FH2_ICON_PAYOUT : e->icon == TS_ICON_ROADS ? FH2_ICON_ROADS
               : e->icon == TS_ICON_TROPHY ? FH2_ICON_TROPHY : FH2_ICON_NONE;
        t.expire_s = 20;
        api->show_toast(mod, &t);
    } else if (e->kind == TS_EV_FEED) {
        log_line("chat: %s: %s", e->title, e->text);
        if (!(hud_ok() & FH2_HUD_AVAILABLE)) phone_window_feed(e->title, e->text, e->style);
        if (hud && hud_added && hud->version >= 2) {
            char parts[4][TS_TEXT];
            int n = ts_feed_split(e->text, 52, parts, 4);
            for (int i = 0; i < n; ++i) {
                FH2HudFeedLine line;
                memset(&line, 0, sizeof(line));
                line.size = sizeof(line);
                line.name = i == 0 ? e->title : "";
                line.text = parts[i];
                line.style = (uint32_t)e->style;
                line.ms = 7000 + 1500 * (uint32_t)(n - 1);
                hud->post_hud_feed(mod, &line);
            }
        }
    } else if (e->kind == TS_EV_SOUND) {
        play(e->sound);
    }
}

/* ------------------------------------------------------------------ the phone's Options: the same settings as the mod menu */

static void on_setting(void *user, const char *key, int value);

typedef struct {
    const char *key, *de, *en;
    int *value, count;
} PhoneSetting;

#define PHONE_SETTINGS 17
static int opt_wipe_save, opt_wipe_tele; /* 4.0: 1 = armed (press again within 8 s) */
static ULONGLONG wipe_armed_t;
static PhoneSetting phone_settings[PHONE_SETTINGS] = {
    {"Difficulty", "Schwierigkeit", "Difficulty", &opt_difficulty, 4},
    {"SpeedLimits", "Tempolimits", "Speed limits", &opt_limits, 4},
    {"Police", "Polizei", "Police", &opt_police, 3},
    {"Pay", "Bezahlung", "Pay", &opt_pay, 5},
    {"TimeLimit", "Zeitlimits", "Time limits", &opt_time_limit, 3},
    {"PhoneStyle", "Design", "Design", &opt_phone_style, TS_THEMES},
    {"Device", "Gerät", "Device", &opt_device, TS_DEVICES},
    {"Language", "Sprache", "Language", &opt_language, 3},
    {"AutoNavigation", "Navigation automatisch", "Auto GPS", &opt_nav, 2},
    {"RidePanel", "Panel am Tacho", "Panel by the speedometer", &opt_dash, 2},
    {"Sounds", "Mod-Geräusche", "Mod sounds", &opt_sounds, 4},
    {"Siren", "Sirene & Polizeifunk", "Siren & police radio", &opt_siren, 2},
    {"SpeedWarning", "Tempo-Warnton", "Speed warning tones", &opt_speed_warn, 2},
    {"TripEffect", "Rausch-Effekt", "High effect", &opt_trip, 4},
    {"TelemetryCsv", "Telemetrie-CSV", "Telemetry CSV", &opt_tele, 2},
    {"WipeSave", "Spielstand löschen", "Delete the save", &opt_wipe_save, 2},
    {"WipeTele", "Telemetrie löschen", "Delete the telemetry", &opt_wipe_tele, 2},
};

static const char *phone_setting_name(int i, int v, int de) {
    static const char *const langs[3] = {"Spiel", "Deutsch", "English"}, *const langs_en[3] = {"Game", "Deutsch", "English"};
    static const char *const limits[3] = {"Locker", "Normal", "Streng"}, *const limits_en[3] = {"Relaxed", "Normal", "Strict"};
    static const char *const police[3] = {"Entspannt", "Normal", "Hart"}, *const police_en[3] = {"Relaxed", "Normal", "Hard"};
    static const char *const pay[5] = {"50 %", "75 %", "100 %", "150 %", "200 %"};
    static const char *const vol[4] = {"Aus", "Leise", "Normal", "Laut"}, *const vol_en[4] = {"Off", "Quiet", "Normal", "Loud"};
    if (v < 0 || v >= phone_settings[i].count) v = 0;
    const char *key = phone_settings[i].key;
    if (!strcmp(key, "Device")) return ts_device_name(v, de);
    if (!strcmp(key, "PhoneStyle")) return ts_theme_name(v, de);
    if (!strcmp(key, "Language")) return de ? langs[v] : langs_en[v];
    if (!strcmp(key, "TimeLimit")) return de ? limits[v] : limits_en[v];
    if (!strcmp(key, "Police")) return de ? police[v] : police_en[v];
    if (!strcmp(key, "Pay")) return pay[v];
    if (!strcmp(key, "Sounds")) return de ? vol[v] : vol_en[v];
    if (!strcmp(key, "Difficulty")) {
        static const char *const dde[4] = {"Entspannt", "Normal", "Hart", "Albtraum"}, *const den[4] = {"Relaxed", "Normal", "Hard", "Nightmare"};
        return de ? dde[v] : den[v];
    }
    if (!strcmp(key, "SpeedLimits")) {
        static const char *const lde[4] = {"Aus", "Großzügig (+20)", "Normal", "Streng (-10)"}, *const len[4] = {"Off", "Generous (+20)", "Normal", "Strict (-10)"};
        return de ? lde[v] : len[v];
    }
    if (!strcmp(key, "WipeSave") || !strcmp(key, "WipeTele")) return v ? (de ? "Nochmal: LÖSCHEN!" : "Again: DELETE!") : (de ? "Enter drücken" : "Press Enter");
    if (!strcmp(key, "TripEffect")) {
        static const char *const tde[4] = {"Aus", "Sanft", "Normal", "Stark"}, *const ten[4] = {"Off", "Soft", "Normal", "Strong"};
        return de ? tde[v] : ten[v];
    }
    return v ? (de ? "An" : "On") : (de ? "Aus" : "Off");
}

/* under the lock */
static void fill_phone_settings(BtCore *c) {
    c->setting_count = PHONE_SETTINGS;
    for (int i = 0; i < PHONE_SETTINGS; ++i) {
        snprintf(c->setting_label[i], sizeof(c->setting_label[i]), "%s", c->german ? phone_settings[i].de : phone_settings[i].en);
        snprintf(c->setting_value[i], sizeof(c->setting_value[i]), "%s", phone_setting_name(i, *phone_settings[i].value, c->german));
        int v = *phone_settings[i].value, n = phone_settings[i].count;
        c->setting_index[i] = v >= 0 && v < n ? v : 0;
        c->setting_choices[i] = n;
        for (int k = 0; k < n && k < 12; ++k)
            snprintf(c->setting_choice[i][k], sizeof(c->setting_choice[i][k]), "%s", phone_setting_name(i, k, c->german));
        c->setting_note[i][0] = 0;
    }
    snprintf(c->setting_note[0], sizeof(c->setting_note[0]), "%s", c->german ? "Heat-Tempo, Streifen, Fluchtabstand, Razzien. Schwerer zahlt mehr."
                                                                            : "Heat speed, patrols, escape gap, raids. Harder pays more.");
    snprintf(c->setting_note[1], sizeof(c->setting_note[1]), "%s", c->german ? "Samen und Chemie haben nie ein Limit." : "Seeds and chemicals never have a limit.");
    snprintf(c->setting_note[2], sizeof(c->setting_note[2]), "%s", c->german ? "Wie viele Kontrollen und Streifen, wie schnell die Polizei ist."
                                                                            : "How many checkpoints and patrols, how fast the police are.");
    snprintf(c->setting_note[3], sizeof(c->setting_note[3]), "%s", c->german ? "Wie viel die Aufträge zahlen (echte Spiel-Credits)."
                                                                            : "How much the jobs pay (real game credits).");
    snprintf(c->setting_note[15], sizeof(c->setting_note[15]), "%s", c->german ? "Zweimal Enter: Karriere, Level, Autos, Imperium, Geschäfte, Logbuch von vorn. Einstellungen bleiben."
                                                                              : "Enter twice: career, levels, cars, empire, businesses, logbook from zero. Settings stay.");
    snprintf(c->setting_note[16], sizeof(c->setting_note[16]), "%s", c->german ? "Zweimal Enter: alle Telemetrie-CSVs, Rekorde und Strecken nach Zweck weg."
                                                                              : "Enter twice: all telemetry CSVs, records and distance by purpose gone.");
}

/* not under the lock: row i to value v (-1 = the next one) */
static void phone_setting_set(int i, int v) {
    if (i < 0 || i >= PHONE_SETTINGS) return;
    const PhoneSetting *s = &phone_settings[i];
    if (!strncmp(s->key, "Wipe", 4)) { /* 4.0: not a mod-menu setting; every press counts */
        on_setting(NULL, s->key, 1);
        return;
    }
    if (v >= s->count || v == *s->value) return;
    int next = v >= 0 ? v : (*s->value + 1) % s->count;
    on_setting(NULL, s->key, next);
    if (api->api_version >= 4) api->set_setting(mod, s->key, next);
    log_line("phone: setting %s = %d", s->key, next);
}

/* ------------------------------------------------------------------ the worker */

/* 3.0: the PC's local time as seconds since 1970 (the logbook, the daily goals) */
static long long local_now(void) {
    SYSTEMTIME st;
    GetLocalTime(&st);
    int y = st.wYear, m = st.wMonth, d = st.wDay;
    y -= m <= 2;
    long long era = (y >= 0 ? y : y - 399) / 400;
    unsigned yoe = (unsigned)(y - era * 400), doy = (unsigned)((153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1), doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    long long days = era * 146097 + (long long)doe - 719468;
    return days * 86400 + st.wHour * 3600 + st.wMinute * 60 + st.wSecond;
}

/* 3.0: append text to a file (made with a BOM and a header for Excel if new) */
static void append_file(const wchar_t *path, const char *head, const char *text, size_t len) {
    if (!path[0] || !len) return;
    int fresh = GetFileAttributesW(path) == INVALID_FILE_ATTRIBUTES;
    FILE *f = _wfopen(path, L"ab");
    if (!f) return;
    if (fresh && head) {
        fwrite("\xEF\xBB\xBF", 1, 3, f);
        fwrite(head, 1, strlen(head), f);
    }
    fwrite(text, 1, len, f);
    fclose(f);
}

/* 3.0: the telemetry CSV: a new file each session, rows collected and written every 2 s */
static char tele_buf[64 * 1024];
static size_t tele_len;
static wchar_t tele_path[MAX_PATH];
static ULONGLONG tele_t0, tele_flush_t;
static void tele_flush(void) {
    if (!tele_len) return;
    if (!tele_path[0] && tele_folder[0]) {
        SYSTEMTIME st;
        GetLocalTime(&st);
        CreateDirectoryW(tele_folder, NULL);
        _snwprintf(tele_path, MAX_PATH, L"%ls\\BlowTaxi-%04d%02d%02d-%02d%02d%02d.csv", tele_folder, st.wYear, st.wMonth, st.wDay, st.wHour, st.wMinute, st.wSecond);
        FILE *f = _wfopen(tele_path, L"wb");
        if (f) fwrite(bt_tele_csv_head, 1, strlen(bt_tele_csv_head), f), fclose(f);
        log_line("telemetry: a new CSV file");
    }
    FILE *f = _wfopen(tele_path, L"ab");
    if (f) fwrite(tele_buf, 1, tele_len, f), fclose(f);
    tele_len = 0;
}

/* 4.0: deleting the save and the telemetry (under the lock) */
void bt_toast(BtCore *c, int icon, int sound, const char *title, const char *text);
static void wipe_now(int what) {
    int de = core.german;
    if (what == 1) {
        BtCore fresh;
        (void)fresh;
        int gripline = core.v4.gripline;
        bt_init(&core, (uint32_t)GetTickCount() ^ 0x4D2u, de);
        core.v4.gripline = gripline;
        save_stats(&core);
        if (empire_path[0]) DeleteFileW(empire_path);
        if (log_csv_path[0]) DeleteFileW(log_csv_path);
        core.empire_dirty = 1;
        log_line("the save was deleted");
        bt_toast(&core, TS_ICON_NONE, TS_SOUND_TICK_END, de ? "Spielstand gelöscht" : "Save deleted", de ? "Alles auf Anfang. Viel Glück!" : "Back to the start. Good luck!");
    } else {
        int files = 0;
        if (tele_folder[0]) {
            wchar_t pat[MAX_PATH], full[MAX_PATH];
            WIN32_FIND_DATAW fd;
            _snwprintf(pat, MAX_PATH, L"%ls\\*.csv", tele_folder);
            HANDLE h = FindFirstFileW(pat, &fd);
            if (h != INVALID_HANDLE_VALUE) {
                do {
                    if (fd.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) continue;
                    _snwprintf(full, MAX_PATH, L"%ls\\%ls", tele_folder, fd.cFileName);
                    files += DeleteFileW(full) != 0;
                } while (FindNextFileW(h, &fd));
                FindClose(h);
            }
        }
        tele_path[0] = 0, tele_len = 0, tele_t0 = 0;
        memset(core.tele, 0, sizeof(core.tele));
        memset(core.v4.tmode_m, 0, sizeof(core.v4.tmode_m));
        memset(core.v4.tmode_s, 0, sizeof(core.v4.tmode_s));
        memset(core.v4.grec, 0, sizeof(core.v4.grec));
        for (int i = 0; i < BT_ODO; ++i) {
            BtCarProf *p = &core.v4.carp[i];
            memset(p->mode_m, 0, sizeof(p->mode_m));
            memset(p->mode_s, 0, sizeof(p->mode_s));
            memset(p->rec, 0, sizeof(p->rec));
        }
        core.empire_dirty = 1;
        log_line("the telemetry was deleted (%d files)", files);
        char text[96];
        snprintf(text, sizeof(text), de ? "%d CSV-Dateien und die Werte der Autos sind weg." : "%d CSV files and the cars' values are gone.", files);
        bt_toast(&core, TS_ICON_NONE, TS_SOUND_TICK_END, de ? "Telemetrie gelöscht" : "Telemetry deleted", text);
    }
}

static DWORD WINAPI worker(LPVOID unused) {
    (void)unused;
    game = (unsigned char *)api->wait_for_code(0xFFFFFFFFu);
    if (!game) {
        log_line("the game never came (wait_for_code): nothing to do");
        return 0;
    }
    log_line("game at %p", (void *)game);
    install_hooks();
    int logged_car = 0, units_tick = 0, imperial = -1;
    static TsSpeedWarn warn_state;
    ts_speed_warn_init(&warn_state);
    for (;;) {
        Sleep(100);
        if (units_tick-- <= 0) {
            units_tick = 30;
            int now = game_imperial();
            if (now >= 0 && now != imperial) {
                imperial = now;
                log_line("speed unit from the game: %s", now ? "mph" : "km/h");
            }
        }
        TsEvent events[TS_MAX_EVENTS];
        int n = 0, save = 0, job = 0, de = 0, pressed = -1, want_row = -1, want_value = -1;
        TsHud h;
        static BtCore stats;
        AcquireSRWLockExclusive(&lock);
        core.german = language_german();
        core.now = local_now();
        core.difficulty = opt_difficulty;
        core.limit_mode = opt_limits;
        core.time_factor = time_factor();
        core.police = opt_police;
        core.pay_percent = pay_percents[opt_pay];
        core.nav = opt_nav;
        core.map_ok = ts_map_road_count() > 0;
        core.cards_on = opt_dash && phone_window_ok();
        if (imperial >= 0) core.imperial = imperial;
        if (InterlockedExchange(&want_toggle, 0)) bt_phone_toggle(&core);
        if (InterlockedExchange(&want_back, 0)) bt_phone_back(&core);
        if (InterlockedExchange(&want_next, 0)) bt_phone_next(&core);
        if (InterlockedExchange(&want_prev, 0)) bt_phone_prev(&core);
        LONG tab = InterlockedExchange(&want_tab, 0);
        for (LONG k = 0; k < (tab < 0 ? -tab : tab) && k < BT_TABS; ++k) bt_phone_tab(&core, tab < 0 ? -1 : 1);
        LONG steps = InterlockedExchange(&want_steps, 0); /* 3.1: clicks: move to the row, then take it */
        for (LONG k = 0; k < (steps < 0 ? -steps : steps) && k < 64; ++k) steps < 0 ? bt_phone_prev(&core) : bt_phone_next(&core);
        if (InterlockedExchange(&want_accept, 0)) bt_phone_accept(&core);
        LONG offer = InterlockedExchange(&want_offer, -1);
        if (offer >= 0) bt_take_offer(&core, (int)offer);
        if (InterlockedExchange(&want_cancel, 0)) bt_cancel(&core);
        if (InterlockedExchange(&want_foot, 0)) bt_v4_foot_key(&core); /* 4.0 */
        LONG wipe = InterlockedExchange(&want_wipe, 0);
        if (wipe) wipe_now((int)wipe);
        if ((opt_wipe_save || opt_wipe_tele) && GetTickCount64() - wipe_armed_t > 8000) opt_wipe_save = opt_wipe_tele = 0;
        {   /* 4.0: Gripline next to Blow Taxi: walking on foot */
            static int grip_checked;
            if (!grip_checked && api->api_version >= 2 && api->mod_version) {
                grip_checked = 1;
                core.v4.gripline = api->mod_version("Gripline") != NULL;
                log_line("Gripline %s", core.v4.gripline ? "found: walking on foot works with its walk key (F / LS+Y)" : "not installed: 'get out' is pretend walking");
            }
        }
        pressed = core.setting_pressed, core.setting_pressed = -1;
        want_row = core.setting_want_row, want_value = core.setting_want_value;
        core.setting_want_row = core.setting_want_value = -1;
        bt_step(&core);
        credits_count(&core);
        /* 3.0: the logbook's line, a telemetry row, the high's screen effect */
        static char log_line_out[512];
        log_line_out[0] = 0;
        if (core.log_csv[0]) {
            snprintf(log_line_out, sizeof(log_line_out), "%s", core.log_csv);
            core.log_csv[0] = 0;
        }
        if (opt_tele && core.tele_row && core.car_ok && tele_len + 200 < sizeof(tele_buf)) {
            ULONGLONG now_ms = GetTickCount64();
            if (!tele_t0) tele_t0 = now_ms;
            bt_tele_csv_row(&core, (double)(now_ms - tele_t0) / 1000.0, tele_buf + tele_len, sizeof(tele_buf) - tele_len);
            tele_len += strlen(tele_buf + tele_len);
        }
        {
            static const float strength[4] = {0.0f, 0.55f, 1.0f, 1.4f};
            float tl = bt_trip_level(&core) * strength[opt_trip & 3];
            trip_window_set(tl > 1.0f ? 1.0f : tl, bt_trip_class(&core));
        }
        {   /* the shop with the game's credits */
            core.credits_mode = credits_code != 0;
            core.game_credits = credits_balance;
            LONG done = InterlockedExchange(&credits_buy_done, -1);
            if (done >= 0) bt_shop_credit_done(&core, done & 0xFFFF, (done >> 16) & 1, credits_balance);
            if (!core.credits_mode && core.credit_buy_item >= 0) core.credit_buy_item = -1;
            static int handed = -1;
            if (core.credit_buy_item < 0) handed = -1;
            else if (handed != core.credit_buy_item && credits_buy_item < 0) {
                handed = core.credit_buy_item;
                credits_buy_cost = core.credit_buy_cost;
                InterlockedExchange(&credits_buy_item, handed);
                if (credits_backup == 0) InterlockedExchange(&credits_backup, 1);
            }
        }
        fill_phone_settings(&core);
        n = bt_take_events(&core, events, TS_MAX_EVENTS);
        for (int i = 0; i < n; ++i) save |= events[i].kind == TS_EV_SAVE;
        bt_hud(&core, &h);
        job = core.active;
        de = core.german;
        InterlockedExchange(&phone_is_open, core.phone_open);
        if (save) stats = core;
        size_t empire_len = 0;
        if (save || core.empire_dirty || (core.odo_dirty && core.t - core.odo_saved_t > 30.0)) {
            empire_len = bt_empire_save(&core, empire_text, sizeof(empire_text));
            core.empire_dirty = core.odo_dirty = 0;
            core.odo_saved_t = core.t;
        }
        ReleaseSRWLockExclusive(&lock);
        if (log_line_out[0])
            append_file(log_csv_path, de ? bt_log_csv_head_de : bt_log_csv_head_en, log_line_out, strlen(log_line_out));
        if (tele_len && GetTickCount64() - tele_flush_t > 2000) tele_flush_t = GetTickCount64(), tele_flush();
        if (empire_len && empire_path[0]) { /* write a new file, then swap it in */
            wchar_t tmp[MAX_PATH];
            if (_snwprintf(tmp, MAX_PATH, L"%ls.new", empire_path) > 0) {
                FILE *f = _wfopen(tmp, L"wb");
                if (f) {
                    int ok = fwrite(empire_text, 1, empire_len, f) == empire_len;
                    ok &= fclose(f) == 0;
                    if (ok) MoveFileExW(tmp, empire_path, MOVEFILE_REPLACE_EXISTING);
                }
            }
        }

        if (pressed >= 0) phone_setting_set(pressed, -1);
        if (want_row >= 0) phone_setting_set(want_row, want_value);
        credits_worker_step(de);
        if (!logged_car && car_samples > 0) {
            logged_car = 1;
            log_line("the own car is seen (first sample)");
        }
        for (int i = 0; i < n; ++i) deliver(&events[i]);
        if (save) save_stats(&stats);

        uint32_t ui = api->api_version >= 10 ? api->ui_status(mod) : 0;
        int page = !(ui & FH2_UI_TOASTS) || (ui & FH2_UI_ON_SCREEN); /* not over the pause menu or the map */
        {   /* the speed warning's tones while the sign shows */
            int level = opt_speed_warn && opt_sounds > 0 && h.sign_limit > 0 && page ? h.sign_over : 0;
            int r = ts_speed_warn(&warn_state, level, (double)GetTickCount64() / 1000.0);
            if (r == TS_WARN_YELLOW) sfx_play(SFX_SPEED_WARN, SFX_SLOT_WARN);
            else if (r == TS_WARN_RED) sfx_play(SFX_SPEED_ALARM, SFX_SLOT_WARN);
            else if (r == TS_WARN_STOP) sfx_stop(SFX_SLOT_WARN);
        }
        TsHud hud_h = h;
        if (phone_window_ok()) {
            phone_window_show(&h, opt_phone_style | opt_device << 8, h.panel && page);
            hud_h.panel = 0;
            phone_window_dash(&h, (job || h.card.kind) && page && opt_dash);
            if (job && opt_dash) hud_h.chips = 0;
        } else {
            phone_window_show(&h, 0, 0);
            phone_window_dash(&h, 0);
        }
        push_hud(&hud_h);
        phone_popup(&hud_h, de, job);
        fallback_status(&h, job && !h.panel);
    }
}

/* ------------------------------------------------------------------ keys, settings rows, the page */

/* 3.1: the phone window's clicks (its own thread) */
static void phone_click(int what, int arg) {
    if (what == PHONE_IN_STEPS) InterlockedExchangeAdd(&want_steps, arg);
    else if (what == PHONE_IN_ACCEPT) InterlockedExchange(&want_accept, 1);
    else if (what == PHONE_IN_BACK) InterlockedExchange(&want_back, 1);
    else if (what == PHONE_IN_TAB) InterlockedExchangeAdd(&want_tab, arg);
}

static void on_hotkey(void *user, const char *key) {
    (void)user;
    if (!strcmp(key, "Phone")) InterlockedExchange(&want_toggle, 1);
    else if (!strcmp(key, "Next")) InterlockedExchange(&want_next, 1);
    else if (!strcmp(key, "Accept")) InterlockedExchange(&want_accept, 1);
    else if (!strcmp(key, "Prev")) InterlockedExchange(&want_prev, 1);
    else if (!strcmp(key, "Back")) InterlockedExchange(&want_back, 1);
    else if (!strcmp(key, "TabLeft")) InterlockedExchange(&want_tab, -1);
    else if (!strcmp(key, "TabRight")) InterlockedExchange(&want_tab, 1);
    else if (!strcmp(key, "Foot")) InterlockedExchange(&want_foot, 1);
}

static void on_rebind(void *user, const char *key, uint32_t vk, uint32_t modifiers, uint32_t pad) {
    (void)user;
    for (int i = 0; i < KEYS; ++i)
        if (!strcmp(key, key_names[i])) key_vk[i] = vk, key_mod[i] = modifiers, key_pad[i] = pad;
    save_settings();
}

static void on_setting(void *user, const char *key, int value) {
    (void)user;
    if (!strcmp(key, "WipeSave") || !strcmp(key, "WipeTele")) { /* 4.0: armed by the first press, done by the second (or "Yes" in the menu) */
        int tele = !strcmp(key, "WipeTele");
        int *armed = tele ? &opt_wipe_tele : &opt_wipe_save;
        if (*armed && GetTickCount64() - wipe_armed_t < 8000) {
            *armed = 0;
            InterlockedExchange(&want_wipe, tele ? 2 : 1);
        } else *armed = 1, wipe_armed_t = GetTickCount64();
        return;
    }
    if (!strcmp(key, "WipeSaveMenu") || !strcmp(key, "WipeTeleMenu")) { /* the mod menu: "Yes, delete now" */
        if (value == 1) InterlockedExchange(&want_wipe, !strcmp(key, "WipeTeleMenu") ? 2 : 1);
        if (value && api->api_version >= 4) api->set_setting(mod, key, 0);
        return;
    }
    if (!strcmp(key, "SpeedWarning")) opt_speed_warn = value != 0;
    else if (!strcmp(key, "Siren")) opt_siren = value != 0;
    else if (!strcmp(key, "TripEffect")) opt_trip = value >= 0 && value <= 3 ? value : 2;
    else if (!strcmp(key, "Difficulty")) opt_difficulty = value >= 0 && value <= 3 ? value : 1;
    else if (!strcmp(key, "SpeedLimits")) opt_limits = value >= 0 && value <= 3 ? value : 2;
    else if (!strcmp(key, "TelemetryCsv")) opt_tele = value != 0;
    else if (!strcmp(key, "RidePanel")) opt_dash = value != 0;
    else if (!strcmp(key, "Sounds")) {
        int was = opt_sounds;
        opt_sounds = value < 0 || value > 3 ? 2 : value;
        if (opt_sounds != was) {
            sounds_load();
            if (opt_sounds > 0) sfx_play(SFX_REQUEST, -1);
        }
    } else if (!strcmp(key, "AutoNavigation")) {
        opt_nav = value != 0;
        AcquireSRWLockExclusive(&lock);
        bt_renew_nav(&core);
        ReleaseSRWLockExclusive(&lock);
    } else if (!strcmp(key, "TimeLimit")) opt_time_limit = value >= 0 && value <= 2 ? value : 1;
    else if (!strcmp(key, "Police")) opt_police = value >= 0 && value <= 2 ? value : 1;
    else if (!strcmp(key, "Pay")) opt_pay = value >= 0 && value <= 4 ? value : 2;
    else if (!strcmp(key, "Language")) opt_language = value >= 0 && value <= 2 ? value : 0;
    else if (!strcmp(key, "PhoneStyle")) opt_phone_style = value >= 0 && value < TS_THEMES ? value : TS_THEME_NARCO;
    else if (!strcmp(key, "Device")) opt_device = value >= 0 && value < TS_DEVICES ? value : 0;
    save_settings();
}

/* the page under Pause > MODS > YOUR MODS > Blow Taxi: the offers for the controller */
static char page_text[16][2][96];
static FH2PageRow page_rows[16];
static char page_keys[16][8];

static void page_open(void *user, const char *page_key) {
    (void)user;
    (void)page_key;
    AcquireSRWLockExclusive(&lock);
    if (!core.active && !core.offer_count) bt_refresh_offers(&core);
    static BtCore c;
    c = core;
    ReleaseSRWLockExclusive(&lock);
    int de = c.german, n = 0;
#define ROW(key_, label_, value_, style_)                                                                              \
    do {                                                                                                               \
        if (n < 16) {                                                                                                  \
            memset(&page_rows[n], 0, sizeof(page_rows[n]));                                                            \
            page_rows[n].size = sizeof(FH2PageRow);                                                                    \
            page_rows[n].key = key_;                                                                                   \
            snprintf(page_text[n][0], 96, "%s", label_);                                                               \
            snprintf(page_text[n][1], 96, "%s", value_);                                                               \
            page_rows[n].label = page_text[n][0];                                                                      \
            page_rows[n].value = page_text[n][1];                                                                      \
            page_rows[n].style = style_;                                                                               \
            n++;                                                                                                       \
        }                                                                                                              \
    } while (0)
    char a[96], b[96], g[24];
    snprintf(a, sizeof(a), "Level %d · %s", c.level, bt_rank_name(c.level, de));
    snprintf(b, sizeof(b), "%lld XP", c.xp);
    ROW(NULL, a, b, FH2_ROW_HEADING);
    if (c.active) {
        bt_grams_text(c.job.grams, de, g, sizeof(g));
        snprintf(a, sizeof(a), "%s %s · %s", g, bt_drug_name(&c, c.job.drug), bt_kind_name(&c, c.job.kind));
        snprintf(b, sizeof(b), "Heat %d%%", (int)(c.heat + 0.5f));
        ROW(NULL, a, b, FH2_ROW_NORMAL);
        ROW("cancel", de ? "Auftrag abbrechen" : "Cancel job", "", FH2_ROW_NORMAL);
    } else {
        for (int i = 0; i < c.offer_count && i < 8; ++i) {
            const BtOffer *o = &c.offers[i];
            bt_grams_text(o->grams, de, g, sizeof(g));
            snprintf(a, sizeof(a), "%s · %s %s", bt_kind_name(&c, o->kind), g, bt_drug_name(&c, o->drug));
            snprintf(b, sizeof(b), "%s%s", ts_cr(de, o->pay), bt_car_fits(&c, o) ? "" : (de ? " · falsches Auto" : " · wrong car"));
            snprintf(page_keys[i], sizeof(page_keys[i]), "o%d", i);
            ROW(page_keys[i], a, b, FH2_ROW_NORMAL);
        }
        if (!c.offer_count) ROW(NULL, de ? "Gerade keine Aufträge" : "No jobs right now", "", FH2_ROW_DIM);
    }
#undef ROW
    api->set_page_rows(mod, "App", page_rows, (uint32_t)n);
}

static void page_select(void *user, const char *page_key, const char *row_key) {
    (void)user;
    (void)page_key;
    if (!row_key) return;
    if (!strcmp(row_key, "cancel")) InterlockedExchange(&want_cancel, 1);
    else if (row_key[0] == 'o') InterlockedExchange(&want_offer, atoi(row_key + 1));
}

static void add_choice(const char *key, const char *label, const char *desc, const char *const *choices, int count, int value) {
    FH2Setting s;
    memset(&s, 0, sizeof(s));
    s.size = sizeof(s);
    s.key = key;
    s.label = label;
    s.description = desc;
    s.value = value;
    s.on_change = on_setting;
    if (count > 2 && api->api_version >= 9) {
        s.kind = FH2_SETTING_CHOICE;
        s.choices = choices;
        s.choice_count = (uint32_t)count;
    }
    api->add_setting(mod, &s);
}

static void add_rows(void) {
    if (api->api_version < 4) return;
    const char *police[3] = {TR("row.Police.choice.0", "Relaxed"), TR("row.Police.choice.1", "Normal"), TR("row.Police.choice.2", "Hard")};
    add_choice("Police", TR("row.Police.label", "Police"),
               TR("row.Police.description", "How many checkpoints and patrols there are, how quickly the heat rises and how fast the police chase you."),
               police, 3, opt_police);
    const char *pay[5] = {"50 %", "75 %", "100 %", "150 %", "200 %"};
    add_choice("Pay", TR("row.Pay.label", "Pay"), TR("row.Pay.description", "How much the jobs pay, in real game credits."), pay, 5, opt_pay);
    const char *limits[3] = {TR("row.TimeLimit.choice.0", "Relaxed"), TR("row.TimeLimit.choice.1", "Normal"), TR("row.TimeLimit.choice.2", "Strict")};
    add_choice("TimeLimit", TR("row.TimeLimit.label", "Time limits"), TR("row.TimeLimit.description", "How much time the buyers give you."), limits, 3,
               opt_time_limit);
    add_choice("AutoNavigation", TR("row.AutoNavigation.label", "Auto GPS"),
               TR("row.AutoNavigation.description", "Sets the game's GPS to each supplier and buyer."), NULL, 2, opt_nav);
    add_choice("RidePanel", TR("row.RidePanel.label", "Panel by the speedometer"),
               TR("row.RidePanel.description", "While a job runs: speed limit, G-meter, heat, time and the goods' condition, bottom right."), NULL, 2,
               opt_dash);
    const char *vol[4] = {TR("row.Sounds.choice.0", "Off"), TR("row.Sounds.choice.1", "Quiet"), TR("row.Sounds.choice.2", "Normal"),
                          TR("row.Sounds.choice.3", "Loud")};
    add_choice("Sounds", TR("row.Sounds.label", "Mod sounds"),
               TR("row.Sounds.description", "Siren, police radio, handoff, level up, payout. Own WAVs: put them in BlowTaxi\\sounds."), vol, 4, opt_sounds);
    add_choice("Siren", TR("row.Siren.label", "Siren & police radio"),
               TR("row.Siren.description", "The siren in a chase and at raids, and the police radio crackle. Off: silent, the pop-ups stay."), NULL, 2, opt_siren);
    add_choice("SpeedWarning", TR("row.SpeedWarning.label", "Speed warning tones"),
               TR("row.SpeedWarning.description", "A tone when you go over the local limit with goods on board."), NULL, 2, opt_speed_warn);
    const char *diff[4] = {TR("row.Difficulty.choice.0", "Relaxed"), TR("row.Difficulty.choice.1", "Normal"), TR("row.Difficulty.choice.2", "Hard"),
                           TR("row.Difficulty.choice.3", "Nightmare")};
    add_choice("Difficulty", TR("row.Difficulty.label", "Difficulty"),
               TR("row.Difficulty.description", "How fast the heat rises, how many patrols, how hard escapes and raids are; harder pays more and gives more XP."),
               diff, 4, opt_difficulty);
    const char *lims[4] = {TR("row.SpeedLimits.choice.0", "Off"), TR("row.SpeedLimits.choice.1", "Generous (+20)"), TR("row.SpeedLimits.choice.2", "Normal"),
                           TR("row.SpeedLimits.choice.3", "Strict (-10)")};
    add_choice("SpeedLimits", TR("row.SpeedLimits.label", "Speed limits"),
               TR("row.SpeedLimits.description", "Off: speed never draws heat. Generous: 20 km/h more. Strict: 10 less and almost no leeway. Seeds and chemicals never have a limit."),
               lims, 4, opt_limits);
    const char *trip[4] = {TR("row.TripEffect.choice.0", "Off"), TR("row.TripEffect.choice.1", "Soft"), TR("row.TripEffect.choice.2", "Normal"),
                           TR("row.TripEffect.choice.3", "Strong")};
    add_choice("TripEffect", TR("row.TripEffect.label", "High effect"),
               TR("row.TripEffect.description", "Colours and waves over the picture after consuming; more units, a stronger effect. Borderless or windowed mode."),
               trip, 4, opt_trip);
    add_choice("TelemetryCsv", TR("row.TelemetryCsv.label", "Telemetry CSV"),
               TR("row.TelemetryCsv.description", "Writes BlowTaxi\\telemetry\\*.csv (10 per second) for fh2_telemetrie.html: car ID, speed, drift, g, position."),
               NULL, 2, opt_tele);
#ifndef BT_LANG
    const char *langs[3] = {TR("row.Language.choice.0", "Game"), "Deutsch", "English"};
    add_choice("Language", TR("row.Language.label", "Language"), TR("row.Language.description", "The mod's texts."), langs, 3, opt_language);
#endif
    static const char *themes[TS_THEMES];
    for (int i = 0; i < TS_THEMES; ++i) themes[i] = ts_theme_name(i, 0);
    add_choice("PhoneStyle", TR("row.PhoneStyle.label", "Phone design"), TR("row.PhoneStyle.description", "The burner phone's look."), themes, TS_THEMES,
               opt_phone_style);
    static const char *wipe[3];
    wipe[0] = TR("row.Wipe.choice.0", "No"), wipe[1] = TR("row.Wipe.choice.1", "Yes, delete now");
    add_choice("WipeSaveMenu", TR("row.WipeSave.label", "Delete the save"),
               TR("row.WipeSave.description", "Career, levels, cars' levels, empire, businesses and logbook start from zero. Settings and keys stay."), wipe, 2, 0);
    add_choice("WipeTeleMenu", TR("row.WipeTele.label", "Delete the telemetry"),
               TR("row.WipeTele.description", "Deletes BlowTaxi\\telemetry\\*.csv and the cars' telemetry, records and distances by purpose."), wipe, 2, 0);
    const char *devices[TS_DEVICES] = {"Phone", "Edge", "Tablet"};
    add_choice("Device", TR("row.Device.label", "Device"), TR("row.Device.description", "Phone, slim Edge phone or tablet."), devices, TS_DEVICES,
               opt_device);
}

static void add_keys(void) {
    if (api->api_version < 9) {
        log_line("the platform has no hotkeys (API %u): use the page under Pause > MODS > YOUR MODS", api->api_version);
        return;
    }
    const char *labels[KEYS] = {TR("hotkey.Phone.label", "Burner phone open/close"), TR("hotkey.Next.label", "Next entry"),
                                TR("hotkey.Accept.label", "Take job / cancel"), TR("hotkey.Prev.label", "Previous entry"),
                                TR("hotkey.Back.label", "Back"), TR("hotkey.TabLeft.label", "Tab to the left"), TR("hotkey.TabRight.label", "Tab to the right"),
                                TR("hotkey.Foot.label", "Get out / in (with Gripline: its walk key)")};
    for (int i = 0; i < KEYS; ++i) {
        FH2Hotkey k;
        memset(&k, 0, sizeof(k));
        k.size = sizeof(k);
        k.key = key_names[i];
        k.label = labels[i];
        k.vk = key_vk[i];
        k.modifiers = key_mod[i];
        k.pad_chord = key_pad[i];
        k.on_press = on_hotkey;
        k.on_rebind = on_rebind;
        if (!api->add_hotkey(mod, &k)) log_line("hotkey %s not added (see above)", key_names[i]);
    }
}

static void add_page(void) {
    if (api->api_version < 8) return;
    FH2Page p;
    memset(&p, 0, sizeof(p));
    p.size = sizeof(p);
    p.key = "App";
    p.title = "Blow Taxi";
    p.label = TR("page.App.label", "Blow Taxi (jobs)");
    p.description = TR("page.App.description", "Take jobs with the controller; your level.");
    p.on_open = page_open;
    p.on_select = page_select;
    if (!api->add_page(mod, &p)) log_line("the page could not be added (see above)");
}

/* ------------------------------------------------------------------ entry */

FH2MOD_EXPORT int fh2mod_init(const FH2ModApi *platform) {
    if (!platform || platform->api_version < 3) return 1;
    api = platform;
    FH2ModInfo info;
    memset(&info, 0, sizeof(info));
    info.size = sizeof(info);
    info.name = MOD_NAME;
    info.version = MOD_VERSION;
    info.platform_version = "2.9.0";
    info.check_updates = 0;
    info.description = "Blow Taxi - the best courier in the universe. Deliver packages on a burner phone (F6), drive inconspicuously, "
                       "shake off the police, level up and unlock more. Pays real game credits.";
    info.offline_only = 1;
    mod = api->register_mod(&info);
    if (!mod) return 0;
    if (api->api_version >= 10 && api->size >= offsetof(FH2ModApi, add_translation) + sizeof(api->add_translation) && api->add_translation)
        log_line("German menu texts: %d", api->add_translation(mod, "de", bt_l10n_de, strlen(bt_l10n_de)));

    wchar_t folder[MAX_PATH];
    int folder_ok = 0;
    if (api->azimuth_dir && _snwprintf(folder, MAX_PATH, L"%ls\\%ls", api->azimuth_dir, MOD_FOLDER) > 0) {
        folder_ok = 1;
        CreateDirectoryW(folder, NULL);
        _snwprintf(ini_path, MAX_PATH, L"%ls\\BlowTaxi.ini", folder);
        _snwprintf(empire_path, MAX_PATH, L"%ls\\BlowTaxi-empire.txt", folder);
        _snwprintf(sound_folder, MAX_PATH, L"%ls\\sounds", folder);
        _snwprintf(tele_folder, MAX_PATH, L"%ls\\telemetry", folder);
        _snwprintf(log_csv_path, MAX_PATH, L"%ls\\%ls", folder, language_german() ? L"BlowTaxi-Logbuch.csv" : L"BlowTaxi-Logbook.csv");
    }
    if (api->api_version >= 9) {
        const wchar_t *path = api->session_log_path(mod, MOD_FOLDER, 5);
        if (path) log_file = _wfopen(path, L"w");
    }
    log_line("%s %s, platform %s (API %u)", MOD_NAME, MOD_VERSION, api->platform_version, api->api_version);

    load_settings();
    map_load(folder_ok ? folder : NULL);
    sounds_load();
    save_settings();
    bt_init(&core, (uint32_t)GetTickCount() ^ (uint32_t)GetCurrentProcessId() * 2654435761u, language_german());
    load_stats();
    {   /* 2.0: the empire file */
        size_t n = 0;
        char *text = empire_path[0] ? (char *)read_whole(empire_path, sizeof(empire_text) - 1, &n) : NULL;
        if (text) {
            memcpy(empire_text, text, n);
            empire_text[n] = 0;
            free(text);
            bt_empire_load(&core, empire_text);
        }
        int owned = 0;
        for (int i = 0; i < BT_PROPS; ++i) owned += core.props[i].owned && bt_prop_defs[i].cost > 0;
        log_line("empire: %d properties, %d cars on the odometer", owned, core.odo_n);
    }
    core.time_factor = time_factor();
    log_line("career: level %d, %lld XP, %d deliveries", core.level, core.xp, core.deliveries);

    if (api->api_version >= 10) api->ui_uses(mod, FH2_UI_USES_TOASTS);
    add_rows();
    add_keys();
    add_page();
    add_hud();
    credits_snapshot();

    install_key_hook();
    HANDLE keys = CreateThread(NULL, 0, keys_thread, NULL, 0, NULL);
    if (keys) CloseHandle(keys);
    phone_window_start(log_line);
    phone_window_input(phone_click);
    trip_window_start(log_line);
    phone_window_dash_place(opt_dash_right, opt_dash_bottom);
    HANDLE thread = CreateThread(NULL, 0, worker, NULL, 0, NULL);
    if (thread) CloseHandle(thread);
    else log_line("could not start the worker thread");
    return 0;
}

BOOL WINAPI DllMain(HINSTANCE instance, DWORD reason, LPVOID reserved) {
    (void)instance;
    (void)reserved;
    if (reason == DLL_PROCESS_ATTACH) DisableThreadLibraryCalls(instance);
    return TRUE;
}
