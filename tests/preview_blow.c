/* Blow Taxi: pictures of the phone and the ride panel without the game (for the README and for checking the look).
   Writes <dir>/<name>.bgra + .json; tools/phone_preview.py turns them into PNGs (with stand-in fonts).
   Usage: preview_blow <dir> */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "blow.h"
#include "phone_draw.h"
#include "stops.h"
#include "cars.h"
#include "blow_internal.h"

static FILE *json;
static int first_text;

static void json_str(const char *s) {
    fputc('"', json);
    for (; *s; ++s) {
        if (*s == '"' || *s == '\\') fputc('\\', json), fputc(*s, json);
        else if ((unsigned char)*s < 32) fprintf(json, "\\u%04x", *s);
        else fputc(*s, json);
    }
    fputc('"', json);
}

static void on_text(void *user, const TsPhoneText *t) {
    (void)user;
    if (!t->utf8 || !t->utf8[0]) return;
    fprintf(json, "%s{\"text\":", first_text ? "" : ",");
    first_text = 0;
    json_str(t->utf8);
    fprintf(json, ",\"x\":%d,\"y\":%d,\"w\":%d,\"h\":%d,\"size\":%d,\"weight\":%d,\"color\":%u,\"align\":%d,\"wrap\":%d}", t->x, t->y, t->w, t->h,
            t->size, t->weight, t->color, t->align, t->wrap);
}

static const char *dir;

static void begin(const char *name, int w, int h, uint32_t **px, TsPhoneCanvas *cv) {
    char path[512];
    snprintf(path, sizeof(path), "%s/%s.json", dir, name);
    json = fopen(path, "w");
    fprintf(json, "{\"w\":%d,\"h\":%d,\"texts\":[", w, h);
    first_text = 1;
    *px = calloc((size_t)w * h, 4);
    memset(cv, 0, sizeof(*cv));
    cv->px = *px, cv->w = w, cv->h = h, cv->text = on_text;
}

static void end(const char *name, uint32_t *px, int w, int h) {
    fprintf(json, "]}\n");
    fclose(json);
    char path[512];
    snprintf(path, sizeof(path), "%s/%s.bgra", dir, name);
    FILE *f = fopen(path, "wb");
    fwrite(px, 4, (size_t)w * h, f);
    fclose(f);
    free(px);
}

static void phone(const char *name, const BtCore *c, int theme) {
    TsHud h;
    bt_hud(c, &h);
    int w, hh;
    ts_device_size(TS_DEVICE_PHONE, 1.0f, &w, &hh);
    uint32_t *px;
    TsPhoneCanvas cv;
    begin(name, w, hh, &px, &cv);
    ts_device_draw(&h, TS_DEVICE_PHONE, theme, 1.0f, "23:42", &cv);
    ts_device_finish(TS_DEVICE_PHONE, theme, 1.0f, &cv);
    end(name, px, w, hh);
}

static void dash(const char *name, const BtCore *c, int theme) {
    TsHud h;
    bt_hud(c, &h);
    int w, hh;
    ts_dash_size(1.0f, &w, &hh);
    uint32_t *px;
    TsPhoneCanvas cv;
    begin(name, w, hh, &px, &cv);
    ts_dash_draw(&h, theme, 1.0f, &cv);
    ts_dash_finish(1.0f, &cv);
    end(name, px, w, hh);
}

static void sample(BtCore *c, float x, float z, float vx, float vz) {
    TsCar car;
    memset(&car, 0, sizeof(car));
    car.pos[0] = x, car.pos[2] = z, car.vel[0] = vx, car.vel[2] = vz;
    car.fwd[2] = 1.0f, car.right[0] = 1.0f;
    bt_car_sample(c, 1.0f / 30.0f, &car);
}

int main(int argc, char **argv) {
    dir = argc > 1 ? argv[1] : ".";
    static BtCore c;
    bt_init(&c, 42, 1);
    c.level = 12;
    c.xp = bt_xp_for_level(12) + 900;
    c.game_credits = 1284500;
    c.deliveries = 61, c.streak = 4, c.best_streak = 9, c.busts = 3, c.escapes = 7, c.earned = 2140000, c.best_pay = 96400;
    c.wanted = 2.2f;
    c.upgrades = 1u << BT_UP_SCANNER | 1u << BT_UP_TINT;
    for (unsigned i = 0; i < ts_car_count; ++i)
        if (ts_cars[i].group == TS_GROUP_SPORTS && ts_cars[i].make[0]) {
            bt_set_car(&c, ts_cars[i].media);
            break;
        }
    const float *p = ts_places[5].pos;
    for (int i = 0; i < 30; ++i) sample(&c, p[0], p[2], 0, 0);
    for (int i = 0; i < 3; ++i) c.grams[i] = 4200 + 900 * i;
    bt_refresh_offers(&c);
    c.phone_open = 1;
    /* 2.0: an empire */
    for (int i = 0; i < BT_PROPS; ++i)
        if (bt_prop_defs[i].cost > 0 && bt_prop_defs[i].level <= 12 && (i % 2 == 0 || bt_prop_defs[i].kind == BT_PROP_WAREHOUSE)) c.props[i].owned = 1;
    c.props[6].grow_strain = 9, c.props[6].grow_plants = 6, c.props[6].grow_end = c.t + 222;
    c.props[6].stock[BT_DRUGS + 3] = 840;
    c.props[16].stock[BT_DRUGS + 9] = 2400, c.props[16].stock[BT_MDMA] = 900, c.props[16].dealers = 2;
    c.props[12].owned = 1, c.props[12].lab_recipe = 0, c.props[12].lab_end = c.t + 130, c.props[12].cooks = 1;
    c.props[12].chem[BT_EL_C] = 40, c.props[12].chem[BT_EL_H] = 52, c.props[12].chem[BT_EL_N] = 6;
    c.market_hot = BT_MDMA, c.market[BT_MDMA] = 1.45f;
    c.talents[BT_T_CALM] = 2, c.talents[BT_T_HAGGLE] = 3, c.talents[BT_T_GREEN] = 1;
    c.connections = 1u << BT_C_COP | 1u << BT_C_SEEDS;
    c.spotters = 1;
    const char *cars[5] = {0};
    int nc = 0;
    for (unsigned i = 0; i < ts_car_count && nc < 5; ++i)
        if (ts_cars[i].make[0] && (i % 37 == 0)) cars[nc++] = ts_cars[i].media;
    for (int i = 0; i < nc; ++i) {
        snprintf(c.odo[c.odo_n].media, sizeof(c.odo[0].media), "%s", cars[i]);
        c.odo[c.odo_n++].metres = 4567.0 * (i + 1) * (i + 2);
    }
    snprintf(c.odo[c.odo_n].media, sizeof(c.odo[0].media), "%.39s", c.car_media);
    c.odo[c.odo_n].metres = 81234.0;
    c.odo_i = c.odo_n++;
    bt_refresh_offers(&c);
    c.tab = BT_TAB_JOBS;
    phone("01_jobs", &c, TS_THEME_NARCO);
    c.tab = BT_TAB_EMPIRE, c.sel = 6;
    phone("08_empire", &c, TS_THEME_NARCO);
    c.emp_prop = 16, c.emp_sel = 0;
    phone("09_warehouse", &c, TS_THEME_NARCO);
    c.emp_prop = 0, c.emp_sel = 0;
    c.emp_pick = BT_PK_STRAIN_SHOP, c.emp_pick_sel = 4;
    phone("10_seeds", &c, TS_THEME_NARCO);
    c.emp_prop = -1, c.emp_pick = 0;
    c.tab = BT_TAB_GARAGE, c.sel = 0;
    phone("11_garage", &c, TS_THEME_MIAMI);
    c.tab = BT_TAB_PROFILE, c.prof_view = 1, c.prof_sel = 1;
    phone("12_talents", &c, TS_THEME_MIAMI);
    c.prof_view = 3, c.prof_sel = 0;
    phone("13_protection", &c, TS_THEME_NARCO);
    c.prof_view = 0, c.prof_sel = 0;
    c.tab = BT_TAB_GOODS, c.v_view = 0, c.v_sel = 1 + BT_MDMA;
    phone("02_lexicon", &c, TS_THEME_NARCO);
    c.v_view = 1, c.v_item = BT_KOKAIN;
    phone("15_drug", &c, TS_THEME_NARCO);
    c.v_view = 2, c.v_item = 9;
    phone("16_strain", &c, TS_THEME_MIAMI);
    c.v_view = 3, c.v_sel = 2;
    phone("17_elements", &c, TS_THEME_NARCO);
    c.v_view = 4, c.v_item = BT_EL_BR;
    phone("18_bromine", &c, TS_THEME_NARCO);
    c.v_view = 0;
    /* 3.0: attributes, achievements, the logbook, statistics, territories, the shop's categories, telemetry */
    c.stats[BT_S_DRIVE] = 6, c.stats[BT_S_STEALTH] = 8, c.stats[BT_S_TRADE] = 4, c.stats[BT_S_RESPECT] = 3;
    c.items[0] = c.items[2] = c.items[27] = 1;
    c.achs = 0x1F3;
    c.now = 1764450000 + 79200;
    bt_daily_step(&c);
    c.daily_have[0] = 1;
    for (int i = 0; i < 6; ++i) {
        c.job.kind = i % 3, c.job.mode = 0, c.job.drug = (i * 7) % BT_DRUGS, c.job.grams = 120 + 40 * i, c.job.pickup = 9 + i, c.job.dest[0] = 20 + 3 * i, c.job.drops = 1;
        c.driven_m = 3200.0f + 900.0f * i, c.job_t0 = c.t - 300 - 40 * i, c.job_pay = 8000 + 3100 * i, c.job_xp = 140 + 20 * i, c.job_top = 120 + 9 * i;
        c.heat_max = 20 + 10 * i, c.quality = 90, c.paid_drops = 1, c.picked_at = (double)(c.now - 400 + 900 * i), c.now += 900;
        bt_log_job(&c, i == 4 ? BT_LOG_BUSTED : BT_LOG_DONE);
    }
    c.infl[0][BT_GANGS] = 58, c.infl[0][0] = 30, c.infl[0][1] = 6, c.infl[0][2] = 3, c.infl[0][3] = 3, c.owner[0] = BT_GANGS, c.guards[0] = 2;
    c.infl[6][BT_GANGS] = 22, c.infl[6][1] = 60, c.infl[6][0] = 8, c.infl[6][2] = 6, c.infl[6][3] = 4;
    c.tab = BT_TAB_PROFILE, c.prof_view = 4, c.prof_sel = 1;
    phone("19_attributes", &c, TS_THEME_NARCO);
    c.prof_view = 5, c.prof_sel = 3;
    phone("20_achievements", &c, TS_THEME_MIAMI);
    c.prof_view = 6, c.prof_sel = 0;
    phone("21_daily", &c, TS_THEME_NARCO);
    c.prof_view = 7, c.prof_sel = 1;
    phone("22_logbook", &c, TS_THEME_NARCO);
    c.prof_view = 8, c.prof_sel = 0;
    phone("23_statistics", &c, TS_THEME_MIAMI);
    c.prof_view = 9, c.prof_sel = 0, c.high_drug = BT_LSD, c.high_units = 2, c.high_t0 = c.t - 60, c.high_until = c.t + 600, c.come_until = c.t + 900, c.load = 34, c.craving = 12;
    phone("24_body", &c, TS_THEME_NARCO);
    c.prof_view = 0;
    c.tab = BT_TAB_EMPIRE, c.emp_prop = -2, c.v_view = 0, c.v_sel = 0;
    phone("25_territories", &c, TS_THEME_NARCO);
    c.v_view = 1, c.v_item = 6, c.v_sel = 0;
    phone("26_territory", &c, TS_THEME_NARCO);
    c.emp_prop = -1, c.v_view = 0;
    c.tab = BT_TAB_SHOP, c.v_view = 0, c.v_sel = 1;
    phone("27_shop", &c, TS_THEME_MIAMI);
    c.v_view = 1, c.v_item = 4, c.v_sel = 2;
    phone("28_labgear", &c, TS_THEME_NARCO);
    c.v_view = 0;
    {
        BtTele *t = &c.tele[c.odo_i];
        t->drive_s = 5400, t->total_s = 6100, t->top = 287, t->gl = 0.61f, t->gb = 1.12f, t->gt = 1.04f, t->dm = 38, t->dd = 95, t->segs = 14;
        float h[BT_HIST] = {120, 340, 610, 880, 940, 720, 520, 380, 300, 190, 120, 70, 50, 30, 20, 10};
        memcpy(t->hist, h, sizeof(h));
    }
    c.tab = BT_TAB_GARAGE, c.v_view = 1, c.v_item = c.odo_i;
    phone("29_telemetry", &c, TS_THEME_NARCO);
    c.v_view = 0;
    /* 3.1 */
    c.crew_n = 7, c.crew_gear = 2;
    for (int i = 0; i < BT_ITEMS; ++i) if (bt_items[i].cat == BT_IC_HOME && bt_items[i].level <= 12) c.items[i] = 2;
    c.tab = BT_TAB_SHOP, c.v_view = 1, c.v_item = 1 + BT_IC_HOME, c.v_sel = 3;
    phone("30_homes", &c, TS_THEME_MIAMI);
    for (int i = 0; i < BT_ITEMS; ++i) if (bt_items[i].cat == BT_IC_BOOK) { c.items[i] = 1; c.v_view = 2, c.v_item = i, c.v_sel = 0; break; }
    phone("31_book", &c, TS_THEME_NARCO);
    c.v_view = 1, c.v_item = 1 + BT_IC_SECURITY, c.v_sel = 1;
    phone("32_security", &c, TS_THEME_NARCO);
    c.v_view = 0;
    c.tab = BT_TAB_EMPIRE, c.emp_prop = -2, c.v_view = 2, c.v_sel = 0;
    phone("33_crew", &c, TS_THEME_NARCO);
    c.emp_prop = -3, c.v_view = 0, c.v_sel = 1;
    phone("34_stock", &c, TS_THEME_MIAMI);
    c.emp_prop = 16, c.emp_sel = 0, c.props[16].lvl = 2;
    phone("35_place", &c, TS_THEME_NARCO);
    c.emp_prop = -1;
    {
        BtLog *l = &c.log[(c.log_head + BT_LOG - 1) % BT_LOG];
        const float *a2 = ts_places[l->pickup].pos, *b2 = ts_places[l->dest].pos;
        l->rn = 30;
        for (int k = 0; k < 30; ++k) l->rx[k] = (short)(a2[0] + (b2[0] - a2[0]) * k / 29.0f + 300.0f * sinf(k * 0.4f)), l->rz[k] = (short)(a2[2] + (b2[2] - a2[2]) * k / 29.0f);
    }
    c.tab = BT_TAB_PROFILE, c.prof_view = 7, c.prof_sel = 0, c.log_map = 1;
    phone("36_route", &c, TS_THEME_NARCO);
    c.log_map = 0, c.prof_view = 4, c.prof_sel = BT_S_NERVES;
    phone("37_nerves", &c, TS_THEME_MIAMI);
    c.prof_view = 0;
    c.tab = BT_TAB_MAP, c.map_zoom = 2;
    c.upgrades |= 1u << BT_UP_RADIO;
    phone("38_map_homes", &c, TS_THEME_NARCO);
    c.tab = BT_TAB_PROFILE, c.sel = 0;
    phone("03_profile", &c, TS_THEME_MIAMI);
    c.tab = BT_TAB_SHOP, c.v_view = 1, c.v_item = 0, c.v_sel = 10;
    phone("04_upgrades", &c, TS_THEME_NARCO);
    c.v_view = 0;
    c.tab = BT_TAB_MAP, c.map_zoom = 2;
    phone("14_map", &c, TS_THEME_NARCO);
    /* 4.0: the city, the garage's car card, the casino, the lexicon's icons, legal offers */
    {
        c.level = 140, c.xp = bt_xp_for_level(140) + 5000;
        c.v4.biz[0] = 2, c.v4.biz[1] = 1, c.v4.biz[8] = 3, c.v4.site[0] = 1, c.v4.site[4] = 2;
        c.tab = BT_TAB_CITY, c.v4.city_view = 0, c.v4.city_sel = 0;
        phone("20_city", &c, TS_THEME_NARCO);
        c.v4.city_view = 1, c.v4.city_sel = 1;
        phone("21_businesses", &c, TS_THEME_NARCO);
        c.v4.city_view = 13, c.v4.city_item = 5, c.v4.city_sel = 4;
        phone("22_market", &c, TS_THEME_MIAMI);
        c.v4.city_view = 2, c.v4.city_sel = 0;
        phone("23_plantations", &c, TS_THEME_NARCO);
        BtCarProf *pr = bt_prof(&c);
        if (pr) {
            pr->xp = bt_car_xp_at(87) + 300, pr->sxp[BT_CS_DEALER] = bt_car_xp_at(140), pr->sxp[BT_CS_SPEED] = bt_car_xp_at(66), pr->sxp[BT_CS_ESCAPE] = bt_car_xp_at(41);
            pr->tal[0] = 4, pr->tal[5] = 7, pr->tal[10] = 3, pr->tele_nodes = 0x1F7u, pr->jobs_ill = 211, pr->jobs_leg = 64, pr->earned = 8400000;
            pr->rec[BT_REC_0_100] = 4.12f, pr->rec[BT_REC_QM] = 12.6f, pr->rec[BT_REC_QM_KMH] = 182, pr->rec[BT_REC_BRAKE] = 38.4f, pr->rec[BT_REC_TOP] = 287;
        }
        c.tab = BT_TAB_GARAGE, c.v4.gar_view = 1, c.v4.gar_item = c.odo_i, c.v4.gar_sel = 1;
        phone("24_car_card", &c, TS_THEME_NARCO);
        c.v4.gar_view = 3, c.v4.gar_sel = 5;
        phone("25_car_talents", &c, TS_THEME_NARCO);
        c.v4.gar_view = 5;
        phone("26_records", &c, TS_THEME_NARCO);
        c.tab = BT_TAB_CASINO;
        BtCasino *k = &c.v4.cas;
        k->game = 0, c.v4.city_sel = 0;
        phone("27_casino", &c, TS_THEME_NARCO);
        k->game = BT_CAS_SLOTS, k->state = 2, k->stake = 1000, k->reel[0] = k->reel[1] = k->reel[2] = 4, k->win = 80000;
        snprintf(k->msg, sizeof(k->msg), "Drei gleiche! 80x +80.000 CR");
        c.v4.city_sel = 0;
        phone("28_slots", &c, TS_THEME_NARCO);
        k->game = BT_CAS_BLACKJACK, k->state = 1, k->pn = 3, k->dn = 2, k->msg[0] = 0;
        k->pc[0] = 10, k->pc[1] = 15, k->pc[2] = 29, k->dc[0] = 40, k->dc[1] = 13;
        phone("29_blackjack", &c, TS_THEME_NARCO);
        k->game = BT_CAS_SCRATCH, k->state = 1, k->revealed = 0x5Bu;
        for (int i = 0; i < 9; ++i) k->field[i] = (unsigned char)(i % 6);
        phone("30_scratch", &c, TS_THEME_NARCO);
        k->game = BT_CAS_LOTTO, k->state = 2, k->pick_n = 6;
        unsigned char pick[6] = {3, 11, 17, 25, 38, 44}, drw[6] = {11, 2, 38, 29, 44, 7};
        memcpy(k->pick, pick, 6), memcpy(k->draw, drw, 6);
        snprintf(k->msg, sizeof(k->msg), "3 Richtige +10.000 CR");
        phone("31_lotto", &c, TS_THEME_NARCO);
        k->game = BT_CAS_ROULETTE, k->state = 2, k->number = 19;
        snprintf(k->msg, sizeof(k->msg), "19 Rot +2.000 CR");
        phone("32_roulette", &c, TS_THEME_NARCO);
        k->game = BT_CAS_DICE, k->state = 2, k->pc[0] = 6, k->pc[1] = 5, k->dc[0] = 2, k->dc[1] = 4;
        snprintf(k->msg, sizeof(k->msg), "11 : 6 +2.000 CR");
        phone("33_dice", &c, TS_THEME_NARCO);
        c.tab = BT_TAB_GOODS, c.v_view = 0, c.v_sel = 1 + BT_ROHOPIUM;
        phone("34_lexicon_icons", &c, TS_THEME_NARCO);
        c.v_sel = 1 + BT_OXYCODON + 4;
        phone("35_lexicon_pills", &c, TS_THEME_NARCO);
        c.tab = BT_TAB_JOBS;
        bt_refresh_offers(&c);
        phone("36_jobs_v4", &c, TS_THEME_NARCO);
        c.level = 12, c.xp = bt_xp_for_level(12) + 900;
        bt_refresh_offers(&c);
    }
    /* a job: goods on board */
    c.tab = BT_TAB_JOBS, c.sel = 0;
    bt_take_offer(&c, 0);
    c.stage = BT_STAGE_DROP;
    c.deadline = c.t + 140.0;
    c.heat = 43.0f, c.heat_max = 51.0f, c.quality = 88.0f;
    c.limit_kmh = 50, c.road = 1;
    const float *d = ts_places[c.job.dest[0]].pos;
    float mx = p[0] + (d[0] - p[0]) * 0.4f, mz = p[2] + (d[2] - p[2]) * 0.4f;
    for (int i = 0; i < 10; ++i) sample(&c, mx + i * 0.6f, mz, 18.0f, 2.0f);
    c.phone_open = 1;
    c.job_tab = 0;
    phone("05_job", &c, TS_THEME_NARCO);
    c.phone_open = 0;
    dash("06_dash", &c, TS_THEME_NARCO);
    /* the chase */
    c.heat = 100.0f;
    c.stage = BT_STAGE_CHASE;
    c.chase_t0 = c.t - 40.0;
    c.trail_n = 0;
    c.car_s = 0;
    c.cop_s = -230.0f;
    c.phone_open = 1;
    c.job_sel = 0;
    phone("07_chase", &c, TS_THEME_MIAMI);
    printf("previews in %s\n", dir);
    return 0;
}
