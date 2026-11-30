/* Blow Taxi 4.0: the step, the wanted level up to 6 stars with its police tools (spike strips, roadblocks, a
   helicopter, faster cars), safe houses that cool you down, getting out on foot (with Gripline), what every level
   unlocks, purchases and saving. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "blow_internal.h"

void bt_v4_init(BtCore *c) {
    memset(&c->v4, 0, sizeof(c->v4));
    c->v4.ws_prop = -1;
    c->v4.mk_ev_terr = -1;
    bt_market_init(c);
    for (int i = 0; i < BT_RECS; ++i) c->v4.grec_car[i] = -1;
}

/* ------------------------------------------------------------------ levels: every level brings something */

long long bt_v4_level_bonus(int level) {
    double l = level < 60 ? level : 60;
    double v = 500.0 * pow(l, 1.6);
    if (level > 60) v += 2000.0 * (level - 60);
    return (long long)(v / 100.0 + 0.5) * 100;
}

int bt_v4_route_max(const BtCore *c) {
    int m = 7000 + (c->level > 18 ? 120 * (c->level - 18) : 0);
    return m > 32000 ? 32000 : m;
}

void bt_v4_unlock_text(const BtCore *c, int level, char *out, size_t size) {
    size_t n = strlen(out);
#define ADD(...) n += (size_t)snprintf(out + n, n < size ? size - n : 0, __VA_ARGS__)
    int strains = 0;
    const char *first = NULL;
    for (int s = BT_STRAINS_V3; s < BT_STRAINS; ++s)
        if (bt_strains[s].level == level) strains++, first = first ? first : bt_strains[s].name;
    if (strains == 1) ADD("%s%s: %s", n ? ", " : "", T(c, "Sorte", "Strain"), first);
    else if (strains > 1) ADD("%s%d %s", n ? ", " : "", strains, T(c, "neue Sorten", "new strains"));
    for (int b = 0; b < BT_BIZ; ++b)
        if (bt_biz[b].level == level) ADD("%s%s", n ? ", " : "", bt_biz[b].name);
    for (int s = 0; s < BT_SITES; ++s)
        if (bt_sites[s].level == level) ADD("%s%s", n ? ", " : "", c->german ? bt_sites[s].de : bt_sites[s].en);
    static const int mod_level[BT_MODS] = {7, 14, 21, 28, 35, 50};
    static const char *const mde[BT_MODS] = {"zerbrechliche Ware", "Bomben-Fahrten", "leise Fahrten", "knappe Zeiten", "Streifen-Jagd", "Nachtschichten"};
    static const char *const men[BT_MODS] = {"fragile goods", "bomb runs", "silent runs", "tight times", "patrol hunts", "night shifts"};
    for (int k = 0; k < BT_MODS; ++k)
        if (mod_level[k] == level) ADD("%s%s: %s", n ? ", " : "", T(c, "Herausforderung", "Challenge"), c->german ? mde[k] : men[k]);
    if (level == 5) ADD("%s%s", n ? ", " : "", T(c, "Aufträge für bestimmte Autos", "jobs for certain cars"));
    if (level == 12) ADD("%s%s", n ? ", " : "", T(c, "Aufträge nach Herkunft (JDM, Deutsche ...)", "jobs by origin (JDM, German ...)"));
    if (level == 20) ADD("%s%s", n ? ", " : "", T(c, "Aufträge nur für eine Marke", "jobs for one make"));
    if (level == 45) ADD("%s%s", n ? ", " : "", T(c, "Aufträge für genau ein Modell", "jobs for one exact model"));
    if (level > 18 && level % 10 == 0 && bt_v4_route_max(c) < 32000) ADD("%s%s", n ? ", " : "", T(c, "längere Fahrten auf der Karte", "longer drives on the map"));
    if (level % 25 == 0) ADD("%s%s", n ? ", " : "", T(c, "Polizei wird härter, Kunden zahlen mehr", "the police get tougher, buyers pay more"));
    ADD("%s+0,2 %% %s", n ? ", " : "", T(c, "Ruf (Lohn)", "reputation (pay)"));
#undef ADD
}

/* ------------------------------------------------------------------ safe places */

int bt_v4_safe_near(const BtCore *c, float within) {
    if (!c->car_ok) return -1;
    int best = -1;
    float bd = within;
    for (int p = 0; p < BT_PROPS; ++p)
        if (c->props[p].owned && bt_prop_defs[p].cost > 0) {
            int pl = bt_prop_place(p);
            float d = bt_dist(c->car.pos, ts_places[pl].pos);
            if (d < bd) bd = d, best = pl;
        }
    for (int b = 0; b < BT_BIZ; ++b)
        if (c->v4.biz[b]) {
            int pl = bt_biz_place(b);
            float d = bt_dist(c->car.pos, ts_places[pl].pos);
            if (d < bd) bd = d, best = pl;
        }
    for (int i = 0; i < BT_ITEMS; ++i)
        if (c->items[i] && bt_items[i].place) {
            int pl = bt_place_index(bt_items[i].place);
            if (pl < 0) continue;
            float d = bt_dist(c->car.pos, ts_places[pl].pos);
            if (d < bd) bd = d, best = pl;
        }
    return best;
}

static void safe_step(BtCore *c, double dt) {
    BtV4 *v = &c->v4;
    int chase = c->active && c->stage == BT_STAGE_CHASE;
    if (chase || c->wanted < 0.05f || c->speed > 1.0f || bt_v4_safe_near(c, 60.0f) < 0) {
        v->safe_since = 0.0;
        return;
    }
    v->safe_since += dt;
    if (v->safe_since >= 15.0) {
        v->safe_since = 0.0;
        c->wanted = c->wanted > 1.0f ? c->wanted - 1.0f : 0.0f;
        v->safe_uses++;
        char s[32], text[TS_TEXT];
        bt_stars(c->wanted, s, sizeof(s));
        snprintf(text, sizeof(text), "%s %s", T(c, "Untergetaucht. Fahndung jetzt:", "Lying low. Wanted now:"), c->wanted >= 0.5f ? s : T(c, "keine", "none"));
        bt_toast(c, TS_ICON_NONE, TS_SOUND_TICK, T(c, "Unterschlupf", "Safe house"), text);
    }
}

/* ------------------------------------------------------------------ the police's tools */

float bt_v4_cop_speed_mult(const BtCore *c) {
    float w = c->wanted;
    float m = 1.0f + 0.05f * (w > 1.0f ? w - 1.0f : 0.0f);
    if (w >= 5.0f) m += 0.08f; /* interceptors */
    if (w >= 6.0f) m += 0.06f; /* the special unit */
    if (c->level >= 100) m += 0.0004f * (float)((c->level < 600 ? c->level : 600) - 100);
    return m;
}

static void put_hazard(BtCore *c, int kind, float ahead, float side) {
    BtV4 *v = &c->v4;
    int slot = -1;
    for (int i = 0; i < BT_HAZARDS; ++i)
        if (v->hz[i].until <= c->t) {
            slot = i;
            break;
        }
    if (slot < 0) return;
    float vx = c->car.vel[0], vz = c->car.vel[2], sp = sqrtf(vx * vx + vz * vz);
    if (sp < 1.0f) vx = c->car.fwd[0], vz = c->car.fwd[2], sp = sqrtf(vx * vx + vz * vz);
    if (sp < 0.01f) return;
    vx /= sp, vz /= sp;
    BtHazard *h = &v->hz[slot];
    h->x = c->car.pos[0] + vx * ahead - vz * side;
    h->z = c->car.pos[2] + vz * ahead + vx * side;
    h->kind = kind, h->hit = 0;
    h->until = c->t + (kind == BT_HZ_ROADBLOCK ? 120.0 : 90.0);
}

static void tools_now(BtCore *c) {
    BtV4 *v = &c->v4;
    float w = c->wanted;
    char text[TS_TEXT];
    if (w >= 2.0f) {
        put_hazard(c, BT_HZ_SPIKES, 450.0f + 200.0f * bt_rnd_unit(c), 0.0f);
        v->spikes_n++;
        bt_chat(c, 2, T(c, "Polizeifunk", "Police radio"), T(c, "Nagelband wird ausgelegt.", "Deploying a spike strip."));
    }
    if (w >= 3.0f) {
        put_hazard(c, BT_HZ_ROADBLOCK, 800.0f + 400.0f * bt_rnd_unit(c), 0.0f);
        v->blocks_n++;
        bt_chat(c, 2, T(c, "Polizeifunk", "Police radio"), T(c, "Straßensperre steht.", "Roadblock in place."));
    }
    if (w >= 4.0f && v->heli_until < c->t) {
        v->heli_until = c->t + 60.0 + 15.0 * (w - 4.0f);
        v->heli_n++;
        snprintf(text, sizeof(text), "%s", T(c, "Ein Hubschrauber hat dich! Abstand allein reicht nicht: fahr in einen Unterschlupf (eigene Immobilie, Geschäft, Wohnung) oder halte durch, bis er tanken muss.",
                                         "A helicopter has you! Distance alone won't do: get into a safe house (your property, business, home) or hold out until it must refuel."));
        bt_toast(c, TS_ICON_NONE, BT_SOUND_SIREN, T(c, "HUBSCHRAUBER!", "HELICOPTER!"), text);
    }
}

void bt_v4_chase_start(BtCore *c) {
    c->cop_speed *= bt_v4_cop_speed_mult(c);
    c->v4.hz_t = c->t + 35.0;
    tools_now(c);
}

/* 0 go on, 1 got away (a safe house hid you from the helicopter), 2 no escape now (the helicopter sees you) */
int bt_v4_chase_step(BtCore *c) {
    BtV4 *v = &c->v4;
    char text[TS_TEXT];
    float gap = c->car_s - c->cop_s;
    for (int i = 0; i < BT_HAZARDS; ++i) {
        BtHazard *h = &v->hz[i];
        if (h->until <= c->t || h->hit) continue;
        float dx = c->car.pos[0] - h->x, dz = c->car.pos[2] - h->z, d = sqrtf(dx * dx + dz * dz);
        float r = h->kind == BT_HZ_SPIKES ? 22.0f : 35.0f;
        if (d > r) continue;
        h->hit = 1;
        v->hz_hits++;
        if (h->kind == BT_HZ_SPIKES) {
            if (gap > 60.0f) c->cop_s = c->car_s - 60.0f;
            c->quality = c->quality > 35.0f ? c->quality - 15.0f : 20.0f;
            snprintf(text, sizeof(text), "%s", T(c, "Reifen zerfetzt! Die Polizei holt auf.", "Tyres shredded! The police are catching up."));
            bt_toast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Nagelband!", "Spike strip!"), text);
        } else {
            if (c->speed > 22.0f) { /* through it */
                if (gap > 35.0f) c->cop_s = c->car_s - 35.0f;
                c->wanted = c->wanted + 0.5f > 6.0f ? 6.0f : c->wanted + 0.5f;
                c->quality = c->quality > 40.0f ? c->quality - 20.0f : 20.0f;
                bt_toast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Straßensperre durchbrochen!", "Roadblock smashed!"), T(c, "Die ganze Wache ist jetzt hinter dir.", "The whole station is after you now."));
            } else {
                c->cop_s = c->car_s - 8.0f;
                bt_toast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Straßensperre!", "Roadblock!"), T(c, "Umdrehen! Sofort!", "Turn around! Now!"));
            }
        }
    }
    if (c->t >= v->hz_t) {
        v->hz_t = c->t + 40.0;
        if (c->wanted >= 2.0f) tools_now(c);
    }
    if (v->heli_until > c->t) {
        if (bt_v4_safe_near(c, 70.0f) >= 0 && c->speed < 2.0f) {
            if (v->safe_since <= 0.0) v->safe_since = c->t;
            if (c->t - v->safe_since >= 6.0) {
                v->heli_until = 0.0, v->safe_since = 0.0, v->safe_uses++;
                bt_toast(c, TS_ICON_TROPHY, 0, T(c, "Im Unterschlupf verschwunden", "Vanished into the safe house"), T(c, "Der Hubschrauber verliert dich.", "The helicopter loses you."));
                return 1;
            }
        } else v->safe_since = 0.0;
        return 2;
    }
    if (bt_v4_safe_near(c, 60.0f) >= 0 && c->speed < 2.0f && gap > 120.0f) {
        if (v->safe_since <= 0.0) v->safe_since = c->t;
        if (c->t - v->safe_since >= 5.0) return v->safe_since = 0.0, 1;
    }
    return 0;
}

/* ------------------------------------------------------------------ on foot */

void bt_v4_foot_key(BtCore *c) {
    BtV4 *v = &c->v4;
    if (v->on_foot) {
        v->on_foot = 0;
        bt_toast(c, TS_ICON_NONE, TS_SOUND_TICK, T(c, "Eingestiegen", "Back in"), c->car_name);
        return;
    }
    if (!c->car_ok || c->speed > 1.0f) return;
    v->on_foot = 1;
    v->foot_t0 = c->t;
    memcpy(v->foot_pos, c->car.pos, sizeof(v->foot_pos));
    bt_toast(c, TS_ICON_NONE, TS_SOUND_TICK, T(c, "Zu Fuß", "On foot"),
             v->gripline ? T(c, "Übergaben zu Fuß bringen 10 % mehr und keine Blicke aufs Auto.", "Handoffs on foot pay 10 % more, nobody sees the car.")
                         : T(c, "Mit Gripline läufst du wirklich (F / LS+Y). Übergaben zu Fuß: +10 %.", "With Gripline you really walk (F / LS+Y). Handoffs on foot: +10 %."));
}
int bt_v4_on_foot(const BtCore *c) { return c->v4.on_foot; }

static int foot_drop_seen = -1;
static void foot_step(BtCore *c, double dt) {
    BtV4 *v = &c->v4;
    static double fast;
    if (!v->on_foot) return;
    v->foot_s += dt;
    if (c->speed < 8.0f) v->foot_m += c->speed * (float)dt; /* Gripline: beyond 45 m the car follows the walker */
    if (c->speed > 9.0f) fast += dt;
    else fast = 0.0;
    if (fast > 2.0) v->on_foot = 0, fast = 0.0; /* driving again: back in */
    if (c->active && c->stage == BT_STAGE_HANDOFF && foot_drop_seen != c->drop_i) {
        foot_drop_seen = c->drop_i;
        v->foot_drops++;
        long long extra = (long long)((float)c->job.pay / (float)(c->job.drops > 0 ? c->job.drops : 1) * 0.10f) / 10 * 10;
        if (extra > 0 && !bt_kind_is_legal(c->job.kind)) {
            c->wallet += extra, c->job_pay += extra;
            char text[TS_TEXT];
            snprintf(text, sizeof(text), "+%s", bt_cr(c, extra));
            bt_toast(c, TS_ICON_PAYOUT, 0, T(c, "Übergabe zu Fuß", "Handoff on foot"), text);
        }
        if (c->heat > 10.0f) c->heat -= 10.0f;
    }
    if (!c->active) foot_drop_seen = -1;
}

/* ------------------------------------------------------------------ the step */

void bt_v4_step(BtCore *c, double dt) {
    static int prev_escapes = -1;
    bt_v4_cars_step(c, dt);
    foot_step(c, dt);
    safe_step(c, dt);
    bt_biz_step(c);
    bt_sites_step(c);
    bt_market_step(c);
    bt_cas_step(c);
    if (prev_escapes >= 0 && c->escapes > prev_escapes) {
        BtCarProf *p = bt_prof(c);
        if (p) p->escapes += c->escapes - prev_escapes;
        bt_car_gain(c, BT_CS_ESCAPE, 150);
        c->v4.heli_until = 0.0;
    }
    prev_escapes = c->escapes;
    if (!(c->active && c->stage == BT_STAGE_CHASE))
        for (int i = 0; i < BT_HAZARDS; ++i) c->v4.hz[i].until = 0.0;
    if (c->v4.wipe_armed && c->t - c->v4.wipe_t > 8.0) c->v4.wipe_armed = 0;
}

/* ------------------------------------------------------------------ purchases */

static int request(BtCore *c, int code, long long cost, int need_level) {
    char text[TS_TEXT];
    if (c->level < need_level) {
        snprintf(text, sizeof(text), T(c, "Erst ab Level %d.", "From level %d."), need_level);
        bt_toast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Noch nicht", "Not yet"), text);
        return 1;
    }
    if (!c->credits_mode) {
        bt_toast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Geht nicht", "Not possible"), T(c, "Die Spielversion passt nicht (siehe Log).", "The game version doesn't match (see the log)."));
        return 1;
    }
    if (c->game_credits >= 0 && c->game_credits < cost) {
        snprintf(text, sizeof(text), T(c, "Kostet %s, du hast %s.", "Costs %s, you have %s."), bt_cr(c, cost), bt_cr(c, c->game_credits));
        bt_toast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Zu wenig Credits", "Not enough credits"), text);
        return 1;
    }
    if (c->credit_buy_item >= 0) return 1;
    c->credit_buy_item = code;
    c->credit_buy_cost = cost;
    return 1;
}

static int rx_drug(const BtCore *c) {
    static const int rx[] = {BT_TRAMADOL, BT_PREGABALIN, BT_GABAPENTIN, BT_DIAZEPAM, BT_ZOLPIDEM, BT_METHYLPHENIDAT, BT_OXYCODON, BT_LORAZEPAM,
                             BT_LISDEXAMFETAMIN, BT_CLONAZEPAM, BT_PROMETHAZIN, BT_HYDROMORPHON, BT_METHADON, BT_BUPRENORPHIN, BT_TAPENTADOL, BT_FENTANYL};
    int n = 0, ok[16];
    for (int i = 0; i < 16; ++i)
        if (bt_drug_unlocked(c, rx[i])) ok[n++] = rx[i];
    if (!n) return -1;
    return ok[(int)((c->t / 600.0)) % n]; /* the pharmacy's offer changes every 10 minutes */
}

long long bt_v4_cost(const BtCore *c, int code) {
    if (code >= BT_BUY_BIZ && code < BT_BUY_BIZ + BT_BIZ) return bt_biz_cost(c, code - BT_BUY_BIZ);
    if (code >= BT_BUY_TRAIN && code < BT_BUY_TRAIN + BT_BIZ) return bt_train_cost(c, code - BT_BUY_TRAIN);
    if (code >= BT_BUY_SITE && code < BT_BUY_SITE + BT_SITES) return bt_site_cost(c, code - BT_BUY_SITE);
    if (code >= BT_BUY_SITE + 50 && code < BT_BUY_SITE + 50 + BT_SITES) {
        const BtSiteDef *d = &bt_sites[code - BT_BUY_SITE - 50];
        return (long long)(bt_product_value(d->product) * d->amount * 5 / 4 / 100 + 1) * 100;
    }
    if (code == BT_BUY_CASINO) return c->v4.cas.stake;
    if (code == BT_BUY_SAFE) return (long long)(30000.0 * c->wanted * c->wanted / 100.0 + 0.5) * 100 + 10000;
    if (code == BT_BUY_BLISTER || code == BT_BUY_V4 + 450) return c->v4.ws_cost;
    return 0;
}

int bt_v4_buy(BtCore *c, int code) {
    char text[TS_TEXT];
    if (code < BT_BUY_V4) return 0;
    if (code >= BT_BUY_BIZ && code < BT_BUY_BIZ + BT_BIZ) {
        int b = code - BT_BUY_BIZ, l = c->v4.biz[b];
        if (l >= BT_BIZ_LVL_MAX) return bt_toast(c, TS_ICON_NONE, TS_SOUND_TICK, bt_biz[b].name, T(c, "Voll ausgebaut.", "Fully upgraded.")), 1;
        return request(c, code, bt_v4_cost(c, code), bt_biz[b].level + 4 * l);
    }
    if (code >= BT_BUY_TRAIN && code < BT_BUY_TRAIN + BT_BIZ) {
        int b = code - BT_BUY_TRAIN;
        const BtBizType *t = &bt_biz_types[bt_biz[b].type];
        if (t->train == -1) return 1;
        if (!bt_biz_near(c, b)) {
            bt_toast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Training", "Training"), T(c, "Fahr hin und halte an (oder steig mit Gripline aus).", "Drive there and stop (or get out with Gripline)."));
            return 1;
        }
        if (t->train >= 0) {
            if (c->v4.train[t->train] >= 10) return bt_toast(c, TS_ICON_NONE, TS_SOUND_TICK, T(c, "Training", "Training"), T(c, "Ausgereizt: +10 ist das Maximum.", "Maxed out: +10 is the limit.")), 1;
            if (c->t < c->v4.train_until[t->train]) {
                snprintf(text, sizeof(text), T(c, "Muskelkater. Wieder in %d s.", "Sore muscles. Again in %d s."), (int)(c->v4.train_until[t->train] - c->t));
                return bt_toast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Pause", "Rest"), text), 1;
            }
        } else if (t->train == -2) {
            const BtCarProf *p = bt_prof_c(c);
            if (!p) return 1;
            if (p->bonus_pts >= 20) return bt_toast(c, TS_ICON_NONE, TS_SOUND_TICK, T(c, "Werkstatt", "Workshop"), T(c, "Mehr geht an diesem Auto nicht.", "This car can't take more.")), 1;
        }
        return request(c, code, bt_v4_cost(c, code), bt_biz[b].level - 2);
    }
    if (code >= BT_BUY_SITE && code < BT_BUY_SITE + BT_SITES) {
        int s = code - BT_BUY_SITE, l = c->v4.site[s];
        if (l >= BT_SITE_LVL_MAX) return bt_toast(c, TS_ICON_NONE, TS_SOUND_TICK, c->german ? bt_sites[s].de : bt_sites[s].en, T(c, "Voll ausgebaut.", "Fully upgraded.")), 1;
        return request(c, code, bt_v4_cost(c, code), bt_sites[s].level + 5 * l);
    }
    if (code >= BT_BUY_SITE + 50 && code < BT_BUY_SITE + 50 + BT_SITES) {
        int s = code - BT_BUY_SITE - 50;
        if (!c->v4.site[s] || bt_sites[s].raw >= 0) return 1;
        return request(c, code, bt_v4_cost(c, code), 1);
    }
    if (code == BT_BUY_CASINO) return request(c, code, c->v4.cas.stake, 1);
    if (code == BT_BUY_SAFE) {
        if (c->wanted < 0.5f) return bt_toast(c, TS_ICON_NONE, TS_SOUND_TICK, T(c, "Fahndung", "Wanted"), T(c, "Gerade sucht dich keiner.", "Nobody's looking for you right now.")), 1;
        if (bt_v4_safe_near(c, 80.0f) < 0) return bt_toast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Unterschlupf", "Safe house"), T(c, "Fahr erst zu einem deiner Orte.", "Get to one of your places first.")), 1;
        return request(c, code, bt_v4_cost(c, code), 1);
    }
    if (code == BT_BUY_BLISTER) {
        int ph = -1;
        for (int b = 0; b < BT_BIZ; ++b)
            if (bt_biz[b].type == BT_BZ_PHARMACY && (c->v4.biz[b] || bt_biz_near(c, b))) ph = b;
        if (ph < 0 && !bt_has_conn(c, BT_C_PHARMA)) {
            bt_toast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Apotheke", "Pharmacy"), T(c, "Kauf eine Apotheke, steh vor einer oder kenn den Pharmavertreter.", "Own a pharmacy, stand at one or know the pharma rep."));
            return 1;
        }
        int d = rx_drug(c);
        if (d < 0) return bt_toast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Apotheke", "Pharmacy"), T(c, "Noch keine Medikamente freigeschaltet.", "No medicines unlocked yet.")), 1;
        int terr = ph >= 0 ? bt_place_terr(bt_biz_place(ph)) : 0;
        int amount = 200;
        long long cost = (long long)((double)bt_product_value(d) * amount * (ph >= 0 && c->v4.biz[ph] ? 0.35 : 0.5));
        if (!bt_market_buy(c, terr < 0 ? 0 : terr, d, amount)) return 1;
        c->v4.ws_cost = cost < 100 ? 100 : cost;
        if (c->credit_buy_item == BT_BUY_V4 + 450) c->credit_buy_item = BT_BUY_BLISTER, c->credit_buy_cost = c->v4.ws_cost;
        return 1;
    }
    if (code == BT_BUY_V4 + 450) return request(c, code, c->v4.ws_cost, 1);
    return 1;
}

void bt_v4_purchase_done(BtCore *c, int code, int ok) {
    char text[TS_TEXT];
    if (code == BT_BUY_CASINO) return bt_cas_paid(c, ok);
    if (code == BT_BUY_V4 + 450 || code == BT_BUY_BLISTER) return bt_market_bought(c, ok);
    if (!ok) {
        bt_toast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Nicht bezahlt", "Not paid"), T(c, "Der Kontostand reicht nicht.", "The balance isn't enough."));
        return;
    }
    if (code >= BT_BUY_BIZ && code < BT_BUY_BIZ + BT_BIZ) {
        int b = code - BT_BUY_BIZ;
        int was = c->v4.biz[b]++;
        snprintf(text, sizeof(text), "%s · %s %d", bt_biz[b].name, T(c, "Stufe", "Level"), c->v4.biz[b]);
        bt_toast(c, TS_ICON_TROPHY, TS_SOUND_PAYOUT, was ? T(c, "Geschäft ausgebaut", "Business upgraded") : T(c, "Geschäft gekauft", "Business bought"), text);
        if (!was) bt_gain_xp(c, 100 + bt_biz[b].level * 10);
    } else if (code >= BT_BUY_TRAIN && code < BT_BUY_TRAIN + BT_BIZ) {
        int b = code - BT_BUY_TRAIN;
        const BtBizType *t = &bt_biz_types[bt_biz[b].type];
        c->v4.trained++;
        if (t->train >= 0) {
            c->v4.train[t->train]++;
            c->v4.train_until[t->train] = c->t + 240.0;
            snprintf(text, sizeof(text), "%s +1 (%s +%d)", bt_stat_name(c, t->train), T(c, "trainiert", "trained"), c->v4.train[t->train]);
            bt_toast(c, TS_ICON_TROPHY, TS_SOUND_PAYOUT, c->german ? t->de : t->en, text);
        } else if (t->train == -2) {
            BtCarProf *p = bt_prof(c);
            if (p) p->bonus_pts++;
            snprintf(text, sizeof(text), "%.60s · +1 %s", c->car_name, T(c, "Talentpunkt", "talent point"));
            bt_toast(c, TS_ICON_TROPHY, TS_SOUND_PAYOUT, T(c, "Werkstatt", "Workshop"), text);
        }
        bt_gain_xp(c, 30);
    } else if (code >= BT_BUY_SITE && code < BT_BUY_SITE + BT_SITES) {
        int s = code - BT_BUY_SITE;
        int was = c->v4.site[s]++;
        if (!was) c->v4.site_end[s] = 0.0, c->v4.site_raw[s] = bt_sites[s].raw < 0 ? 5 : 0;
        snprintf(text, sizeof(text), "%s · %s %d", c->german ? bt_sites[s].de : bt_sites[s].en, T(c, "Stufe", "Level"), c->v4.site[s]);
        bt_toast(c, TS_ICON_TROPHY, TS_SOUND_PAYOUT, was ? T(c, "Ausgebaut", "Upgraded") : T(c, "Gekauft", "Bought"), text);
    } else if (code >= BT_BUY_SITE + 50 && code < BT_BUY_SITE + 50 + BT_SITES) {
        int s = code - BT_BUY_SITE - 50;
        c->v4.site_raw[s] += 5;
        bt_toast(c, TS_ICON_PAYOUT, TS_SOUND_PAYOUT, c->german ? bt_sites[s].de : bt_sites[s].en, T(c, "Chemie-Set da: 5 Ansätze.", "Chemical set in: 5 batches."));
    } else if (code == BT_BUY_SAFE) {
        c->wanted = 0.0f;
        c->v4.safe_uses++;
        bt_toast(c, TS_ICON_TROPHY, TS_SOUND_PAYOUT, T(c, "Untergetaucht", "Gone to ground"), T(c, "Neue Papiere, neues Gesicht. Keine Fahndung mehr.", "New papers, new face. No more wanted level."));
    }
    c->empire_dirty = 1;
}

/* ------------------------------------------------------------------ saving */

void bt_v4_save(const BtCore *c, char *out, size_t cap, size_t *pn) {
    size_t n = *pn;
#define PUT(...)                                                                                                       \
    do {                                                                                                               \
        int w_ = snprintf(out + n, n < cap ? cap - n : 0, __VA_ARGS__);                                                \
        if (w_ > 0) n += (size_t)w_;                                                                                   \
    } while (0)
    const BtV4 *v = &c->v4;
    for (int i = 0; i < c->odo_n && i < BT_ODO; ++i) {
        const BtCarProf *p = &v->carp[i];
        if (!p->xp && !p->mode_s[0] && !p->jobs_ill && !p->jobs_leg && !p->jobs_fail && !p->rec[0] && !p->rec[BT_REC_TOP]) continue;
        PUT("V4 p %d %lld", i, p->xp);
        for (int k = 0; k < BT_CAR_SKILLS; ++k) PUT(" %lld", p->sxp[k]);
        for (int k = 0; k < BT_CAR_TAL; ++k) PUT(" %d", p->tal[k]);
        PUT(" %d %d %d %d %d %d %d %lld", p->bonus_pts, p->jobs_ill, p->jobs_leg, p->jobs_fail, p->escapes, p->busts, p->crashes, p->earned);
        for (int k = 0; k < BT_TMODES; ++k) PUT(" %.0f %.0f", (double)p->mode_m[k], (double)p->mode_s[k]);
        for (int k = 0; k < BT_RECS; ++k) PUT(" %.2f", (double)p->rec[k]);
        PUT(" %.1f %.1f %u\n", (double)p->max_heat, (double)p->max_stars, p->tele_nodes);
    }
    PUT("V4 g");
    for (int k = 0; k < BT_RECS; ++k) PUT(" %.2f %d", (double)v->grec[k], v->grec_car[k]);
    for (int k = 0; k < BT_TMODES; ++k) PUT(" %.0f %.0f", v->tmode_m[k], v->tmode_s[k]);
    PUT(" %.0f %.0f %d %.1f %d %lld %lld %d %d %d %d %d %lld %lld %d %d\n", v->foot_s, (double)v->foot_m, v->foot_drops, (double)v->stars_max, v->legal_done,
        v->biz_earned, v->site_made, v->safe_uses, v->heli_n, v->blocks_n, v->spikes_n, v->car_fails, v->mk_bought, v->mk_sold, v->trained, v->no_demand);
    for (int b = 0; b < BT_BIZ; ++b)
        if (v->biz[b]) PUT("V4 b %d %d\n", b, v->biz[b]);
    PUT("V4 t");
    for (int s = 0; s < BT_STATS; ++s) PUT(" %d", v->train[s]);
    PUT("\n");
    for (int s = 0; s < BT_SITES; ++s)
        if (v->site[s]) PUT("V4 s %d %d %d %d %.0f\n", s, v->site[s], v->site_raw[s], v->site_out[s], v->site_end[s] > c->t ? v->site_end[s] - c->t : 0.0);
    for (int p = 0; p < BT_PROPS; ++p)
        for (int k = 0; k < BT_PRODUCTS; ++k)
            if (v->dprice[p][k]) PUT("V4 d %d %d %d\n", p, k, v->dprice[p][k]);
    for (int t = 0; t < BT_TERRS; ++t) {
        PUT("V4 m %d", t);
        for (int d = 0; d < BT_DRUGS; ++d) PUT(" %d", (int)(v->demand[t][d] * 100.0f + 0.5f));
        PUT("\n");
    }
    const BtCasino *k = &v->cas;
    PUT("V4 k %lld %lld %lld %d %d\n", k->total_in, k->total_out, k->best, k->games, k->jackpots);
#undef PUT
    *pn = n;
}

static const char *num(const char *q, double *out) {
    char *e;
    *out = strtod(q, &e);
    return e == q ? NULL : e;
}

int bt_v4_load_line(BtCore *c, const char *buf) {
    if (strncmp(buf, "V4 ", 3)) return 0;
    BtV4 *v = &c->v4;
    const char *q = buf + 5;
    double x;
    char k = buf[3];
#define NEXT(dst) do { if (!q || !(q = num(q, &x))) return 1; dst; } while (0)
    if (k == 'p') {
        int i;
        NEXT(i = (int)x + bt_load_odo_base);
        if (i < 0 || i >= BT_ODO) return 1;
        BtCarProf *p = &v->carp[i];
        NEXT(p->xp = (long long)x);
        for (int s = 0; s < BT_CAR_SKILLS; ++s) NEXT(p->sxp[s] = (long long)x);
        for (int t = 0; t < BT_CAR_TAL; ++t) NEXT(p->tal[t] = (unsigned char)(x >= 0 && x <= BT_CAR_TAL_MAX ? x : 0));
        NEXT(p->bonus_pts = (int)x);
        NEXT(p->jobs_ill = (int)x);
        NEXT(p->jobs_leg = (int)x);
        NEXT(p->jobs_fail = (int)x);
        NEXT(p->escapes = (int)x);
        NEXT(p->busts = (int)x);
        NEXT(p->crashes = (int)x);
        NEXT(p->earned = (long long)x);
        for (int m = 0; m < BT_TMODES; ++m) {
            NEXT(p->mode_m[m] = (float)x);
            NEXT(p->mode_s[m] = (float)x);
        }
        for (int r = 0; r < BT_RECS; ++r) NEXT(p->rec[r] = (float)x);
        NEXT(p->max_heat = (float)x);
        NEXT(p->max_stars = (float)x);
        NEXT(p->tele_nodes = (unsigned)x);
    } else if (k == 'g') {
        for (int r = 0; r < BT_RECS; ++r) {
            NEXT(v->grec[r] = (float)x);
            NEXT(v->grec_car[r] = (short)(x >= 0 ? x + bt_load_odo_base : -1));
        }
        for (int m = 0; m < BT_TMODES; ++m) {
            NEXT(v->tmode_m[m] = x);
            NEXT(v->tmode_s[m] = x);
        }
        NEXT(v->foot_s = x);
        NEXT(v->foot_m = (float)x);
        NEXT(v->foot_drops = (int)x);
        NEXT(v->stars_max = (float)x);
        NEXT(v->legal_done = (int)x);
        NEXT(v->biz_earned = (long long)x);
        NEXT(v->site_made = (long long)x);
        NEXT(v->safe_uses = (int)x);
        NEXT(v->heli_n = (int)x);
        NEXT(v->blocks_n = (int)x);
        NEXT(v->spikes_n = (int)x);
        NEXT(v->car_fails = (int)x);
        NEXT(v->mk_bought = (long long)x);
        NEXT(v->mk_sold = (long long)x);
        NEXT(v->trained = (int)x);
        NEXT(v->no_demand = (int)x);
    } else if (k == 'b') {
        int b, l;
        NEXT(b = (int)x);
        NEXT(l = (int)x);
        if (b >= 0 && b < BT_BIZ && l >= 0 && l <= BT_BIZ_LVL_MAX) v->biz[b] = (unsigned char)l;
    } else if (k == 't') {
        for (int s = 0; s < BT_STATS; ++s) NEXT(v->train[s] = (unsigned char)(x >= 0 && x <= 10 ? x : 0));
    } else if (k == 's') {
        int s, l;
        NEXT(s = (int)x);
        NEXT(l = (int)x);
        if (s < 0 || s >= BT_SITES || l < 0 || l > BT_SITE_LVL_MAX) return 1;
        v->site[s] = (unsigned char)l;
        NEXT(v->site_raw[s] = (int)x);
        NEXT(v->site_out[s] = (int)x);
        NEXT(v->site_end[s] = c->t + x);
    } else if (k == 'd') {
        int p, pr, pct;
        NEXT(p = (int)x);
        NEXT(pr = (int)x);
        NEXT(pct = (int)x);
        if (p >= 0 && p < BT_PROPS && pr >= 0 && pr < BT_PRODUCTS && pct >= 0 && pct < 256) v->dprice[p][pr] = (unsigned char)pct;
    } else if (k == 'm') {
        int t;
        NEXT(t = (int)x);
        if (t < 0 || t >= BT_TERRS) return 1;
        for (int d = 0; d < BT_DRUGS; ++d) NEXT(v->demand[t][d] = x > 10 && x < 300 ? (float)x / 100.0f : v->demand[t][d]);
    } else if (k == 'k') {
        BtCasino *cs = &v->cas;
        NEXT(cs->total_in = (long long)x);
        NEXT(cs->total_out = (long long)x);
        NEXT(cs->best = (long long)x);
        NEXT(cs->games = (int)x);
        NEXT(cs->jackpots = (int)x);
    }
#undef NEXT
    return 1;
}
