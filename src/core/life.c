/* Blow Taxi 3.0: the boss's life. Attributes with stat points, consuming one unit of the goods (a game mechanic:
   short buffs, then the comedown, tolerance, cravings and the body's load), the screen effect of a high, things to
   buy (luxury, furniture, equipment for farms, labs and stores in every size), achievements, daily goals, the
   logbook, statistics, roaming patrol cars and police-free areas. Pure C, tested in tests/test_blow.c. */
#include "blow_internal.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static float unit01(BtCore *c) {
    c->rng = c->rng * 1664525u + 1013904223u;
    return (float)(c->rng >> 8) / 16777216.0f;
}

static void ltoast(BtCore *c, int icon, int sound, const char *title, const char *text) {
    if (c->event_count >= TS_MAX_EVENTS) return;
    TsEvent *e = &c->events[c->event_count++];
    memset(e, 0, sizeof(*e));
    e->kind = TS_EV_TOAST;
    e->icon = icon, e->sound = sound;
    e->speaker = -1;
    snprintf(e->title, sizeof(e->title), "%s", title);
    snprintf(e->text, sizeof(e->text), "%s", text);
}
static void lsave(BtCore *c) {
    c->empire_dirty = 1;
    if (c->event_count < TS_MAX_EVENTS) {
        TsEvent *e = &c->events[c->event_count++];
        memset(e, 0, sizeof(*e));
        e->kind = TS_EV_SAVE;
        e->speaker = -1;
    }
}

/* ------------------------------------------------------------------ attributes */

static const char *const stat_de[BT_STATS] = {"Fahren", "Tarnung", "Handel", "Charisma", "Chemie", "Botanik", "Kondition", "Stauraum", "Respekt", "Glück", "Nerven"};
static const char *const stat_en[BT_STATS] = {"Driving", "Stealth", "Trade", "Charisma", "Chemistry", "Botany", "Stamina", "Packing", "Respect", "Luck", "Nerves"};
static const char *const stat_what_de[BT_STATS] = {
    "Je Punkt 2,5 % weniger Abstand nötig zum Entkommen, die Polizei ist etwas langsamer.",
    "Je Punkt 2,5 % weniger Heat durch Tempo, Manöver und Kontrollen.",
    "Je Punkt 2 % mehr Geld für jeden Deal und eigene Ware.",
    "Je Punkt 2 % billigere Bestechung, die klappt öfter, Dealer verkaufen mehr.",
    "Je Punkt 3 % mehr Ausbeute im Labor, 1,5 % schneller.",
    "Je Punkt 3 % mehr Ernte, 1,5 % schneller.",
    "Je Punkt 3 % weniger Belastung und Verlangen beim Konsum, kürzerer Kater.",
    "Je Punkt 3 % mehr Platz für Ware im Auto.",
    "Je Punkt 5 % mehr Einfluss in den Revieren, seltener Überfälle, bessere Chancen im Revierkampf.",
    "Je Punkt 3 % seltener Fallen und Razzien, 1 % Chance auf doppelte XP.",
    "Je Punkt sinkt die Heat 6 % schneller, und sie steigt erst später wieder an.",
};
static const char *const stat_what_en[BT_STATS] = {
    "Per point 2.5 % less gap needed to escape, the police a little slower.",
    "Per point 2.5 % less heat from speed, moves and checkpoints.",
    "Per point 2 % more money for every deal and your own goods.",
    "Per point 2 % cheaper bribes that work more often, dealers sell more.",
    "Per point 3 % more lab yield, 1.5 % faster.",
    "Per point 3 % more harvest, 1.5 % faster.",
    "Per point 3 % less load and craving from consuming, a shorter comedown.",
    "Per point 3 % more room for goods in the car.",
    "Per point 5 % more influence in the territories, fewer ambushes, better turf war odds.",
    "Per point 3 % fewer stings and raids, 1 % chance of double XP.",
    "Per point the heat falls 6 % faster and starts rising again later.",
};
const char *bt_stat_name(const BtCore *c, int s) { return s >= 0 && s < BT_STATS ? (c->german ? stat_de[s] : stat_en[s]) : "?"; }
const char *bt_stat_what(const BtCore *c, int s) { return s >= 0 && s < BT_STATS ? (c->german ? stat_what_de[s] : stat_what_en[s]) : ""; }

/* what a high does to the attributes: per kind, while high (and the comedown after) */
const signed char bt_high_fx[BT_CLASSES][BT_STATS] = {
    /*            drive stealth trade charisma chem botany stamina packing respect luck */
    /* canna  */ {-1, 2, -2, 1, 0, 3, 0, 0, 0, 1, 2},
    /* stim   */ {3, -3, 3, 2, 1, 0, 3, 0, 1, -1, -2},
    /* empath */ {-2, -1, 2, 5, 0, 0, 1, 0, 1, 0, 1},
    /* psy    */ {-3, -3, -1, 0, 3, 3, 0, 0, 0, 3, -2},
    /* disso  */ {-5, -2, -3, -1, 2, 0, 2, 0, 0, 0, 1},
    /* opioid */ {-3, 2, -2, 0, 0, 0, 5, 0, 1, 0, 3},
    /* depr   */ {-4, -3, 1, 3, 0, 0, -1, 0, 1, 0, 2},
    /* mild   */ {1, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1},
    /* other  */ {-4, -2, -2, 0, 2, 2, 0, 0, 0, 2, -1},
};
static const signed char come_fx[BT_CLASSES][BT_STATS] = {
    /* canna  */ {0, 0, -1, 0, 0, 0, -1, 0, 0, 0, 0},
    /* stim   */ {-1, 0, -2, -2, 0, 0, -3, 0, 0, 0, -2},
    /* empath */ {0, 0, -1, -3, 0, 0, -2, 0, 0, 0, -1},
    /* psy    */ {0, 0, 0, 0, 0, 0, -1, 0, 0, 0, 0},
    /* disso  */ {-1, 0, -1, 0, 0, 0, -1, 0, 0, 0, 0},
    /* opioid */ {-2, -1, -2, -2, 0, 0, -2, 0, 0, 0, -2},
    /* depr   */ {-1, 0, -1, -1, 0, 0, -2, 0, 0, 0, -1},
    /* mild   */ {0, 0, 0, 0, 0, 0, -1, 0, 0, 0, 0},
    /* other  */ {-1, 0, 0, 0, 0, 0, -1, 0, 0, 0, 0},
};
static const float class_secs[BT_CLASSES] = {420, 300, 480, 720, 240, 540, 360, 240, 300};

int bt_fx(const BtCore *c, int fx) {
    int sum = 0;
    for (int i = 0; i < BT_ITEMS; ++i) {
        if (!c->items[i]) continue;
        int lv = c->items[i]; /* 3.1: upgraded things work that many times */
        if (bt_items[i].fx == fx) sum += bt_items[i].amount * lv;
        if (bt_items[i].fx2 == fx) sum += bt_items[i].amount2 * lv;
    }
    return sum;
}

static float high_power(const BtCore *c) { /* 0..2.5: how strong the high is now (stacked units, minus tolerance) */
    if (c->high_drug < 0 || c->t >= c->high_until) return 0.0f;
    float p = c->high_units * bt_drugs[c->high_drug].strength * (1.0f - 0.7f * c->tol[c->high_drug]);
    float left = (float)((c->high_until - c->t) / (c->high_until - c->high_t0 + 0.001));
    if (left < 0.2f) p *= left / 0.2f; /* it wears off */
    float rise = (float)((c->t - c->high_t0) / 20.0);
    if (rise < 1.0f) p *= rise < 0.05f ? 0.05f : rise; /* it comes on */
    return clampf(p, 0.0f, 2.5f);
}

int bt_stat(const BtCore *c, int s) {
    if (s < 0 || s >= BT_STATS) return 0;
    float v = (float)c->stats[s];
    static const int fx_of[BT_STATS] = {BT_FX_DRIVE, BT_FX_STEALTH, BT_FX_TRADE, BT_FX_CHARISMA, -1, -1, BT_FX_STAMINA, -1, BT_FX_RESPECT, BT_FX_LUCK, BT_FX_NERVES};
    if (fx_of[s] >= 0) v += (float)bt_fx(c, fx_of[s]);
    v += (float)bt_car_stat_bonus(c, s); /* 3.1: what the car says about you */
    v += (float)c->v4.train[s]; /* 4.0: trained at the gym, the dojo, the library ... */
    if (c->high_drug >= 0) {
        int cls = bt_drugs[c->high_drug].cls;
        if (c->t < c->high_until) v += (float)bt_high_fx[cls][s] * high_power(c);
        else if (c->t < c->come_until) v += (float)come_fx[cls][s] * clampf(c->high_units, 0.5f, 2.0f);
    }
    if (c->craving > 50.0f && !(c->high_drug >= 0 && c->t < c->high_until)) v -= (c->craving - 50.0f) / 25.0f; /* withdrawal */
    return (int)floorf(v + 0.5f);
}

int bt_stat_points(const BtCore *c) {
    int total = 3 + 2 * (c->level - 1) + c->bonus_points, spent = 0;
    for (int s = 0; s < BT_STATS; ++s) spent += c->stats[s];
    return total - spent;
}

int bt_stat_raise(BtCore *c, int s) {
    char text[TS_TEXT];
    if (s < 0 || s >= BT_STATS) return 0;
    if (c->stats[s] >= BT_STAT_MAX) {
        ltoast(c, TS_ICON_NONE, TS_SOUND_TICK, bt_stat_name(c, s), T(c, "Schon am Maximum (20).", "Maxed out (20)."));
        return 0;
    }
    if (bt_stat_points(c) <= 0) {
        ltoast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Keine Stat-Punkte", "No stat points"),
               T(c, "2 pro Level, mehr für Erfolge und Tagesziele.", "2 per level, more for achievements and daily goals."));
        return 0;
    }
    c->stats[s]++;
    snprintf(text, sizeof(text), "%s %d \xE2\x86\x92 %d", bt_stat_name(c, s), c->stats[s] - 1, c->stats[s]);
    ltoast(c, TS_ICON_TROPHY, TS_SOUND_NOTIFY, T(c, "Attribut gesteigert", "Attribute raised"), text);
    lsave(c);
    return 1;
}

float bt_sf(const BtCore *c, int s, float per_point) {
    float f = 1.0f + per_point * (float)bt_stat(c, s);
    return f < 0.2f ? 0.2f : f;
}

/* ------------------------------------------------------------------ consumption */

static const char *const trip_lines_de[] = {
    "Die Straße atmet. Ein und aus.", "Der Tacho zeigt Farben, keine Zahlen.", "Ein Olivenbaum winkt dir zu. Du winkst zurück.",
    "Streife! ... ach nein, ein Eiswagen.", "Das Navi spricht plötzlich Italienisch. Oder Delfin.", "Die Wolken bilden ein Logo: BLOW TAXI.",
    "Du hörst den Motor in Farben.", "Hat der Kreisverkehr gerade gelacht?", "Dein Lenkrad fühlt sich an wie Samt.",
    "Der Mond fährt neben dir her. Er will auch was.",
};
static const char *const trip_lines_en[] = {
    "The road is breathing. In and out.", "The speedo shows colours, not numbers.", "An olive tree waves at you. You wave back.",
    "Patrol! ... oh no, an ice-cream van.", "The satnav suddenly speaks Italian. Or dolphin.", "The clouds form a logo: BLOW TAXI.",
    "You hear the engine in colours.", "Did that roundabout just laugh?", "Your steering wheel feels like velvet.",
    "The moon is driving next to you. It wants some too.",
};

/* one unit from your stock (any property) or from the load of a running contract */
static int take_unit(BtCore *c, int drug) {
    for (int i = 0; i < BT_PROPS; ++i)
        if (c->props[i].owned && c->props[i].stock[drug] > 0) {
            c->props[i].stock[drug]--;
            c->empire_dirty = 1;
            return 1;
        }
    if (c->active && c->job.mode == BT_MODE_CONTRACT && c->job.drug == drug && c->job.grams > 1 && c->stage >= BT_STAGE_DROP &&
        c->stage != BT_STAGE_CHASE) {
        c->job.grams--;
        c->quality = clampf(c->quality - 2.0f, 20.0f, 100.0f); /* the buyer notices the bag is lighter */
        return 1;
    }
    return 0;
}

int bt_consume(BtCore *c, int drug) {
    char text[TS_TEXT];
    if (drug < 0 || drug >= BT_DRUGS) return 0;
    const BtDrug *d = &bt_drugs[drug];
    if (!take_unit(c, drug)) {
        snprintf(text, sizeof(text), T(c, "Keine %s auf Lager (oder in deiner aktuellen Ladung).", "No %s in stock (or in your current load)."),
                 bt_drug_name(c, drug));
        ltoast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Nichts da", "Nothing there"), text);
        return 0;
    }
    float stamina = bt_sf(c, BT_S_STAMINA, -0.03f);
    int mixing = c->high_drug >= 0 && c->t < c->high_until && c->high_drug != drug;
    float strain = (6.0f + 12.0f * d->strength) * stamina * (mixing ? 1.6f : 1.0f);
    if (c->high_drug == drug && c->t < c->high_until) {
        c->high_units += 1.0f; /* more: stronger and a little longer */
        c->high_until += class_secs[d->cls] * 0.35f;
    } else {
        c->high_drug = drug;
        c->high_units = 1.0f;
        c->high_t0 = c->t;
        c->high_until = c->t + class_secs[d->cls] * (0.8f + 0.4f * d->strength);
    }
    c->come_until = c->high_until + class_secs[d->cls] * 0.6f * stamina;
    c->load += strain;
    c->craving = clampf(c->craving + 30.0f * d->addictive * stamina, 0.0f, 100.0f);
    c->tol[drug] = clampf(c->tol[drug] + 0.12f, 0.0f, 0.9f);
    c->st[BT_ST_CONSUMED]++;
    c->halluc_t = c->t + 25.0;
    if (c->load >= 100.0f) { /* too much: the emergency room */
        c->st[BT_ST_COLLAPSES]++;
        c->load = 35.0f;
        c->high_drug = -1;
        c->high_until = c->come_until = 0;
        c->cooldown_until = c->t + 150.0;
        if (c->active) c->quality = 20.0f;
        ltoast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "ZUSAMMENBRUCH", "COLLAPSE"),
               T(c, "Zu viel. Notaufnahme. Zweieinhalb Minuten keine Aufträge. Das ist kein Spiel, im echten Leben schon gar nicht.",
                 "Too much. Emergency room. No jobs for two and a half minutes. Not a game, least of all in real life."));
        lsave(c);
        return 1;
    }
    char tm[16];
    bt_time(tm, sizeof(tm), c->high_until - c->t);
    snprintf(text, sizeof(text), "%s · %s · %s %s%s", bt_drug_name(c, drug), bt_class_name(c, d->cls), T(c, "wirkt", "lasts"), tm,
             mixing ? T(c, " · Mischkonsum: doppelt riskant!", " · Mixing: twice the risk!") : "");
    ltoast(c, TS_ICON_NONE, TS_SOUND_NOTIFY, c->high_units > 1.5f ? T(c, "Nachgelegt", "Another one") : T(c, "Konsumiert", "Consumed"), text);
    if (c->load > 70.0f)
        ltoast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Dein Körper warnt dich", "Your body warns you"),
               T(c, "Herz rast, Schweiß. Noch mehr wäre gefährlich.", "Racing heart, sweat. More would be dangerous."));
    lsave(c);
    return 1;
}

float bt_trip_level(const BtCore *c) {
    float p = high_power(c);
    if (p > 0.0f) {
        int cls = bt_drugs[c->high_drug].cls;
        float k = cls == BT_CL_PSY ? 0.55f : cls == BT_CL_OTHER || cls == BT_CL_DISSO ? 0.45f : cls == BT_CL_MILD ? 0.12f : 0.3f;
        return clampf(p * k, 0.0f, 1.0f);
    }
    if (c->high_drug >= 0 && c->t < c->come_until) return 0.12f;
    return 0.0f;
}

int bt_trip_class(const BtCore *c) {
    if (c->high_drug < 0) return -1;
    if (c->t < c->high_until) return bt_drugs[c->high_drug].cls;
    return c->t < c->come_until ? BT_CLASSES : -1; /* BT_CLASSES: the comedown */
}

static uint32_t argb(float a, float r, float g, float b) { /* premultiplied */
    a = clampf(a, 0.0f, 1.0f);
    unsigned A = (unsigned)(a * 255.0f + 0.5f), R = (unsigned)(clampf(r, 0, 1) * a * 255.0f + 0.5f),
             G = (unsigned)(clampf(g, 0, 1) * a * 255.0f + 0.5f), B = (unsigned)(clampf(b, 0, 1) * a * 255.0f + 0.5f);
    return A << 24 | R << 16 | G << 8 | B;
}

static void hue(float h, float *r, float *g, float *b) {
    h = h - floorf(h);
    *r = clampf(fabsf(h * 6.0f - 3.0f) - 1.0f, 0, 1);
    *g = clampf(2.0f - fabsf(h * 6.0f - 2.0f), 0, 1);
    *b = clampf(2.0f - fabsf(h * 6.0f - 4.0f), 0, 1);
}

void bt_trip_render(const BtCore *c, uint32_t *px, int w, int h, double tt) { bt_trip_draw(bt_trip_level(c), bt_trip_class(c), px, w, h, tt); }

void bt_trip_draw(float L, int cls, uint32_t *px, int w, int h, double tt) {
    float t = (float)fmod(tt, 3600.0);
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            float u = ((float)x + 0.5f) / (float)w * 2.0f - 1.0f, v = ((float)y + 0.5f) / (float)h * 2.0f - 1.0f;
            u *= (float)w / (float)(h > 0 ? h : 1) * 0.5625f;
            float rr = sqrtf(u * u + v * v), ang = atan2f(v, u);
            float vig = clampf((rr - 0.35f) / 0.9f, 0.0f, 1.0f); /* 0 in the middle, 1 at the edges */
            float a = 0, r = 0, g = 0, b = 0;
            if (L <= 0.0f || cls < 0) {
                px[y * w + x] = 0;
                continue;
            }
            switch (cls) {
            case BT_CL_PSY: {
                /* a breathing kaleidoscope: hue waves and rings from the middle, stronger with the dose */
                float k = 6.0f, seg = fabsf(fmodf(ang * k / 6.2832f + 10.0f, 1.0f) - 0.5f);
                float pl = sinf(u * 5.0f + t * 0.9f) + sinf(v * 6.0f - t * 0.7f) + sinf((u + v) * 4.0f + t * 1.3f) + sinf(rr * 14.0f - t * 2.2f + seg * 6.0f);
                hue(pl * 0.12f + t * 0.05f + rr * 0.3f, &r, &g, &b);
                a = L * (0.22f + 0.5f * vig) * (0.65f + 0.35f * sinf(pl * 1.7f));
                break;
            }
            case BT_CL_OTHER: {
                float sw = sinf(ang * 3.0f + rr * 9.0f - t * 1.6f);
                r = 0.8f + 0.2f * sw, g = 0.25f + 0.5f * (1.0f - sw), b = 0.2f;
                a = L * (0.18f + 0.55f * vig) * (0.6f + 0.4f * sw);
                break;
            }
            case BT_CL_EMPATH: {
                float beat = 0.5f + 0.5f * sinf(t * 7.5f) * sinf(t * 7.5f);
                hue(0.83f + 0.08f * sinf(rr * 6.0f - t), &r, &g, &b);
                r = 0.5f + 0.5f * r, g = 0.35f + 0.3f * g, b = 0.6f + 0.4f * b;
                a = L * (0.08f + 0.7f * vig) * (0.6f + 0.4f * beat);
                break;
            }
            case BT_CL_STIM: {
                float pulse = powf(0.5f + 0.5f * sinf(t * 9.0f), 4.0f);
                r = 0.75f, g = 0.9f, b = 1.0f;
                a = L * vig * vig * (0.5f + 0.5f * pulse);
                break;
            }
            case BT_CL_DISSO: { /* a tunnel: the edges go dark and grey-violet */
                float tun = clampf((rr - 0.25f) / 0.8f, 0.0f, 1.0f);
                r = 0.32f, g = 0.28f, b = 0.42f + 0.1f * sinf(rr * 10.0f - t * 1.5f);
                a = L * (0.15f + 0.85f * tun * tun);
                break;
            }
            case BT_CL_OPIOID:
            case BT_CL_DEPR:
                r = 0.55f, g = 0.32f, b = 0.12f;
                a = L * (0.12f + 0.8f * vig) * (0.85f + 0.15f * sinf(t * 0.8f));
                break;
            case BT_CL_CANNA:
                r = 0.45f, g = 0.75f, b = 0.25f + 0.1f * sinf(u * 3.0f + t * 0.6f);
                a = L * (0.06f + 0.6f * vig) * (0.8f + 0.2f * sinf(v * 4.0f + t * 0.5f));
                break;
            case BT_CL_MILD:
                r = g = b = 1.0f;
                a = L * 0.6f * vig * vig;
                break;
            default: /* the comedown: grey, flat */
                r = g = b = 0.25f;
                a = L * (0.2f + 0.8f * vig);
                break;
            }
            px[y * w + x] = argb(a * 0.85f, r, g, b);
        }
}

/* ------------------------------------------------------------------ things to buy */

#define L(cat, de, en, wde, wen, lv, cost, size, fx, n, fx2, n2) {cat, de, en, wde, wen, lv, cost, size, fx, n, fx2, n2, 3, NULL}
#define BOOK(de, en, wde, wen, lv, cost, fx, n, fx2, n2) {BT_IC_BOOK, de, en, wde, wen, lv, cost, 0, fx, n, fx2, n2, 1, NULL}
#define HOME(de, en, wde, wen, lv, cost, size, fx, n, fx2, n2, place) {BT_IC_HOME, de, en, wde, wen, lv, cost, size, fx, n, fx2, n2, 5, place}
const BtItem bt_items[BT_ITEMS] = {
    /* luxury: respect and charisma */
    L(BT_IC_LUX, "Goldkette", "Gold chain", "+1 Respekt. Klein, aber man sieht sie.", "+1 respect. Small, but people see it.", 2, 8000, 0, BT_FX_RESPECT, 1, -1, 0),
    L(BT_IC_LUX, "Designer-Sonnenbrille", "Designer sunglasses", "+1 Charisma. Niemand sieht deine Augen.", "+1 charisma. Nobody sees your eyes.", 3, 12000, 0, BT_FX_CHARISMA, 1, -1, 0),
    L(BT_IC_LUX, "Maßanzug", "Tailored suit", "+1 Charisma, +1 Tarnung. Sieht nach Geschäftsmann aus.", "+1 charisma, +1 stealth. Looks like business.", 6, 45000, 1, BT_FX_CHARISMA, 1, BT_FX_STEALTH, 1),
    L(BT_IC_LUX, "Diamant-Grillz", "Diamond grillz", "+2 Respekt. Jedes Lächeln ein Statement.", "+2 respect. Every smile a statement.", 8, 90000, 1, BT_FX_RESPECT, 2, -1, 0),
    L(BT_IC_LUX, "Schweizer Uhr", "Swiss watch", "+2 Charisma. Pünktlich und protzig.", "+2 charisma. Punctual and flashy.", 10, 180000, 1, BT_FX_CHARISMA, 2, -1, 0),
    L(BT_IC_LUX, "Glücksbringer-Ring", "Lucky ring", "+2 Glück. Ein Ring mit Geschichte.", "+2 luck. A ring with a story.", 12, 250000, 1, BT_FX_LUCK, 2, -1, 0),
    L(BT_IC_LUX, "Ölgemälde", "Oil painting", "+2 Respekt, +1 Charisma. Bildung beeindruckt.", "+2 respect, +1 charisma. Culture impresses.", 15, 600000, 2, BT_FX_RESPECT, 2, BT_FX_CHARISMA, 1),
    L(BT_IC_LUX, "Weinkeller-Sammlung", "Wine cellar collection", "+2 Charisma. Für Verhandlungen bei Tisch.", "+2 charisma. For deals over dinner.", 17, 900000, 2, BT_FX_CHARISMA, 2, -1, 0),
    L(BT_IC_LUX, "Rennpferd", "Racehorse", "+3 Respekt, +1 Glück. Gewinnt sogar manchmal.", "+3 respect, +1 luck. Even wins sometimes.", 20, 1800000, 2, BT_FX_RESPECT, 3, BT_FX_LUCK, 1),
    L(BT_IC_LUX, "Riva-Motorboot", "Classic motorboat", "+3 Respekt. Für die Riviera.", "+3 respect. For the Riviera.", 23, 3200000, 3, BT_FX_RESPECT, 3, -1, 0),
    L(BT_IC_LUX, "Kunstsammlung", "Art collection", "+3 Charisma, +2 Respekt. Und ein Ort für Geld.", "+3 charisma, +2 respect. And a place for money.", 27, 6000000, 3, BT_FX_CHARISMA, 3, BT_FX_RESPECT, 2),
    L(BT_IC_LUX, "Superyacht", "Superyacht", "+4 Respekt, +2 Charisma. Partys auf See.", "+4 respect, +2 charisma. Parties at sea.", 32, 12000000, 4, BT_FX_RESPECT, 4, BT_FX_CHARISMA, 2),
    L(BT_IC_LUX, "Privatjet", "Private jet", "+3 Glück, +3 Tarnung. Nie wieder Zoll.", "+3 luck, +3 stealth. Never customs again.", 38, 20000000, 4, BT_FX_LUCK, 3, BT_FX_STEALTH, 3),
    L(BT_IC_LUX, "Private Insel", "Private island", "+5 Respekt, +3 Glück. Der Gipfel.", "+5 respect, +3 luck. The summit.", 45, 25000000, 4, BT_FX_RESPECT, 5, BT_FX_LUCK, 3),
    /* furniture: comfort for your people, safety */
    L(BT_IC_FURN, "Matratzenlager", "Mattress pile", "+5 % Dealer-Umsatz: die Jungs schlafen nicht mehr im Auto.", "+5 % dealer sales: the boys stop sleeping in cars.", 2, 3000, 0, BT_FX_DEALER, 5, -1, 0),
    L(BT_IC_FURN, "Ledersofa", "Leather sofa", "+5 % Dealer-Umsatz, +1 Kondition.", "+5 % dealer sales, +1 stamina.", 4, 9000, 0, BT_FX_DEALER, 5, BT_FX_STAMINA, 1),
    L(BT_IC_FURN, "Großbild-Fernseher", "Big-screen TV", "+1 Charisma: Leute kommen gern vorbei.", "+1 charisma: people like dropping by.", 5, 14000, 0, BT_FX_CHARISMA, 1, -1, 0),
    L(BT_IC_FURN, "Wandtresor", "Wall safe", "-10 % Razzia-Chance: weniger liegt herum.", "-10 % raid chance: less lying around.", 6, 25000, 1, BT_FX_RAID, 10, -1, 0),
    L(BT_IC_FURN, "Überwachungskameras", "Security cameras", "-15 % Razzia-Chance: du siehst sie kommen.", "-15 % raid chance: you see them coming.", 9, 60000, 1, BT_FX_RAID, 15, -1, 0),
    L(BT_IC_FURN, "Billardtisch", "Pool table", "+1 Respekt, +5 % Dealer-Umsatz.", "+1 respect, +5 % dealer sales.", 10, 70000, 1, BT_FX_RESPECT, 1, BT_FX_DEALER, 5),
    L(BT_IC_FURN, "Panzertür", "Armoured door", "-15 % Razzia-Chance.", "-15 % raid chance.", 13, 150000, 2, BT_FX_RAID, 15, -1, 0),
    L(BT_IC_FURN, "Heimkino", "Home cinema", "+1 Kondition, +1 Charisma.", "+1 stamina, +1 charisma.", 15, 220000, 2, BT_FX_STAMINA, 1, BT_FX_CHARISMA, 1),
    L(BT_IC_FURN, "Aquarium mit Hai", "Aquarium with a shark", "+2 Respekt. Jeder Gast schluckt.", "+2 respect. Every guest gulps.", 18, 450000, 2, BT_FX_RESPECT, 2, -1, 0),
    L(BT_IC_FURN, "Panikraum", "Panic room", "-20 % Razzia-Chance, +1 Glück.", "-20 % raid chance, +1 luck.", 22, 900000, 3, BT_FX_RAID, 20, BT_FX_LUCK, 1),
    L(BT_IC_FURN, "Wellness-Bereich", "Spa", "+2 Kondition: schneller wieder fit.", "+2 stamina: back on your feet faster.", 25, 1400000, 3, BT_FX_STAMINA, 2, -1, 0),
    L(BT_IC_FURN, "Goldener Thron", "Golden throne", "+4 Respekt. Geschmack ist relativ.", "+4 respect. Taste is relative.", 35, 5000000, 4, BT_FX_RESPECT, 4, -1, 0),
    /* grow equipment (all your farms) */
    L(BT_IC_GROW, "LED-Lampe S", "LED lamp S", "+5 % Ernte.", "+5 % harvest.", 4, 6000, 0, BT_FX_GROW_YIELD, 5, -1, 0),
    L(BT_IC_GROW, "Abluft mit Aktivkohlefilter", "Exhaust with carbon filter", "-5 % Razzia-Chance: riecht nach nichts.", "-5 % raid chance: smells of nothing.", 4, 8000, 0, BT_FX_RAID, 5, -1, 0),
    L(BT_IC_GROW, "Tropfbewässerung", "Drip irrigation", "-5 % Wachstumszeit.", "-5 % grow time.", 5, 12000, 0, BT_FX_GROW_SPEED, 5, -1, 0),
    L(BT_IC_GROW, "LED-Panel M", "LED panel M", "+10 % Ernte.", "+10 % harvest.", 7, 40000, 1, BT_FX_GROW_YIELD, 10, -1, 0),
    L(BT_IC_GROW, "Klimaanlage", "Air conditioning", "-8 % Wachstumszeit, +3 % Ernte.", "-8 % grow time, +3 % harvest.", 9, 65000, 1, BT_FX_GROW_SPEED, 8, BT_FX_GROW_YIELD, 3),
    L(BT_IC_GROW, "Hydroponik-System", "Hydroponic system", "-10 % Wachstumszeit, +10 % Ernte.", "-10 % grow time, +10 % harvest.", 12, 180000, 2, BT_FX_GROW_SPEED, 10, BT_FX_GROW_YIELD, 10),
    L(BT_IC_GROW, "CO\xE2\x82\x82-Generator", "CO\xE2\x82\x82 generator", "+12 % Ernte.", "+12 % harvest.", 14, 260000, 2, BT_FX_GROW_YIELD, 12, -1, 0),
    L(BT_IC_GROW, "LED-Halle L", "LED hall L", "+15 % Ernte.", "+15 % harvest.", 18, 700000, 3, BT_FX_GROW_YIELD, 15, -1, 0),
    L(BT_IC_GROW, "Klimakammer", "Climate chamber", "-15 % Wachstumszeit.", "-15 % grow time.", 22, 1200000, 3, BT_FX_GROW_SPEED, 15, -1, 0),
    L(BT_IC_GROW, "Aeroponik-Türme", "Aeroponic towers", "+15 % Ernte, -10 % Zeit.", "+15 % harvest, -10 % time.", 27, 3000000, 4, BT_FX_GROW_YIELD, 15, BT_FX_GROW_SPEED, 10),
    L(BT_IC_GROW, "Vollautomatische Gewächshausanlage XL", "Fully automatic greenhouse XL", "+20 % Ernte, -15 % Zeit.", "+20 % harvest, -15 % time.", 33, 7000000, 4, BT_FX_GROW_YIELD, 20, BT_FX_GROW_SPEED, 15),
    L(BT_IC_GROW, "Botaniker-Labor", "Botanist's lab", "+6 % Ernte, -5 % Wachstumszeit.", "+6 % harvest, -5 % time.", 40, 12000000, 4, BT_FX_GROW_YIELD, 6, BT_FX_GROW_SPEED, 5),
    /* lab equipment (all your labs) */
    L(BT_IC_LAB, "Glaswaren-Set", "Glassware set", "+5 % Ausbeute.", "+5 % yield.", 7, 9000, 0, BT_FX_LAB_YIELD, 5, -1, 0),
    L(BT_IC_LAB, "Präzisionswaage", "Precision scale", "+5 % Ausbeute: nichts geht verloren.", "+5 % yield: nothing gets lost.", 7, 12000, 0, BT_FX_LAB_YIELD, 5, -1, 0),
    L(BT_IC_LAB, "Magnetrührer", "Magnetic stirrer", "-5 % Laborzeit.", "-5 % lab time.", 8, 18000, 0, BT_FX_LAB_SPEED, 5, -1, 0),
    L(BT_IC_LAB, "Abzug", "Fume hood", "-8 % Razzia-Chance: kein verdächtiger Geruch.", "-8 % raid chance: no suspicious smell.", 9, 45000, 1, BT_FX_RAID, 8, -1, 0),
    L(BT_IC_LAB, "Rotationsverdampfer", "Rotary evaporator", "-10 % Laborzeit.", "-10 % lab time.", 11, 90000, 1, BT_FX_LAB_SPEED, 10, -1, 0),
    L(BT_IC_LAB, "Reaktor 20 L", "Reactor 20 L", "+10 % Ausbeute.", "+10 % yield.", 13, 160000, 2, BT_FX_LAB_YIELD, 10, -1, 0),
    L(BT_IC_LAB, "Analysegerät", "Analyser", "+8 % Ausbeute: reinere Ware, bessere Preise.", "+8 % yield: purer goods, better prices.", 16, 350000, 2, BT_FX_LAB_YIELD, 8, -1, 0),
    L(BT_IC_LAB, "Reinraum", "Clean room", "-12 % Laborzeit, +5 % Ausbeute.", "-12 % lab time, +5 % yield.", 20, 800000, 3, BT_FX_LAB_SPEED, 12, BT_FX_LAB_YIELD, 5),
    L(BT_IC_LAB, "Industriereaktor 200 L", "Industrial reactor 200 L", "+15 % Ausbeute.", "+15 % yield.", 24, 1800000, 3, BT_FX_LAB_YIELD, 15, -1, 0),
    L(BT_IC_LAB, "Durchflussanlage", "Flow system", "-15 % Laborzeit.", "-15 % lab time.", 29, 4000000, 4, BT_FX_LAB_SPEED, 15, -1, 0),
    L(BT_IC_LAB, "Prozessleitsystem", "Process control system", "+15 % Ausbeute, -10 % Zeit.", "+15 % yield, -10 % time.", 34, 8000000, 4, BT_FX_LAB_YIELD, 15, BT_FX_LAB_SPEED, 10),
    L(BT_IC_LAB, "Pharma-Fertigungsstraße", "Pharma production line", "+20 % Ausbeute, -15 % Zeit.", "+20 % yield, -15 % time.", 42, 18000000, 4, BT_FX_LAB_YIELD, 20, BT_FX_LAB_SPEED, 15),
    /* storage and logistics */
    L(BT_IC_STORE, "Schwerlastregale", "Heavy shelving", "+10 % Lagerplatz überall.", "+10 % storage everywhere.", 3, 5000, 0, BT_FX_STORAGE, 10, -1, 0),
    L(BT_IC_STORE, "Vakuumierer", "Vacuum sealer", "+5 % Platz im Auto, +1 Tarnung: kein Geruch.", "+5 % room in the car, +1 stealth: no smell.", 4, 9000, 0, BT_FX_CAPACITY, 5, BT_FX_STEALTH, 1),
    L(BT_IC_STORE, "Doppelter Boden", "False floor", "+15 % Platz im Auto.", "+15 % room in the car.", 8, 40000, 1, BT_FX_CAPACITY, 15, -1, 0),
    L(BT_IC_STORE, "Kühlraum", "Cold room", "+15 % Lagerplatz.", "+15 % storage.", 10, 70000, 1, BT_FX_STORAGE, 15, -1, 0),
    L(BT_IC_STORE, "Gabelstapler", "Forklift", "+20 % Lagerplatz.", "+20 % storage.", 14, 160000, 2, BT_FX_STORAGE, 20, -1, 0),
    L(BT_IC_STORE, "Drogenspürhund-Störer", "Sniffer-dog masker", "+2 Tarnung.", "+2 stealth.", 17, 300000, 2, BT_FX_STEALTH, 2, -1, 0),
    L(BT_IC_STORE, "Hochregallager", "High-bay store", "+30 % Lagerplatz.", "+30 % storage.", 21, 900000, 3, BT_FX_STORAGE, 30, -1, 0),
    L(BT_IC_STORE, "Schmuggel-Umbau", "Smuggler's conversion", "+25 % Platz im Auto, +1 Tarnung.", "+25 % room in the car, +1 stealth.", 26, 2000000, 3, BT_FX_CAPACITY, 25, BT_FX_STEALTH, 1),
    L(BT_IC_STORE, "Containerterminal-Anteil", "Container terminal share", "+40 % Lagerplatz.", "+40 % storage.", 31, 5500000, 4, BT_FX_STORAGE, 40, -1, 0),
    L(BT_IC_STORE, "Logistik-KI", "Logistics AI", "+20 % Platz im Auto, +2 Glück.", "+20 % room in the car, +2 luck.", 39, 11000000, 4, BT_FX_CAPACITY, 20, BT_FX_LUCK, 2),
    /* 3.1: special gear */
    L(BT_IC_SPECIAL, "Zweithandy mit Prepaid", "Second prepaid phone", "+3 % Bezahlung: Kunden erreichen dich immer.", "+3 % pay: buyers always reach you.", 2, 4000, 0, BT_FX_PAY, 3, -1, 0),
    L(BT_IC_SPECIAL, "Nachtsichtgerät", "Night vision goggles", "+1 Tarnung, +1 Glück.", "+1 stealth, +1 luck.", 5, 18000, 0, BT_FX_STEALTH, 1, BT_FX_LUCK, 1),
    L(BT_IC_SPECIAL, "Abhörsicheres Krypto-Handy", "Encrypted phone", "+1 Charisma, -5 % Razzien.", "+1 charisma, -5 % raids.", 7, 35000, 0, BT_FX_CHARISMA, 1, BT_FX_RAID, 5),
    L(BT_IC_SPECIAL, "Kugelsichere Weste", "Bulletproof vest", "Überfälle gehen öfter gut aus.", "Ambushes go well more often.", 8, 30000, 1, BT_FX_DEFENSE, 8, -1, 0),
    L(BT_IC_SPECIAL, "Späh-Drohne mit Wärmebild", "Thermal scout drone", "Zeigt Streifenwagen auf der Karte, auch ohne Polizeifunk.", "Shows patrol cars on the map, even without the police radio.", 9, 75000, 1, BT_FX_SCOUT, 1, BT_FX_STEALTH, 1),
    L(BT_IC_SPECIAL, "Geldzählmaschine", "Money counter", "+8 % Dealer-Umsatz.", "+8 % dealer sales.", 10, 22000, 0, BT_FX_DEALER, 8, -1, 0),
    L(BT_IC_SPECIAL, "Störsender-Koffer", "Jammer case", "+2 Tarnung.", "+2 stealth.", 12, 120000, 1, BT_FX_STEALTH, 2, -1, 0),
    L(BT_IC_SPECIAL, "Gefälschte Polizeimarke", "Fake police badge", "+2 Glück, kürzer untertauchen.", "+2 luck, shorter lying low.", 14, 160000, 0, BT_FX_LUCK, 2, BT_FX_LIELOW, 10),
    L(BT_IC_SPECIAL, "Satellitentelefon", "Satellite phone", "+2 Charisma, +3 % Bezahlung.", "+2 charisma, +3 % pay.", 16, 240000, 1, BT_FX_CHARISMA, 2, BT_FX_PAY, 3),
    L(BT_IC_SPECIAL, "Waschsalon (Geldwäsche)", "Laundromat (money laundering)", "+6 % Bezahlung: sauberes Geld redet lauter.", "+6 % pay: clean money talks louder.", 19, 650000, 2, BT_FX_PAY, 6, -1, 0),
    L(BT_IC_SPECIAL, "Leibwächter", "Bodyguard", "Überfälle gehen viel öfter gut aus, +1 Respekt.", "Ambushes go well far more often, +1 respect.", 21, 900000, 2, BT_FX_DEFENSE, 15, BT_FX_RESPECT, 1),
    L(BT_IC_SPECIAL, "Anwaltskanzlei auf Abruf", "Law firm on call", "Viel kürzer untertauchen nach dem Erwischtwerden.", "Lie low far shorter after being caught.", 24, 1500000, 3, BT_FX_LIELOW, 25, -1, 0),
    L(BT_IC_SPECIAL, "Hubschrauber-Späher", "Helicopter spotter", "Sieht jede Streife, +2 Glück.", "Sees every patrol, +2 luck.", 30, 4500000, 3, BT_FX_SCOUT, 1, BT_FX_LUCK, 2),
    L(BT_IC_SPECIAL, "Eigene Bank auf den Caymans", "Own bank on the Caymans", "+10 % Bezahlung, -10 % Razzien.", "+10 % pay, -10 % raids.", 41, 16000000, 4, BT_FX_PAY, 10, BT_FX_RAID, 10),
    /* 3.1: homes at real places (on the map), each built up to level 5 */
    HOME("Einzimmerwohnung Vieux Nice", "Studio flat Vieux Nice", "Klein, laut, deins. +1 Kondition, kürzer untertauchen.", "Small, loud, yours. +1 stamina, shorter lying low.", 2, 25000, 0,
         BT_FX_STAMINA, 1, BT_FX_LIELOW, 4, "Nizza \xC2\xB7 Vieux Nice"),
    HOME("Studio am Hafen", "Harbour studio", "Blick auf die Boote. +1 Respekt, +1 Kondition.", "A view of the boats. +1 respect, +1 stamina.", 4, 45000, 0, BT_FX_RESPECT, 1,
         BT_FX_STAMINA, 1, "Nizza \xC2\xB7 Port Lympia"),
    HOME("Dachwohnung am Uhrturm", "Attic flat by the clock tower", "Ruhe in den Bergen. +1 Glück, kürzer untertauchen.", "Quiet in the mountains. +1 luck, shorter lying low.", 6, 60000, 0,
         BT_FX_LUCK, 1, BT_FX_LIELOW, 5, "Sisteron \xC2\xB7 Tour de l'Horloge"),
    HOME("Altbauwohnung Garibaldi", "Period flat Garibaldi", "Stuck an der Decke. +1 Charisma, +1 Respekt.", "Stucco on the ceiling. +1 charisma, +1 respect.", 9, 140000, 1, BT_FX_CHARISMA, 1,
         BT_FX_RESPECT, 1, "Nizza \xC2\xB7 Place Garibaldi"),
    HOME("Bauernhaus mit Olivenhain", "Farmhouse with olive grove", "+1 Kondition, +4 % Ernte.", "+1 stamina, +4 % harvest.", 11, 220000, 1, BT_FX_STAMINA, 1, BT_FX_GROW_YIELD, 4,
         "Saint Martin \xC2\xB7 Ferme des Oliviers"),
    HOME("Strandhaus", "Beach house", "Füße im Sand. +2 Kondition.", "Feet in the sand. +2 stamina.", 12, 280000, 1, BT_FX_STAMINA, 2, -1, 0, "Castelletto \xC2\xB7 Spiaggia"),
    HOME("Casa Colonica", "Casa colonica", "Toskana-Feeling. +1 Charisma, +3 % Bezahlung.", "Tuscan feeling. +1 charisma, +3 % pay.", 14, 350000, 2, BT_FX_CHARISMA, 1, BT_FX_PAY, 3,
         "Bei Horizon Festival \xC2\xB7 Casa Colonica"),
    HOME("Loft am Fischerstrand", "Loft at the fishermen's beach", "Industrie-Chic. +2 Respekt.", "Industrial chic. +2 respect.", 16, 500000, 2, BT_FX_RESPECT, 2, -1, 0,
         "Bei Nizza \xC2\xB7 Plage des P\xC3\xAA""cheurs"),
    HOME("Penthouse Promenade", "Promenade penthouse", "Dachterrasse mit Pool. +2 Charisma, +2 Respekt.", "Roof terrace with pool. +2 charisma, +2 respect.", 20, 1200000, 3, BT_FX_CHARISMA, 2,
         BT_FX_RESPECT, 2, "Nizza \xC2\xB7 Promenade des Anglais"),
    HOME("Bergchalet am Lac Bleu", "Mountain chalet at Lac Bleu", "Kamin, Stille, Versteck. +2 Kondition, kürzer untertauchen.", "Fireplace, silence, hideout. +2 stamina, shorter lying low.", 22,
         1500000, 3, BT_FX_STAMINA, 2, BT_FX_LIELOW, 8, "Alpes de Haute \xC2\xB7 Lac Bleu"),
    HOME("Villa dei Cipressi", "Villa dei Cipressi", "Zypressenallee, Weinkeller. +3 Respekt.", "Cypress avenue, wine cellar. +3 respect.", 26, 3000000, 4, BT_FX_RESPECT, 3, -1, 0,
         "San Giovanni \xC2\xB7 Villa dei Cipressi"),
    HOME("Villa Serena", "Villa Serena", "Neben dem Festival. +2 Charisma, +2 Glück.", "Next to the festival. +2 charisma, +2 luck.", 30, 5000000, 4, BT_FX_CHARISMA, 2, BT_FX_LUCK, 2,
         "Horizon Festival \xC2\xB7 Villa Serena"),
    HOME("Villa Rufolo", "Villa Rufolo", "Gärten über dem Meer. +3 Respekt, +3 % Bezahlung.", "Gardens above the sea. +3 respect, +3 % pay.", 34, 8000000, 4, BT_FX_RESPECT, 3, BT_FX_PAY, 3,
         "Castelletto \xC2\xB7 Villa Rufolo"),
    HOME("Castello di Valle", "Castello di Valle", "Eine echte Burg. +4 Respekt, -10 % Razzien.", "A real castle. +4 respect, -10 % raids.", 40, 15000000, 4, BT_FX_RESPECT, 4, BT_FX_RAID, 10,
         "Montellino \xC2\xB7 Castello di Valle"),
    HOME("Leuchtturm-Residenz", "Lighthouse residence", "Du siehst alles kommen. +3 Glück, Streifen auf der Karte.", "You see everything coming. +3 luck, patrols on the map.", 45, 20000000, 4,
         BT_FX_LUCK, 3, BT_FX_SCOUT, 1, "Nizza \xC2\xB7 Phare du Port"),
    /* 3.1: more luxury furniture */
    L(BT_IC_FURN, "Designer-Stehlampe", "Designer floor lamp", "+1 Charisma. Licht ist alles.", "+1 charisma. Light is everything.", 3, 6000, 0, BT_FX_CHARISMA, 1, -1, 0),
    L(BT_IC_FURN, "Perserteppich", "Persian rug", "+1 Respekt. Handgeknüpft, angeblich.", "+1 respect. Hand-knotted, allegedly.", 5, 15000, 0, BT_FX_RESPECT, 1, -1, 0),
    L(BT_IC_FURN, "Massagesessel", "Massage chair", "+1 Nerven, +1 Kondition.", "+1 nerves, +1 stamina.", 6, 20000, 0, BT_FX_NERVES, 1, BT_FX_STAMINA, 1),
    L(BT_IC_FURN, "Jukebox mit Italo-Disco", "Jukebox with Italo disco", "+1 Charisma, +3 % Dealer.", "+1 charisma, +3 % dealers.", 7, 28000, 0, BT_FX_CHARISMA, 1, BT_FX_DEALER, 3),
    L(BT_IC_FURN, "Flipperautomat", "Pinball machine", "+1 Nerven. Wer flippert, denkt nicht an Blaulicht.", "+1 nerves. Pinball beats thinking about blue lights.", 8, 35000, 0, BT_FX_NERVES, 1, -1, 0),
    L(BT_IC_FURN, "Bar mit Neonschild", "Bar with neon sign", "+2 Charisma.", "+2 charisma.", 11, 90000, 1, BT_FX_CHARISMA, 2, -1, 0),
    L(BT_IC_FURN, "Kristall-Kronleuchter", "Crystal chandelier", "+2 Respekt.", "+2 respect.", 13, 140000, 1, BT_FX_RESPECT, 2, -1, 0),
    L(BT_IC_FURN, "Sauna", "Sauna", "+2 Nerven, +1 Kondition.", "+2 nerves, +1 stamina.", 15, 180000, 2, BT_FX_NERVES, 2, BT_FX_STAMINA, 1),
    L(BT_IC_FURN, "Weinwand mit 600 Flaschen", "Wine wall with 600 bottles", "+2 Charisma, +2 % Bezahlung.", "+2 charisma, +2 % pay.", 17, 320000, 2, BT_FX_CHARISMA, 2, BT_FX_PAY, 2),
    L(BT_IC_FURN, "Marmorbad mit goldenen Hähnen", "Marble bath with golden taps", "+2 Respekt, +1 Nerven.", "+2 respect, +1 nerves.", 19, 450000, 2, BT_FX_RESPECT, 2, BT_FX_NERVES, 1),
    L(BT_IC_FURN, "Dachgarten mit Palmen", "Roof garden with palms", "+2 Nerven, +3 % Ernte.", "+2 nerves, +3 % harvest.", 21, 600000, 3, BT_FX_NERVES, 2, BT_FX_GROW_YIELD, 3),
    L(BT_IC_FURN, "Indoor-Pool mit Unterwasserlicht", "Indoor pool with underwater lights", "+3 Respekt, +1 Kondition.", "+3 respect, +1 stamina.", 24, 1100000, 3, BT_FX_RESPECT, 3, BT_FX_STAMINA, 1),
    L(BT_IC_FURN, "Ledersofa-Landschaft aus Mailand", "Milanese leather sofa landscape", "+3 Charisma.", "+3 charisma.", 27, 1600000, 3, BT_FX_CHARISMA, 3, -1, 0),
    L(BT_IC_FURN, "Privatkino mit Kinosesseln", "Private cinema with real seats", "+2 Nerven, +2 Charisma.", "+2 nerves, +2 charisma.", 31, 2800000, 4, BT_FX_NERVES, 2, BT_FX_CHARISMA, 2),
    L(BT_IC_FURN, "Aquarium-Wand mit Rochen", "Aquarium wall with rays", "+3 Respekt, +2 Nerven.", "+3 respect, +2 nerves.", 36, 6000000, 4, BT_FX_RESPECT, 3, BT_FX_NERVES, 2),
    /* 3.1: reading: bought once, read in the shop; the knowledge stays */
    BOOK("Hanf-Journal, Ausgabe 42", "Hemp Journal, issue 42", "Fachzeitschrift: Geschichte, Sorten, Märkte. +4 % Ernte.", "Trade magazine: history, strains, markets. +4 % harvest.", 3, 900, BT_FX_GROW_YIELD, 4, -1, 0),
    BOOK("Sortenkunde Spezial", "Strain guide special", "Genetik der Klassiker. +3 % Ernte, -3 % Wachstumszeit.", "The classics' genetics. +3 % harvest, -3 % grow time.", 6, 1800, BT_FX_GROW_YIELD, 3, BT_FX_GROW_SPEED, 3),
    BOOK("Chemie für Einsteiger", "Chemistry for beginners", "Atome, Formeln, Bindungen. +4 % Ausbeute.", "Atoms, formulas, bonds. +4 % yield.", 7, 2500, BT_FX_LAB_YIELD, 4, -1, 0),
    BOOK("Das Periodensystem: eine Biografie", "The periodic table: a biography", "Mendelejews Geniestreich. +3 % Ausbeute, -3 % Laborzeit.", "Mendeleev's stroke of genius. +3 % yield, -3 % lab time.", 9, 3500, BT_FX_LAB_YIELD, 3, BT_FX_LAB_SPEED, 3),
    BOOK("Laborsicherheit im Alltag", "Everyday lab safety", "Brille auf, Abzug an. -5 % Razzien (kein Knall, keine Nachbarn).", "Goggles on, hood on. -5 % raids (no bang, no neighbours).", 10, 3000, BT_FX_RAID, 5, -1, 0),
    BOOK("Marketing für Untergrund-Unternehmer", "Marketing for underground entrepreneurs", "Marke, Mundpropaganda, Stammkunden. +4 % Bezahlung.", "Brand, word of mouth, regulars. +4 % pay.", 5, 4000, BT_FX_PAY, 4, -1, 0),
    BOOK("Die Kunst des Verhandelns", "The art of negotiation", "Schweigen ist das stärkste Angebot. +1 Handel, +1 Charisma.", "Silence is the strongest offer. +1 trade, +1 charisma.", 8, 5000, BT_FX_TRADE, 1, BT_FX_CHARISMA, 1),
    BOOK("Fluchtfahren für Anfänger", "Getaway driving for beginners", "Weit vorausschauen, sauber bremsen. +1 Fahren.", "Look far ahead, brake clean. +1 driving.", 4, 3500, BT_FX_DRIVE, 1, -1, 0),
    BOOK("Meditation für Gestresste", "Meditation for the stressed", "Einatmen. Blaulicht. Ausatmen. +2 Nerven.", "Breathe in. Blue lights. Breathe out. +2 nerves.", 6, 2000, BT_FX_NERVES, 2, -1, 0),
    BOOK("Aufstieg und Fall der Riviera-Clans", "Rise and fall of the Riviera clans", "Eine (erfundene) Chronik der Gangs. +1 Respekt, +1 Glück.", "An (invented) chronicle of the gangs. +1 respect, +1 luck.", 12, 8000, BT_FX_RESPECT, 1, BT_FX_LUCK, 1),
    /* 3.1: security for the car and the properties */
    L(BT_IC_SECURITY, "Panzerglas-Scheiben", "Armoured glass", "Überfälle gehen öfter gut aus.", "Ambushes go well more often.", 6, 45000, 1, BT_FX_DEFENSE, 6, -1, 0),
    L(BT_IC_SECURITY, "GPS-Tracker-Blocker", "GPS tracker blocker", "+1 Tarnung: niemand verfolgt dein Auto digital.", "+1 stealth: nobody follows your car digitally.", 5, 15000, 0, BT_FX_STEALTH, 1, -1, 0),
    L(BT_IC_SECURITY, "Kennzeichen-Wechsler", "Plate flipper", "+1 Tarnung, kürzer untertauchen.", "+1 stealth, shorter lying low.", 11, 80000, 1, BT_FX_STEALTH, 1, BT_FX_LIELOW, 5),
    L(BT_IC_SECURITY, "Rammschutz und verstärkte Türen", "Ram guard and reinforced doors", "Überfälle gehen öfter gut aus, +1 Nerven.", "Ambushes go well more often, +1 nerves.", 14, 160000, 2, BT_FX_DEFENSE, 8, BT_FX_NERVES, 1),
    L(BT_IC_SECURITY, "Alarmanlage", "Alarm system", "-6 % Razzien: du bist schneller weg als sie drin.", "-6 % raids: you're gone before they're in.", 3, 8000, 0, BT_FX_RAID, 6, -1, 0),
    L(BT_IC_SECURITY, "Wachhund Bruno", "Guard dog Bruno", "-5 % Razzien, Überfälle gehen öfter gut aus.", "-5 % raids, ambushes go well more often.", 5, 12000, 0, BT_FX_RAID, 5, BT_FX_DEFENSE, 3),
    L(BT_IC_SECURITY, "Bewegungsmelder rundum", "Motion sensors all round", "-5 % Razzien.", "-5 % raids.", 7, 20000, 0, BT_FX_RAID, 5, -1, 0),
    L(BT_IC_SECURITY, "Stahltüren mit Mehrfachriegel", "Steel doors with multi-locks", "-8 % Razzien.", "-8 % raids.", 10, 60000, 1, BT_FX_RAID, 8, -1, 0),
    L(BT_IC_SECURITY, "Sicherheitsdienst rund um die Uhr", "Security service round the clock", "-12 % Razzien, Überfälle gehen öfter gut aus.", "-12 % raids, ambushes go well more often.", 18, 500000, 2, BT_FX_RAID, 12, BT_FX_DEFENSE, 5),
    L(BT_IC_SECURITY, "Fluchttunnel", "Escape tunnel", "Viel kürzer untertauchen, +1 Nerven.", "Lie low far shorter, +1 nerves.", 23, 1300000, 3, BT_FX_LIELOW, 15, BT_FX_NERVES, 1),
    L(BT_IC_SECURITY, "Bunker-Tresorraum", "Bunker vault", "-15 % Razzien.", "-15 % raids.", 29, 3500000, 4, BT_FX_RAID, 15, -1, 0),
};
#undef L
#undef HOME
#undef BOOK

int bt_item_owned(const BtCore *c, int item) { return item >= 0 && item < BT_ITEMS && c->items[item]; }

long long bt_item_cost(const BtCore *c, int item) {
    if (item < 0 || item >= BT_ITEMS) return 0;
    return (long long)((double)bt_items[item].cost * (1.0 + 0.75 * c->items[item]) / 100.0 + 0.5) * 100;
}

void bt_item_done(BtCore *c, int item) {
    if (item < 0 || item >= BT_ITEMS) return;
    c->st[BT_ST_SPENT_ITEMS] += bt_item_cost(c, item);
    c->items[item]++;
    char text[TS_TEXT];
    if (c->items[item] == 1) snprintf(text, sizeof(text), "%s", c->german ? bt_items[item].de : bt_items[item].en);
    else snprintf(text, sizeof(text), "%s \xC2\xB7 %s %d/%d", c->german ? bt_items[item].de : bt_items[item].en, T(c, "Stufe", "level"), c->items[item], bt_items[item].maxlvl);
    ltoast(c, TS_ICON_TROPHY, TS_SOUND_PAYOUT, c->items[item] == 1 ? T(c, "Gekauft", "Bought") : T(c, "Ausgebaut", "Upgraded"), text);
    if (bt_items[item].cat == BT_IC_HOME && c->items[item] == 1) bt_story_banter(c, -1 - item);
    lsave(c);
}

/* 3.1: the difficulty */
float bt_diff(const BtCore *c, int what) {
    static const float t[5][4] = {{0.6f, 1.0f, 1.35f, 1.8f}, {0.85f, 1.0f, 1.2f, 1.5f}, {0.9f, 1.0f, 1.15f, 1.35f}, {0.8f, 1.0f, 1.15f, 1.3f}, {0.5f, 1.0f, 1.4f, 2.0f}};
    int d = c->difficulty >= 0 && c->difficulty <= 3 ? c->difficulty : 1;
    return what >= 0 && what < 5 ? t[what][d] : 1.0f;
}

float bt_heat_rise(const BtCore *c) { return bt_car_stealth(c) * bt_v3_heat_mult(c); }
float bt_heat_fall(const BtCore *c) { return bt_sf(c, BT_S_NERVES, 0.06f) * (bt_has(c, BT_UP_PLATES) ? 1.5f : 1.0f); }

/* 3.1: seeds and chemicals are legal goods with a delivery note: no limits, no police */
int bt_job_legal(const BtCore *c) { return c->active && ((c->job.mode == BT_MODE_TRANSFER && c->job.cargo != BT_CARGO_PRODUCT) || c->job.mode == BT_MODE_LEGAL); }

/* ------------------------------------------------------------------ level-up money */

long long bt_level_bonus(int level) { return bt_v4_level_bonus(level); } /* 4.0: levels up to 1000 */

/* ------------------------------------------------------------------ achievements */

#define A(de, en, wde, wen, xp, pts) {de, en, wde, wen, xp, pts}
const BtAch bt_achs[BT_ACHS] = {
    A("Erste Lieferung", "First delivery", "Liefere zum ersten Mal.", "Deliver for the first time.", 50, 0),
    A("Stammfahrer", "Regular", "10 Lieferungen.", "10 deliveries.", 150, 1),
    A("Profi", "Pro", "100 Lieferungen.", "100 deliveries.", 800, 2),
    A("Legende der Straße", "Street legend", "500 Lieferungen.", "500 deliveries.", 3000, 3),
    A("Unsichtbar", "Ghost", "Ein Auftrag ohne nennenswerte Heat.", "A job with hardly any heat.", 100, 0),
    A("Geist", "Phantom", "25 unsichtbare Fahrten.", "25 ghost runs.", 900, 2),
    A("Entkommen", "Got away", "Häng die Polizei ab.", "Shake off the police.", 120, 0),
    A("Fluchtkünstler", "Escape artist", "25 Mal entkommen.", "Escape 25 times.", 1500, 2),
    A("Hausbesitzer", "Home owner", "Kauf deine erste Immobilie.", "Buy your first property.", 200, 1),
    A("Immobilienhai", "Property shark", "Besitze 8 Immobilien.", "Own 8 properties.", 2000, 2),
    A("Grüner Daumen", "Green thumb", "Die erste Ernte.", "The first harvest.", 150, 0),
    A("Plantagenkönig", "Plantation king", "1.000 Pflanzen geerntet.", "1,000 plants harvested.", 2500, 2),
    A("Heisenberg", "Heisenberg", "Die erste Laborcharge.", "The first lab batch.", 200, 1),
    A("Großindustrie", "Big industry", "100 Laborchargen.", "100 lab batches.", 3000, 2),
    A("Periodensystem", "Periodic table", "Kauf alle 10 Elemente mindestens einmal.", "Buy all 10 elements at least once.", 800, 1),
    A("Erste Million", "First million", "1 Mio. CR verdient.", "Earned 1 million CR.", 500, 1),
    A("Zehn Millionen", "Ten million", "10 Mio. CR verdient.", "Earned 10 million CR.", 2000, 2),
    A("Hundert Millionen", "Hundred million", "100 Mio. CR verdient.", "Earned 100 million CR.", 8000, 3),
    A("Aufsteiger", "Climber", "Level 10.", "Level 10.", 0, 1),
    A("Boss", "Boss", "Level 25.", "Level 25.", 0, 2),
    A("Kingpin", "Kingpin", "Level 50.", "Level 50.", 0, 5),
    A("Revier", "Turf", "Erobere ein Revier.", "Take a territory.", 600, 1),
    A("Warlord", "Warlord", "Halte 4 Reviere gleichzeitig.", "Hold 4 territories at once.", 3000, 2),
    A("Herrscher der Riviera", "Ruler of the Riviera", "Halte alle 9 Reviere.", "Hold all 9 territories.", 15000, 5),
    A("Krieger", "Warrior", "Gewinne 5 Revierkämpfe.", "Win 5 turf wars.", 1500, 1),
    A("Kilometerfresser", "Mile muncher", "1.000 km gefahren.", "1,000 km driven.", 1000, 1),
    A("Weltumrundung", "Round the world", "40.000 km gefahren.", "40,000 km driven.", 10000, 3),
    A("Fuhrpark", "Fleet", "20 verschiedene Autos gefahren.", "20 different cars driven.", 800, 1),
    A("Sammler", "Collector", "60 verschiedene Autos gefahren.", "60 different cars driven.", 3000, 2),
    A("300 Sachen", "300 club", "Erreiche 300 km/h.", "Reach 300 km/h.", 500, 1),
    A("Drift-König", "Drift king", "Halte einen 45-Grad-Drift.", "Hold a 45 degree drift.", 400, 1),
    A("Uhrwerk", "Clockwork", "10 Eilaufträge gegen die Uhr.", "10 rush jobs.", 900, 1),
    A("Heiße Ware", "Hot goods", "10 heiße Lieferungen (Mindesttempo).", "10 hot deliveries (minimum speed).", 900, 1),
    A("Gejagt", "Hunted", "10 gejagte Lieferungen geschafft.", "10 hunted deliveries done.", 1500, 2),
    A("Kartell", "Cartel", "Ein Kartell-Deal.", "A cartel deal.", 700, 1),
    A("Serientäter", "Serial", "Eine Serie von 10.", "A streak of 10.", 1000, 1),
    A("Unbestechlich?", "Incorruptible?", "50.000 CR Bestechung gezahlt.", "Paid 50,000 CR in bribes.", 400, 0),
    A("Lebemann", "Bon vivant", "Kauf 10 Dinge im Shop.", "Buy 10 things in the shop.", 1000, 1),
    A("Luxus pur", "Pure luxury", "Kauf alle Luxuswaren.", "Buy all luxury goods.", 10000, 3),
    A("Vollausstattung", "Fully kitted", "Kauf alle Grow- und Laborgeräte.", "Buy all grow and lab equipment.", 8000, 3),
    A("Nachtschicht", "Night shift", "25 Lieferungen zwischen 22 und 5 Uhr.", "25 deliveries between 10 pm and 5 am.", 800, 1),
    A("Polizeifrei", "Police-free", "10 Lieferungen in einer polizeifreien Zone.", "10 deliveries in a police-free zone.", 900, 1),
    A("Ausweichmanöver", "Dodger", "50 Streifenwagen ausgewichen.", "Dodged 50 patrol cars.", 1200, 1),
    A("Pflichtbewusst", "Dutiful", "10 Tagesziele erfüllt.", "10 daily goals done.", 1000, 1),
    A("Woche durch", "Week straight", "7 Tage in Folge alle Tagesziele.", "All daily goals 7 days in a row.", 3000, 2),
    A("Sortiment", "Assortment", "Liefere 25 verschiedene Drogen aus.", "Deliver 25 different drugs.", 2000, 2),
    A("Komplettes Lexikon", "Full lexicon", "Liefere alle Drogen mindestens einmal.", "Deliver every drug at least once.", 12000, 4),
    A("Netzwerker", "Networker", "Alle Connections.", "Every connection.", 5000, 2),
};
#undef A

int bt_ach_have(const BtCore *c, int a) { return a >= 0 && a < BT_ACHS && (c->achs >> a & 1u); }

/* progress: have and need, for the list */
static void ach_need(const BtCore *c, int a, long long *have, long long *need) {
    int props = 0, cars = 0, drugs = 0, conns = 0, items = 0, lux = 0, luxn = 0, gear = 0, gearn = 0, els = 0;
    for (int i = 0; i < BT_PROPS; ++i) props += c->props[i].owned && bt_prop_defs[i].cost > 0;
    for (int i = 0; i < c->odo_n; ++i) cars += c->odo[i].metres > 100.0;
    for (int d = 0; d < BT_DRUGS; ++d) drugs += c->grams[d] > 0;
    for (int i = 0; i < BT_CONNECTIONS; ++i) conns += bt_has_conn(c, i);
    for (int i = 0; i < BT_ITEMS; ++i) {
        items += c->items[i] != 0;
        if (bt_items[i].cat == BT_IC_LUX) lux += c->items[i] != 0, luxn++;
        if (bt_items[i].cat == BT_IC_GROW || bt_items[i].cat == BT_IC_LAB) gear += c->items[i] != 0, gearn++;
    }
    for (int k = 0; k < BT_CHEMS; ++k) els += (int)(c->el_bought >> k & 1u);
    long long h = 0, n = 1;
    switch (a) {
    case 0: h = c->deliveries, n = 1; break;
    case 1: h = c->deliveries, n = 10; break;
    case 2: h = c->deliveries, n = 100; break;
    case 3: h = c->deliveries, n = 500; break;
    case 4: h = c->clean_runs, n = 1; break;
    case 5: h = c->clean_runs, n = 25; break;
    case 6: h = c->escapes, n = 1; break;
    case 7: h = c->escapes, n = 25; break;
    case 8: h = props, n = 1; break;
    case 9: h = props, n = 8; break;
    case 10: h = c->st[BT_ST_HARVESTS], n = 1; break;
    case 11: h = c->st[BT_ST_PLANTS], n = 1000; break;
    case 12: h = c->st[BT_ST_BATCHES], n = 1; break;
    case 13: h = c->st[BT_ST_BATCHES], n = 100; break;
    case 14: h = els, n = BT_CHEMS; break;
    case 15: h = c->earned, n = 1000000; break;
    case 16: h = c->earned, n = 10000000; break;
    case 17: h = c->earned, n = 100000000; break;
    case 18: h = c->level, n = 10; break;
    case 19: h = c->level, n = 25; break;
    case 20: h = c->level, n = 50; break;
    case 21: h = c->st[BT_ST_TERR_WON], n = 1; break;
    case 22: h = bt_terrs_owned(c), n = 4; break;
    case 23: h = bt_terrs_owned(c), n = BT_TERRS; break;
    case 24: h = c->st[BT_ST_WARS_WON], n = 5; break;
    case 25: h = (long long)c->km_total, n = 1000; break;
    case 26: h = (long long)c->km_total, n = 40000; break;
    case 27: h = cars, n = 20; break;
    case 28: h = cars, n = 60; break;
    case 29: {
        float top = 0;
        for (int i = 0; i < c->odo_n; ++i) top = c->tele[i].top > top ? c->tele[i].top : top;
        h = (long long)top, n = 300;
        break;
    }
    case 30: {
        float dm = 0;
        for (int i = 0; i < c->odo_n; ++i) dm = c->tele[i].dm > dm ? c->tele[i].dm : dm;
        h = (long long)dm, n = 45;
        break;
    }
    case 31: h = c->st[BT_ST_RUSH], n = 10; break;
    case 32: h = c->st[BT_ST_HOTSHOT], n = 10; break;
    case 33: h = c->st[BT_ST_HUNTED], n = 10; break;
    case 34: h = c->cartel_done, n = 1; break;
    case 35: h = c->best_streak, n = 10; break;
    case 36: h = c->st[BT_ST_BRIBE_CR], n = 50000; break;
    case 37: h = items, n = 10; break;
    case 38: h = lux, n = luxn; break;
    case 39: h = gear, n = gearn; break;
    case 40: h = c->st[BT_ST_NIGHT], n = 25; break;
    case 41: h = c->st[BT_ST_FREEZONE], n = 10; break;
    case 42: h = c->st[BT_ST_COPS_DODGED], n = 50; break;
    case 43: h = c->st[BT_ST_DAILY], n = 10; break;
    case 44: h = c->daily_best, n = 7; break;
    case 45: h = drugs, n = 25; break;
    case 46: h = drugs, n = BT_DRUGS; break;
    case 47: h = conns, n = BT_CONNECTIONS; break;
    default: break;
    }
    *have = h, *need = n;
}

void bt_ach_progress(const BtCore *c, int a, char *out, size_t size) {
    long long h, n;
    ach_need(c, a, &h, &n);
    if (bt_ach_have(c, a)) snprintf(out, size, "\xE2\x9C\x93");
    else snprintf(out, size, "%lld/%lld", h < n ? h : n, n);
}

void bt_ach_check(BtCore *c) {
    char text[TS_TEXT];
    for (int a = 0; a < BT_ACHS; ++a) {
        if (bt_ach_have(c, a)) continue;
        long long h, n;
        ach_need(c, a, &h, &n);
        if (h < n) continue;
        c->achs |= (uint64_t)1 << a;
        c->bonus_points += bt_achs[a].points;
        if (bt_achs[a].xp > 0) c->xp += bt_achs[a].xp; /* the level follows with the next XP (gain_xp) */
        snprintf(text, sizeof(text), "%s · +%d XP%s", c->german ? bt_achs[a].what_de : bt_achs[a].what_en, bt_achs[a].xp,
                 bt_achs[a].points ? (bt_achs[a].points > 1 ? T(c, " · +Stat-Punkte", " · +stat points") : T(c, " · +1 Stat-Punkt", " · +1 stat point")) : "");
        ltoast(c, TS_ICON_TROPHY, BT_SOUND_LEVELUP, c->german ? bt_achs[a].de : bt_achs[a].en, text);
        TsCard k;
        memset(&k, 0, sizeof(k));
        k.kind = TS_CARD_TIER;
        k.secs = 6.0f;
        snprintf(k.title, sizeof(k.title), "%s", T(c, "ERFOLG", "ACHIEVEMENT"));
        snprintf(k.name, sizeof(k.name), "%s", c->german ? bt_achs[a].de : bt_achs[a].en);
        snprintf(k.note, sizeof(k.note), "%.95s", c->german ? bt_achs[a].what_de : bt_achs[a].what_en);
        bt_utf8_trim(k.note);
        k.money = -1, k.stars = -1;
        k.tier = bt_achs[a].points >= 3 ? TS_TIER_PLATINUM : bt_achs[a].points == 2 ? TS_TIER_GOLD : bt_achs[a].points ? TS_TIER_SILVER : TS_TIER_BRONZE;
        bt_card_push(c, &k);
        lsave(c);
    }
}

/* ------------------------------------------------------------------ the local clock */

static void civil(long long secs, int *y, int *mo, int *d, int *h, int *mi, int *wd) {
    long long days = secs >= 0 ? secs / 86400 : (secs - 86399) / 86400;
    long long rem = secs - days * 86400;
    *h = (int)(rem / 3600), *mi = (int)(rem % 3600 / 60);
    *wd = (int)((days + 3) % 7); /* 0 Monday (1970-01-01 was a Thursday) */
    if (*wd < 0) *wd += 7;
    long long z = days + 719468, era = (z >= 0 ? z : z - 146096) / 146097;
    unsigned doe = (unsigned)(z - era * 146097), yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
    *d = (int)(doy - (153 * mp + 2) / 5 + 1);
    *mo = (int)(mp < 10 ? mp + 3 : mp - 9);
    *y = (int)(yoe + era * 400 + (*mo <= 2));
}

/* ------------------------------------------------------------------ daily goals */

static unsigned hash32(unsigned x) {
    x ^= x >> 16, x *= 0x7feb352du, x ^= x >> 15, x *= 0x846ca68bu, x ^= x >> 16;
    return x;
}

void bt_daily_step(BtCore *c) {
    if (c->now <= 0) return;
    int day = (int)(c->now / 86400);
    if (day == c->daily_day) return;
    int all = c->daily_done == (1 << BT_DAILY) - 1;
    if (c->daily_day > 0) {
        if (!(all && day == c->daily_day + 1)) c->daily_streak = all ? c->daily_streak : 0;
        if (day != c->daily_day + 1) c->daily_streak = 0;
    }
    c->daily_day = day;
    c->daily_done = 0;
    unsigned h = hash32((unsigned)day * 2654435761u);
    int used = 0;
    for (int i = 0; i < BT_DAILY; ++i) {
        int k;
        do k = (int)(h % BT_D_KINDS), h = hash32(h + 77u);
        while (used >> k & 1);
        used |= 1 << k;
        c->daily_kind[i] = k;
        c->daily_have[i] = 0;
        c->daily_item[i] = -1;
        int L = c->level;
        switch (k) {
        case BT_D_DELIVER: c->daily_goal[i] = 3 + L / 8; break;
        case BT_D_CARGO_KM: c->daily_goal[i] = 10 + L / 2; break;
        case BT_D_EARN: c->daily_goal[i] = (int)(20000 + 6000 * L); break;
        case BT_D_GHOST: c->daily_goal[i] = 2 + L / 15; break;
        case BT_D_FAST: c->daily_goal[i] = 2 + L / 20; break;
        case BT_D_OWN: c->daily_goal[i] = L >= 4 ? 2 : 1; break;
        case BT_D_HARVEST: c->daily_goal[i] = 1 + L / 20; break;
        default: { /* a drug you have unlocked */
            int n = 0, pick[BT_DRUGS];
            for (int d = 0; d < BT_DRUGS; ++d)
                if (c->level >= bt_drugs[d].level) pick[n++] = d;
            c->daily_item[i] = n ? pick[h % (unsigned)n] : BT_SATIVA;
            c->daily_goal[i] = 2;
            break;
        }
        }
    }
    lsave(c);
}

void bt_daily_add(BtCore *c, int kind, int item, int amount) {
    char text[TS_TEXT];
    for (int i = 0; i < BT_DAILY; ++i) {
        if (c->daily_done >> i & 1 || c->daily_kind[i] != kind) continue;
        if (kind == BT_D_DRUG && item != c->daily_item[i]) continue;
        c->daily_have[i] += amount;
        if (c->daily_have[i] < c->daily_goal[i]) continue;
        c->daily_done |= 1 << i;
        c->st[BT_ST_DAILY]++;
        int xp = 150 + 20 * c->level;
        c->xp += xp;
        long long cr = 5000 + 2500LL * c->level;
        c->wallet += cr;
        c->earned += cr;
        snprintf(text, sizeof(text), "%s · +%d XP · +%s", bt_daily_text(c, i, (char[96]){0}, 96), xp, bt_cr(c, cr));
        ltoast(c, TS_ICON_TROPHY, BT_SOUND_LEVELUP, T(c, "Tagesziel erfüllt", "Daily goal done"), text);
        if (c->daily_done == (1 << BT_DAILY) - 1) {
            c->daily_streak++;
            if (c->daily_streak > c->daily_best) c->daily_best = c->daily_streak;
            if (c->daily_best > c->st[BT_ST_MAX_STREAK_DAYS]) c->st[BT_ST_MAX_STREAK_DAYS] = c->daily_best;
            c->bonus_points++;
            snprintf(text, sizeof(text), T(c, "Alle drei geschafft! +1 Stat-Punkt · Serie %d Tage", "All three done! +1 stat point · streak %d days"),
                     c->daily_streak);
            ltoast(c, TS_ICON_TROPHY, TS_SOUND_PAYOUT, T(c, "Tagesbonus", "Daily bonus"), text);
        }
        lsave(c);
    }
}

const char *bt_daily_text(const BtCore *c, int i, char *out, size_t size) {
    int g = c->daily_goal[i];
    switch (c->daily_kind[i]) {
    case BT_D_DELIVER: snprintf(out, size, T(c, "%d Lieferungen", "%d deliveries"), g); break;
    case BT_D_CARGO_KM: snprintf(out, size, T(c, "%d km mit Ware an Bord", "%d km with goods on board"), g); break;
    case BT_D_EARN: snprintf(out, size, T(c, "%s verdienen", "Earn %s"), bt_cr(c, g)); break;
    case BT_D_GHOST: snprintf(out, size, T(c, "%d unsichtbare Fahrten", "%d ghost runs"), g); break;
    case BT_D_FAST: snprintf(out, size, T(c, "%d Vollgas-Aufträge (Eil, Heiß, Gejagt)", "%d full-throttle jobs (rush, hot, hunted)"), g); break;
    case BT_D_OWN: snprintf(out, size, T(c, "%d Mal eigene Ware verkaufen", "Sell your own goods %d times"), g); break;
    case BT_D_HARVEST: snprintf(out, size, T(c, "%d Ernten oder Chargen", "%d harvests or batches"), g); break;
    default: snprintf(out, size, T(c, "%d Lieferungen %s", "%d deliveries of %s"), g, bt_drug_name(c, c->daily_item[i])); break;
    }
    return out;
}

/* ------------------------------------------------------------------ the logbook */

void bt_log_job(BtCore *c, int result) {
    bt_v4_job_end(c, result); /* 4.0: the car's career */
    BtLog *l = &c->log[c->log_head];
    memset(l, 0, sizeof(*l));
    l->when = c->now;
    l->picked = c->job.mode >= 0 && c->picked_at > 0 ? (long long)c->picked_at : 0;
    l->kind = c->job.kind, l->mode = c->job.mode;
    l->product = c->job.mode == BT_MODE_CONTRACT ? c->job.drug : c->job.item;
    l->amount = c->job.mode == BT_MODE_CONTRACT ? c->job.grams : c->job.amount;
    if (c->job.mode == BT_MODE_TRANSFER && c->job.cargo != BT_CARGO_PRODUCT) l->product = -1 - c->job.cargo; /* seeds -2, chemicals -3 */
    if (c->job.mode == BT_MODE_LEGAL) l->product = -10 - c->job.item; /* 4.0: legal goods */
    l->pickup = (short)c->job.pickup;
    l->dest = (short)c->job.dest[c->job.drops > 0 ? (c->drop_i < c->job.drops ? c->drop_i : c->job.drops - 1) : 0];
    l->metres = c->driven_m;
    l->secs = (float)(c->t - c->job_t0);
    l->top_kmh = c->job_top;
    l->heat_max = c->heat_max;
    l->pay = (int)c->job_pay;
    l->xp = c->job_xp;
    l->result = (unsigned char)result;
    l->drops = (unsigned char)c->paid_drops;
    l->quality = (unsigned char)(c->quality + 0.5f);
    l->escapes = 0;
    snprintf(l->car, sizeof(l->car), "%.39s", c->car_name[0] ? c->car_name : c->car_media);
    for (int i = 0; i < 40 && c->route_n > 0; ++i) { /* the route, at most 40 points */
        int k = c->route_n <= 40 ? i : i * (c->route_n - 1) / 39;
        if (k >= c->route_n) break;
        l->rx[i] = (short)c->route[k][0], l->rz[i] = (short)c->route[k][1];
        l->rn = (unsigned char)(i + 1);
    }
    bt_utf8_trim(l->car);
    c->log_head = (c->log_head + 1) % BT_LOG;
    if (c->log_n < BT_LOG) c->log_n++;
    /* the line for the logbook file (Excel opens it: semicolons, the local date) */
    int y = 0, mo = 0, d = 0, h = 0, mi = 0, wd = 0, py = 0, pmo = 0, pd = 0, ph = 0, pmi = 0, pwd = 0;
    if (l->when > 0) civil(l->when, &y, &mo, &d, &h, &mi, &wd);
    if (l->picked > 0) civil(l->picked, &py, &pmo, &pd, &ph, &pmi, &pwd);
    char what[96], from[64], to[64];
    bt_cargo_text(c, &c->job, what, sizeof(what));
    snprintf(from, sizeof(from), "%s", bt_place(c, l->pickup));
    snprintf(to, sizeof(to), "%s", bt_place(c, l->dest));
    static const char *const res_de[] = {"geliefert", "teilweise", "erwischt", "abgebrochen", "zu spät"};
    static const char *const res_en[] = {"delivered", "partly", "busted", "cancelled", "too late"};
    for (char *p = what; *p; ++p) if (*p == ';') *p = ',';
    snprintf(c->log_csv, sizeof(c->log_csv), "%04d-%02d-%02d;%02d:%02d;%02d:%02d;%.0f;%s;%s;%s;%s;%.1f;%.0f;%.0f;%d;%d;%s;%d;%s\n", y, mo, d, ph, pmi,
             h, mi, l->secs, bt_kind_name(c, l->kind), what, from, to, l->metres / 1000.0f, l->top_kmh, l->heat_max, l->pay, l->xp,
             c->german ? res_de[result % 5] : res_en[result % 5], l->quality, l->car);
    if (result == BT_LOG_DONE || result == BT_LOG_PART) {
        if (l->when > 0) {
            c->hours[h]++;
            c->days[wd]++;
            if (h >= 22 || h < 5) c->st[BT_ST_NIGHT]++;
        }
        float avg = l->secs > 1.0f ? l->metres / l->secs * 3.6f : 0.0f;
        if (l->metres > 1500.0f && avg * 10.0f > (float)c->st[BT_ST_BEST_AVG]) c->st[BT_ST_BEST_AVG] = (long long)(avg * 10.0f);
    }
}

const char bt_log_csv_head_de[] = "Datum;Abgeholt;Geliefert;Dauer s;Art;Ware;Von;Nach;km;Top km/h;Heat max %;CR;XP;Ergebnis;Qualität %;Auto\n";
const char bt_log_csv_head_en[] = "Date;Picked up;Delivered;Duration s;Kind;Goods;From;To;km;Top km/h;Max heat %;CR;XP;Result;Quality %;Car\n";

/* ------------------------------------------------------------------ statistics */

static const char *const st_de[BT_ST_N] = {
    "Strecke mit Ware", "Zeit mit Ware", "Top-Speed mit Ware", "Bester Schnitt (Lieferung)", "Bestechung gezahlt", "Bestechungen",
    "Für Immobilien ausgegeben", "Für Dinge ausgegeben", "Ernten", "Pflanzen geerntet", "Laborchargen", "Atome gekauft", "Konsumiert",
    "Zusammenbrüche", "Reviere erobert", "Reviere verloren", "Revierkämpfe gewonnen", "Revierkämpfe verloren", "Überfälle",
    "Streifen ausgewichen", "Lieferungen polizeifrei", "Eilaufträge", "Heiße Lieferungen", "Gejagte Lieferungen", "Nachtlieferungen",
    "Unfälle mit Ware", "Kontrollen passiert", "Dealer-Einnahmen", "Schutzgeld kassiert", "Tagesziele", "Level-Boni", "Eigene Ware verkauft",
    "Transporte", "Sekunden zu früh (Eil)", "Verfolgungen", "Streifen hinter dir", "Fallen", "Fahrten im Rausch", "Beste Tagesserie",
};
static const char *const st_en[BT_ST_N] = {
    "Distance with goods", "Time with goods", "Top speed with goods", "Best average (delivery)", "Bribes paid", "Bribes",
    "Spent on properties", "Spent on things", "Harvests", "Plants harvested", "Lab batches", "Atoms bought", "Consumed",
    "Collapses", "Territories taken", "Territories lost", "Turf wars won", "Turf wars lost", "Ambushes",
    "Patrol cars dodged", "Deliveries police-free", "Rush jobs", "Hot deliveries", "Hunted deliveries", "Night deliveries",
    "Crashes with goods", "Checkpoints passed", "Dealer income", "Protection money", "Daily goals", "Level bonuses", "Own goods sold",
    "Transports", "Seconds early (rush)", "Chases", "Patrols behind you", "Stings", "Drives while high", "Best daily streak",
};
const char *bt_stat_label(const BtCore *c, int st) { return st >= 0 && st < BT_ST_N ? (c->german ? st_de[st] : st_en[st]) : "?"; }

void bt_stat_value(const BtCore *c, int st, char *out, size_t size) {
    long long v = c->st[st];
    switch (st) {
    case BT_ST_CARGO_M: bt_km(c, out, size, (float)v); break;
    case BT_ST_CARGO_S: bt_time(out, size, (double)v); break;
    case BT_ST_TOP_CARGO:
    case BT_ST_BEST_AVG: snprintf(out, size, "%d %s", bt_speed_shown(c, (int)(v / 10)), bt_speed_unit(c)); break;
    case BT_ST_BRIBE_CR:
    case BT_ST_SPENT_PROPS:
    case BT_ST_SPENT_ITEMS:
    case BT_ST_DEALER_CR:
    case BT_ST_TRIBUTE_CR:
    case BT_ST_LEVEL_CR: snprintf(out, size, "%s", bt_cr(c, v)); break;
    case BT_ST_SECONDS_EARLY: bt_time(out, size, (double)v); break;
    default: snprintf(out, size, "%lld", v); break;
    }
}

/* ------------------------------------------------------------------ territories of places */

int bt_place_terr(int place) {
    if (place < 0 || place >= (int)ts_place_count) return -1;
    const char *n = ts_places[place].name;
    for (int t = 0; t < BT_TERRS; ++t)
        for (int k = 0; k < 2; ++k) {
            const char *p = bt_terrs[t].prefix[k];
            if (p && *p && !strncmp(n, p, strlen(p)) && (!n[strlen(p)] || !strncmp(n + strlen(p), " \xC2\xB7", 3))) return t;
        }
    return -1;
}

int bt_terr_at(const float pos[3]) {
    int best = -1;
    float bd = 1e30f;
    for (unsigned i = 0; i < ts_place_count; ++i) {
        float dx = ts_places[i].pos[0] - pos[0], dz = ts_places[i].pos[2] - pos[2], d = dx * dx + dz * dz;
        if (d < bd) bd = d, best = (int)i;
    }
    return bd < 1500.0f * 1500.0f ? bt_place_terr(best) : -1;
}

/* ------------------------------------------------------------------ police-free areas and patrol cars */

int bt_police_free_here(const BtCore *c) { return c->free_terr >= 0 && c->t < c->free_until && c->car_ok && bt_terr_at(c->car.pos) == c->free_terr; }

static void free_zone_step(BtCore *c) {
    char text[TS_TEXT];
    if (c->free_next <= 0.0) c->free_next = c->t + 300.0 + 600.0 * unit01(c);
    if (c->free_terr >= 0 && c->t >= c->free_until) {
        if (bt_has(c, BT_UP_RADIO)) {
            snprintf(text, sizeof(text), T(c, "%s: die Streifen sind zurück.", "%s: the patrols are back."), c->german ? bt_terrs[c->free_terr].de : bt_terrs[c->free_terr].en);
            ltoast(c, TS_ICON_NONE, BT_SOUND_RADIO, T(c, "Polizeifunk", "Police radio"), text);
        }
        c->free_terr = -1;
        c->free_announced = 0;
    }
    if (c->free_terr < 0 && !c->free_announced && c->t >= c->free_next - 60.0 && c->free_next > 0.0) {
        c->free_warn = c->free_next;
        c->free_announced = 1;
        c->free_next_terr = (int)(unit01(c) * BT_TERRS) % BT_TERRS; /* the coming one (kept here until it starts) */
        if (bt_has(c, BT_UP_RADIO)) {
            static const char *const why_de[] = {"Großeinsatz am Hafen", "Schichtwechsel mit Personalmangel", "Präsidentenbesuch woanders", "Streik der Polizeigewerkschaft"};
            static const char *const why_en[] = {"a big operation at the harbour", "a shift change, short of staff", "a state visit elsewhere", "a police union strike"};
            int w = (int)(unit01(c) * 4) % 4;
            snprintf(text, sizeof(text), T(c, "In 1 Minute: %s ist frei, %s. Etwa 5 Minuten.", "In 1 minute: %s is clear, %s. About 5 minutes."),
                     c->german ? bt_terrs[c->free_next_terr].de : bt_terrs[c->free_next_terr].en, c->german ? why_de[w] : why_en[w]);
            ltoast(c, TS_ICON_NONE, BT_SOUND_RADIO, T(c, "Polizeifunk abgehört", "Police radio overheard"), text);
        }
    }
    if (c->free_terr < 0 && c->free_announced && c->t >= c->free_next) {
        c->free_terr = c->free_next_terr;
        c->free_until = c->t + 240.0 + 120.0 * unit01(c);
        c->free_next = c->free_until + 600.0 + 900.0 * unit01(c);
        if (bt_has(c, BT_UP_RADIO)) {
            snprintf(text, sizeof(text), T(c, "%s: keine Streifen, keine Kontrollen. Gib Gas!", "%s: no patrols, no checkpoints. Floor it!"),
                     c->german ? bt_terrs[c->free_terr].de : bt_terrs[c->free_terr].en);
            ltoast(c, TS_ICON_NONE, BT_SOUND_RADIO, T(c, "POLIZEIFREIE ZONE", "POLICE-FREE ZONE"), text);
            bt_story_banter(c, BT_BANTER_FREEZONE);
        }
    }
}

static void cop_target(BtCore *c, BtCop *k) {
    int tries = 0, p;
    do {
        p = (int)(unit01(c) * (float)ts_place_count);
        if (p >= (int)ts_place_count) p = 0;
        float dx = ts_places[p].pos[0] - k->x, dz = ts_places[p].pos[2] - k->z;
        if (dx * dx + dz * dz < 3500.0f * 3500.0f || tries > 6) break;
    } while (++tries < 8);
    k->target = p;
    k->tx = ts_places[p].pos[0], k->tz = ts_places[p].pos[2];
    k->speed = 11.0f + 8.0f * unit01(c);
}

static int cops_wanted(const BtCore *c) {
    int n = c->police == 0 ? 2 : c->police == 2 ? 6 : 4;
    n += (int)c->wanted / 2 + (c->difficulty >= 2 ? c->difficulty - 1 : c->difficulty == 0 ? -1 : 0);
    if (n < 1) n = 1;
    return n > BT_COPS ? BT_COPS : n;
}

void bt_cops_step(BtCore *c) {
    if (!ts_place_count || !c->car_ok) return;
    double dt = c->cops_t > 0.0 ? c->t - c->cops_t : 0.0;
    c->cops_t = c->t;
    if (dt <= 0.0 || dt > 2.0) dt = 0.1;
    int want = cops_wanted(c);
    for (int i = 0; i < BT_COPS; ++i) {
        BtCop *k = &c->cops[i];
        if (i >= want) {
            k->target = -1;
            continue;
        }
        if (k->target < 0) { /* a new patrol car somewhere near, not on top of you */
            float a = unit01(c) * 6.2832f, r = 1200.0f + 2500.0f * unit01(c);
            k->x = c->car.pos[0] + cosf(a) * r, k->z = c->car.pos[2] + sinf(a) * r;
            cop_target(c, k);
        }
        float dx = k->tx - k->x, dz = k->tz - k->z, d = sqrtf(dx * dx + dz * dz);
        float step = k->speed * (float)dt;
        /* they keep out of a police-free area */
        int free = c->free_terr >= 0 && c->t < c->free_until;
        if (d <= step + 1.0f) cop_target(c, k);
        else k->x += dx / d * step, k->z += dz / d * step;
        if (free) {
            float at[3] = {k->x, 0, k->z};
            if (bt_terr_at(at) == c->free_terr) cop_target(c, k);
        }
        /* too far from you: it comes back somewhere around you */
        float px = k->x - c->car.pos[0], pz = k->z - c->car.pos[2];
        if (px * px + pz * pz > 6000.0f * 6000.0f) k->target = -1;
        /* dodged: it came close while you had goods, and nothing happened */
        float near = sqrtf(px * px + pz * pz);
        if (bt_carrying(c) && near < 180.0f) k->seen_t = c->t;
        else if (k->seen_t > 0.0 && near > 400.0f) {
            k->seen_t = 0.0;
            if (c->active && c->stage != BT_STAGE_CHASE) c->st[BT_ST_COPS_DODGED]++;
        }
    }
}

int bt_cop_near(const BtCore *c, float within) {
    int best = -1;
    float bd = within * within;
    int want = cops_wanted(c);
    for (int i = 0; i < want && i < BT_COPS; ++i) {
        if (c->cops[i].target < 0) continue;
        float dx = c->cops[i].x - c->car.pos[0], dz = c->cops[i].z - c->car.pos[2], d = dx * dx + dz * dz;
        if (d < bd) bd = d, best = i;
    }
    return best;
}

/* the heat factor of 3.0: stealth, the high, police-free areas, the gangs' turf */
float bt_v3_heat_mult(const BtCore *c) {
    float m = bt_sf(c, BT_S_STEALTH, -0.025f) * bt_diff(c, 0);
    if (bt_police_free_here(c)) m *= 0.1f;
    if (c->active) m *= bt_gangs_heat_mult(c, c->job.dest[c->drop_i < c->job.drops ? c->drop_i : 0]);
    return clampf(m, 0.05f, 3.0f);
}

/* ------------------------------------------------------------------ every step */

void bt_life_step(BtCore *c) {
    static const double dt_fixed = 0.1;
    double dt = dt_fixed;
    /* the body recovers, the craving fades, tolerance goes */
    float stamina = bt_sf(c, BT_S_STAMINA, 0.03f);
    c->load = clampf(c->load - (float)dt * 0.06f * stamina, 0.0f, 150.0f);
    c->craving = clampf(c->craving - (float)dt * 0.015f * stamina, 0.0f, 100.0f);
    for (int d = 0; d < BT_DRUGS; ++d)
        if (c->tol[d] > 0.0f) c->tol[d] = clampf(c->tol[d] - (float)dt * 0.0002f, 0.0f, 1.0f);
    if (c->high_drug >= 0 && c->t >= c->come_until) c->high_drug = -1, c->high_units = 0;
    /* hallucinations: a psychedelic high talks to you */
    if (c->high_drug >= 0 && c->t < c->high_until && c->t >= c->halluc_t) {
        int cls = bt_drugs[c->high_drug].cls;
        if (cls == BT_CL_PSY || cls == BT_CL_OTHER || cls == BT_CL_DISSO) {
            int n = (int)(sizeof(trip_lines_de) / sizeof(trip_lines_de[0]));
            int i = (int)(unit01(c) * (float)n) % n;
            ltoast(c, TS_ICON_NONE, 0, "\xE2\x9C\xBA", c->german ? trip_lines_de[i] : trip_lines_en[i]);
            c->halluc_t = c->t + 35.0 + 40.0 * unit01(c);
        } else c->halluc_t = c->t + 1e6;
    }
    /* a craving speaks up */
    static double crave_said;
    if (c->craving > 70.0f && c->t - crave_said > 300.0 && !(c->high_drug >= 0 && c->t < c->high_until)) {
        crave_said = c->t;
        ltoast(c, TS_ICON_NONE, TS_SOUND_TICK, T(c, "Verlangen", "Craving"),
               T(c, "Du bist unruhig, alle Werte leiden. Warten hilft. Die Privatklinik im Profil auch.",
                 "You're restless, every attribute suffers. Waiting helps. So does the private clinic in your profile."));
    }
    free_zone_step(c);
    bt_cops_step(c);
    bt_daily_step(c);
    bt_story_step(c);
    if (c->t >= c->ach_check_t) {
        c->ach_check_t = c->t + 2.0;
        bt_ach_check(c);
    }
}
