/* Blow Taxi 3.0: rival gangs and territories. The map is split into nine territories by the game's towns. Four
   fictional gangs hold them at the start. Every sale raises your influence where it happens; the gangs push back
   over time. Over 50 % a territory is yours: its sales pay more, it pays protection money, and the gangs try to
   win it back unless your people guard it. A turf war (bought with the game's credits) decides it faster.
   Pure C, tested in tests/test_blow.c. */
#include "blow_internal.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

const BtTerr bt_terrs[BT_TERRS] = {
    {"Nizza", "Nice", {"Nizza", ""}},
    {"Umland Nizza", "Nice outskirts", {"Bei Nizza", ""}},
    {"Saint Martin", "Saint Martin", {"Saint Martin", ""}},
    {"Sisteron", "Sisteron", {"Sisteron", ""}},
    {"Alpes de Haute", "Alpes de Haute", {"Alpes de Haute", ""}},
    {"Castelletto", "Castelletto", {"Castelletto", ""}},
    {"Montellino", "Montellino", {"Montellino", ""}},
    {"San Giovanni", "San Giovanni", {"San Giovanni", ""}},
    {"Festival", "Festival", {"Horizon Festival", "Bei Horizon Festival"}},
};

const BtGang bt_gangs[BT_GANGS] = {
    {"Les Loups du Port", "Marius \"Le Loup\"", 1u << 0 | 1u << 1, 1.0f},
    {"Sangue d'Oro", "Donna Celeste", 1u << 6 | 1u << 7, 1.1f},
    {"Viper Syndikat", "Vex", 1u << 5 | 1u << 8, 1.2f},
    {"Frères de la Durance", "Le Vieux Gaspard", 1u << 2 | 1u << 3 | 1u << 4, 0.9f},
};

static const char *const taunt[BT_GANGS][2][3] = {
    {{"Der Hafen gehört den Wölfen. Merk dir das.", "Noch eine Lieferung in Nizza und du schwimmst mit den Fischen.", "Respekt, Kleiner. Aber das ist unser Revier."},
     {"The harbour belongs to the wolves. Remember that.", "One more drop in Nice and you sleep with the fishes.", "Respect, kid. But this is our turf."}},
    {{"La famiglia vergisst nichts.", "Donna Celeste lädt dich zum Essen ein. Komm nicht.", "Wer in Montellino verkauft, zahlt an uns."},
     {"La famiglia forgets nothing.", "Donna Celeste invites you to dinner. Don't come.", "Whoever sells in Montellino pays us."}},
    {{"Vex sieht alles. Auch dein Auto.", "Schöne Karre. Wäre schade drum.", "Das Festival ist unsere Bühne."},
     {"Vex sees everything. Your car too.", "Nice ride. Shame if something happened to it.", "The festival is our stage."}},
    {{"In den Bergen gelten unsere Regeln.", "Der Alte hat schon Größere als dich kommen und gehen sehen.", "Die Durance ist tief, Junge."},
     {"In the mountains our rules apply.", "The old man has seen bigger than you come and go.", "The Durance runs deep, boy."}},
};

static float gunit(BtCore *c) {
    c->rng = c->rng * 1664525u + 1013904223u;
    return (float)(c->rng >> 8) / 16777216.0f;
}

static void gtoast(BtCore *c, int sound, const char *title, const char *text) {
    if (c->event_count >= TS_MAX_EVENTS) return;
    TsEvent *e = &c->events[c->event_count++];
    memset(e, 0, sizeof(*e));
    e->kind = TS_EV_TOAST;
    e->sound = sound;
    e->speaker = -1;
    snprintf(e->title, sizeof(e->title), "%s", title);
    snprintf(e->text, sizeof(e->text), "%s", text);
}

static const char *tname(const BtCore *c, int t) { return t >= 0 && t < BT_TERRS ? (c->german ? bt_terrs[t].de : bt_terrs[t].en) : "?"; }

void bt_gangs_init(BtCore *c) {
    for (int t = 0; t < BT_TERRS; ++t) {
        int home = -1;
        for (int g = 0; g < BT_GANGS; ++g)
            if (bt_gangs[g].home >> t & 1u) home = g;
        for (int g = 0; g <= BT_GANGS; ++g) c->infl[t][g] = g == BT_GANGS ? 0.0f : home < 0 ? 25.0f : g == home ? 70.0f : 10.0f;
        c->owner[t] = home;
        c->guards[t] = 0;
    }
    c->war_terr = -1;
    c->gang_t = c->tribute_t = 0.0;
}

static void normalise(BtCore *c, int t) {
    float sum = 0.0f;
    for (int g = 0; g <= BT_GANGS; ++g) {
        if (c->infl[t][g] < 0.0f) c->infl[t][g] = 0.0f;
        sum += c->infl[t][g];
    }
    if (sum <= 0.0f) return;
    for (int g = 0; g <= BT_GANGS; ++g) c->infl[t][g] *= 100.0f / sum;
}

/* who holds it: over 50 %, or keeps holding it until someone else has more */
static void settle(BtCore *c, int t) {
    int best = 0;
    for (int g = 1; g <= BT_GANGS; ++g)
        if (c->infl[t][g] > c->infl[t][best]) best = g;
    int was = c->owner[t];
    if (c->infl[t][best] < 50.0f && was >= 0 && c->infl[t][was] >= c->infl[t][best] - 0.01f) return;
    if (c->infl[t][best] < 50.0f) return;
    if (best == was) return;
    c->owner[t] = best;
    char text[TS_TEXT];
    if (best == BT_GANGS) {
        c->st[BT_ST_TERR_WON]++;
        snprintf(text, sizeof(text), T(c, "%s gehört jetzt dir. +15 %% auf Verkäufe dort, Schutzgeld jede Stunde Spielzeit.",
                                         "%s is yours now. +15 %% on sales there, protection money every game hour."), tname(c, t));
        gtoast(c, BT_SOUND_LEVELUP, T(c, "REVIER EROBERT", "TERRITORY TAKEN"), text);
    } else if (was == BT_GANGS) {
        c->st[BT_ST_TERR_LOST]++;
        snprintf(text, sizeof(text), T(c, "%s hat dir %s abgenommen.", "%s took %s from you."), bt_gangs[best].name, tname(c, t));
        gtoast(c, TS_SOUND_ERROR, T(c, "Revier verloren", "Territory lost"), text);
    }
    c->empire_dirty = 1;
}

static void push(BtCore *c, int t, int g, float amount) {
    if (amount <= 0.0f) return;
    float others = 100.0f - c->infl[t][g];
    if (others <= 0.01f) return;
    if (amount > others) amount = others;
    for (int k = 0; k <= BT_GANGS; ++k)
        if (k != g) c->infl[t][k] -= amount * c->infl[t][k] / others;
    c->infl[t][g] += amount;
    normalise(c, t);
    settle(c, t);
}

int bt_terrs_owned(const BtCore *c) {
    int n = 0;
    for (int t = 0; t < BT_TERRS; ++t) n += c->owner[t] == BT_GANGS;
    return n;
}

void bt_gangs_sale(BtCore *c, int place, long long pay) {
    int t = bt_place_terr(place);
    if (t < 0) return;
    float amount = (1.5f + clampf((float)pay / 20000.0f, 0.0f, 4.0f)) * bt_sf(c, BT_S_RESPECT, 0.05f);
    push(c, t, BT_GANGS, amount);
    /* a gang notices you on its turf */
    int o = c->owner[t];
    if (o >= 0 && o < BT_GANGS && gunit(c) < 0.25f) {
        char who[64];
        snprintf(who, sizeof(who), "%s (%s)", bt_gangs[o].boss, bt_gangs[o].name);
        gtoast(c, TS_SOUND_TICK, who, taunt[o][c->german ? 0 : 1][(int)(gunit(c) * 3) % 3]);
    }
}

float bt_gangs_pay_mult(const BtCore *c, int place) {
    int t = bt_place_terr(place);
    if (t < 0) return 1.0f;
    return c->owner[t] == BT_GANGS ? 1.15f : 1.0f;
}

float bt_gangs_heat_mult(const BtCore *c, int place) {
    int t = bt_place_terr(place);
    if (t < 0) return 1.0f;
    if (c->owner[t] == BT_GANGS) return 0.85f; /* your people look out for you */
    if (c->owner[t] >= 0) return 1.0f + 0.002f * c->infl[t][c->owner[t]]; /* their eyes and ears tip off the police */
    return 1.0f;
}

long long bt_war_cost(const BtCore *c, int t) {
    if (t < 0 || t >= BT_TERRS) return 0;
    int o = c->owner[t];
    float strength = o >= 0 && o < BT_GANGS ? c->infl[t][o] * bt_gangs[o].power : 30.0f;
    return (long long)((20000.0f + 2200.0f * strength) * (1.0f + 0.03f * (float)c->level) / 1000.0f + 0.5f) * 1000;
}

long long bt_guard_cost(const BtCore *c, int t) {
    if (t < 0 || t >= BT_TERRS) return 0;
    return (long long)(15000 + 12000 * c->guards[t]) * (100 - 10 * bt_talent(c, BT_T_NETWORK)) / 100;
}

float bt_war_chance(const BtCore *c, int t) {
    if (t < 0 || t >= BT_TERRS) return 0.0f;
    int o = c->owner[t];
    float enemy = o >= 0 && o < BT_GANGS ? c->infl[t][o] * bt_gangs[o].power : 20.0f;
    float p = 0.45f + 0.015f * (float)bt_stat(c, BT_S_RESPECT) + 0.01f * (float)bt_stat(c, BT_S_LUCK) + 0.05f * (float)c->guards[t] + 0.004f * bt_crew_power(c) +
              0.004f * c->infl[t][BT_GANGS] - 0.004f * enemy;
    return clampf(p, 0.1f, 0.92f);
}

void bt_gangs_war_paid(BtCore *c, int t) {
    if (t < 0 || t >= BT_TERRS) return;
    c->war_terr = t;
    c->war_until = c->t + 60.0;
    char text[TS_TEXT];
    snprintf(text, sizeof(text), T(c, "Deine Leute rücken in %s ein. In einer Minute weißt du mehr. Chance %d %%.",
                                     "Your people move into %s. You'll know more in a minute. Odds %d %%."), tname(c, t), (int)(bt_war_chance(c, t) * 100.0f + 0.5f));
    gtoast(c, BT_SOUND_SIREN, T(c, "REVIERKAMPF", "TURF WAR"), text);
}

void bt_gangs_guards_paid(BtCore *c, int t) {
    if (t < 0 || t >= BT_TERRS) return;
    if (c->guards[t] < BT_GUARDS_MAX) c->guards[t]++;
    char text[TS_TEXT];
    snprintf(text, sizeof(text), T(c, "%d/%d Leute bewachen %s.", "%d/%d people guard %s."), c->guards[t], BT_GUARDS_MAX, tname(c, t));
    gtoast(c, TS_SOUND_PAYOUT, T(c, "Verstärkung", "Reinforcements"), text);
    c->empire_dirty = 1;
}

void bt_gangs_truce_paid(BtCore *c) {
    c->truce_until = c->t + 1200.0;
    gtoast(c, TS_SOUND_PAYOUT, T(c, "Waffenstillstand", "Truce"),
           T(c, "Die Bosse geben dir 20 Minuten Ruhe. Keine Angriffe, keine Überfälle.", "The bosses give you 20 minutes of peace. No attacks, no ambushes."));
    c->empire_dirty = 1;
}

static void war_result(BtCore *c) {
    int t = c->war_terr;
    c->war_terr = -1;
    char text[TS_TEXT];
    if (gunit(c) < bt_war_chance(c, t)) {
        c->st[BT_ST_WARS_WON]++;
        push(c, t, BT_GANGS, 30.0f);
        snprintf(text, sizeof(text), T(c, "%s: die Gegner ziehen sich zurück. +30 %% Einfluss.", "%s: the rivals pull back. +30 %% influence."), tname(c, t));
        gtoast(c, BT_SOUND_LEVELUP, T(c, "Revierkampf gewonnen", "Turf war won"), text);
        c->xp += 200 + 15 * c->level;
    } else {
        c->st[BT_ST_WARS_LOST]++;
        int o = c->owner[t];
        if (o >= 0 && o < BT_GANGS) push(c, t, o, 8.0f);
        if (c->guards[t] > 0) c->guards[t]--;
        c->wanted = clampf(c->wanted + 0.5f, 0.0f, 6.0f);
        snprintf(text, sizeof(text), T(c, "%s: deine Leute mussten fliehen. Die Polizei hat es mitbekommen.", "%s: your people had to run. The police noticed."), tname(c, t));
        gtoast(c, TS_SOUND_ERROR, T(c, "Revierkampf verloren", "Turf war lost"), text);
    }
    c->empire_dirty = 1;
}

/* an ambush on a rival's turf while you carry goods: your respect and driving decide */
static void ambush_step(BtCore *c) {
    if (!c->active || c->ambushed || !bt_carrying(c) || c->stage != BT_STAGE_DROP || c->t < c->truce_until || bt_job_legal(c)) return;
    int t = bt_terr_at(c->car.pos);
    if (t < 0 || c->owner[t] < 0 || c->owner[t] == BT_GANGS) return;
    if (c->level < 6) return; /* the gangs take you seriously later */
    float chance = 0.00007f * (c->infl[t][c->owner[t]] / 50.0f) * bt_sf(c, BT_S_RESPECT, -0.03f); /* per step: roughly one job in six */
    if (gunit(c) >= chance) return;
    c->ambushed = 1;
    c->st[BT_ST_AMBUSH]++;
    int g = c->owner[t];
    char title[64], text[TS_TEXT];
    snprintf(title, sizeof(title), "%s: %s", T(c, "Überfall", "Ambush"), bt_gangs[g].name);
    float defend = 0.35f + 0.03f * (float)bt_stat(c, BT_S_RESPECT) + 0.025f * (float)bt_stat(c, BT_S_DRIVE) + 0.05f * (float)c->guards[t] +
                   0.01f * (float)bt_fx(c, BT_FX_DEFENSE) + 0.003f * bt_crew_power(c);
    if (gunit(c) < defend) {
        snprintf(text, sizeof(text), "%s", T(c, "Ein Wagen schneidet dir den Weg ab, du bist schneller. Respekt +.", "A car cuts you off, you're faster. Respect +."));
        push(c, t, BT_GANGS, 3.0f);
        c->job_xp += 50;
        gtoast(c, TS_SOUND_NOTIFY, title, text);
    } else {
        c->quality = clampf(c->quality - 30.0f, 20.0f, 100.0f);
        c->heat = clampf(c->heat + 25.0f, 0.0f, 100.0f);
        snprintf(text, sizeof(text), "%s", T(c, "Sie haben einen Teil der Ware geschnappt. Und es gab Lärm: Heat +25.", "They grabbed part of the goods. And it was loud: heat +25."));
        gtoast(c, TS_SOUND_ERROR, title, text);
    }
}

void bt_gangs_step(BtCore *c) {
    if (c->war_terr >= 0 && c->t >= c->war_until) war_result(c);
    ambush_step(c);
    if (c->t < c->gang_t) return;
    c->gang_t = c->t + 90.0;
    int peace = c->t < c->truce_until;
    for (int t = 0; t < BT_TERRS; ++t) {
        /* every gang pushes at home; a gang that lost its home pushes harder */
        for (int g = 0; g < BT_GANGS; ++g) {
            float p = (bt_gangs[g].home >> t & 1u) ? 1.2f : (c->owner[t] == g ? 0.6f : 0.15f);
            if (c->owner[t] == BT_GANGS && (bt_gangs[g].home >> t & 1u)) p *= peace ? 0.0f : 1.6f;
            p *= bt_gangs[g].power * (1.0f - 0.15f * (float)c->guards[t]) * (c->owner[t] == BT_GANGS ? clampf(1.0f - 0.01f * bt_crew_power(c), 0.3f, 1.0f) : 1.0f);
            push(c, t, g, p * (0.5f + gunit(c)));
        }
        if (c->owner[t] == BT_GANGS && c->crew_n > 0) push(c, t, BT_GANGS, 0.02f * bt_crew_power(c)); /* your gang shows presence */
        if (c->owner[t] == BT_GANGS && !peace && gunit(c) < 0.05f * (1.0f - 0.18f * (float)c->guards[t]) * clampf(1.0f - 0.008f * bt_crew_power(c), 0.3f, 1.0f)) {
            int g = 0;
            for (int k = 1; k < BT_GANGS; ++k)
                if (c->infl[t][k] > c->infl[t][g]) g = k;
            push(c, t, g, 10.0f);
            char text[TS_TEXT];
            snprintf(text, sizeof(text), T(c, "%s greift %s an! -10 %% Einfluss. Wachen helfen.", "%s attacks %s! -10 %% influence. Guards help."),
                     bt_gangs[g].name, tname(c, t));
            gtoast(c, TS_SOUND_ERROR, T(c, "Angriff", "Attack"), text);
        }
    }
    /* protection money: every game hour of your territories (60 s of game time = 1 game minute; 1 hour = 600 s here) */
    if (c->tribute_t <= 0.0) c->tribute_t = c->t + 600.0;
    if (c->t >= c->tribute_t) {
        c->tribute_t = c->t + 600.0;
        long long sum = 0;
        for (int t = 0; t < BT_TERRS; ++t)
            if (c->owner[t] == BT_GANGS) sum += (long long)(4000 + 250 * c->level) * (2 + c->guards[t]) / 2;
        if (sum > 0) {
            c->wallet += sum;
            c->earned += sum;
            c->st[BT_ST_TRIBUTE_CR] += sum;
            char text[TS_TEXT];
            snprintf(text, sizeof(text), T(c, "%s aus %d Revieren", "%s from %d territories"), bt_cr(c, sum), bt_terrs_owned(c));
            gtoast(c, TS_SOUND_PAYOUT, T(c, "Schutzgeld", "Protection money"), text);
        }
    }
    c->empire_dirty = 1;
}
