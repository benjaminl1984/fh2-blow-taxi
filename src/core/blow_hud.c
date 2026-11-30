/* Blow Taxi: what the phone, the HUD chips and the ride panel show (a TsHud, drawn by phone_draw.c). */
#include "blow_internal.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

int in_checkpoint_hint(const BtCore *c);

static TsMapPin *pin(TsHud *h, int kind, int route, float x, float z, const char *label) {
    if (h->map_pin_count >= TS_MAP_PINS) return NULL;
    TsMapPin *p = &h->map_pin[h->map_pin_count++];
    memset(p, 0, sizeof(*p));
    p->x = x, p->z = z;
    p->kind = (signed char)kind, p->route = (signed char)route;
    if (label) snprintf(p->label, sizeof(p->label), "%s", label);
    return p;
}

static void place_pin(const BtCore *c, TsHud *h, int kind, int route, int place, int with_label) {
    if (place < 0 || place >= (int)ts_place_count) return;
    pin(h, kind, route, ts_places[place].pos[0], ts_places[place].pos[2], with_label ? bt_place(c, place) : NULL);
}

static void town_pins(const BtCore *c, TsHud *h) {
    for (unsigned i = 0; i < ts_place_count; ++i)
        if (ts_places[i].kind == TS_PLACE_FESTIVAL || ts_places[i].kind == TS_PLACE_OUTPOST)
            place_pin(c, h, ts_places[i].kind == TS_PLACE_FESTIVAL ? TS_PIN_FESTIVAL : TS_PIN_TOWN, TS_ROUTE_NONE, (int)i, 1);
}

static void police_pins(const BtCore *c, TsHud *h) {
    for (int i = 0; i < BT_CHECKPOINTS; ++i) {
        if (!bt_checkpoint_known(c, i)) continue;
        const float *p = ts_places[c->cp[i].place].pos;
        TsMapPin *m = pin(h, TS_PIN_POLICE, TS_ROUTE_NONE, p[0], p[2], T(c, "Kontrolle", "Checkpoint"));
        if (m) m->num = (short)c->cp[i].radius;
    }
    if (c->active && c->stage == BT_STAGE_CHASE) {
        float at[2];
        bt_cop_xz(c, at);
        TsMapPin *m = pin(h, TS_PIN_POLICE, TS_ROUTE_NONE, roundf(at[0]), roundf(at[1]), T(c, "Polizei", "Police"));
        if (m) m->num = 40;
    }
    /* 3.0: the police radio shows the patrol cars */
    if (bt_has(c, BT_UP_RADIO) || bt_fx(c, BT_FX_SCOUT) > 0)
        for (int i = 0; i < BT_COPS; ++i) {
            if (c->cops[i].target < 0) continue;
            TsMapPin *m = pin(h, TS_PIN_POLICE, TS_ROUTE_NONE, roundf(c->cops[i].x), roundf(c->cops[i].z), "");
            if (m) m->num = 25;
        }
    /* 4.0: spike strips, roadblocks, the helicopter over you */
    for (int i = 0; i < BT_HAZARDS; ++i) {
        const BtHazard *z = &c->v4.hz[i];
        if (z->until <= c->t || z->hit) continue;
        TsMapPin *m = pin(h, TS_PIN_POLICE, TS_ROUTE_NONE, roundf(z->x), roundf(z->z), z->kind == BT_HZ_SPIKES ? T(c, "Nagelband", "Spikes") : T(c, "Sperre", "Roadblock"));
        if (m) m->num = z->kind == BT_HZ_SPIKES ? 22 : 35;
    }
    if (c->active && c->stage == BT_STAGE_CHASE && c->v4.heli_until > c->t) {
        TsMapPin *m = pin(h, TS_PIN_POLICE, TS_ROUTE_NONE, roundf(c->car.pos[0]), roundf(c->car.pos[2]), T(c, "Hubschrauber", "Helicopter"));
        if (m) m->num = 120;
    }
}

/* 2.0: your places and the shops; num: the kind (+10 when it isn't yours) */
static void prop_pins(const BtCore *c, TsHud *h) {
    static const char *const short_de[BT_PROP_KINDS] = {"Samen", "Chemie", "Farm", "Labor", "Lager"};
    static const char *const short_en[BT_PROP_KINDS] = {"Seeds", "Chem", "Farm", "Lab", "Store"};
    for (int i = 0; i < BT_PROPS; ++i) {
        const BtPropDef *d = &bt_prop_defs[i];
        int mine = c->props[i].owned && d->cost > 0, shop = d->cost == 0;
        if (!mine && !shop && c->level < d->level) continue;
        const float *p = ts_places[bt_prop_place(i)].pos;
        TsMapPin *m = pin(h, TS_PIN_PROP, TS_ROUTE_NONE, p[0], p[2], c->german ? short_de[d->kind] : short_en[d->kind]);
        if (m) m->num = (short)(d->kind + (mine || shop ? 0 : 10));
    }
    /* 3.1: homes at their real places (pink): yours filled, the ones you could buy hollow */
    for (int i = 0; i < BT_ITEMS; ++i) {
        const BtItem *it = &bt_items[i];
        if (!it->place || (!c->items[i] && c->level + 5 < it->level)) continue;
        for (unsigned k = 0; k < ts_place_count; ++k)
            if (!strcmp(ts_places[k].name, it->place)) {
                TsMapPin *m = pin(h, TS_PIN_PROP, TS_ROUTE_NONE, ts_places[k].pos[0], ts_places[k].pos[2], c->items[i] ? T(c, "Zuhause", "Home") : "");
                if (m) m->num = (short)(5 + (c->items[i] ? 0 : 10));
                break;
            }
    }
}

static void car_pin(const BtCore *c, TsHud *h, int route) {
    if (!c->car_ok) return;
    pin(h, TS_PIN_CAR, route, roundf(c->car.pos[0]), roundf(c->car.pos[2]), NULL);
    float vx = c->car.vel[0], vz = c->car.vel[2], fs = c->fwd_sign < -0.2f ? -1.0f : 1.0f;
    float hd = vx * vx + vz * vz > 9.0f ? atan2f(vx, vz) : atan2f(fs * c->car.fwd[0], fs * c->car.fwd[2]);
    h->map_heading = roundf(hd * 90.0f) / 90.0f;
}

static void fit(TsHud *h, int only_main) {
    float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
    int n = 0;
    for (int i = 0; i < h->map_pin_count; ++i) {
        const TsMapPin *p = &h->map_pin[i];
        if (p->kind != TS_PIN_CAR && (p->route == TS_ROUTE_NONE || (only_main && p->route != TS_ROUTE_MAIN))) continue;
        if (p->x < x0) x0 = p->x;
        if (p->x > x1) x1 = p->x;
        if (p->z < z0) z0 = p->z;
        if (p->z > z1) z1 = p->z;
        ++n;
    }
    if (!n) {
        h->map_x = 3600.0f, h->map_z = -4500.0f, h->map_w = 15000.0f, h->map_h = 7600.0f;
        return;
    }
    h->map_x = (x0 + x1) * 0.5f, h->map_z = (z0 + z1) * 0.5f;
    h->map_w = (x1 - x0) * 1.25f + 500.0f, h->map_h = (z1 - z0) * 1.25f + 700.0f;
    if (h->map_w < 1400.0f) h->map_w = 1400.0f;
    if (h->map_h < 1400.0f) h->map_h = 1400.0f;
}

static void whole(TsHud *h) { h->map_x = 3600.0f, h->map_z = -4500.0f, h->map_w = 15000.0f, h->map_h = 7600.0f; }

static void navi(const BtCore *c, TsHud *h) {
    if (!c->car_ok) return whole(h);
    float a = h->map_heading, ahead = 150.0f;
    h->map_navi = 1, h->map_rot = a, h->map_navi_t = 1.0f;
    h->map_x = roundf(c->car.pos[0]) + ahead * sinf(a), h->map_z = roundf(c->car.pos[2]) + ahead * cosf(a);
    h->map_w = h->map_h = 600.0f;
}

static void around(const BtCore *c, TsHud *h, float metres) {
    h->map_x = c->car_ok ? roundf(c->car.pos[0]) : 6150.0f, h->map_z = c->car_ok ? roundf(c->car.pos[2]) : -5851.0f;
    h->map_w = h->map_h = metres;
}

/* the job's pins: pickup, the drops (the next one is the route's main leg) */
static void job_pins(const BtCore *c, TsHud *h, const BtOffer *o, int stage, int drop_i) {
    int loading = stage == BT_STAGE_PICKUP || stage == BT_STAGE_LOADING;
    if (loading) place_pin(c, h, TS_PIN_PICKUP, TS_ROUTE_MAIN, o->pickup, 1);
    for (int i = drop_i; i < o->drops; ++i) {
        int route = !loading && i == drop_i && stage != BT_STAGE_CHASE ? TS_ROUTE_MAIN : TS_ROUTE_LATER;
        TsMapPin *p = pin(h, TS_PIN_DEST, route, ts_places[o->dest[i]].pos[0], ts_places[o->dest[i]].pos[2], bt_place(c, o->dest[i]));
        if (p) p->num = (short)(i + 1);
    }
}

static void meter_progress(TsHud *h, float p) { h->trip_progress = roundf(clampf(p, 0.0f, 1.0f) * 50.0f) / 50.0f; }

/* the target of the stage now */
static const float *target_of(const BtCore *c) {
    if (!c->active) return NULL;
    if (c->stage == BT_STAGE_PICKUP || c->stage == BT_STAGE_LOADING) return ts_places[c->job.pickup].pos;
    if (c->stage == BT_STAGE_CHASE) return NULL;
    return ts_places[c->job.dest[c->drop_i]].pos;
}

/* ------------------------------------------------------------------ the HUD while a job runs */

static void job_hud(const BtCore *c, TsHud *h) {
    char km[24], tm[16], g[96];
    const float *target = target_of(c);
    h->chips = 1;
    h->trip_on = 1;
    h->trip_class = -1;
    h->trip_surge = 1.0f;
    bt_cargo_text(c, &c->job, g, sizeof(g));
    if (target && c->car_ok) {
        bt_km(c, km, sizeof(km), bt_dist(c->car.pos, target));
        snprintf(h->chip1, sizeof(h->chip1), "%s", km);
    }
    int carrying = bt_carrying(c);
    /* the speed limit where you are (only matters with the goods on board) */
    int lim = c->limit_kmh;
    if (lim > 0) snprintf(h->chip2, sizeof(h->chip2), "Max %d %s", bt_speed_shown(c, lim), bt_speed_unit(c));
    else snprintf(h->chip2, sizeof(h->chip2), "%s", T(c, "Kein Limit", "No limit"));
    if (carrying && c->stage != BT_STAGE_CHASE) {
        h->sign_limit = lim > 0 ? bt_speed_shown(c, lim) : 50;
        h->sign_free = lim == 0;
        snprintf(h->sign_unit, sizeof(h->sign_unit), "%s", bt_speed_unit(c));
        float kmh = c->speed * 3.6f;
        int patrol = c->t < c->patrol_until;
        float tol = patrol ? 3.0f : BT_HEAT_TOLERANCE_KMH;
        h->sign_over = lim <= 0 || !c->car_ok ? 0 : kmh > (float)lim + tol + 10.0f ? 2 : kmh > (float)lim + tol ? 1 : 0;
        float gl = c->acc_lat / 7.5f, gf = c->acc_long > 0.0f ? c->acc_long / 5.5f : c->acc_long / 8.0f;
        h->g_on = c->car_ok;
        h->g_lat = roundf(clampf(gl, -1.6f, 1.6f) * 20.0f) / 20.0f;
        h->g_long = roundf(clampf(gf, -1.6f, 1.6f) * 20.0f) / 20.0f;
        h->g_over = h->g_lat * h->g_lat + h->g_long * h->g_long > 1.0f;
        snprintf(h->chip3, sizeof(h->chip3), "%s %d%%%s", "HEAT", (int)(c->heat + 0.5f),
                 patrol ? T(c, " · STREIFE!", " · PATROL!") : in_checkpoint_hint(c) ? T(c, " · KONTROLLE", " · CHECKPOINT") : "");
        if (bt_job_legal(c)) snprintf(h->chip3, sizeof(h->chip3), "%s", T(c, "LEGAL \xC2\xB7 Gas geben!", "LEGAL \xC2\xB7 floor it!"));
        h->stars = c->quality >= 95.0f ? 5 : c->quality >= 80.0f ? 4 : c->quality >= 60.0f ? 3 : c->quality >= 40.0f ? 2 : 1;
    }
    h->meter = c->job.mode == BT_MODE_TRANSFER ? -1 : c->job.pay;
    snprintf(h->meter_label, sizeof(h->meter_label), "%s", T(c, "WERT", "VALUE"));
    double left = 0.0;
    int timed = 1;
    switch (c->stage) {
    case BT_STAGE_PICKUP:
        snprintf(h->chip0, sizeof(h->chip0), "%s", T(c, "Abholen", "Pick up"));
        snprintf(h->trip_label, sizeof(h->trip_label), "%s · %s", T(c, "ABHOLEN", "PICK UP"), bt_pickup_name(c, &c->job));
        snprintf(h->trip_to, sizeof(h->trip_to), "%s", bt_place(c, c->job.pickup));
        left = c->pickup_deadline - c->t;
        if (c->car_ok && c->job.pickup_m > 1.0f) meter_progress(h, 1.0f - bt_dist(c->car.pos, ts_places[c->job.pickup].pos) / c->job.pickup_m);
        break;
    case BT_STAGE_LOADING: {
        snprintf(h->chip0, sizeof(h->chip0), "%s", T(c, "Laden", "Loading"));
        snprintf(h->trip_label, sizeof(h->trip_label), "%s", T(c, "WARE WIRD GELADEN", "LOADING THE GOODS"));
        snprintf(h->trip_to, sizeof(h->trip_to), "%s", bt_place(c, c->job.pickup));
        float l = (float)(BT_LOAD_S - (c->t - c->stage_t));
        h->countdown = l > 0.0f ? (int)(l + 0.999f) : 0;
        snprintf(h->countdown_label, sizeof(h->countdown_label), "%.40s · %s", g, T(c, "wird geladen", "loading"));
        bt_utf8_trim(h->countdown_label);
        left = c->pickup_deadline - c->t;
        meter_progress(h, 1.0f);
        break;
    }
    case BT_STAGE_DROP:
    case BT_STAGE_HANDOFF: {
        int hand = c->stage == BT_STAGE_HANDOFF;
        snprintf(h->chip0, sizeof(h->chip0), "%s", hand ? T(c, "Übergabe", "Handoff") : T(c, "Zum Kunden", "To the buyer"));
        if (c->job.drops > 1)
            snprintf(h->trip_label, sizeof(h->trip_label), "%s %d/%d · %s", hand ? T(c, "ÜBERGABE", "HANDOFF") : T(c, "KUNDE", "BUYER"), c->drop_i + 1,
                     c->job.drops, bt_buyer_name(c, &c->job, c->drop_i));
        else if (c->job.mode == BT_MODE_TRANSFER)
            snprintf(h->trip_label, sizeof(h->trip_label), "%s · %s", hand ? T(c, "EINLAGERN", "STORING") : T(c, "TRANSPORT", "TRANSPORT"),
                     bt_buyer_name(c, &c->job, 0));
        else
            snprintf(h->trip_label, sizeof(h->trip_label), "%s · %s", hand ? T(c, "ÜBERGABE", "HANDOFF") : T(c, "ZUM KUNDEN", "TO THE BUYER"),
                     bt_buyer_name(c, &c->job, c->drop_i));
        snprintf(h->trip_to, sizeof(h->trip_to), "%s", bt_place(c, c->job.dest[c->drop_i]));
        left = c->deadline - c->t;
        if (hand) {
            float l = (float)(BT_HANDOFF_S - (c->t - c->stage_t));
            h->countdown = l > 0.0f ? (int)(l + 0.999f) : 0;
            snprintf(h->countdown_label, sizeof(h->countdown_label), "%s", T(c, "Übergabe läuft · stehen bleiben", "Handoff · stay put"));
        }
        /* progress over all drops */
        float leg = 0.0f;
        const float *from = c->drop_i == 0 ? ts_places[c->job.pickup].pos : ts_places[c->job.dest[c->drop_i - 1]].pos;
        float leg_m = bt_dist(from, ts_places[c->job.dest[c->drop_i]].pos);
        if (c->car_ok && leg_m > 1.0f) leg = 1.0f - bt_dist(c->car.pos, ts_places[c->job.dest[c->drop_i]].pos) / leg_m;
        meter_progress(h, ((float)c->drop_i + clampf(leg, 0.0f, 1.0f)) / (float)c->job.drops);
        break;
    }
    case BT_STAGE_CHASE: {
        float at[2], gap = bt_cop_xz(c, at), need = bt_escape_need(c);
        snprintf(h->chip0, sizeof(h->chip0), "%s", T(c, "VERFOLGUNG!", "PURSUIT!"));
        bt_km(c, km, sizeof(km), gap < 0.0f ? 0.0f : gap);
        snprintf(h->chip1, sizeof(h->chip1), "%s %s", T(c, "Abstand", "Gap"), km);
        snprintf(h->chip3, sizeof(h->chip3), "%s", gap > need ? T(c, "Weiter so ... gleich weg!", "Keep going ... almost gone!")
                                                   : gap < 60.0f ? T(c, "DIREKT HINTER DIR!", "RIGHT BEHIND YOU!")
                                                                 : T(c, "Häng sie ab!", "Shake them off!"));
        snprintf(h->trip_label, sizeof(h->trip_label), "%s", T(c, "POLIZEI HÄNGT DIR AM HECK", "POLICE ON YOUR TAIL"));
        bt_km(c, km, sizeof(km), need);
        snprintf(h->trip_to, sizeof(h->trip_to), "%s %s %s", T(c, "Mehr als", "Get"), km, T(c, "Abstand", "away"));
        left = BT_CHASE_MAX_S - (c->t - c->chase_t0);
        meter_progress(h, gap / need);
        h->g_on = 0;
        break;
    }
    }
    if (bt_immune(c) && c->stage != BT_STAGE_CHASE) {
        bt_time(tm, sizeof(tm), c->immune_until - c->t);
        snprintf(h->chip3, sizeof(h->chip3), "%s %s", T(c, "IMMUN", "IMMUNE"), tm);
    }
    if (timed) {
        bt_time(tm, sizeof(tm), left);
        if (carrying && c->stage != BT_STAGE_CHASE)
            snprintf(h->corner, sizeof(h->corner), "%s%s · %d%%", left < 0 ? "+" : "", tm, (int)(c->quality + 0.5f));
        else snprintf(h->corner, sizeof(h->corner), "%s%s", left < 0 ? "+" : "", tm);
    }
}

/* the car is in a checkpoint's circle now (only for the chip) */
int in_checkpoint_hint(const BtCore *c) {
    if (!c->car_ok) return 0;
    for (int i = 0; i < BT_CHECKPOINTS; ++i)
        if (c->cp[i].place >= 0 && c->t < c->cp[i].until && bt_dist(c->car.pos, ts_places[c->cp[i].place].pos) < c->cp[i].radius) return 1;
    return 0;
}

/* ------------------------------------------------------------------ the phone */

static void car_line(const BtCore *c, char *out, size_t size) {
    if (c->car_kind == TS_CAR_UNKNOWN) snprintf(out, size, "%s", c->car_ok ? T(c, "Auto wird erkannt ...", "Reading your car ...") : T(c, "Kein Auto erkannt", "No car yet"));
    else snprintf(out, size, "%s", c->car_name);
}

static void jobs_tab(const BtCore *c, TsHud *h) {
    char a[64], b[48], g[24], km[24], tm[16];
    h->page = TS_PAGE_RIDES;
    char room[24], stars[24];
    bt_grams_text(bt_capacity(c), c->german, room, sizeof(room));
    car_line(c, a, sizeof(a));
    if (c->odo_i >= 0) { /* 2.0: the odometer */
        char km[24];
        bt_odo_text(c, c->odo[c->odo_i].metres, km, sizeof(km));
        snprintf(a + strlen(a), sizeof(a) - strlen(a), " · %s", km);
    }
    snprintf(a + strlen(a), sizeof(a) - strlen(a), " · %s", room);
    bt_utf8_trim(a);
    bt_stars(c->wanted, stars, sizeof(stars));
    if (c->wanted >= 1.0f) snprintf(b, sizeof(b), "%s", stars);
    else snprintf(b, sizeof(b), "%s", T(c, "Sauber", "Clean"));
    row(h, a, b, 2);
    if (c->t < c->cooldown_until) {
        bt_time(tm, sizeof(tm), c->cooldown_until - c->t);
        row(h, T(c, "Untertauchen ...", "Lying low ..."), tm, 2);
        snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Nach der Festnahme will dich keiner. Warte ab, dann kommen neue Aufträge.",
                                                       "After the arrest nobody wants you. Wait, then new jobs come."));
        return;
    }
    if (!c->car_ok) {
        row(h, T(c, "Kein Auto erkannt", "No car found"), T(c, "erst losfahren", "drive first"), 2);
        return;
    }
    if (!c->offer_count) {
        row(h, T(c, "Suche Aufträge ...", "Finding jobs ..."), "", 0);
        h->row_selected = h->row_count - 1;
        snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Enter = jetzt suchen.", "Enter = search now."));
        return;
    }
    int base = h->row_count;
    for (int i = 0; i < c->offer_count && h->row_count < 8; ++i) {
        const BtOffer *o = &c->offers[i];
        if (o->mode == BT_MODE_OWN) bt_amount_text(o->item, o->amount, c->german, g, sizeof(g));
        else if (o->mode == BT_MODE_LEGAL) snprintf(g, sizeof(g), "%d", o->amount);
        else bt_amount_text(o->drug, o->grams, c->german, g, sizeof(g));
        if (o->mode == BT_MODE_LEGAL) snprintf(a, sizeof(a), "%s %s", g, bt_legal_goods_name(c, o->item, o->amount != 1));
        else snprintf(a, sizeof(a), "%s · %s", o->mode == BT_MODE_OWN ? bt_product_name(c, o->item) : bt_drug_name(c, o->drug), g);
        bt_km(c, km, sizeof(km), o->trip_m);
        snprintf(b, sizeof(b), "%s · %s", km, bt_cr(c, o->pay));
        row(h, a, b, 0);
        if (h->row_count <= 9) /* 4.0: an icon for the goods */
            h->row_icon[h->row_count - 1] = o->mode == BT_MODE_LEGAL ? bt_biz_icon(o->biz >= 0 ? bt_biz[o->biz].type : 0) : bt_product_icon(o->mode == BT_MODE_OWN ? o->item : o->drug);
        int fits = bt_car_fits(c, o);
        const char *warn = o->sting >= 0 && (bt_has(c, BT_UP_INFORMANT) || c->spotters >= 2) ? T(c, "⚠ Bulle!", "⚠ Cop!") : "";
        if (o->mode == BT_MODE_OWN) snprintf(a, sizeof(a), "%s · %s", T(c, "Eigene Ware", "Own goods"), bt_prop_defs[o->from_prop].name);
        else if (o->drops > 1) snprintf(a, sizeof(a), "%s · %d %s", bt_kind_name(c, o->kind), o->drops, T(c, "Kunden", "buyers"));
        else snprintf(a, sizeof(a), "%s · %s", bt_kind_name(c, o->kind), bt_place(c, o->dest[0]));
        if (!fits) snprintf(b, sizeof(b), "%s%s", warn[0] ? warn : "", warn[0] ? " · " : "");
        else b[0] = 0;
        if (!fits) snprintf(b + strlen(b), sizeof(b) - strlen(b), "%s", T(c, "falsches Auto", "wrong car"));
        else if (warn[0]) snprintf(b, sizeof(b), "%s", warn);
        else snprintf(b, sizeof(b), "+%d XP", o->xp);
        row(h, a, b, 2);
    }
    int sel = c->sel < c->offer_count ? c->sel : 0;
    h->row_selected = base + sel * 2;
    const BtOffer *o = &c->offers[sel];
    snprintf(h->accept_label, sizeof(h->accept_label), "%s", bt_car_fits(c, o) ? T(c, "Auftrag annehmen", "Take the job") : T(c, "Falsches Auto", "Wrong car"));
    bt_km(c, km, sizeof(km), o->pickup_m);
    bt_time(tm, sizeof(tm), o->limit_s);
    const char *risk = o->risk > 0.66f ? T(c, "hoch", "high") : o->risk > 0.33f ? T(c, "mittel", "medium") : T(c, "gering", "low");
    char need[64] = "";
    unsigned cars = bt_kinds[o->kind].cars;
    if (cars) {
        size_t n = 0;
        for (int gi = 0; gi < TS_GROUPS && n < sizeof(need); ++gi)
            if (cars >> gi & 1u) n += (size_t)snprintf(need + n, sizeof(need) - n, "%s%s", n ? "/" : " · ", ts_group_name(gi, c->german));
    } else if (o->grams > bt_capacity(c)) {
        bt_grams_text(o->grams, c->german, g, sizeof(g));
        snprintf(need, sizeof(need), " · %s %s", g, T(c, "Platz nötig", "room needed"));
    }
    char who[96] = "";
    if (o->mode == BT_MODE_LEGAL) snprintf(who, sizeof(who), " \xC2\xB7 %s", T(c, "legal: keine Polizei", "legal: no police"));
    else if (o->mode == BT_MODE_CONTRACT) snprintf(who, sizeof(who), " \xC2\xB7 %s%s%s", c->german ? bt_clients[o->ctype].de : bt_clients[o->ctype].en,
                                              bt_clients[o->ctype].single ? T(c, " (Einzeldosen)", " (single doses)") : "",
                                              bt_client_likes(c, o->ctype) ? T(c, ", mögen dein Auto: +20 %", ", like your car: +20 %") : "");
    char line[512];
    snprintf(line, sizeof(line), "%s %s (%s) · %s %s · %s %s%s%s", bt_pickup_name(c, o), T(c, "in", "in"), km, T(c, "Zeit", "time"), tm,
             T(c, "Risiko", "risk"), risk, need, who);
    size_t ln = strlen(line);
    if (ln >= sizeof(h->footer)) ln = sizeof(h->footer) - 1;
    memcpy(h->footer, line, ln);
    h->footer[ln] = 0; /* bt_hud trims a cut UTF-8 character */
    /* 4.0: what the job needs of the car, why this car can't */
    char req[200], why[160];
    bt_v4_req_text(c, o, req, sizeof(req));
    if (req[0] || !bt_v4_car_ok(c, o, why, sizeof(why))) {
        if (bt_v4_car_ok(c, o, why, sizeof(why))) snprintf(h->info, sizeof(h->info), "%s %s \xE2\x9C\x93", T(c, "Braucht:", "Needs:"), req);
        else snprintf(h->info, sizeof(h->info), "%s %s\n%s %s", T(c, "Braucht:", "Needs:"), req[0] ? req : "-", T(c, "Dein Auto:", "Your car:"), why);
    }
}

static void settings_tab(const BtCore *c, TsHud *h) {
    h->page = TS_PAGE_SETTINGS;
    if (c->pick_row >= 0 && c->pick_row < c->setting_count) {
        int pr = c->pick_row, n = c->setting_choices[pr], base = h->row_count;
        row(h, c->setting_label[pr], "", 2);
        int first = ts_scroll_first(n, c->pick_sel, 8 - base - 1);
        for (int i = first; i < n && h->row_count < 8; ++i) row(h, c->setting_choice[pr][i], i == c->setting_index[pr] ? T(c, "aktiv", "current") : "", 0);
        h->row_selected = base + 1 + c->pick_sel - first;
        snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Enter wählt aus. Zurück schließt die Liste.", "Enter picks it. Back closes the list."));
        return;
    }
    int n = c->setting_count, base = h->row_count, sel = c->sel < n ? c->sel : 0;
    int first = ts_scroll_first(n, sel, 8 - base);
    for (int i = first; i < n && h->row_count < 8; ++i) row(h, c->setting_label[i], c->setting_value[i], 0);
    if (!n) row(h, T(c, "Keine Einstellungen", "No settings"), "", 2);
    else h->row_selected = base + sel - first;
    if (sel < n && c->setting_note[sel][0]) snprintf(h->footer, sizeof(h->footer), "%s", c->setting_note[sel]);
    else snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Enter ändert die Einstellung. Gespeichert wie im Mod-Menü.", "Enter changes the setting. Saved like in the mod menu."));
}

static void map_tab(const BtCore *c, TsHud *h) {
    char a[64], b[48];
    h->page = TS_PAGE_MAP;
    h->map_on = 1, h->map_keys = TS_MAPKEYS_TAB;
    town_pins(c, h);
    police_pins(c, h);
    prop_pins(c, h);
    for (int i = 0; i < c->offer_count; ++i) place_pin(c, h, TS_PIN_PICKUP, TS_ROUTE_NONE, c->offers[i].pickup, 0);
    car_pin(c, h, TS_ROUTE_NONE);
    float d = 0.0f;
    int town = c->car_ok ? bt_nearest_town(c, c->car.pos, &d) : -1;
    if (town >= 0) {
        bt_km(c, b, sizeof(b), d);
        snprintf(a, sizeof(a), "%s %s", T(c, "Bei", "Near"), bt_place(c, town));
    } else snprintf(a, sizeof(a), "%s", T(c, "Position unbekannt", "Position unknown")), b[0] = 0;
    row(h, a, b, 2);
    static const char *const zde[4] = {"Nah", "Umgebung", "Ganze Karte", "Navi"}, *const zen[4] = {"Near", "Region", "Whole map", "Navi"};
    int z = c->map_zoom % 4;
    row(h, T(c, "Zoom", "Zoom"), c->german ? zde[z] : zen[z], 0);
    h->row_selected = h->row_count - 1;
    if (z == 3) navi(c, h);
    else if (z == 2 || !c->car_ok) whole(h);
    else around(c, h, z == 0 ? 3200.0f : 9000.0f);
    snprintf(h->footer, sizeof(h->footer), "%s", bt_has(c, BT_UP_SCANNER) ? T(c, "Blau: Polizeikontrollen (Scanner). Grün: Lieferanten.", "Blue: police checkpoints (scanner). Green: suppliers.")
                                                                          : T(c, "Grün: Lieferanten. Kontrollen siehst du erst in der Nähe (Scanner im Shop).",
                                                                              "Green: suppliers. Checkpoints show only when near (scanner in the shop)."));
    if (bt_has(c, BT_UP_RADIO)) {
        char tm[16] = "";
        if (c->free_terr >= 0 && c->t < c->free_until) {
            bt_time(tm, sizeof(tm), c->free_until - c->t);
            snprintf(h->footer, sizeof(h->footer), T(c, "Polizeifunk: blaue Punkte sind Streifen. POLIZEIFREI: %s noch %s!", "Police radio: blue dots are patrols. POLICE-FREE: %s for %s!"),
                     c->german ? bt_terrs[c->free_terr].de : bt_terrs[c->free_terr].en, tm);
        } else snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Polizeifunk: blaue Punkte sind Streifenwagen. Komm ihnen mit Ware nicht zu nah.",
                                                              "Police radio: blue dots are patrol cars. Don't get close with goods."));
    }
}

static void job_page(const BtCore *c, TsHud *h) {
    char a[96], b[48];
    h->tab_count = 2;
    h->tab = c->job_tab;
    snprintf(h->tabs[0], sizeof(h->tabs[0]), "%s", T(c, "Auftrag", "Job"));
    snprintf(h->tabs[1], sizeof(h->tabs[1]), "%s", T(c, "Karte", "Map"));
    row(h, "Blow Taxi", h->tabs[c->job_tab], 1);
    h->page = TS_PAGE_JOB + c->job_tab;
    if (c->job_tab == 1) {
        h->map_on = 1, h->map_keys = TS_MAPKEYS_JOB;
        town_pins(c, h);
        prop_pins(c, h);
        police_pins(c, h);
        car_pin(c, h, TS_ROUTE_START);
        job_pins(c, h, &c->job, c->stage, c->drop_i);
        snprintf(a, sizeof(a), "%s", h->trip_label);
        row(h, a, h->chip1, 2);
        row(h, h->trip_to, "", 0);
        int z = c->map_zoom % 3;
        row(h, T(c, "Zoom", "Zoom"), z == 2 ? "Navi" : z ? T(c, "Ganze Karte", "Whole map") : T(c, "Strecke", "Route"), 0);
        h->row_selected = h->row_count - 1;
        if (z == 2) navi(c, h);
        else if (z) whole(h);
        else if (c->stage == BT_STAGE_CHASE) around(c, h, 2400.0f);
        else fit(h, 1);
        return;
    }
    bt_cargo_text(c, &c->job, a, sizeof(a));
    if (c->job.mode == BT_MODE_CONTRACT) snprintf(a + strlen(a), sizeof(a) - strlen(a), " · %s", bt_kind_name(c, c->job.kind));
    bt_utf8_trim(a);
    row(h, a, NULL, 2);
    if (c->stage == BT_STAGE_CHASE) {
        float at[2], gap = bt_cop_xz(c, at), need = bt_escape_need(c);
        bt_km(c, b, sizeof(b), gap < 0.0f ? 0.0f : gap);
        row(h, T(c, "Abstand zur Polizei", "Gap to the police"), b, 0);
        row_meter(h, gap / need, 1);
        bt_time(b, sizeof(b), BT_CHASE_MAX_S - (c->t - c->chase_t0));
        row(h, T(c, "Hubschrauber in", "Helicopter in"), b, 0);
        (void)0;
    } else {
        int buyer = c->stage >= BT_STAGE_DROP;
        row(h, buyer ? (c->job.mode == BT_MODE_TRANSFER ? T(c, "Ziel", "To") : T(c, "Kunde", "Buyer")) : T(c, "Abholung", "Pickup"),
            buyer ? bt_buyer_name(c, &c->job, c->drop_i) : bt_pickup_name(c, &c->job), 0);
        snprintf(b, sizeof(b), "%d%%", (int)(c->heat + 0.5f));
        row(h, "Heat", b, 0);
        row_meter(h, c->heat / 100.0f, 0);
        snprintf(b, sizeof(b), "%d%%", (int)(c->quality + 0.5f));
        row(h, T(c, "Zustand der Ware", "Goods' condition"), b, 0);
        row_meter(h, c->quality / 100.0f, 1);
        if (c->limit_kmh > 0) snprintf(b, sizeof(b), "%d %s", bt_speed_shown(c, c->limit_kmh), bt_speed_unit(c));
        else snprintf(b, sizeof(b), "%s", T(c, "keins (Gelände)", "none (off-road)"));
        row(h, T(c, "Tempolimit hier", "Speed limit here"), b, 0);
        if (c->job.mode != BT_MODE_TRANSFER) {
            snprintf(b, sizeof(b), "%s", bt_cr(c, c->job.pay));
            row(h, T(c, "Bezahlung", "Pay"), b, 0);
        }
    }
    int action = bt_job_action(c);
    if (action) {
        snprintf(b, sizeof(b), "%s", bt_cr(c, bt_bribe_cost(c, action)));
        row(h, action == BT_BUY_BRIBE ? T(c, "Polizei bestechen", "Bribe the police") : T(c, "Schmiergeld: Heat -50", "Grease money: heat -50"), b, 0);
    }
    row(h, c->cancel_armed ? T(c, "Wirklich? Ware ist dann weg", "Really? The goods are lost") : T(c, "Auftrag abbrechen", "Cancel job"),
        c->cancel_armed ? T(c, "nochmal drücken", "press again") : "", 0);
    h->row_selected = action && c->job_sel == 0 ? h->row_count - 2 : h->row_count - 1;
    h->map_keys = TS_MAPKEYS_JOBPAGE;
}

void bt_hud(const BtCore *c, TsHud *h) {
    memset(h, 0, sizeof(*h));
    h->row_selected = -1;
    h->german = c->german;
    h->meter = -1;
    h->trip_class = -1;
    h->trip_surge = 1.0f;
    snprintf(h->app_name, sizeof(h->app_name), "Blow Taxi");
    h->app_logo = 1;
    if (c->card.kind && !(c->active && c->stage != BT_STAGE_PICKUP)) {
        h->card = c->card;
        h->card_serial = c->card_serial;
        h->card_anim = 9.0f;
    }
    if (c->active) job_hud(c, h);
    if (!c->phone_open) return;

    h->panel = 1;
    snprintf(h->line1, sizeof(h->line1), "Blow Taxi");
    snprintf(h->line2, sizeof(h->line2), "%s", T(c, "Du bist der Lieferant", "You are the supplier"));
    char sub[48], stars[24];
    bt_stars(c->wanted, stars, sizeof(stars));
    snprintf(sub, sizeof(sub), "Lvl %d · %s", c->level, c->wanted >= 1.0f ? stars : bt_rank_name(c->level, c->german));
    snprintf(h->head_sub, sizeof(h->head_sub), "%s", sub);
    if (c->game_credits >= 0) snprintf(h->money, sizeof(h->money), "%s", bt_cr(c, c->game_credits));
    else snprintf(h->money, sizeof(h->money), "... CR");
    snprintf(h->money_label, sizeof(h->money_label), "%s", T(c, "Spielkonto", "Game account"));
    h->go_row = -1;
    h->speed_now = c->car_ok ? bt_speed_shown(c, (int)lroundf(c->speed * 3.6f)) : -1;
    snprintf(h->speed_unit, sizeof(h->speed_unit), "%s", bt_speed_unit(c));

    if (c->active) {
        job_page(c, h);
        bt_utf8_trim(h->footer);
        return;
    }
    h->tab_count = BT_TABS;
    h->tab = c->tab;
    h->tab_icons_on = 1;
    static const signed char icons[BT_TABS] = {BT_IC_CAR, BT_IC_HOUSE, BT_IC_CITY, BT_IC_PILL, BT_IC_MAP, BT_IC_GAUGE, BT_IC_PERSON, BT_IC_BAG, BT_IC_DICE, BT_IC_GEAR};
    memcpy(h->tab_icons, icons, sizeof(icons));
    snprintf(h->tabs[BT_TAB_JOBS], sizeof(h->tabs[0]), "%s", T(c, "Jobs", "Jobs"));
    snprintf(h->tabs[BT_TAB_EMPIRE], sizeof(h->tabs[0]), "%s", T(c, "Imperium", "Empire"));
    snprintf(h->tabs[BT_TAB_GOODS], sizeof(h->tabs[0]), "%s", T(c, "Lexikon", "Lexicon"));
    snprintf(h->tabs[BT_TAB_GARAGE], sizeof(h->tabs[0]), "%s", T(c, "Garage", "Garage"));
    snprintf(h->tabs[BT_TAB_MAP], sizeof(h->tabs[0]), "%s", T(c, "Karte", "Map"));
    snprintf(h->tabs[BT_TAB_PROFILE], sizeof(h->tabs[0]), "%s", T(c, "Profil", "Profile"));
    snprintf(h->tabs[BT_TAB_SHOP], sizeof(h->tabs[0]), "%s", T(c, "Shop", "Shop"));
    snprintf(h->tabs[BT_TAB_SETTINGS], sizeof(h->tabs[0]), "%s", T(c, "Optionen", "Options"));
    snprintf(h->tabs[BT_TAB_CITY], sizeof(h->tabs[0]), "%s", T(c, "Stadt", "City"));
    snprintf(h->tabs[BT_TAB_CASINO], sizeof(h->tabs[0]), "%s", T(c, "Casino", "Casino"));
    row(h, "Blow Taxi", h->tabs[c->tab], 1);
    switch (c->tab) {
    case BT_TAB_JOBS: jobs_tab(c, h); break;
    case BT_TAB_GOODS: bt_v3_hud(c, h); break;
    case BT_TAB_MAP: map_tab(c, h); break;
    case BT_TAB_PROFILE: bt_profile_hud(c, h); break;
    case BT_TAB_EMPIRE: bt_empire_hud(c, h); break;
    case BT_TAB_GARAGE:
    case BT_TAB_CITY:
    case BT_TAB_CASINO: bt_v4_hud(c, h); break;
    case BT_TAB_SHOP: bt_v3_hud(c, h); break;
    default: settings_tab(c, h); break;
    }
    bt_utf8_trim(h->footer);
}
