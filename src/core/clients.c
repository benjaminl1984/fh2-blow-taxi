/* Blow Taxi 3.1: who buys, what car they accept, what your car says about you, your own gang, VIP parties.
   Buyers come in groups: students want single doses and refuse a supercar at the dorm, rappers only take the
   goods from a supercar, farmers want an off-roader, wholesalers a van. The car you drive has traits too: an old
   classic charms, a hypercar shows off, a dull hatchback hides, your most-driven car feels like home.
   Pure C, tested in tests/test_blow.c. */
#include "blow_internal.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

#define G(x) (1u << TS_GROUP_##x)
const BtClient bt_clients[BT_CLIENTS] = {
    /* de, en, needs (0 any), likes, amount, pay, xp, single dose */
    {"Stammkunden", "Regulars", "Nehmen alles, Hauptsache pünktlich.", "Take anything, as long as you're on time.", 0, 0, 1.0f, 1.0f, 1.0f, 0},
    {"Studenten", "Students", "Einzeldosen. Ein Supersportler vorm Wohnheim? Niemals.", "Single doses. A supercar outside the dorm? Never.",
     G(SMALL) | G(HATCH) | G(CLASSIC), G(SMALL), 0.15f, 1.05f, 1.15f, 1},
    {"Partyvolk", "Party crowd", "Einzeldosen für heute Nacht. Hot Hatch oder Sportwagen machen Laune.", "Single doses for tonight. Hot hatches or sports cars set the mood.",
     0, G(HATCH) | G(SPORTS), 0.25f, 1.1f, 1.15f, 1},
    {"Rapper & Promis", "Rappers & celebs", "Nur aus einem Supersportler, Sportwagen oder einer Luxuslimousine.", "Only from a supercar, sports car or super saloon.",
     G(SUPER) | G(SPORTS) | G(SALOON), G(SUPER), 0.6f, 1.4f, 1.3f, 0},
    {"Geschäftsleute", "Business people", "Diskret in Limousine, Klassiker oder Sportwagen.", "Discreet in a saloon, classic or sports car.",
     G(SALOON) | G(CLASSIC) | G(SPORTS), G(SALOON), 0.8f, 1.25f, 1.1f, 0},
    {"Landwirte", "Farmers", "Auf dem Hof fährt man Gelände, Van oder Kleinwagen.", "On the farm it's an off-roader, van or small car.",
     G(OFFROAD) | G(BUS) | G(SMALL), G(OFFROAD), 1.5f, 1.05f, 1.1f, 0},
    {"Rentner & Sammler", "Pensioners & collectors", "Vertrauen nur Klassikern, Limousinen und Kleinwagen.", "Only trust classics, saloons and small cars.",
     G(CLASSIC) | G(SALOON) | G(SMALL), G(CLASSIC), 0.7f, 1.15f, 1.2f, 0},
    {"Surfer & Hippies", "Surfers & hippies", "Nehmen alles. Ein Cabrio oder Oldtimer macht sie glücklich.", "Take anything. A convertible or a classic makes them happy.",
     0, G(CLASSIC), 0.5f, 1.0f, 1.1f, 0},
    {"Großhändler", "Wholesalers", "Große Mengen, nur mit Van, Bus oder Geländewagen.", "Big amounts, only with a van, bus or off-roader.", G(OFFROAD) | G(BUS),
     G(BUS), 3.0f, 1.3f, 1.2f, 0},
};
#undef G

int bt_client_ok(const BtCore *c, int ctype) {
    if (ctype < 0 || ctype >= BT_CLIENTS || !bt_clients[ctype].needs) return 1;
    return c->car_group >= 0 && (bt_clients[ctype].needs >> c->car_group & 1u);
}

int bt_client_likes(const BtCore *c, int ctype) {
    if (ctype < 0 || ctype >= BT_CLIENTS || c->car_group < 0) return 0;
    if (ctype == 7 && c->car_index >= 0 && ts_cars[c->car_index].open_top) return 1;
    return (bt_clients[ctype].likes >> c->car_group & 1u) != 0;
}

/* ------------------------------------------------------------------ the car's traits */

enum { TR_CLASSIC = 0, TR_SHOWOFF, TR_PLAIN, TR_MULE, TR_RACER, TR_OPEN, TR_HOME, TR_MOVIE, TR_N };
static const char *const tr_de[TR_N] = {"Oldtimer", "Protzkarre", "Unscheinbar", "Lastesel", "Rennsemmel", "Cabrio", "Vertraut", "Filmauto"};
static const char *const tr_en[TR_N] = {"Classic", "Show-off", "Plain", "Mule", "Racer", "Convertible", "Familiar", "Film car"};

static unsigned traits(const BtCore *c) {
    if (c->car_index < 0 || c->car_index >= (int)ts_car_count) return 0;
    const TsCarInfo *car = &ts_cars[c->car_index];
    unsigned t = 0;
    if (car->year > 0 && car->year < 1975) t |= 1u << TR_CLASSIC;
    if (car->cost >= 1000000) t |= 1u << TR_SHOWOFF;
    if (car->cost > 0 && car->cost < 30000 && (car->group == TS_GROUP_SMALL || car->group == TS_GROUP_SALOON)) t |= 1u << TR_PLAIN;
    if (car->group == TS_GROUP_OFFROAD || car->group == TS_GROUP_BUS || car->kind == TS_CAR_VAN) t |= 1u << TR_MULE;
    if ((car->group == TS_GROUP_SPORTS || car->group == TS_GROUP_SUPER || car->group == TS_GROUP_HATCH) && car->cost >= 60000 && car->cost < 1000000)
        t |= 1u << TR_RACER;
    if (car->open_top) t |= 1u << TR_OPEN;
    if (strstr(car->media, "FF_") || strstr(car->media, "Fast7")) t |= 1u << TR_MOVIE;
    /* the most-driven car of all, over 200 km */
    if (c->odo_i >= 0 && c->odo[c->odo_i].metres > 200000.0) {
        int best = 1;
        for (int i = 0; i < c->odo_n; ++i)
            if (c->odo[i].metres > c->odo[c->odo_i].metres) best = 0;
        if (best) t |= 1u << TR_HOME;
    }
    return t;
}

int bt_car_stat_bonus(const BtCore *c, int s) {
    unsigned t = traits(c);
    int v = 0;
    if (t >> TR_CLASSIC & 1u) v += s == BT_S_CHARISMA ? 2 : s == BT_S_STEALTH ? -1 : 0;
    if (t >> TR_SHOWOFF & 1u) v += s == BT_S_RESPECT ? 3 : s == BT_S_STEALTH ? -2 : 0;
    if (t >> TR_PLAIN & 1u) v += s == BT_S_STEALTH ? 2 : 0;
    if (t >> TR_MULE & 1u) v += s == BT_S_STRENGTH ? 2 : 0;
    if (t >> TR_RACER & 1u) v += s == BT_S_DRIVE ? 2 : 0;
    if (t >> TR_OPEN & 1u) v += s == BT_S_STEALTH ? -1 : s == BT_S_NERVES ? 1 : 0;
    if (t >> TR_HOME & 1u) v += s == BT_S_DRIVE || s == BT_S_NERVES ? 1 : 0;
    if (t >> TR_MOVIE & 1u) v += s == BT_S_RESPECT ? 2 : 0;
    return v;
}

float bt_car_xp_mult(const BtCore *c) {
    unsigned t = traits(c);
    float m = 1.0f;
    if (t >> TR_HOME & 1u) m *= 1.05f;
    if (t >> TR_MOVIE & 1u) m *= 1.10f;
    if ((t >> TR_SHOWOFF & 1u) && c->active && (c->job.kind == BT_JOB_VIP || c->job.kind == BT_JOB_PARTY)) m *= 1.15f;
    if ((t >> TR_CLASSIC & 1u) && c->active && c->job.ctype == 6) m *= 1.15f;
    return m;
}

void bt_car_traits_text(const BtCore *c, char *out, size_t size) {
    unsigned t = traits(c);
    size_t n = 0;
    out[0] = 0;
    for (int i = 0; i < TR_N && n + 20 < size; ++i)
        if (t >> i & 1u) n += (size_t)snprintf(out + n, size - n, "%s%s", n ? " \xC2\xB7 " : "", c->german ? tr_de[i] : tr_en[i]);
    if (!n) snprintf(out, size, "%s", T(c, "keine Besonderheiten", "nothing special"));
}

/* ------------------------------------------------------------------ your own gang */

long long bt_crew_cost(const BtCore *c, int what) {
    if (what == BT_BUY_CREW) return 8000 + 2500LL * c->crew_n + 300LL * c->crew_n * c->crew_n;
    static const long long gear[BT_CREW_GEAR] = {40000, 120000, 350000, 900000, 2500000};
    return c->crew_gear < BT_CREW_GEAR ? gear[c->crew_gear] * (1 + c->crew_n / 10) : 0;
}

float bt_crew_power(const BtCore *c) { return (float)c->crew_n * (1.0f + 0.5f * (float)c->crew_gear); }

/* ------------------------------------------------------------------ VIP parties: influence and people */

static void ctoast(BtCore *c, const char *title, const char *text) {
    if (c->event_count >= TS_MAX_EVENTS) return;
    TsEvent *e = &c->events[c->event_count++];
    memset(e, 0, sizeof(*e));
    e->kind = TS_EV_TOAST;
    e->icon = TS_ICON_TROPHY;
    e->sound = TS_SOUND_PAYOUT;
    e->speaker = -1;
    snprintf(e->title, sizeof(e->title), "%s", title);
    snprintf(e->text, sizeof(e->text), "%s", text);
}

void bt_vip_done(BtCore *c, int party) {
    int place = c->job.dest[c->job.drops > 0 ? c->job.drops - 1 : 0];
    for (int i = 0; i < (party ? 4 : 2); ++i) bt_gangs_sale(c, place, c->job.pay); /* word gets around */
    c->vip_met++;
    c->rng = c->rng * 1664525u + 1013904223u;
    float r = (float)(c->rng >> 8) / 16777216.0f;
    if (r < (party ? 0.25f : 0.08f) * bt_sf(c, BT_S_CHARISMA, 0.04f)) {
        for (int k = 0; k < BT_CONNECTIONS; ++k) {
            if (bt_has_conn(c, k) || bt_connections[k].level > c->level + 5) continue;
            c->connections |= 1u << k;
            char text[TS_TEXT];
            snprintf(text, sizeof(text), T(c, "Auf der Party hast du jemanden kennengelernt: %s. Kostenlos.", "At the party you met someone: %s. For free."),
                     c->german ? bt_connections[k].de : bt_connections[k].en);
            ctoast(c, T(c, "Neue Connection!", "New connection!"), text);
            c->empire_dirty = 1;
            return;
        }
    }
    static const char *const de[4] = {"Ein Schauspieler hat deine Nummer weitergegeben. Respekt in der Szene steigt.",
                                       "Die DJane will dich nächste Woche wieder buchen.", "Ein Fußballprofi nennt dich jetzt \"Bruder\".",
                                       "Jemand hat ein Selfie mit deinem Auto gemacht. 40.000 Likes."};
    static const char *const en[4] = {"An actor passed on your number. Your standing in the scene rises.", "The DJ wants to book you again next week.",
                                       "A footballer calls you \"brother\" now.", "Someone took a selfie with your car. 40,000 likes."};
    int i = (int)(r * 4.0f) % 4;
    ctoast(c, party ? T(c, "Party-Ruf", "Party fame") : T(c, "Promi-Kontakt", "Celebrity contact"), c->german ? de[i] : en[i]);
}
