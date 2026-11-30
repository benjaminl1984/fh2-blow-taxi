/* Blow Taxi 4.0: every car its own career. Levels and ten skills up to 1000, a talent tree per car, the telemetry
   talents of fh2_telemetrie.html, Gripline's records (0-100, quarter mile, braking), what the kilometres were driven
   for, the cars a job needs, and a job that fails when you switch to a car that doesn't fit. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "blow_internal.h"

/* ------------------------------------------------------------------ class, maker, country */

int bt_car_class(int i) {
    if (i < 0 || i >= (int)ts_car_count) return -1;
    const TsCarInfo *k = &ts_cars[i];
    if (k->pclass > 0 && k->pclass <= BT_PCS) return k->pclass - 1; /* exact, from tools/gen_cars.py */
    int cost = k->cost, pc;
    pc = cost < 15000 ? BT_PC_D : cost < 35000 ? BT_PC_C : cost < 80000 ? BT_PC_B : cost < 200000 ? BT_PC_A : cost < 500000 ? BT_PC_S1
         : cost < 1500000 ? BT_PC_S2 : BT_PC_X;
    if (k->group == TS_GROUP_SUPER && pc < BT_PC_A) pc = BT_PC_A;
    if (k->group == TS_GROUP_CLASSIC && pc > BT_PC_S1 && cost < 4000000) pc = BT_PC_S1; /* expensive, but old */
    if ((k->kind == TS_CAR_VAN || k->kind == TS_CAR_BUS) && pc > BT_PC_C) pc = BT_PC_C;
    if (k->group == TS_GROUP_SMALL && pc > BT_PC_B) pc = BT_PC_B;
    return pc;
}

const char *bt_pc_name(int pc) {
    static const char *const n[BT_PCS] = {"D", "C", "B", "A", "S1", "S2", "X"};
    return pc >= 0 && pc < BT_PCS ? n[pc] : "?";
}

static const struct {
    const char *make;
    int origin;
} origins[] = {
    {"Acura", BT_OR_JP}, {"Honda", BT_OR_JP}, {"Nissan", BT_OR_JP}, {"Datsun", BT_OR_JP}, {"Toyota", BT_OR_JP}, {"Mazda", BT_OR_JP},
    {"Mitsubishi", BT_OR_JP}, {"Subaru", BT_OR_JP}, {"Lexus", BT_OR_JP}, {"Infiniti", BT_OR_JP}, {"Scion", BT_OR_JP}, {"Suzuki", BT_OR_JP},
    {"Audi", BT_OR_DE}, {"BMW", BT_OR_DE}, {"Mercedes-Benz", BT_OR_DE}, {"Mercedes-AMG", BT_OR_DE}, {"Porsche", BT_OR_DE},
    {"Volkswagen", BT_OR_DE}, {"Opel", BT_OR_DE}, {"RUF", BT_OR_DE}, {"Gumpert", BT_OR_DE}, {"MINI", BT_OR_GB},
    {"Alfa Romeo", BT_OR_IT}, {"Ferrari", BT_OR_IT}, {"Lamborghini", BT_OR_IT}, {"Maserati", BT_OR_IT}, {"Fiat", BT_OR_IT},
    {"FIAT", BT_OR_IT}, {"Abarth", BT_OR_IT}, {"Lancia", BT_OR_IT}, {"Pagani", BT_OR_IT}, {"Alfa", BT_OR_IT},
    {"Chevrolet", BT_OR_US}, {"Ford", BT_OR_US}, {"Dodge", BT_OR_US}, {"SRT", BT_OR_US}, {"Shelby", BT_OR_US}, {"Plymouth", BT_OR_US},
    {"Pontiac", BT_OR_US}, {"Buick", BT_OR_US}, {"Cadillac", BT_OR_US}, {"Jeep", BT_OR_US}, {"Hummer", BT_OR_US}, {"HUMMER", BT_OR_US},
    {"AMC", BT_OR_US}, {"Hennessey", BT_OR_US}, {"Local Motors", BT_OR_US}, {"Saleen", BT_OR_US}, {"Tesla", BT_OR_US},
    {"Robby Gordon", BT_OR_US}, {"Terradyne", BT_OR_US}, {"Mercury", BT_OR_US}, {"Oldsmobile", BT_OR_US}, {"Chrysler", BT_OR_US},
    {"GMC", BT_OR_US}, {"Ram", BT_OR_US}, {"RAM", BT_OR_US}, {"Mosler", BT_OR_US}, {"Rossion", BT_OR_US}, {"Ultima", BT_OR_GB},
    {"Aston Martin", BT_OR_GB}, {"Jaguar", BT_OR_GB}, {"Land Rover", BT_OR_GB}, {"Lotus", BT_OR_GB}, {"McLaren", BT_OR_GB},
    {"Bentley", BT_OR_GB}, {"Rolls-Royce", BT_OR_GB}, {"Vauxhall", BT_OR_GB}, {"Ariel", BT_OR_GB}, {"Caterham", BT_OR_GB},
    {"Bowler", BT_OR_GB}, {"TVR", BT_OR_GB}, {"Noble", BT_OR_GB}, {"Radical", BT_OR_GB}, {"BAC", BT_OR_GB}, {"Morgan", BT_OR_GB},
    {"Austin-Healey", BT_OR_GB}, {"MG", BT_OR_GB}, {"Triumph", BT_OR_GB}, {"Jensen", BT_OR_GB}, {"Sunbeam", BT_OR_GB},
    {"Renault", BT_OR_FR}, {"Peugeot", BT_OR_FR}, {"Citroën", BT_OR_FR}, {"Citroen", BT_OR_FR}, {"Bugatti", BT_OR_FR}, {"Alpine", BT_OR_FR},
    {"Volvo", BT_OR_SE}, {"Koenigsegg", BT_OR_SE}, {"Zenvo", BT_OR_OTHER}, {"Holden", BT_OR_AU}, {"HSV", BT_OR_AU},
    {"KTM", BT_OR_OTHER}, {"Donkervoort", BT_OR_OTHER}, {"Hyundai", BT_OR_OTHER}, {"Kia", BT_OR_OTHER}, {"W Motors", BT_OR_OTHER},
};

int bt_car_origin(int i) {
    if (i < 0 || i >= (int)ts_car_count) return BT_OR_OTHER;
    for (size_t k = 0; k < sizeof(origins) / sizeof(origins[0]); ++k)
        if (!strcmp(origins[k].make, ts_cars[i].make)) return origins[k].origin;
    return BT_OR_OTHER;
}

const char *bt_origin_name(const BtCore *c, int o) {
    static const char *const de[BT_ORS] = {"JDM (Japan)", "Deutsche", "Italiener", "US-Cars", "Briten", "Franzosen", "Schweden", "Aussies", "Exoten"};
    static const char *const en[BT_ORS] = {"JDM (Japan)", "German", "Italian", "American", "British", "French", "Swedish", "Aussie", "Exotic"};
    return o >= 0 && o < BT_ORS ? (c->german ? de[o] : en[o]) : "?";
}

static const char *makes[96];
static int make_n = -1;
static void makes_setup(void) {
    if (make_n >= 0) return;
    make_n = 0;
    for (unsigned i = 0; i < ts_car_count; ++i) {
        const char *m = ts_cars[i].make;
        if (!m[0]) continue;
        int have = 0;
        for (int k = 0; k < make_n; ++k) have |= !strcmp(makes[k], m);
        if (!have && make_n < 96) makes[make_n++] = m;
    }
}
int bt_make_count(void) { return makes_setup(), make_n; }
const char *bt_make_name(int i) { return makes_setup(), i >= 0 && i < make_n ? makes[i] : "?"; }
int bt_make_of(int car) {
    makes_setup();
    if (car < 0 || car >= (int)ts_car_count) return -1;
    for (int k = 0; k < make_n; ++k)
        if (!strcmp(makes[k], ts_cars[car].make)) return k;
    return -1;
}

/* ------------------------------------------------------------------ levels */

static long long cum[BT_CAR_MAX_LEVEL + 2];
static void cum_setup(void) {
    if (cum[2]) return;
    for (int l = 1; l <= BT_CAR_MAX_LEVEL; ++l) cum[l + 1] = cum[l] + bt_car_xp_need(l);
}
long long bt_car_xp_need(int l) { return 40 + (long long)(12.0 * pow((double)(l < 1 ? 1 : l), 1.1) + 0.5); }
int bt_car_level_of(long long xp) {
    cum_setup();
    int lo = 1, hi = BT_CAR_MAX_LEVEL;
    while (lo < hi) {
        int m = (lo + hi + 1) / 2;
        if (xp >= cum[m]) lo = m;
        else hi = m - 1;
    }
    return lo;
}
int bt_car_level(const BtCarProf *p) { return p ? bt_car_level_of(p->xp) : 1; }
int bt_car_skill(const BtCarProf *p, int s) { return p && s >= 0 && s < BT_CAR_SKILLS ? bt_car_level_of(p->sxp[s]) : 1; }
long long bt_car_xp_at(int level) { return cum_setup(), level < 1 ? 0 : level > BT_CAR_MAX_LEVEL ? cum[BT_CAR_MAX_LEVEL] : cum[level]; }

const char *bt_car_skill_name(const BtCore *c, int s) {
    static const char *const de[BT_CAR_SKILLS] = {"Kurier", "Dealer", "Schmuggel", "Flucht", "Tempo", "Drift", "Ausdauer", "Tarnung", "VIP", "Gewerbe"};
    static const char *const en[BT_CAR_SKILLS] = {"Courier", "Dealer", "Smuggling", "Getaway", "Speed", "Drift", "Endurance", "Stealth", "VIP", "Business"};
    return s >= 0 && s < BT_CAR_SKILLS ? (c->german ? de[s] : en[s]) : "?";
}

BtCarProf *bt_prof(BtCore *c) { return c->odo_i >= 0 && c->odo_i < BT_ODO ? &c->v4.carp[c->odo_i] : NULL; }
const BtCarProf *bt_prof_c(const BtCore *c) { return c->odo_i >= 0 && c->odo_i < BT_ODO ? &c->v4.carp[c->odo_i] : NULL; }

/* ------------------------------------------------------------------ the car's talent tree */

static const struct {
    const char *de, *en, *wde, *wen;
} tal[BT_CAR_TAL] = {
    /* the smuggler */
    {"Doppelboden", "False floor", "+3 % Platz je Rang", "+3 % room per rank"},
    {"Graue Maus", "Grey mouse", "-2 % Heat je Rang", "-2 % heat per rank"},
    {"Kontrollprofi", "Checkpoint pro", "-2 % Heat je Rang", "-2 % heat per rank"},
    {"Gepolstert", "Padded", "-5 % Schaden an der Ware je Rang", "-5 % damage to the goods per rank"},
    {"Geisterwagen", "Ghost car", "-1,5 % Heat, +1 % XP je Rang", "-1.5 % heat, +1 % XP per rank"},
    /* the runner */
    {"Fluchttuning", "Getaway tune", "-3 % Fluchtabstand je Rang", "-3 % escape gap per rank"},
    {"Abschüttler", "Shaker", "Polizei -1 % langsamer je Rang", "Police 1 % slower per rank"},
    {"Bleifuß-Nerven", "Lead-foot nerves", "-2 % Heat beim Rasen je Rang", "-2 % speeding heat per rank"},
    {"Langstrecke", "Long haul", "+2 % Zeitlimit je Rang", "+2 % time limit per rank"},
    {"Unaufhaltsam", "Unstoppable", "-2 % Fluchtabstand je Rang", "-2 % escape gap per rank"},
    /* the dealer */
    {"Kundenliebling", "Buyers' darling", "+2 % Lohn je Rang", "+2 % pay per rank"},
    {"Ruf auf der Straße", "Street rep", "+2 % XP je Rang", "+2 % XP per rank"},
    {"Premium-Service", "Premium service", "+3 % Lohn bei VIPs je Rang", "+3 % VIP pay per rank"},
    {"Stammkundschaft", "Regulars", "+1,5 % Lohn je Rang", "+1.5 % pay per rank"},
    {"Goldgrube", "Gold mine", "+2 % Lohn je Rang", "+2 % pay per rank"},
    /* the courier */
    {"Pünktlich", "On time", "+3 % Zeitlimit je Rang", "+3 % time limit per rank"},
    {"Lieferprofi", "Delivery pro", "+4 % Lohn bei legalen Jobs je Rang", "+4 % legal pay per rank"},
    {"Taxameter", "Taximeter", "+3 % Lohn bei Fahrgästen je Rang", "+3 % passenger pay per rank"},
    {"Warmhaltebox", "Hot box", "+2 % Zeit, -3 % Schaden je Rang", "+2 % time, -3 % damage per rank"},
    {"Allrounder", "All-rounder", "+3 % Auto-XP je Rang", "+3 % car XP per rank"},
};
const char *bt_car_tal_name(const BtCore *c, int t) { return t >= 0 && t < BT_CAR_TAL ? (c->german ? tal[t].de : tal[t].en) : "?"; }
const char *bt_car_tal_what(const BtCore *c, int t) { return t >= 0 && t < BT_CAR_TAL ? (c->german ? tal[t].wde : tal[t].wen) : ""; }
int bt_car_tal_req(int t) { return 1 + (t % 5) * 40; }
int bt_car_tal(const BtCore *c, int t) {
    const BtCarProf *p = bt_prof_c(c);
    return p && t >= 0 && t < BT_CAR_TAL ? p->tal[t] : 0;
}
int bt_car_tal_points(const BtCarProf *p) {
    if (!p) return 0;
    int spent = 0;
    for (int t = 0; t < BT_CAR_TAL; ++t) spent += p->tal[t];
    return bt_car_level(p) / 5 + p->bonus_pts - spent;
}

/* the multipliers the car's talents and the level give */
float bt_v4_capacity_mult(const BtCore *c) { return 1.0f + 0.03f * (float)bt_car_tal(c, 0); }
float bt_v4_heat_mult(const BtCore *c) {
    float m = 1.0f - 0.02f * (float)(bt_car_tal(c, 1) + bt_car_tal(c, 2) + bt_car_tal(c, 7)) - 0.015f * (float)bt_car_tal(c, 4);
    const BtCarProf *p = bt_prof_c(c);
    m *= 1.0f - 0.0002f * (float)bt_car_skill(p, BT_CS_STEALTH); /* up to -20 % at stealth 1000 */
    if (c->active && (c->job.mods & BT_MOD_SILENT)) m *= 1.8f;
    if (c->active && (c->job.mods & BT_MOD_PATROL)) m *= 1.3f;
    return m < 0.3f ? 0.3f : m;
}
float bt_v4_escape_mult(const BtCore *c) {
    const BtCarProf *p = bt_prof_c(c);
    float m = 1.0f - 0.03f * (float)bt_car_tal(c, 5) - 0.02f * (float)bt_car_tal(c, 9) - 0.0002f * (float)bt_car_skill(p, BT_CS_ESCAPE);
    m *= 1.0f + 0.12f * (c->wanted > 1.0f ? c->wanted - 1.0f : 0.0f); /* 4.0: more stars, harder */
    return m < 0.35f ? 0.35f : m;
}
float bt_v4_time_mult(const BtCore *c) {
    float m = 1.0f + 0.02f * (float)bt_car_tal(c, 8) + 0.03f * (float)bt_car_tal(c, 15) + 0.02f * (float)bt_car_tal(c, 18);
    return m;
}
float bt_v4_pay_mult(const BtCore *c, const BtOffer *o) {
    float m = 1.0f + 0.02f * (float)(bt_car_tal(c, 10) + bt_car_tal(c, 14)) + 0.015f * (float)bt_car_tal(c, 13);
    if (o->kind == BT_JOB_VIP || o->kind == BT_JOB_PARTY || o->kind == BT_JOB_LIMO) m += 0.03f * (float)bt_car_tal(c, 12);
    if (bt_kind_is_legal(o->kind)) m += 0.04f * (float)bt_car_tal(c, 16);
    if (o->kind == BT_JOB_TAXI || o->kind == BT_JOB_LIMO) m += 0.03f * (float)bt_car_tal(c, 17);
    m *= 1.0f + 0.002f * (float)(c->level - 1 < 999 ? c->level - 1 : 999); /* 4.0: every level a little more reputation */
    static const float req_bonus[BT_RQS] = {1.0f, 1.25f, 1.6f, 1.1f, 1.15f, 1.1f, 1.2f, 1.3f, 1.35f, 1.15f, 1.1f};
    if (o->req > 0 && o->req < BT_RQS) m *= req_bonus[o->req];
    if (o->mods & BT_MOD_TIGHT) m *= 1.35f;
    if (o->mods & BT_MOD_BOMB) m *= 1.3f;
    if (o->mods & BT_MOD_FRAGILE) m *= 1.25f;
    if (o->mods & BT_MOD_SILENT) m *= 1.2f;
    if (o->mods & BT_MOD_PATROL) m *= 1.25f;
    if (o->mods & BT_MOD_NIGHTOWL) m *= 1.2f;
    return m;
}

/* ------------------------------------------------------------------ XP for the car */

static void car_level_up(BtCore *c, int was, int now) {
    char t[64], x[TS_TEXT];
    snprintf(t, sizeof(t), "%s %d", T(c, "AUTO-LEVEL", "CAR LEVEL"), now);
    int pts = now / 5 - was / 5;
    snprintf(x, sizeof(x), "%.60s%s", c->car_name, pts > 0 ? T(c, " · +1 Talentpunkt fürs Auto", " · +1 talent point for the car") : "");
    bt_toast(c, TS_ICON_TROPHY, 0, t, x);
}

void bt_car_gain(BtCore *c, int skill, long long xp) {
    BtCarProf *p = bt_prof(c);
    if (!p || xp <= 0) return;
    xp = (long long)((double)xp * (1.0 + 0.03 * bt_car_tal(c, 19)));
    int was = bt_car_level(p);
    if (skill >= 0 && skill < BT_CAR_SKILLS) {
        int sw = bt_car_skill(p, skill);
        p->sxp[skill] += xp;
        int sn = bt_car_skill(p, skill);
        if (sn > sw && sn % 25 == 0) {
            char t[64], x[TS_TEXT];
            snprintf(t, sizeof(t), "%s %d", bt_car_skill_name(c, skill), sn);
            snprintf(x, sizeof(x), "%.60s · %s", c->car_name, T(c, "neue Aufträge mit diesem Auto", "new jobs with this car"));
            bt_toast(c, TS_ICON_TROPHY, 0, t, x);
        }
    }
    p->xp += xp;
    int now = bt_car_level(p);
    if (now > was && (now <= 10 || now % 5 == 0)) car_level_up(c, was, now);
}

/* the telemetry talents of fh2_telemetrie.html: each tier reached once gives the car 25 XP and the boss 10 */
static const float tree_val[6][6] = {{100, 150, 200, 250, 300, 350},
                                      {5000, 25000, 100000, 250000, 500000, 1000000},
                                      {0.6f, 0.9f, 1.2f, 1.6f, 2.0f, 0},
                                      {20, 35, 50, 65, 80, 0},
                                      {0.2f, 0.35f, 0.5f, 0.7f, 0.9f, 0},
                                      {0.3f, 0.6f, 0.9f, 1.2f, 1.5f, 0}};
static const char *const tree_de[6][6] = {{"Stadttempo", "Landstraße", "Autobahn-Held", "Highspeed", "Dreihunderter", "Schallnah"},
                                          {"Eingefahren", "Eingespielt", "Vertraut", "Stammwagen", "Langstreckenheld", "Tausender"},
                                          {"Kurvenlage", "Sicher in der Kurve", "Klebt am Asphalt", "Rennreifen-Gefühl", "Achterbahn", ""},
                                          {"Rutscher", "Quersteher", "Driftkönig", "Seitwärts-Profi", "Fast rückwärts", ""},
                                          {"Spurt", "Kickstart", "Beschleuniger", "Druck im Rücken", "Katapult", ""},
                                          {"Sanft", "Bremsbereit", "Ankerwurf", "Vollbremsung", "Wand aus Luft", ""}};
static const char *const tree_en[6][6] = {{"City pace", "Country road", "Motorway hero", "High speed", "Three hundred", "Near sonic"},
                                          {"Run in", "Settled", "Familiar", "Regular", "Long-haul hero", "Thousander"},
                                          {"Cornering", "Sure in bends", "Glued down", "Race-tyre feel", "Rollercoaster", ""},
                                          {"Slider", "Sideways", "Drift king", "Sideways pro", "Nearly backwards", ""},
                                          {"Sprint", "Kickstart", "Accelerator", "Pushed back", "Catapult", ""},
                                          {"Gentle", "Brake-ready", "Anchor drop", "Full stop", "Wall of air", ""}};
int bt_tree_nodes(int branch) { return branch <= 1 ? 6 : 5; }
const char *bt_tree_name(const BtCore *c, int b, int k) { return c->german ? tree_de[b][k] : tree_en[b][k]; }
float bt_tree_value(const BtCore *c, int odo, int b) {
    const BtTele *s = &c->tele[odo];
    switch (b) {
    case 0: return s->top;
    case 1: return (float)c->odo[odo].metres;
    case 2: return s->gt;
    case 3: return s->dm;
    case 4: return s->gl;
    default: return s->gb;
    }
}
float bt_tree_need(int b, int k) { return tree_val[b][k]; }

static void tree_check(BtCore *c) {
    BtCarProf *p = bt_prof(c);
    if (!p) return;
    for (int b = 0, bit = 0; b < 6; ++b)
        for (int k = 0; k < bt_tree_nodes(b); ++k, ++bit) {
            if (p->tele_nodes >> bit & 1u) continue;
            if (bt_tree_value(c, c->odo_i, b) < tree_val[b][k]) continue;
            p->tele_nodes |= 1u << bit;
            bt_car_gain(c, b == 0 ? BT_CS_SPEED : b == 1 ? BT_CS_DISTANCE : b == 3 ? BT_CS_DRIFT : -1, 25);
            char t[64];
            snprintf(t, sizeof(t), "%s: %s", T(c, "Fahrtalent", "Driving talent"), bt_tree_name(c, b, k));
            bt_toast(c, TS_ICON_TROPHY, 0, t, c->car_name);
            bt_gain_xp(c, 10);
        }
}

/* ------------------------------------------------------------------ what the kilometres are for */

int bt_tm_now(const BtCore *c) {
    if (c->v4.on_foot) return BT_TM_FOOT;
    if (!c->active) return BT_TM_FREE;
    if (c->stage == BT_STAGE_CHASE) return BT_TM_FLIGHT;
    return c->job.mode == BT_MODE_LEGAL || bt_job_legal(c) ? BT_TM_LEGAL : BT_TM_ILLEGAL;
}
const char *bt_tm_name(const BtCore *c, int m) {
    static const char *const de[BT_TMODES] = {"freie Fahrt", "Drogen-Job", "legaler Job", "Flucht", "zu Fuß"};
    static const char *const en[BT_TMODES] = {"free roam", "drug job", "legal job", "on the run", "on foot"};
    static const char *const csv[BT_TMODES] = {"free", "drugs", "legal", "flight", "foot"};
    if (m < 0 || m >= BT_TMODES) return "";
    return c ? (c->german ? de[m] : en[m]) : csv[m];
}

/* ------------------------------------------------------------------ records (Gripline's) and the skills' driving XP */

static void record(BtCore *c, int r, float v, int lower_better) {
    BtCarProf *p = bt_prof(c);
    if (!p || v <= 0.0f) return;
    static const char *const de[BT_RECS] = {"0-100 km/h", "0-200 km/h", "Viertelmeile", "Viertelmeile Endtempo", "Bremsweg 100-0", "Höchsttempo"};
    static const char *const en[BT_RECS] = {"0-100 km/h", "0-200 km/h", "Quarter mile", "Quarter mile speed", "Braking 100-0", "Top speed"};
    int better = p->rec[r] <= 0.0f || (lower_better ? v < p->rec[r] - 0.005f : v > p->rec[r] + 0.05f);
    if (!better) return;
    int first = p->rec[r] <= 0.0f;
    p->rec[r] = v;
    int global = c->v4.grec[r] <= 0.0f || (lower_better ? v < c->v4.grec[r] : v > c->v4.grec[r]);
    if (global) c->v4.grec[r] = v, c->v4.grec_car[r] = (short)c->odo_i;
    if (r == BT_REC_TOP && !global) return; /* top speed: only an all-time record is worth a card */
    char t[64], x[TS_TEXT];
    snprintf(t, sizeof(t), "%s%s", global ? T(c, "NEUER REKORD: ", "NEW RECORD: ") : first ? "" : T(c, "Bestwert: ", "Best: "), c->german ? de[r] : en[r]);
    if (r == BT_REC_BRAKE) snprintf(x, sizeof(x), "%.1f m · %.60s", (double)v, c->car_name);
    else if (r == BT_REC_QM_KMH || r == BT_REC_TOP) snprintf(x, sizeof(x), "%.0f km/h · %.60s", (double)v, c->car_name);
    else snprintf(x, sizeof(x), "%.2f s · %.60s", (double)v, c->car_name);
    if (!first || global) bt_toast(c, TS_ICON_TROPHY, 0, t, x);
    if (global) bt_car_gain(c, BT_CS_SPEED, 60);
}

static void records_step(BtCore *c, double dt) {
    BtV4 *v = &c->v4;
    float kmh = c->speed * 3.6f;
    static double metres; /* along the way for the runs (any car) */
    metres += c->speed * dt;
    if (kmh < 1.0f) {
        v->r_from0 = 1, v->r_t0 = c->t, v->r_m0 = (float)metres;
        v->r_got100 = v->r_got200 = v->r_gotqm = 0;
    } else if (v->r_from0) {
        double el = c->t - v->r_t0;
        if (c->acc_long < -3.0f || el > 60.0) v->r_from0 = 0; /* braked: the run is over */
        if (!v->r_got100 && kmh >= 100.0f) v->r_got100 = 1, record(c, BT_REC_0_100, (float)el, 1);
        if (!v->r_got200 && kmh >= 200.0f) v->r_got200 = 1, record(c, BT_REC_0_200, (float)el, 1);
        if (!v->r_gotqm && metres - v->r_m0 >= 402.34) {
            v->r_gotqm = 1;
            record(c, BT_REC_QM, (float)el, 1);
            record(c, BT_REC_QM_KMH, kmh, 0);
        }
    }
    /* braking from 100 */
    if (!v->brake_on && kmh >= 99.0f && kmh <= 103.0f && c->acc_long < -5.0f) v->brake_on = 1, v->brake_m = (float)metres;
    if (v->brake_on) {
        if (c->acc_long > -1.5f && kmh > 3.0f) v->brake_on = 0;
        else if (kmh < 1.0f) {
            v->brake_on = 0;
            float d = (float)metres - v->brake_m;
            if (d > 5.0f && d < 200.0f) record(c, BT_REC_BRAKE, d, 1);
        }
    }
    BtCarProf *p = bt_prof(c);
    if (p && c->odo_i >= 0 && c->tele[c->odo_i].top > p->rec[BT_REC_TOP] + 1.0f && c->tele[c->odo_i].top > 120.0f) record(c, BT_REC_TOP, c->tele[c->odo_i].top, 0);
}

/* ------------------------------------------------------------------ every step */

static int prev_crashes;
void bt_v4_cars_step(BtCore *c, double dt) {
    if (!c->car_ok || dt <= 0.0 || dt > 1.0) return;
    BtV4 *v = &c->v4;
    BtCarProf *p = bt_prof(c);
    int m = bt_tm_now(c);
    v->mode_now = m;
    float d = c->speed * (float)dt;
    v->tmode_m[m] += d;
    v->tmode_s[m] += dt;
    if (p) {
        p->mode_m[m] += d, p->mode_s[m] += (float)dt;
        if (c->active && c->heat > p->max_heat) p->max_heat = c->heat;
        if (c->wanted > p->max_stars) p->max_stars = c->wanted;
    }
    if (c->wanted > v->stars_max) v->stars_max = c->wanted;
    records_step(c, dt);
    /* the driving skills */
    v->km_acc += d;
    if (v->km_acc >= 1000.0f) v->km_acc -= 1000.0f, bt_car_gain(c, BT_CS_DISTANCE, 10);
    if (c->speed * 3.6f >= 150.0f) v->fast_s += dt;
    if (v->fast_s >= 5.0) v->fast_s -= 5.0, bt_car_gain(c, BT_CS_SPEED, 10);
    if (c->drift_deg >= 15.0f && c->speed > 11.0f) v->drift_s += dt;
    if (v->drift_s >= 3.0) v->drift_s -= 3.0, bt_car_gain(c, BT_CS_DRIFT, 9);
    if (m == BT_TM_FLIGHT) {
        static double fl;
        fl += dt;
        if (fl >= 10.0) fl -= 10.0, bt_car_gain(c, BT_CS_ESCAPE, 8);
    }
    /* the challenges */
    if (c->active && c->stage == BT_STAGE_DROP) {
        if ((c->job.mods & BT_MOD_BOMB) && c->t - c->stage_t > 20.0 && c->speed * 3.6f < 60.0f) {
            c->quality -= (float)(6.0 * dt);
            if (c->quality < 20.0f) c->quality = 20.0f;
        }
        if ((c->job.mods & BT_MOD_FRAGILE) && c->crashes > prev_crashes) {
            c->quality -= 25.0f;
            if (c->quality < 20.0f) c->quality = 20.0f;
            bt_toast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Zerbrechlich!", "Fragile!"), T(c, "Das hat geknirscht. Die Ware leidet.", "That crunched. The goods suffer."));
        }
    }
    if (p && c->crashes > prev_crashes) p->crashes += c->crashes - prev_crashes;
    prev_crashes = c->crashes;
    static double tree_t;
    if (c->t - tree_t > 2.0) tree_t = c->t, tree_check(c);
}

/* ------------------------------------------------------------------ the car a job needs */

static int car_matches(const BtCore *c, int req, int v1, int v2) {
    int i = c->car_index;
    if (i < 0) return req == BT_RQ_NONE;
    int pc = bt_car_class(i);
    switch (req) {
    case BT_RQ_NONE: return 1;
    case BT_RQ_MAKE: return bt_make_of(i) == v1;
    case BT_RQ_MODEL: return i == v1 || (v1 >= 0 && v1 < (int)ts_car_count && !strcmp(ts_cars[i].make, ts_cars[v1].make) && !strcmp(ts_cars[i].model, ts_cars[v1].model) && ts_cars[i].year == ts_cars[v1].year);
    case BT_RQ_GROUP: return c->car_group == v1;
    case BT_RQ_CLASS: return pc >= v1;
    case BT_RQ_CLASS_MAX: return pc <= v1;
    case BT_RQ_ORIGIN: return bt_car_origin(i) == v1;
    case BT_RQ_GROUP_CLASS: return c->car_group == v1 && pc >= v2;
    case BT_RQ_ORIGIN_CLASS: return bt_car_origin(i) == v1 && pc >= v2;
    case BT_RQ_OPEN: return ts_cars[i].open_top;
    case BT_RQ_VAN: return c->car_kind == TS_CAR_VAN || c->car_kind == TS_CAR_BUS;
    default: return 1;
    }
}

void bt_v4_req_text(const BtCore *c, const BtOffer *o, char *out, size_t size) {
    out[0] = 0;
    size_t n = 0;
#define ADD(...) n += (size_t)snprintf(out + n, n < size ? size - n : 0, __VA_ARGS__)
    switch (o->req) {
    case BT_RQ_MAKE: ADD("%s %s", T(c, "nur", "only"), bt_make_name(o->req_val)); break;
    case BT_RQ_MODEL: {
        char lab[64];
        bt_car_label(o->req_val >= 0 && o->req_val < (int)ts_car_count ? ts_cars[o->req_val].media : "", lab, sizeof(lab));
        ADD("%s: %.50s", T(c, "genau", "exactly"), lab);
        break;
    }
    case BT_RQ_GROUP: ADD("%s %s", T(c, "nur", "only"), ts_group_name(o->req_val, c->german)); break;
    case BT_RQ_CLASS: ADD("%s %s+", T(c, "Klasse", "Class"), bt_pc_name(o->req_val)); break;
    case BT_RQ_CLASS_MAX: ADD("%s %s %s", T(c, "höchstens", "at most"), T(c, "Klasse", "class"), bt_pc_name(o->req_val)); break;
    case BT_RQ_ORIGIN: ADD("%s %s", T(c, "nur", "only"), bt_origin_name(c, o->req_val)); break;
    case BT_RQ_GROUP_CLASS: ADD("%s · %s+", ts_group_name(o->req_val, c->german), bt_pc_name(o->req_val2)); break;
    case BT_RQ_ORIGIN_CLASS: ADD("%s · %s+", bt_origin_name(c, o->req_val), bt_pc_name(o->req_val2)); break;
    case BT_RQ_OPEN: ADD("%s", T(c, "nur offen (Cabrio, Roadster)", "open cars only")); break;
    case BT_RQ_VAN: ADD("%s", T(c, "nur Transporter", "vans only")); break;
    default: break;
    }
    if (o->req_lvl > 1) ADD("%s%s %d", n ? " · " : "", T(c, "Auto-Lv", "car Lv"), o->req_lvl);
    if (o->req_skill_lvl > 1) ADD("%s%s %d", n ? " · " : "", bt_car_skill_name(c, o->req_skill), o->req_skill_lvl);
    static const char *const mde[BT_MODS] = {"zerbrechlich", "Bombe (über 60)", "leise", "knapp", "Streifen", "Nachtschicht"};
    static const char *const men[BT_MODS] = {"fragile", "bomb (over 60)", "silent", "tight", "patrols", "night shift"};
    for (int k = 0; k < BT_MODS; ++k)
        if (o->mods >> k & 1) ADD("%s%s", n ? " · " : "", c->german ? mde[k] : men[k]);
#undef ADD
}

int bt_v4_car_ok(const BtCore *c, const BtOffer *o, char *why, size_t size) {
    if (why && size) why[0] = 0;
    if (!car_matches(c, o->req, o->req_val, o->req_val2)) {
        if (why) {
            char r[96];
            BtOffer only = *o;
            only.req_lvl = only.req_skill_lvl = 0, only.mods = 0;
            bt_v4_req_text(c, &only, r, sizeof(r));
            snprintf(why, size, "%s", r);
        }
        return 0;
    }
    const BtCarProf *p = bt_prof_c(c);
    if (o->req_lvl > 1 && bt_car_level(p) < o->req_lvl) {
        if (why) snprintf(why, size, T(c, "Dieses Auto braucht Level %d (hat %d).", "This car needs level %d (has %d)."), o->req_lvl, bt_car_level(p));
        return 0;
    }
    if (o->req_skill_lvl > 1 && bt_car_skill(p, o->req_skill) < o->req_skill_lvl) {
        if (why)
            snprintf(why, size, T(c, "Auto braucht %s %d (hat %d).", "The car needs %s %d (has %d)."), bt_car_skill_name(c, o->req_skill), o->req_skill_lvl,
                     bt_car_skill(p, o->req_skill));
        return 0;
    }
    return 1;
}

/* a random requirement fitting the player's level; must_fit: the car you sit in has to meet it */
static void pick_req(BtCore *c, BtOffer *o, int must_fit) {
    int L = c->level, tries = 12;
    while (tries--) {
        int r = BT_RQ_NONE, v1 = 0, v2 = 0;
        int roll = bt_rnd_below(c, 100);
        if (L >= 45 && roll < 10) {
            r = BT_RQ_MODEL;
            if (c->odo_n > 0 && bt_rnd_below(c, 10) < 7) { /* a car you have driven */
                const TsCarInfo *k = ts_car_find(c->odo[bt_rnd_below(c, c->odo_n)].media);
                v1 = k ? (int)(k - ts_cars) : bt_rnd_below(c, (int)ts_car_count);
            } else v1 = bt_rnd_below(c, (int)ts_car_count);
        } else if (L >= 30 && roll < 30) {
            if (bt_rnd_below(c, 2)) r = BT_RQ_GROUP_CLASS, v1 = bt_rnd_below(c, TS_GROUP_BUS), v2 = bt_rnd_below(c, 5);
            else r = BT_RQ_ORIGIN_CLASS, v1 = bt_rnd_below(c, BT_OR_OTHER), v2 = bt_rnd_below(c, 5);
        } else if (L >= 20 && roll < 45) r = BT_RQ_MAKE, v1 = bt_rnd_below(c, bt_make_count());
        else if (L >= 12 && roll < 65) {
            int q = bt_rnd_below(c, 4);
            r = q == 0 ? BT_RQ_OPEN : q == 1 ? BT_RQ_CLASS_MAX : BT_RQ_ORIGIN;
            v1 = r == BT_RQ_CLASS_MAX ? BT_PC_C + bt_rnd_below(c, 2) : bt_rnd_below(c, BT_OR_OTHER);
        } else {
            r = bt_rnd_below(c, 2) ? BT_RQ_GROUP : BT_RQ_CLASS;
            v1 = r == BT_RQ_GROUP ? bt_rnd_below(c, TS_GROUP_BUS) : bt_rnd_below(c, L >= 25 ? 6 : 4);
        }
        if (must_fit && !car_matches(c, r, v1, v2)) continue;
        o->req = r, o->req_val = v1, o->req_val2 = v2;
        return;
    }
}

void bt_v4_offer(BtCore *c, BtOffer *o, int must_fit) {
    int L = c->level;
    /* the kinds that need a certain car anyway */
    if (o->kind == BT_JOB_JDM) o->req = BT_RQ_ORIGIN, o->req_val = BT_OR_JP;
    else if (o->kind == BT_JOB_PARCEL) o->req = BT_RQ_VAN;
    else if (o->kind == BT_JOB_LIMO) o->req = BT_RQ_GROUP, o->req_val = TS_GROUP_SALOON;
    else if (L >= 5 && bt_rnd_unit(c) < 0.25f + (L > 500 ? 0.5f : (float)L / 1000.0f)) pick_req(c, o, must_fit);
    /* the car's own level and skill: the bigger jobs only with a car that has done it before */
    if (L >= 8) {
        int skill = o->kind == BT_JOB_CARTEL || o->kind == BT_JOB_BULK || o->kind == BT_JOB_LONG ? BT_CS_SMUGGLE
                    : o->kind == BT_JOB_HUNTED ? BT_CS_ESCAPE
                    : o->kind == BT_JOB_VIP || o->kind == BT_JOB_PARTY || o->kind == BT_JOB_LIMO ? BT_CS_VIP
                    : o->kind == BT_JOB_RUSH || o->kind == BT_JOB_EXPRESS || o->kind == BT_JOB_HOTSHOT ? BT_CS_SPEED
                    : bt_kind_is_legal(o->kind) ? BT_CS_BUSINESS : BT_CS_DEALER;
        int want = L / 6;
        if (o->kind == BT_JOB_CARTEL) want = L / 3;
        const BtCarProf *p = bt_prof_c(c);
        if (bt_rnd_below(c, 3) == 0 && want > 1) {
            o->req_skill = skill;
            o->req_skill_lvl = want;
            if (must_fit && bt_car_skill(p, skill) < want) o->req_skill_lvl = bt_car_skill(p, skill);
        }
        if (bt_rnd_below(c, 4) == 0) {
            o->req_lvl = L / 4;
            if (must_fit && bt_car_level(p) < o->req_lvl) o->req_lvl = bt_car_level(p);
        }
        if (o->req_lvl <= 1) o->req_lvl = 0;
        if (o->req_skill_lvl <= 1) o->req_skill_lvl = 0;
    }
    /* challenges */
    static const int mod_level[BT_MODS] = {7, 14, 21, 28, 35, 50};
    if (L >= 7 && !bt_job_legal(c) && bt_rnd_below(c, 4) == 0) {
        int k = bt_rnd_below(c, BT_MODS);
        if (L >= mod_level[k] && !((k == 1 || k == 3) && (o->kind == BT_JOB_BULK || o->kind == BT_JOB_CARTEL))) o->mods |= 1 << k;
        if (o->mods & BT_MOD_TIGHT) o->limit_s *= 0.7f;
    }
    if (bt_kind_is_legal(o->kind)) o->mods &= BT_MOD_FRAGILE | BT_MOD_TIGHT;
    o->limit_s *= bt_v4_time_mult(c);
    o->pay = (int)((float)o->pay * bt_v4_pay_mult(c, o) / 50.0f + 0.5f) * 50;
}

/* ------------------------------------------------------------------ the job's car */

void bt_v4_job_begin(BtCore *c) { snprintf(c->v4.job_car, sizeof(c->v4.job_car), "%s", c->car_media); }

void bt_v4_car_changed(BtCore *c) {
    if (!c->active || !c->car_media[0] || !strcmp(c->v4.job_car, c->car_media)) return;
    char why[128];
    int ok = bt_v4_car_ok(c, &c->job, why, sizeof(why));
    unsigned need = bt_kinds[c->job.kind].cars;
    if (ok && need && (c->car_group < 0 || !(need >> c->car_group & 1u))) ok = 0, snprintf(why, sizeof(why), "%s", T(c, "falsche Fahrzeugart", "wrong kind of car"));
    if (ok && c->job.mode == BT_MODE_CONTRACT && !bt_client_ok(c, c->job.ctype)) ok = 0, snprintf(why, sizeof(why), "%s", T(c, "der Kunde will so ein Auto nicht", "the buyer won't take this car"));
    if (ok && bt_carrying(c) && c->job.grams > bt_capacity(c)) ok = 0, snprintf(why, sizeof(why), "%s", T(c, "die Ware passt nicht rein", "the goods won't fit"));
    if (ok) {
        snprintf(c->v4.job_car, sizeof(c->v4.job_car), "%s", c->car_media);
        bt_toast(c, TS_ICON_NONE, TS_SOUND_TICK, T(c, "Auto gewechselt", "Car switched"), T(c, "Passt zum Auftrag. Weiter geht's.", "It fits the job. Carry on."));
        return;
    }
    const TsCarInfo *old = ts_car_find(c->v4.job_car);
    (void)old;
    BtCarProf *p = c->odo_i >= 0 ? &c->v4.carp[c->odo_i] : NULL;
    (void)p;
    c->v4.car_fails++;
    char text[TS_TEXT];
    snprintf(text, sizeof(text), "%s: %.100s", T(c, "Das neue Auto passt nicht", "The new car doesn't fit"), why);
    bt_fail_job(c, T(c, "Auftrag gescheitert", "Job failed"), text);
}

void bt_v4_job_end(BtCore *c, int result) {
    BtCarProf *p = bt_prof(c);
    if (!p) return;
    const BtOffer *o = &c->job;
    int ok = result == BT_LOG_DONE || result == BT_LOG_PART;
    if (result == BT_LOG_BUSTED) p->busts++;
    if (!ok) {
        if (result != BT_LOG_BUSTED) p->jobs_fail++;
        return;
    }
    int legal = o->mode == BT_MODE_LEGAL || bt_job_legal(c);
    if (legal) p->jobs_leg++, c->v4.legal_done++;
    else p->jobs_ill++;
    p->earned += c->job_pay;
    long long xp = c->job.xp > 0 ? c->job.xp : 50;
    bt_car_gain(c, BT_CS_COURIER, xp / 2);
    if (o->mode == BT_MODE_LEGAL) bt_car_gain(c, BT_CS_BUSINESS, xp);
    else if (o->mode == BT_MODE_TRANSFER || o->kind == BT_JOB_BULK || o->kind == BT_JOB_CARTEL || o->kind == BT_JOB_LONG) bt_car_gain(c, BT_CS_SMUGGLE, xp);
    else bt_car_gain(c, BT_CS_DEALER, xp);
    if (o->kind == BT_JOB_VIP || o->kind == BT_JOB_PARTY || o->kind == BT_JOB_LIMO) bt_car_gain(c, BT_CS_VIP, xp);
    if (c->heat_max < 25.0f && !legal) bt_car_gain(c, BT_CS_STEALTH, xp);
    if (c->escapes > 0 && c->chase_extra > 0.0) bt_car_gain(c, BT_CS_ESCAPE, 40);
}
