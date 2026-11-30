/* Blow Taxi: the courier game (see blow.h). The game's state and rules: offers, the job's stages, the heat,
   checkpoints and patrols, the chase, XP and levels, the shop. What the phone shows is in blow_hud.c. */
#include "blow_internal.h"
#include "map.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

/* ------------------------------------------------------------------ the tables */

/* 3.0: the goods table lives in chem.c (with formulas and descriptions) */

#define G(x) (1u << TS_GROUP_##x)
const BtJobKind bt_kinds[BT_JOB_KINDS] = {
    /* de, en, level, pay, xp, heat, amount, avg m/s, cars */
    {"Lieferung", "Delivery", 1, 1.00f, 1.00f, 1.00f, 1.0f, 14.0f, 0},
    {"Eilauftrag", "Express", 3, 1.70f, 1.40f, 0.80f, 0.6f, 21.0f, G(SPORTS) | G(SUPER) | G(HATCH)},
    {"Tour", "Tour", 4, 1.30f, 1.30f, 1.00f, 1.6f, 13.0f, 0},
    {"Fernlieferung", "Long haul", 6, 1.25f, 1.50f, 1.00f, 1.3f, 17.0f, 0},
    {"Großlieferung", "Bulk load", 8, 1.50f, 1.60f, 1.15f, 18.0f, 12.0f, 0},
    {"Promi-Lieferung", "Celebrity drop", 10, 2.40f, 1.70f, 1.30f, 0.5f, 14.0f, G(SALOON) | G(SUPER) | G(CLASSIC)},
    {"Kartell-Deal", "Cartel deal", 25, 2.20f, 2.50f, 1.25f, 30.0f, 13.0f, 0},
    /* 3.0: full throttle */
    {"Eilauftrag gegen die Uhr", "Rush job", 4, 1.55f, 1.45f, 0.70f, 0.7f, 24.0f, 0},
    {"Heiße Ware", "Hot goods", 10, 1.90f, 1.70f, 0.90f, 0.8f, 22.0f, 0},
    {"Gejagt", "Hunted", 16, 2.60f, 2.20f, 1.00f, 1.0f, 18.0f, 0},
    {"VIP-Party", "VIP party", 12, 2.00f, 1.80f, 1.10f, 0.6f, 14.0f, G(SALOON) | G(SUPER) | G(CLASSIC) | G(SPORTS)},
    /* 4.0: legal jobs, the dead drop */
    {"Taxifahrt", "Taxi ride", 2, 0.80f, 0.90f, 0.00f, 1.0f, 13.0f, G(SMALL) | G(HATCH) | G(SALOON) | G(SPORTS) | G(OFFROAD) | G(CLASSIC)},
    {"Lieferrunde", "Delivery round", 1, 0.70f, 0.85f, 0.00f, 1.0f, 11.0f, 0},
    {"Essenslieferung", "Food delivery", 2, 0.85f, 0.90f, 0.00f, 1.0f, 15.0f, 0},
    {"Paketdienst", "Parcel run", 5, 1.00f, 1.00f, 0.00f, 1.0f, 12.0f, 0},
    {"JDM-Treffen", "JDM meet", 9, 1.20f, 1.20f, 0.00f, 1.0f, 17.0f, 0},
    {"Chauffeur", "Chauffeur", 14, 1.40f, 1.20f, 0.00f, 1.0f, 13.0f, G(SALOON) | G(SUPER) | G(CLASSIC)},
    {"Toter Briefkasten", "Dead drop", 7, 1.35f, 1.40f, 0.85f, 0.8f, 14.0f, 0},
};
#undef G

/* fictional nicknames */
const BtContact bt_contacts[BT_CONTACTS] = {
    {"Mama Lucia", 1}, {"Der Professor", 1}, {"Tito", 1}, {"Die Gräfin", 1}, {"Big Mo", 1}, {"Sergej", 1}, {"Hector", 1}, {"Nonna", 1},
    {"Kalle", 0}, {"Snoopy", 0}, {"Rico", 0}, {"Fräulein Rosa", 0}, {"Doc", 0}, {"Jojo", 0}, {"Lucky", 0}, {"Bruno", 0},
    {"Zigzag", 0}, {"Die Zwillinge", 0}, {"Kapitän", 0}, {"Nico", 0}, {"Fifi", 0}, {"Monsieur Paul", 0}, {"Ali", 0}, {"Diva", 0},
};
#define SUPPLIERS 8

/* room for goods by the car's group, grams (a hiding place, not the whole boot) */
static const int group_room[TS_GROUPS] = {1500, 2000, 3500, 1200, 800, 2000, 9000, 25000};
/* how much a car stands out */
static const float group_stealth[TS_GROUPS] = {0.80f, 1.00f, 0.90f, 1.20f, 1.50f, 1.10f, 0.95f, 1.25f};

static const struct {
    const char *de, *en, *what_de, *what_en;
    int level;
    long long cost;
} shop_items[BT_UPGRADES] = {
    {"Polizeiscanner", "Police scanner", "Zeigt alle Kontrollen auf der Karte und warnt früher.",
     "Shows every checkpoint on the map and warns earlier.", 1, 25000},
    {"Getönte Scheiben", "Tinted windows", "Jedes Auto fällt 10 % weniger auf.", "Every car stands out 10 % less.", 2, 20000},
    {"Kontaktbuch", "Contact book", "Ein Auftrag mehr zur Auswahl und 10 % mehr Geld.", "One more offer to choose from and 10 % more pay.", 3, 35000},
    {"Wegwerfhandys", "Burner phones", "Nach einer Flucht steigt die Fahndung nicht, die Heat fällt tiefer.",
     "After an escape the wanted level doesn't rise and the heat drops lower.", 5, 30000},
    {"Geheimfach", "Hidden compartment", "50 % mehr Platz. Kontrollen finden weniger.", "50 % more room. Checkpoints notice less.", 6, 40000},
    {"Luftfederung", "Air suspension", "Die Ware nimmt nur halb so viel Schaden.", "The goods take half the damage.", 7, 45000},
    {"Falsche Kennzeichen", "Fake plates", "Heat und Fahndung kühlen doppelt so schnell ab.", "Heat and wanted level cool down twice as fast.", 9, 50000},
    {"Informant", "Informant", "Verdeckte Ermittler werden in den Aufträgen markiert.", "Undercover buyers are marked in the offers.", 11, 60000},
    {"Anwalt", "Lawyer", "Erwischt kostet weniger XP und du musst kürzer untertauchen.",
     "Getting caught costs less XP and you lie low for less time.", 13, 80000},
    {"Störsender", "Radio jammer", "Die Polizei ist leichter abzuhängen.", "The police are easier to shake off.", 16, 120000},
    {"Polizeifunk", "Police radio", "Streifenwagen auf der Handykarte, polizeifreie Zonen eine Minute vorher angesagt.",
     "Patrol cars on the phone's map, police-free zones announced a minute ahead.", 6, 55000},
};

/* ------------------------------------------------------------------ small helpers */

static TsCore names; /* only for ts_place_name (its language and its English names) */

static uint32_t rnd(BtCore *c) {
    uint32_t x = c->rng ? c->rng : 0x9E3779B9u;
    x ^= x << 13, x ^= x >> 17, x ^= x << 5;
    return c->rng = x;
}
static int rnd_below(BtCore *c, int n) { return n <= 1 ? 0 : (int)(rnd(c) % (uint32_t)n); }
static float rnd_unit(BtCore *c) { return (float)(rnd(c) >> 8) / 16777216.0f; }
static float rnd_range(BtCore *c, float a, float b) { return a + (b - a) * rnd_unit(c); }

float bt_dist(const float a[3], const float b[3]) {
    float dx = a[0] - b[0], dz = a[2] - b[2];
    return sqrtf(dx * dx + dz * dz);
}

const char *bt_place(const BtCore *c, int place) {
    if (place < 0 || place >= (int)ts_place_count) return "?";
    names.german = c->german;
    return ts_place_name(&names, place);
}

int bt_nearest_town(const BtCore *c, const float at[3], float *dist) {
    (void)c;
    int best = -1;
    float bd = 1e9f;
    for (unsigned i = 0; i < ts_place_count; ++i) {
        if (ts_places[i].kind > TS_PLACE_OUTPOST) continue;
        float d = bt_dist(at, ts_places[i].pos);
        if (d < bd) bd = d, best = (int)i;
    }
    if (dist) *dist = bd;
    return best;
}

void bt_km(const BtCore *c, char *out, size_t size, float metres) {
    if (c->imperial) {
        float miles = metres / 1609.344f;
        if (miles < 0.1f) snprintf(out, size, "%d ft", (int)(metres * 3.28084f / 10.0f + 0.5f) * 10);
        else snprintf(out, size, "%.1f mi", miles);
        return;
    }
    if (metres < 1000.0f) snprintf(out, size, "%d m", (int)(metres / 10.0f + 0.5f) * 10);
    else {
        snprintf(out, size, "%.1f km", metres / 1000.0f);
        if (c->german)
            for (char *p = out; *p; ++p)
                if (*p == '.') *p = ',';
    }
}

void bt_time(char *out, size_t size, double seconds) {
    int s = (int)(seconds + 0.999);
    if (s < 0) s = -s;
    snprintf(out, size, "%d:%02d", s / 60, s % 60);
}

int bt_speed_shown(const BtCore *c, int kmh) {
    if (!c->imperial) return kmh;
    return (int)(kmh / 1.609344f / 5.0f + 0.5f) * 5;
}
const char *bt_speed_unit(const BtCore *c) { return c->imperial ? "mph" : "km/h"; }
const char *bt_cr(const BtCore *c, long long v) { return ts_cr(c->german, v); }

void bt_stars(float wanted, char *out, size_t size) {
    int n = (int)(wanted + 0.001f);
    if (n > 6) n = 6; /* 4.0: six stars */
    size_t k = 0;
    out[0] = 0;
    for (int i = 0; i < 6 && k + 4 < size; ++i) {
        const char *s = i < n ? "\xE2\x98\x85" : "\xE2\x98\x86"; /* ★ ☆ */
        memcpy(out + k, s, 3);
        k += 3;
    }
    out[k] = 0;
}

void bt_grams_text(long long grams, int german, char *out, size_t size) {
    if (grams < 1000) snprintf(out, size, "%lld g", grams);
    else if (grams < 100000) {
        snprintf(out, size, "%.1f kg", (double)grams / 1000.0);
        if (german)
            for (char *p = out; *p; ++p)
                if (*p == '.') *p = ',';
    } else snprintf(out, size, "%lld kg", grams / 1000);
}

/* a text cut by snprintf may end in half a UTF-8 character: drop it */
void bt_utf8_trim(char *s) {
    size_t n = strlen(s);
    if (!n) return;
    size_t i = n;
    while (i > 0 && ((unsigned char)s[i - 1] & 0xC0) == 0x80) --i; /* back over continuation bytes */
    if (i == 0) return;
    unsigned char lead = (unsigned char)s[i - 1];
    size_t need = lead >= 0xF0 ? 4 : lead >= 0xE0 ? 3 : lead >= 0xC0 ? 2 : 1;
    if (n - (i - 1) < need) s[i - 1] = 0;
}

const char *bt_drug_name(const BtCore *c, int drug) {
    if (drug < 0 || drug >= BT_DRUGS) return "?";
    return c->german ? bt_drugs[drug].de : bt_drugs[drug].en;
}
const char *bt_kind_name(const BtCore *c, int kind) {
    if (kind < 0 || kind >= BT_JOB_KINDS) return "?";
    return c->german ? bt_kinds[kind].de : bt_kinds[kind].en;
}

int bt_has(const BtCore *c, int item) { return item >= 0 && item < BT_UPGRADES && (c->upgrades >> item & 1u); }

/* ------------------------------------------------------------------ events */

static void event(BtCore *c, int kind, int icon, int sound, int style, const char *title, const char *text) {
    if (c->event_count >= TS_MAX_EVENTS) { /* the oldest goes */
        memmove(c->events, c->events + 1, sizeof(TsEvent) * (TS_MAX_EVENTS - 1));
        c->event_count = TS_MAX_EVENTS - 1;
    }
    TsEvent *e = &c->events[c->event_count++];
    memset(e, 0, sizeof(*e));
    e->kind = kind, e->icon = icon, e->sound = sound, e->style = style;
    e->speaker = -1;
    snprintf(e->title, sizeof(e->title), "%s", title ? title : "");
    snprintf(e->text, sizeof(e->text), "%s", text ? text : "");
}
static void toast(BtCore *c, int icon, int sound, const char *title, const char *text) { event(c, TS_EV_TOAST, icon, sound, 0, title, text); }
static void chat(BtCore *c, int style, const char *who, const char *text) { event(c, TS_EV_FEED, 0, 0, style, who, text); }
static void sound(BtCore *c, int which) { event(c, TS_EV_SOUND, 0, which, 0, "", ""); }
static void save(BtCore *c) { event(c, TS_EV_SAVE, 0, 0, 0, "", ""); }

int bt_take_events(BtCore *c, TsEvent *out, int max) {
    int n = c->event_count < max ? c->event_count : max;
    memcpy(out, c->events, sizeof(TsEvent) * (size_t)n);
    memmove(c->events, c->events + n, sizeof(TsEvent) * (size_t)(c->event_count - n));
    c->event_count -= n;
    return n;
}

/* a line of a set, German or English (never the same twice in a row) */
typedef struct {
    const char *de, *en;
} Line;
static int last_line[16];
static const char *line_of(BtCore *c, int set, const Line *lines, int n) {
    int i = rnd_below(c, n);
    if (n > 1 && set >= 0 && set < 16 && i == last_line[set]) i = (i + 1) % n;
    if (set >= 0 && set < 16) last_line[set] = i;
    return c->german ? lines[i].de : lines[i].en;
}

static const Line L_LOAD[] = {
    {"Das %s ist im Versteck. Fahr wie Oma.", "The %s is stashed. Drive like grandma."},
    {"Alles verpackt. Keine Faxen, keine Blitzer.", "All packed. No stunts, no speed cameras."},
    {"Pass auf dich auf. Die Bullen sind heute überall.", "Watch yourself. The cops are everywhere today."},
    {"Du kennst die Regeln: blinken, bremsen, Klappe halten.", "You know the rules: indicate, brake, keep quiet."},
    {"Bring es heil hin. Der Kunde zahlt nur für ganze Ware.", "Get it there in one piece. They only pay for whole goods."},
    {"Ruhig bleiben. Wer rast, fliegt auf.", "Stay calm. Whoever speeds gets caught."},
};
static const Line L_HAPPY[] = {
    {"Pünktlich und sauber. So mag ich das.", "On time and clean. That's how I like it."},
    {"Perfekt. Du hast mich nie gesehen.", "Perfect. You never saw me."},
    {"Top Fahrer. Bis zum nächsten Mal.", "Top driver. Until next time."},
    {"Geld stimmt. Verschwinde, bevor jemand guckt.", "Money's right. Get lost before anyone looks."},
    {"Ich sag's weiter: auf dich ist Verlass.", "I'll spread the word: you can be trusted."},
};
static const Line L_MEH[] = {
    {"Das Paket sieht aus, als wärst du Rallye gefahren.", "This package looks like you ran a rally."},
    {"Zu spät. Ich zieh dir was ab.", "Too late. I'm taking something off."},
    {"Nächstes Mal weniger Action, ja?", "A bit less action next time, okay?"},
};
static const Line L_RADIO[] = {
    {"Verdächtiges Fahrzeug flüchtet, alle Einheiten!", "Suspect vehicle fleeing, all units!"},
    {"Verstärkung ist unterwegs.", "Backup is on the way."},
    {"Fahrzeug hält nicht an. Verfolgung läuft.", "Vehicle not stopping. Pursuit in progress."},
    {"Straßensperre wird vorbereitet.", "Setting up a roadblock."},
};

/* ------------------------------------------------------------------ levels */

long long bt_xp_need(int level) {
    if (level < 1) level = 1;
    if (level <= 50) return 120 + (long long)(45.0 * pow((double)level, 1.3) + 0.5);
    /* 4.0: past 50 it grows slowly, so level 1000 stays reachable */
    long long n50 = 120 + (long long)(45.0 * pow(50.0, 1.3) + 0.5);
    return (long long)((double)n50 * (1.0 + 0.02 * (level - 50)) + 0.5);
}

static long long level_cum[BT_MAX_LEVEL + 2];
static void level_setup(void) {
    if (level_cum[2]) return;
    for (int l = 1; l <= BT_MAX_LEVEL; ++l) level_cum[l + 1] = level_cum[l] + bt_xp_need(l);
}
long long bt_xp_for_level(int level) {
    level_setup();
    if (level <= 1) return 0;
    if (level > BT_MAX_LEVEL) level = BT_MAX_LEVEL;
    return level_cum[level];
}

int bt_level_for_xp(long long xp) {
    level_setup();
    int lo = 1, hi = BT_MAX_LEVEL;
    while (lo < hi) {
        int m = (lo + hi + 1) / 2;
        if (xp >= level_cum[m]) lo = m;
        else hi = m - 1;
    }
    return lo;
}

const char *bt_rank_name(int level, int german) {
    static const char *const de[11] = {"Laufbursche", "Kurier", "Fahrer", "Transporteur", "Lieferant", "Profi",
                                       "Großhändler", "Baron", "Kartell-Kurier", "Legende", "König der Straße"};
    static const char *const en[11] = {"Errand boy", "Courier", "Wheelman", "Transporter", "Supplier", "Pro",
                                       "Wholesaler", "Baron", "Cartel runner", "Legend", "King of the road"};
    if (level >= 60) { /* 4.0 */
        static const char *const hde[10] = {"Pate", "Großpate", "Schattenkönig", "Imperator", "Unberührbar", "Mythos", "Halbgott", "Unsterblich", "Titan", "Gott der Riviera"};
        static const char *const hen[10] = {"Godfather", "Grand godfather", "Shadow king", "Emperor", "Untouchable", "Myth", "Demigod", "Immortal", "Titan", "God of the Riviera"};
        int k = level >= 1000 ? 9 : (level - 60) / 105;
        if (k > 9) k = 9;
        return german ? hde[k] : hen[k];
    }
    int i = level / 5;
    if (i > 10) i = 10;
    return german ? de[i] : en[i];
}

int bt_drug_unlocked(const BtCore *c, int drug) { return drug >= 0 && drug < BT_DRUGS && c->level >= bt_drugs[drug].level; }
int bt_kind_unlocked(const BtCore *c, int kind) { return kind >= 0 && kind < BT_JOB_KINDS && c->level >= bt_kinds[kind].level; }
int bt_drops_max(int level) { return level >= 25 ? 4 : level >= 12 ? 3 : 2; }

int bt_capacity(const BtCore *c) {
    int room = c->car_group >= 0 && c->car_group < TS_GROUPS ? group_room[c->car_group] : 1500;
    if (c->car_kind == TS_CAR_VAN && room < 12000) room = 12000;
    if (bt_has(c, BT_UP_STASH)) room = room * 3 / 2;
    room = (int)((float)room * bt_sf(c, BT_S_STRENGTH, 0.03f) * (1.0f + 0.01f * (float)bt_fx(c, BT_FX_CAPACITY)) * bt_v4_capacity_mult(c));
    return room;
}

float bt_car_stealth(const BtCore *c) {
    float s = c->car_group >= 0 && c->car_group < TS_GROUPS ? group_stealth[c->car_group] : 1.0f;
    if (c->car_index >= 0 && c->car_index < (int)ts_car_count && ts_cars[c->car_index].open_top) s += 0.10f;
    if (bt_has(c, BT_UP_TINT)) s *= 0.9f;
    return s;
}

int bt_car_fits(const BtCore *c, const BtOffer *o) {
    unsigned need = bt_kinds[o->kind].cars;
    if (need && (c->car_group < 0 || !(need >> c->car_group & 1u))) return 0;
    if (!need && o->mode == BT_MODE_CONTRACT && !bt_client_ok(c, o->ctype)) return 0;
    if (!bt_v4_car_ok(c, o, NULL, 0)) return 0; /* 4.0: the make, model, class, the car's own level */
    return o->grams <= bt_capacity(c);
}

int bt_limit_for(int road) {
    switch (road) {
    case BT_ROAD_TOWN: return 50;
    case BT_ROAD_DIRT: return 70;
    case BT_ROAD_MOTORWAY: return 130;
    case BT_ROAD_OFFROAD: return 0;
    default: return 90;
    }
}

int bt_carrying(const BtCore *c) {
    return c->active && (c->stage == BT_STAGE_DROP || c->stage == BT_STAGE_HANDOFF || c->stage == BT_STAGE_CHASE);
}

/* ------------------------------------------------------------------ the GPS */

static void set_nav(BtCore *c, const float at[3]) {
    c->nav_on = 1;
    c->nav_target[0] = at[0], c->nav_target[1] = at[1], c->nav_target[2] = at[2];
    c->nav_serial++;
    c->gps_arrived = 0;
}

static void clear_nav(BtCore *c) {
    if (!c->nav_on) return;
    c->nav_on = 0;
    c->nav_serial++;
    c->gps_arrived = 0;
}

void bt_renew_nav(BtCore *c) {
    if (c->nav_on) c->nav_serial++;
}

static void nav_to_stage(BtCore *c) {
    if (!c->active) return clear_nav(c);
    if (c->stage == BT_STAGE_PICKUP || c->stage == BT_STAGE_LOADING) set_nav(c, ts_places[c->job.pickup].pos);
    else if (c->stage == BT_STAGE_CHASE) clear_nav(c);
    else set_nav(c, ts_places[c->job.dest[c->drop_i]].pos);
}

static int arrived_at(const BtCore *c, const float at[3]) {
    if (!c->car_ok) return 0;
    float d = bt_dist(c->car.pos, at);
    return d < BT_ARRIVE_RADIUS || (c->gps_arrived && d < BT_ARRIVE_RADIUS_GPS);
}

/* ------------------------------------------------------------------ setup */

void bt_init(BtCore *c, uint32_t seed, int german) {
    memset(c, 0, sizeof(*c));
    ts_init(&names, seed ^ 0x5A5A5A5Au, german); /* the place names (and their English) */
    c->rng = seed ? seed : 1;
    c->german = german;
    c->pay_percent = 100;
    c->police = 1;
    c->time_factor = 1.0f;
    c->nav = 1;
    c->level = 1;
    c->quality = 100.0f;
    c->car_kind = TS_CAR_UNKNOWN;
    c->car_group = -1;
    c->car_index = -1;
    c->pick_row = -1;
    c->setting_pressed = -1;
    c->setting_want_row = c->setting_want_value = -1;
    c->credit_buy_item = -1;
    c->game_credits = -1;
    c->credits_mode = 1;
    c->fwd_sign = 1.0f;
    for (int i = 0; i < BT_CHECKPOINTS; ++i) c->cp[i].place = -1;
    c->cp_next = 5.0;
    for (int i = 0; i < 16; ++i) last_line[i] = -1;
    bt_chem_setup();
    c->high_drug = -1;
    c->story_ch = -1;
    c->raid_prop = -1;
    c->difficulty = 1, c->limit_mode = 2;
    c->free_terr = -1;
    for (int i = 0; i < BT_COPS; ++i) c->cops[i].target = -1;
    bt_gangs_init(c);
    bt_empire_init(c);
    bt_v4_init(c);
}

void bt_set_car(BtCore *c, const char *media) {
    if (!media) media = "";
    if (!strcmp(media, c->car_media) && (c->car_kind != TS_CAR_UNKNOWN || !*media)) return;
    snprintf(c->car_media, sizeof(c->car_media), "%s", media);
    c->odo_i = -1; /* the odometer: this car's line (a new one if it's new) */
    for (int i = 0; i < c->odo_n && *media; ++i)
        if (!strcmp(c->odo[i].media, media)) c->odo_i = i;
    if (c->odo_i < 0 && *media && c->odo_n < BT_ODO) {
        snprintf(c->odo[c->odo_n].media, sizeof(c->odo[0].media), "%s", media);
        c->odo[c->odo_n].metres = 0.0;
        c->odo_i = c->odo_n++;
    }
    const TsCarInfo *car = ts_car_find(media);
    c->car_index = car ? (int)(car - ts_cars) : -1;
    c->car_group = car ? car->group : -1;
    if (car) {
        c->car_kind = car->kind;
        bt_car_label(media, c->car_name, sizeof(c->car_name)); /* 3.0: the game's own name ("1998 Toyota Supra RZ") */
    } else {
        c->car_kind = *media ? TS_CAR_NORMAL : TS_CAR_UNKNOWN;
        snprintf(c->car_name, sizeof(c->car_name), "%s", media);
    }
    bt_v4_car_changed(c); /* 4.0: another car during a job: it fails if the car doesn't fit */
}

/* ------------------------------------------------------------------ the road and its speed limit */

static int road_here(const BtCore *c) {
    float town_d = 1e9f;
    bt_nearest_town(c, c->car.pos, &town_d);
    int town = town_d < 900.0f;
    if (!town) /* the towns' bus stops and car parks */
        for (unsigned i = 0; i < ts_place_count && !town; ++i)
            if ((ts_places[i].kind == TS_PLACE_STOP || ts_places[i].kind == TS_PLACE_PARKING) && bt_dist(c->car.pos, ts_places[i].pos) < 280.0f)
                town = 1;
    if (!c->map_ok) return town ? BT_ROAD_TOWN : BT_ROAD_COUNTRY;
    int kind = ts_map_road_near(c->car.pos[0], c->car.pos[2], 28.0f, NULL);
    switch (kind) {
    case TS_ROAD_MOTORWAY: return BT_ROAD_MOTORWAY;
    case TS_ROAD_STREET: return town ? BT_ROAD_TOWN : BT_ROAD_COUNTRY;
    case TS_ROAD_DIRT: return BT_ROAD_DIRT;
    default: return BT_ROAD_OFFROAD; /* a trail or no road: nobody watches */
    }
}

static void road_step(BtCore *c) {
    if (!c->car_ok || c->t < c->road_check_t) return;
    c->road_check_t = c->t + 0.5;
    int now = road_here(c);
    if (c->road == BT_ROAD_UNKNOWN) {
        c->road = c->road_pending = now;
    } else if (now == c->road) {
        c->road_pending = now;
    } else if (now != c->road_pending) {
        c->road_pending = now, c->road_pending_t = c->t;
    } else if (c->t - c->road_pending_t >= 1.5) {
        c->road = now;
    }
    c->limit_kmh = bt_limit_for(c->road);
    /* 3.1: the speed-limit setting; transports of legal goods have none */
    if (c->limit_kmh > 0) {
        if (c->limit_mode == 0 || bt_job_legal(c)) c->limit_kmh = 0;
        else if (c->limit_mode == 1) c->limit_kmh += 20;
        else if (c->limit_mode == 3) c->limit_kmh -= 10;
    }
}

/* ------------------------------------------------------------------ police checkpoints */

int bt_checkpoint_known(const BtCore *c, int i) {
    if (i < 0 || i >= BT_CHECKPOINTS || c->cp[i].place < 0 || c->t >= c->cp[i].until) return 0;
    if (bt_has(c, BT_UP_SCANNER)) return 1;
    return c->car_ok && bt_dist(c->car.pos, ts_places[c->cp[i].place].pos) < 450.0f + 400.0f * (float)c->spotters + c->cp[i].radius;
}

static int checkpoints_wanted(const BtCore *c) { return 2 + c->police + (c->wanted >= 3.0f); }

static void checkpoint_step(BtCore *c) {
    if (c->t < c->cp_next) return;
    c->cp_next = c->t + 20.0;
    int active = 0;
    for (int i = 0; i < BT_CHECKPOINTS; ++i) {
        if (c->cp[i].place >= 0 && c->t >= c->cp[i].until) c->cp[i].place = -1;
        active += c->cp[i].place >= 0;
    }
    for (int i = 0; i < BT_CHECKPOINTS && active < checkpoints_wanted(c); ++i) {
        if (c->cp[i].place >= 0) continue;
        /* on a road (a race start, a bus stop), not where the player is now */
        for (int tries = 0; tries < 30; ++tries) {
            int p = rnd_below(c, (int)ts_place_count);
            if (ts_places[p].kind == TS_PLACE_FESTIVAL || ts_places[p].kind == TS_PLACE_PARKING) continue;
            if (c->car_ok && bt_dist(c->car.pos, ts_places[p].pos) < 700.0f) continue;
            if (c->active && (p == c->job.pickup || p == c->job.dest[c->drop_i])) continue;
            int clash = 0;
            for (int k = 0; k < BT_CHECKPOINTS; ++k)
                if (c->cp[k].place >= 0 && bt_dist(ts_places[c->cp[k].place].pos, ts_places[p].pos) < 1200.0f) clash = 1;
            if (clash) continue;
            c->cp[i].place = p;
            c->cp[i].radius = rnd_range(c, 170.0f, 260.0f);
            c->cp[i].until = c->t + rnd_range(c, 240.0f, 420.0f);
            ++active;
            break;
        }
    }
}

/* the checkpoint the car is in (-1 none) */
static int in_checkpoint(const BtCore *c) {
    if (!c->car_ok) return -1;
    for (int i = 0; i < BT_CHECKPOINTS; ++i)
        if (c->cp[i].place >= 0 && c->t < c->cp[i].until && bt_dist(c->car.pos, ts_places[c->cp[i].place].pos) < c->cp[i].radius) return i;
    return -1;
}

/* ------------------------------------------------------------------ the chase's trail */

static void trail_reset(BtCore *c) {
    c->trail_n = 0;
    c->car_s = 0.0f;
    if (!c->car_ok) return;
    c->trail[0][0] = c->car.pos[0], c->trail[0][1] = c->car.pos[2];
    c->trail_n = 1;
}

static void trail_push(BtCore *c) {
    if (!c->trail_n) return trail_reset(c);
    const float *last = c->trail[(c->trail_n - 1) % BT_TRAIL];
    float dx = c->car.pos[0] - last[0], dz = c->car.pos[2] - last[1], d = sqrtf(dx * dx + dz * dz);
    while (d >= BT_TRAIL_STEP) { /* points every 10 m along the way */
        float k = BT_TRAIL_STEP / d;
        float nx = last[0] + dx * k, nz = last[1] + dz * k;
        float *p = c->trail[c->trail_n % BT_TRAIL];
        p[0] = nx, p[1] = nz;
        c->trail_n++;
        last = p;
        dx = c->car.pos[0] - last[0], dz = c->car.pos[2] - last[1], d = sqrtf(dx * dx + dz * dz);
    }
    c->car_s = (float)(c->trail_n - 1) * BT_TRAIL_STEP + d;
}

float bt_cop_xz(const BtCore *c, float out[2]) {
    float gap = c->car_s - c->cop_s;
    if (!c->trail_n) {
        out[0] = c->car.pos[0], out[1] = c->car.pos[2];
        return gap;
    }
    float first = (float)(c->trail_n > BT_TRAIL ? c->trail_n - BT_TRAIL : 0) * BT_TRAIL_STEP;
    float s = c->cop_s < first ? first : c->cop_s;
    int i = (int)(s / BT_TRAIL_STEP);
    if (i >= c->trail_n - 1) {
        const float *p = c->trail[(c->trail_n - 1) % BT_TRAIL];
        out[0] = p[0], out[1] = p[1];
        return gap;
    }
    float k = (s - (float)i * BT_TRAIL_STEP) / BT_TRAIL_STEP;
    const float *a = c->trail[i % BT_TRAIL], *b = c->trail[(i + 1) % BT_TRAIL];
    out[0] = a[0] + (b[0] - a[0]) * k, out[1] = a[1] + (b[1] - a[1]) * k;
    return gap;
}

/* ------------------------------------------------------------------ the car (every frame) */

#define LIM_GAS 5.5f
#define LIM_BRAKE 8.0f
#define LIM_SIDE 7.5f

static float police_factor(const BtCore *c) { return c->police == 0 ? 0.7f : c->police == 2 ? 1.35f : 1.0f; }

float bt_heat_rate_hint(const BtCore *c) {
    if (!bt_carrying(c) || c->stage == BT_STAGE_CHASE) return 0.0f;
    return c->t - c->heat_rise_t < 0.5 ? 1.0f : 0.0f;
}

static void add_heat(BtCore *c, float v) {
    if (v <= 0.0f || bt_immune(c)) return;
    v *= bt_v4_heat_mult(c); /* 4.0: the car's talents and stealth, the challenges */
    c->heat += v;
    c->heat_rise_t = c->t;
}

static void damage(BtCore *c, float v) {
    if (bt_has(c, BT_UP_SUSPENSION)) v *= 0.5f;
    v *= 1.0f - 0.15f * (float)bt_talent(c, BT_T_SHOCKS);
    int k = c->job.kind;
    if (k == BT_JOB_BULK || k == BT_JOB_CARTEL) v *= 2.2f;
    else if (k == BT_JOB_VIP) v *= 1.5f;
    c->quality = clampf(c->quality - v, 20.0f, 100.0f);
}

void bt_car_sample(BtCore *c, float dt, const TsCar *car) {
    if (!(dt > 0.0f) || dt > 0.25f) return;
    for (int i = 0; i < 3; ++i)
        if (!isfinite(car->pos[i]) || !isfinite(car->vel[i])) return;
    c->t += dt;
    c->car = *car;
    c->car_ok = 1;
    c->speed = sqrtf(car->vel[0] * car->vel[0] + car->vel[1] * car->vel[1] + car->vel[2] * car->vel[2]);
    if (c->speed > 4.0f) { /* which way the forward vector points: most driving goes forwards */
        float d = (car->vel[0] * car->fwd[0] + car->vel[1] * car->fwd[1] + car->vel[2] * car->fwd[2]) / c->speed;
        if (fabsf(d) > 0.7f) c->fwd_sign += ((d > 0 ? 1.0f : -1.0f) - c->fwd_sign) * clampf(dt / 3.0f, 0.0f, 1.0f);
    }
    float fs = c->fwd_sign < -0.2f ? -1.0f : 1.0f;
    int jump = 0, jolt = 0;
    if (c->have_prev) {
        float dx = car->pos[0] - c->prev_pos[0], dy = car->pos[1] - c->prev_pos[1], dz = car->pos[2] - c->prev_pos[2];
        float moved = sqrtf(dx * dx + dy * dy + dz * dz);
        jump = moved > c->speed * dt + 5.0f; /* rewind, reset, fast travel */
        if (!jump) {
            float dv[3] = {car->vel[0] - c->prev_vel[0], car->vel[1] - c->prev_vel[1], car->vel[2] - c->prev_vel[2]};
            float along = fs * (dv[0] * car->fwd[0] + dv[1] * car->fwd[1] + dv[2] * car->fwd[2]) / dt;
            float side = (dv[0] * car->right[0] + dv[1] * car->right[1] + dv[2] * car->right[2]) / dt;
            float k = clampf(dt / 0.4f, 0.0f, 1.0f);
            c->acc_long += (along - c->acc_long) * k;
            c->acc_lat += (side - c->acc_lat) * k;
            jolt = sqrtf(dv[0] * dv[0] + dv[1] * dv[1] + dv[2] * dv[2]) > 4.5f && dt <= 0.1f;
            float flat = sqrtf(dx * dx + dz * dz);
            c->km_total += flat / 1000.0;
            if (c->active) c->driven_m += flat;
            if (c->active && bt_carrying(c)) c->st[BT_ST_CARGO_M] += (long long)(flat + 0.5f);
            if (c->odo_i >= 0 && c->odo_i < c->odo_n) c->odo[c->odo_i].metres += flat, c->odo_dirty = 1;
        } else c->acc_long = c->acc_lat = 0.0f;
    }
    c->prev_pos[0] = car->pos[0], c->prev_pos[1] = car->pos[1], c->prev_pos[2] = car->pos[2];
    c->prev_vel[0] = car->vel[0], c->prev_vel[1] = car->vel[1], c->prev_vel[2] = car->vel[2];
    c->have_prev = 1;

    /* the wanted level cools down all the time */
    c->wanted -= dt / (bt_has(c, BT_UP_PLATES) ? 150.0f : 300.0f);
    if (c->wanted < 0.0f) c->wanted = 0.0f;

    if (!c->active) return;
    if (jump) {
        if (c->stage == BT_STAGE_CHASE) trail_reset(c), c->cop_s = c->car_s - 400.0f; /* a reset: the police lost sight a bit */
        return;
    }
    if (c->stage == BT_STAGE_CHASE) {
        trail_push(c);
        int off = c->road == BT_ROAD_OFFROAD || c->road == BT_ROAD_DIRT;
        c->cop_speed += 0.04f * dt; /* backup comes */
        float v = c->cop_speed * (off ? 0.8f : 1.0f) * (bt_has(c, BT_UP_JAMMER) ? 0.9f : 1.0f);
        c->cop_s += v * dt;
        if (c->cop_s > c->car_s) c->cop_s = c->car_s;
        if (jolt && c->t >= c->crash_cooldown) c->crash_cooldown = c->t + 1.5, c->crashes++, damage(c, 3.0f);
        return;
    }
    if (!bt_carrying(c)) return;
    if (c->route_n < 96) { /* 3.1: the route, a point every 150 m */
        float *l = c->route_n ? c->route[c->route_n - 1] : NULL;
        if (!l || fabsf(l[0] - car->pos[0]) + fabsf(l[1] - car->pos[2]) > 150.0f) c->route[c->route_n][0] = car->pos[0], c->route[c->route_n][1] = car->pos[2], c->route_n++;
    } else { /* full: keep every other point */
        for (int i = 0; i < 48; ++i) c->route[i][0] = c->route[2 * i][0], c->route[i][1] = c->route[2 * i][1];
        c->route_n = 48;
    }
    if (bt_job_legal(c)) { /* 3.1: seeds and chemicals with a delivery note: nobody cares */
        c->heat = 0.0f;
        return;
    }

    /* the heat: how much the driving makes people look */
    const BtJobKind *kind = &bt_kinds[c->job.kind];
    int patrol = c->t < c->patrol_until;
    float mult = bt_car_stealth(c) * bt_drugs[c->job.drug].risk * kind->heat * (1.0f + 0.15f * floorf(c->wanted)) * police_factor(c) *
                 (patrol ? 2.2f : 1.0f) * (c->road == BT_ROAD_OFFROAD ? 0.5f : 1.0f) * (c->job.heat_mult > 0.0f ? c->job.heat_mult : 1.0f) *
                 bt_v3_heat_mult(c);
    int fast_kind = c->job.kind == BT_JOB_EXPRESS || c->job.kind == BT_JOB_RUSH || c->job.kind == BT_JOB_HOTSHOT;
    int freezone = bt_police_free_here(c);
    float kmh = c->speed * 3.6f;
    if (c->limit_kmh > 0) {
        float over = kmh - (float)c->limit_kmh - (patrol ? 3.0f : BT_HEAT_TOLERANCE_KMH * (c->limit_mode == 3 ? 0.4f : 1.0f)) - 3.0f * (float)bt_talent(c, BT_T_SNEAK);
        if (over > 0.0f && !freezone) add_heat(c, over * 0.10f * mult * (fast_kind ? 0.3f : 1.0f) * dt);
    }
    int harsh = c->acc_long > LIM_GAS || c->acc_long < -LIM_BRAKE || fabsf(c->acc_lat) > LIM_SIDE;
    if (!harsh) c->harsh_since = c->t;
    else if (c->t - c->harsh_since < 0.6) harsh = 0;
    if (harsh) {
        add_heat(c, 3.0f * mult * dt * (1.0f - 0.1f * (float)bt_talent(c, BT_T_CALM)));
        damage(c, 0.6f * dt);
        if (!c->was_harsh) c->harsh_moments++;
    }
    c->was_harsh = harsh;
    if (jolt && c->t >= c->crash_cooldown) {
        c->crash_cooldown = c->t + 1.5;
        c->crashes++;
        c->st[BT_ST_CRASHES]++;
        add_heat(c, 10.0f * mult);
        damage(c, 5.0f);
        sound(c, TS_SOUND_ERROR);
    }
    /* 3.0: a patrol car near you: it looks, faster the closer and the faster you are */
    int cop = freezone ? -1 : bt_cop_near(c, 160.0f);
    if (cop >= 0 && !bt_immune(c)) {
        float dx = c->cops[cop].x - c->car.pos[0], dz = c->cops[cop].z - c->car.pos[2], d = sqrtf(dx * dx + dz * dz);
        float over = c->limit_kmh > 0 ? kmh - (float)c->limit_kmh : 0.0f;
        /* at a legal speed only a known face draws looks */
        float base = c->wanted >= 1.0f ? 1.5f : 0.15f;
        add_heat(c, (base + (over > 0.0f ? over * 0.25f : 0.0f)) * (1.0f - d / 160.0f) * mult * dt);
        bt_story_banter(c, BT_BANTER_COP);
    }
    if (c->high_drug >= 0 && c->t < c->high_until && !c->high_job) c->high_job = 1, c->st[BT_ST_TRIPS_HIGH]++;
    int cp = freezone ? -1 : in_checkpoint(c);
    if (cp >= 0 && !c->cp_counted) c->cp_counted = 1, c->st[BT_ST_CHECKPOINTS]++;
    if (cp < 0) c->cp_counted = 0;
    if (cp >= 0) {
        float k = bt_has(c, BT_UP_STASH) ? 0.6f : 1.0f;
        add_heat(c, (kmh > 40.0f ? 7.0f : 1.2f) * mult * k * dt);
    }
    /* 3.0: hot goods spoil when you go slow */
    if (c->job.kind == BT_JOB_HOTSHOT && c->stage == BT_STAGE_DROP && kmh < 70.0f && c->t - c->leg_t > 25.0) {
        c->quality = clampf(c->quality - 1.2f * dt, 20.0f, 100.0f);
    }
    if (c->t - c->heat_rise_t > 4.0 / bt_sf(c, BT_S_NERVES, 0.05f)) c->heat -= 1.6f * dt * bt_heat_fall(c);
    c->heat = clampf(c->heat, 0.0f, 100.0f);
    if (c->heat > c->heat_max) c->heat_max = c->heat;
}

/* ------------------------------------------------------------------ offers */

static int recent(const BtCore *c, int place) {
    for (int k = 0; k < 24; ++k)
        if (c->recent[k] == place + 1) return 1;
    return 0;
}
static void remember(BtCore *c, int place) {
    c->recent[c->recent_pos % 24] = (short)(place + 1);
    c->recent_pos = (c->recent_pos + 1) % 24;
}

/* a place min..max metres from `from`, not one in avoid (nor within 300 m of one); real places first */
static int pick_place(BtCore *c, const float from[3], float min_m, float max_m, const int *avoid, int n_avoid) {
    int cand[512], n = 0, fresh[512], nf = 0;
    for (unsigned i = 0; i < ts_place_count && n < 512; ++i) {
        float d = bt_dist(from, ts_places[i].pos);
        if (d < min_m || d > max_m) continue;
        int bad = 0;
        for (int k = 0; k < n_avoid && !bad; ++k)
            bad = avoid[k] >= 0 && ((int)i == avoid[k] || bt_dist(ts_places[i].pos, ts_places[avoid[k]].pos) < 300.0f);
        if (bad) continue;
        cand[n++] = (int)i;
        if (!recent(c, (int)i) && (ts_places[i].kind != TS_PLACE_SPOT || rnd_unit(c) < 0.35f)) fresh[nf++] = (int)i;
    }
    if (nf) return fresh[rnd_below(c, nf)];
    if (n) return cand[rnd_below(c, n)];
    /* nothing in range: the farthest one below max, else the nearest one above min */
    int best = -1;
    float bd = 1e9f;
    for (unsigned i = 0; i < ts_place_count; ++i) {
        int bad = 0;
        for (int k = 0; k < n_avoid && !bad; ++k) bad = (int)i == avoid[k];
        if (bad) continue;
        float d = bt_dist(from, ts_places[i].pos), off = d < min_m ? min_m - d : d > max_m ? d - max_m : 0.0f;
        if (off < bd) bd = off, best = (int)i;
    }
    return best;
}

static int pick_kind(BtCore *c, int must_fit) {
    static const float weight[BT_JOB_KINDS] = {3.0f, 2.0f, 2.0f, 1.5f, 1.5f, 1.2f, 0.8f, 1.6f, 1.2f, 0.9f, 1.0f, 0, 0, 0, 0, 0, 0, 1.0f}; /* the legal ones: bt_v4_legal_offer */
    float sum = 0.0f, w[BT_JOB_KINDS];
    for (int k = 0; k < BT_JOB_KINDS; ++k) {
        w[k] = bt_kind_unlocked(c, k) ? weight[k] : 0.0f;
        if (must_fit && bt_kinds[k].cars && (c->car_group < 0 || !(bt_kinds[k].cars >> c->car_group & 1u))) w[k] = 0.0f;
        if (must_fit && (k == BT_JOB_BULK || k == BT_JOB_CARTEL) && (bt_capacity(c) < 2500 || !bt_client_ok(c, 8))) w[k] = 0.0f; /* 4.0: the wholesaler wants a van */
        if (k == BT_JOB_CARTEL && bt_has_conn(c, BT_C_CARTEL)) w[k] *= 2.0f;
        sum += w[k];
    }
    float r = rnd_unit(c) * sum;
    for (int k = 0; k < BT_JOB_KINDS; ++k) {
        if (r < w[k]) return k;
        r -= w[k];
    }
    return BT_JOB_STANDARD;
}

static int pick_drug(BtCore *c, int kind) {
    float w[BT_DRUGS], sum = 0.0f;
    for (int d = 0; d < BT_DRUGS; ++d) {
        w[d] = 0.0f;
        if (!bt_drug_unlocked(c, d)) continue;
        w[d] = 1.0f + 0.25f * (float)d; /* the newer goods a bit more often */
        if (c->level - bt_drugs[d].level < 3) w[d] += 1.5f; /* just unlocked: try it out */
        if (kind == BT_JOB_VIP && (d == BT_KOKAIN || d == BT_KETAMIN || d == BT_HYBRID)) w[d] += 3.0f;
        if (kind == BT_JOB_PARTY && (d == BT_MDMA || d == BT_KOKAIN || d == BT_KETAMIN || d == BT_LSD || d == BT_2CB || d == BT_LACHGAS)) w[d] += 4.0f;
        if (kind == BT_JOB_CARTEL && (d == BT_KOKAIN || d == BT_HEROIN || d == BT_METH)) w[d] += 4.0f;
        if (kind == BT_JOB_BULK && d <= BT_AMPHETAMIN) w[d] += 2.0f;
        sum += w[d];
    }
    float r = rnd_unit(c) * sum;
    for (int d = 0; d < BT_DRUGS; ++d) {
        if (r < w[d]) return d;
        r -= w[d];
    }
    return BT_SATIVA;
}

static float trust_bonus(const BtCore *c, int contact) {
    int t = contact >= 0 && contact < BT_CONTACTS ? c->trust[contact] : 0;
    return t >= 25 ? 1.10f : t >= 10 ? 1.05f : 1.0f;
}

/* the expected pay and XP of an offer (all drops, all goes well) */
static void price(BtCore *c, BtOffer *o) {
    const BtDrug *d = &bt_drugs[o->drug];
    const BtJobKind *k = &bt_kinds[o->kind];
    float km = o->trip_m / 1000.0f;
    float dist = 0.6f + 0.15f * km;
    if (dist > 2.6f) dist = 2.6f;
    float ref = 0.5f * (float)(d->grams_min + d->grams_max) * (1.0f + 0.07f * (float)(c->level - d->level)) * k->amount;
    float amount = ref > 1.0f ? powf((float)o->grams / ref, 0.3f) : 1.0f;
    float base = 2.0f * (1500.0f + 220.0f * powf((float)c->level, 1.25f));
    float pay = base * d->pay * k->pay * dist * amount * trust_bonus(c, o->client[0]) * (bt_has(c, BT_UP_CONTACTS) ? 1.1f : 1.0f);
    pay *= (float)c->pay_percent / 100.0f;
    pay *= (1.0f + 0.05f * (float)bt_talent(c, BT_T_HAGGLE)) * (c->market[o->drug] > 0.1f ? c->market[o->drug] : 1.0f);
    if (o->kind == BT_JOB_CARTEL && bt_has_conn(c, BT_C_CARTEL)) pay *= 1.25f;
    pay *= bt_sf(c, BT_S_TRADE, 0.02f) * bt_gangs_pay_mult(c, o->dest[0]) * bt_diff(c, 1) * (1.0f + 0.01f * (float)bt_fx(c, BT_FX_PAY)) *
           (o->mode == BT_MODE_CONTRACT ? bt_clients[o->ctype].pay : 1.0f);
    o->pay = (int)(pay / 50.0f + 0.5f) * 50;
    o->xp = (int)((40.0f + 12.0f * km) * d->xp * k->xp * (1.0f + 0.04f * (float)c->level) * bt_diff(c, 2) *
                  (o->mode == BT_MODE_CONTRACT ? bt_clients[o->ctype].xp : 1.0f) + 0.5f);
}

static void make_offer(BtCore *c, BtOffer *o, int must_fit) {
    memset(o, 0, sizeof(*o));
    o->sting = -1;
    o->from_prop = o->to_prop = -1;
    o->heat_mult = 1.0f;
    o->kind = pick_kind(c, must_fit);
    o->drug = pick_drug(c, o->kind);
    /* 3.1: who buys */
    if (o->kind == BT_JOB_BULK || o->kind == BT_JOB_CARTEL) o->ctype = 8;
    else if (o->kind == BT_JOB_VIP || o->kind == BT_JOB_PARTY) o->ctype = rnd_below(c, 2) ? 3 : 4;
    else {
        o->ctype = rnd_below(c, 8);
        if (must_fit && !bt_client_ok(c, o->ctype)) o->ctype = 0;
    }
    const BtDrug *d = &bt_drugs[o->drug];
    const BtJobKind *k = &bt_kinds[o->kind];
    /* the amount: grows with the level */
    float g = rnd_range(c, (float)d->grams_min, (float)d->grams_max) * (1.0f + 0.07f * (float)(c->level - d->level)) * k->amount *
              (1.0f + 0.15f * (float)bt_talent(c, BT_T_BULK)) * bt_clients[o->ctype].amount;
    int step = g >= 2000.0f ? 100 : g >= 300.0f ? 10 : 5;
    o->grams = ((int)g / step) * step;
    if (o->grams < 10) o->grams = 10;
    if (must_fit && o->grams > bt_capacity(c) && !k->cars) o->grams = (bt_capacity(c) / step) * step;
    if (o->grams > 60000) o->grams = 60000;
    /* who and where */
    o->supplier = rnd_below(c, SUPPLIERS);
    int avoid[BT_MAX_DROPS + 1];
    o->pickup = pick_place(c, c->car.pos, 250.0f, 2200.0f, NULL, 0);
    avoid[0] = o->pickup;
    o->pickup_m = bt_dist(c->car.pos, ts_places[o->pickup].pos);
    float lo = 1200.0f, hi = 2200.0f + 260.0f * (float)c->level;
    float far = (float)bt_v4_route_max(c); /* 4.0: longer drives with the level */
    if (hi > far) hi = far;
    float stretch = far / 7000.0f;
    switch (o->kind) {
    case BT_JOB_EXPRESS: lo = 1500.0f, hi = 4500.0f; break;
    case BT_JOB_TOUR: lo = 700.0f, hi = 2200.0f; break;
    case BT_JOB_LONG: lo = 6000.0f, hi = 15000.0f * (stretch > 1.0f ? (stretch < 2.0f ? stretch : 2.0f) : 1.0f); break;
    case BT_JOB_BULK: lo = 1500.0f, hi = 6000.0f; break;
    case BT_JOB_VIP: lo = 1500.0f, hi = 5000.0f; break;
    case BT_JOB_CARTEL: lo = 4000.0f, hi = 12000.0f * (stretch > 1.0f ? (stretch < 2.0f ? stretch : 2.0f) : 1.0f); break;
    case BT_JOB_DEADDROP: lo = 1500.0f, hi = 5000.0f; break;
    case BT_JOB_RUSH: lo = 2500.0f, hi = 7000.0f; break;
    case BT_JOB_HOTSHOT: lo = 3000.0f, hi = 8000.0f; break;
    case BT_JOB_HUNTED: lo = 2500.0f, hi = 6000.0f; break;
    case BT_JOB_PARTY: lo = 1500.0f, hi = 5000.0f; break;
    default: break;
    }
    o->drops = o->kind == BT_JOB_TOUR ? 2 + rnd_below(c, bt_drops_max(c->level) - 1) : 1;
    float straight = 0.0f;
    const float *from = ts_places[o->pickup].pos;
    for (int i = 0; i < o->drops; ++i) {
        o->dest[i] = pick_place(c, from, lo, hi, avoid, i + 1);
        avoid[i + 1] = o->dest[i];
        straight += bt_dist(from, ts_places[o->dest[i]].pos);
        from = ts_places[o->dest[i]].pos;
        /* buyers: not the same one twice in a tour */
        int cl;
        do cl = SUPPLIERS + rnd_below(c, BT_CONTACTS - SUPPLIERS);
        while (i > 0 && cl == o->client[i - 1]);
        o->client[i] = cl;
    }
    o->trip_m = straight * BT_ROAD_FACTOR;
    o->limit_s = (o->trip_m / k->avg_speed) * c->time_factor + 25.0f * (float)o->drops;
    if (o->limit_s < 90.0f) o->limit_s = 90.0f;
    /* undercover police: more likely with a high wanted level and hard goods */
    if (c->level >= 3) {
        float chance = (0.05f + 0.03f * floorf(c->wanted) + (bt_drugs[o->drug].risk >= 1.15f ? 0.03f : 0.0f)) * bt_sf(c, BT_S_LUCK, -0.03f) * bt_diff(c, 4);
        if (o->kind == BT_JOB_HUNTED) chance = 0.0f;
        if (rnd_unit(c) < chance) o->sting = rnd_below(c, o->drops);
    }
    if (o->kind == BT_JOB_DEADDROP) o->sting = -1; /* nobody to meet */
    o->risk = clampf((d->risk * k->heat - 0.6f) / 1.3f + 0.08f * c->wanted, 0.0f, 1.0f);
    price(c, o);
    /* 4.0: the area's demand, the car a job needs, challenges */
    int terr = bt_place_terr(o->dest[0]);
    o->pay = (int)((float)o->pay * (0.7f + 0.3f * bt_market_demand(c, terr, o->drug)) / 50.0f + 0.5f) * 50;
    o->biz = -1;
    bt_v4_offer(c, o, must_fit);
}

static int max_offers(const BtCore *c) { return BT_OFFERS + (bt_has(c, BT_UP_CONTACTS) ? 1 : 0); }

void bt_refresh_offers(BtCore *c) {
    c->offer_count = 0;
    c->offers_t = c->t;
    if (!c->car_ok || c->active || c->t < c->cooldown_until) return;
    int n = max_offers(c);
    for (int i = 0; i < n; ++i) make_offer(c, &c->offers[i], i == 0);
    c->offer_count = n;
    /* 4.0: a legal job from the businesses (one or two of the offers) */
    if (n >= 3 && rnd_unit(c) < 0.7f) {
        BtOffer lg;
        if (bt_v4_legal_offer(c, &lg, 0)) c->offers[1] = lg;
        if (rnd_unit(c) < 0.3f && bt_v4_legal_offer(c, &lg, 1)) c->offers[2] = lg;
    }
    BtOffer own; /* 2.0: you are the supplier: buyers for your own goods */
    if (bt_own_offer(c, &own)) c->offers[n - 1] = own;
    if (c->sel >= n) c->sel = 0;
}

/* ------------------------------------------------------------------ cards */

void bt_card_push(BtCore *c, const TsCard *k) {
    if (!c->cards_on) return;
    if (c->card.kind == TS_CARD_NONE) {
        c->card = *k;
        c->card_at = c->t;
        c->card_serial++;
        return;
    }
    if (c->card_queued < 3) c->card_queue[c->card_queued++] = *k;
}

static void card_step(BtCore *c) {
    if (c->card.kind == TS_CARD_NONE) return;
    if (c->active && c->stage != BT_STAGE_PICKUP) { /* the panel shows the job */
        memset(&c->card, 0, sizeof(c->card));
        c->card_queued = 0;
        return;
    }
    if (c->t - c->card_at < c->card.secs) return;
    memset(&c->card, 0, sizeof(c->card));
    if (c->card_queued > 0) {
        c->card = c->card_queue[0];
        memmove(c->card_queue, c->card_queue + 1, sizeof(c->card_queue[0]) * (size_t)(c->card_queued - 1));
        c->card_queued--;
        c->card_at = c->t;
        c->card_serial++;
    }
}

static void card_pair(TsCard *k, const char *label, const char *value) {
    if (k->pairs >= TS_CARD_PAIRS || !value || !value[0]) return;
    snprintf(k->label[k->pairs], sizeof(k->label[0]), "%s", label);
    snprintf(k->value[k->pairs], sizeof(k->value[0]), "%s", value);
    k->pairs++;
}

/* ------------------------------------------------------------------ XP and levels */

static const char *unlock_text(BtCore *c, int level, char *out, size_t size) {
    out[0] = 0;
    size_t n = 0;
    for (int d = 0; d < BT_DRUGS; ++d)
        if (bt_drugs[d].level == level) n += (size_t)snprintf(out + n, n < size ? size - n : 0, "%s%s", n ? ", " : "", bt_drug_name(c, d));
    for (int k = 0; k < BT_JOB_KINDS; ++k)
        if (bt_kinds[k].level == level && level > 1)
            n += (size_t)snprintf(out + n, n < size ? size - n : 0, "%s%s", n ? ", " : "", bt_kind_name(c, k));
    if (level == 12 || level == 25)
        n += (size_t)snprintf(out + n, n < size ? size - n : 0, "%s%s", n ? ", " : "", T(c, "längere Touren", "longer tours"));
    for (int i = 0; i < BT_UPGRADES; ++i)
        if (shop_items[i].level == level && level > 1)
            n += (size_t)snprintf(out + n, n < size ? size - n : 0, "%s%s: %s", n ? ", " : "", T(c, "Shop", "Shop"), bt_shop_name(c, i));
    for (int i = 0; i < BT_PROPS; ++i)
        if (bt_prop_defs[i].level == level && bt_prop_defs[i].cost > 0 && level > 1)
            n += (size_t)snprintf(out + n, n < size ? size - n : 0, "%s%s", n ? ", " : "", bt_prop_defs[i].name);
    for (int i = 0; i < BT_ITEMS; ++i)
        if (bt_items[i].level == level && level > 1)
            n += (size_t)snprintf(out + n, n < size ? size - n : 0, "%s%s", n ? ", " : "", c->german ? bt_items[i].de : bt_items[i].en);
    bt_v4_unlock_text(c, level, out, size); /* 4.0: strains, businesses, plantations, challenges, reputation */
    if (!out[0]) snprintf(out, size, "%s", T(c, "Größere Mengen, längere Strecken, mehr Geld", "Bigger amounts, longer routes, more money"));
    return out;
}

static void gain_xp(BtCore *c, int xp) {
    if (xp > 0) c->xp += xp;
    int was = c->level, now = bt_level_for_xp(c->xp);
    if (now <= was) return;
    c->level = now;
    char title[64], text[TS_TEXT];
    for (int l = was + 1; l <= now; ++l) {
        long long bonus = bt_level_bonus(l);
        c->wallet += bonus;
        c->earned += bonus;
        c->st[BT_ST_LEVEL_CR] += bonus;
        char un[TS_TEXT];
        unlock_text(c, l, un, sizeof(un));
        snprintf(text, sizeof(text), "+%s · +2 %s · %.140s", bt_cr(c, bonus), T(c, "Stat-Punkte", "stat points"), un);
        snprintf(title, sizeof(title), "%s %d · %s", T(c, "LEVEL", "LEVEL"), l, bt_rank_name(l, c->german));
        toast(c, TS_ICON_TROPHY, 0, title, text);
        TsCard k;
        memset(&k, 0, sizeof(k));
        k.kind = TS_CARD_TIER;
        k.secs = 7.0f;
        snprintf(k.title, sizeof(k.title), "%s", T(c, "LEVEL UP", "LEVEL UP"));
        snprintf(k.name, sizeof(k.name), "%s %d · %s", T(c, "Level", "Level"), l, bt_rank_name(l, c->german));
        size_t tl = strlen(text);
        if (tl >= sizeof(k.note)) tl = sizeof(k.note) - 1;
        memcpy(k.note, text, tl);
        k.note[tl] = 0;
        bt_utf8_trim(k.note);
        k.money = (int)bonus, k.stars = -1;
        k.tier = l >= 40 ? TS_TIER_PLATINUM : l >= 25 ? TS_TIER_GOLD : l >= 10 ? TS_TIER_SILVER : TS_TIER_BRONZE;
        if (now - was <= 3 || l == now) bt_card_push(c, &k); /* 4.0: many levels at once: only the last cards */
    }
    sound(c, BT_SOUND_LEVELUP);
    save(c);
}

static void lose_xp(BtCore *c, long long xp) {
    long long floor_xp = bt_xp_for_level(c->level); /* never a level down */
    c->xp -= xp;
    if (c->xp < floor_xp) c->xp = floor_xp;
}

/* ------------------------------------------------------------------ the job */

static void end_job(BtCore *c) {
    c->active = 0;
    c->stage = BT_STAGE_PICKUP;
    c->cancel_armed = 0;
    c->job_tab = 0;
    c->patrol_until = 0;
    clear_nav(c);
    c->offer_count = 0;
    c->offers_t = c->t - BT_OFFER_REFRESH_S + 8.0; /* new offers soon */
    save(c);
}

int bt_take_offer(BtCore *c, int index) {
    if (c->active || index < 0 || index >= c->offer_count) return 0;
    BtOffer *o = &c->offers[index];
    char text[TS_TEXT];
    if (!bt_v4_car_ok(c, o, text, sizeof(text))) { /* 4.0 */
        toast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Falsches Auto", "Wrong car"), text);
        return 0;
    }
    if (!bt_car_fits(c, o)) {
        unsigned need = bt_kinds[o->kind].cars;
        if (need && (c->car_group < 0 || !(need >> c->car_group & 1u))) {
            char list[96] = "";
            size_t n = 0;
            for (int g = 0; g < TS_GROUPS; ++g)
                if (need >> g & 1u) n += (size_t)snprintf(list + n, sizeof(list) - n, "%s%s", n ? ", " : "", ts_group_name(g, c->german));
            snprintf(text, sizeof(text), "%s %s", T(c, "Nur mit:", "Only with:"), list);
        } else if (!bt_client_ok(c, o->ctype)) {
            snprintf(text, sizeof(text), "%s: %s", c->german ? bt_clients[o->ctype].de : bt_clients[o->ctype].en,
                     c->german ? bt_clients[o->ctype].what_de : bt_clients[o->ctype].what_en);
        } else {
            char g[24], room[24];
            bt_grams_text(o->grams, c->german, g, sizeof(g));
            bt_grams_text(bt_capacity(c), c->german, room, sizeof(room));
            snprintf(text, sizeof(text), "%s %s, %s %s", g, T(c, "passen nicht rein. Platz:", "won't fit. Room:"), room,
                     T(c, "(Geländewagen, Van, Bus)", "(off-roader, van, bus)"));
        }
        toast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Falsches Auto", "Wrong car"), text);
        return 0;
    }
    return bt_begin_job(c, o);
}

/* the pickup's name: a contract's supplier, or the place your own goods come from */
const char *bt_pickup_name(const BtCore *c, const BtOffer *o) {
    (void)c;
    if (o->mode == BT_MODE_LEGAL) return o->kind == BT_JOB_TAXI ? T(c, "Fahrgast", "Passenger") : o->biz >= 0 && o->biz < BT_BIZ ? bt_biz[o->biz].name : "?";
    return o->mode == BT_MODE_CONTRACT || o->from_prop < 0 ? bt_contacts[o->supplier].name : bt_prop_defs[o->from_prop].name;
}

const char *bt_buyer_name(const BtCore *c, const BtOffer *o, int drop) {
    (void)c;
    if (o->mode == BT_MODE_TRANSFER && o->to_prop >= 0) return bt_prop_defs[o->to_prop].name;
    if (o->mode == BT_MODE_LEGAL) return T(c, "Kunde", "Customer");
    int k = o->client[drop < 0 ? 0 : drop >= BT_MAX_DROPS ? BT_MAX_DROPS - 1 : drop];
    return bt_contacts[k >= 0 && k < BT_CONTACTS ? k : SUPPLIERS].name;
}

int bt_begin_job(BtCore *c, const BtOffer *src) {
    BtOffer copy = *src; /* src may be one of the offers, which are cleared below */
    const BtOffer *o = &copy;
    char text[TS_TEXT];
    if (c->active) return 0;
    if (o->grams > bt_capacity(c)) {
        char g[24], room[24];
        bt_grams_text(o->grams, c->german, g, sizeof(g));
        bt_grams_text(bt_capacity(c), c->german, room, sizeof(room));
        snprintf(text, sizeof(text), "%s / %s %s", g, room, T(c, "Platz im Auto", "room in the car"));
        toast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Passt nicht rein", "Won't fit"), text);
        return 0;
    }
    c->job = *o;
    c->active = 1;
    c->stage = BT_STAGE_PICKUP;
    c->drop_i = 0;
    c->stage_t = c->job_t0 = c->t;
    c->pickup_deadline = c->t + o->pickup_m * BT_ROAD_FACTOR / 12.0f + 120.0f;
    c->heat = c->heat_max = 0.0f;
    c->quality = 100.0f;
    c->crashes = c->harsh_moments = 0;
    c->paid_drops = c->failed_drops = 0;
    c->job_pay = 0;
    c->job_xp = 0;
    c->warned = 0;
    c->patrols = 0;
    c->patrol_until = 0;
    c->driven_m = 0.0f;
    c->job_top = 0.0f;
    c->picked_at = 0;
    c->ambushed = 0;
    c->high_job = 0;
    c->route_n = 0;
    c->chase_extra = 0.0;
    c->cancel_armed = 0;
    c->phone_open = 0;
    c->job_tab = 0;
    remember(c, o->pickup);
    for (int i = 0; i < o->drops; ++i) remember(c, o->dest[i]);
    c->offer_count = 0;
    bt_v4_job_begin(c);
    nav_to_stage(c);
    char what[96];
    bt_cargo_text(c, o, what, sizeof(what));
    snprintf(text, sizeof(text), "%s · %s %s (%s)", what, T(c, "abholen bei", "pick up at"), bt_pickup_name(c, o), bt_place(c, o->pickup));
    toast(c, TS_ICON_ROADS, TS_SOUND_NOTIFY,
          o->mode == BT_MODE_LEGAL ? bt_kind_name(c, o->kind) : o->mode == BT_MODE_TRANSFER ? T(c, "Transport", "Transport") : o->mode == BT_MODE_OWN ? T(c, "Eigene Ware verkaufen", "Selling own goods") : bt_kind_name(c, o->kind),
          text);
    return 1;
}

void bt_cancel(BtCore *c) {
    if (!c->active) return;
    int had = bt_carrying(c);
    if (c->stage == BT_STAGE_CHASE) { /* no way out of a chase by the menu */
        toast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Geht nicht", "Not now"), T(c, "Erst die Polizei abhängen!", "Lose the police first!"));
        return;
    }
    if (had && c->job.mode != BT_MODE_CONTRACT) c->streak = 0;
    else if (had) {
        if (c->trust[c->job.supplier] > 2) c->trust[c->job.supplier] -= 2;
        else c->trust[c->job.supplier] = 0;
        c->streak = 0;
        chat(c, 3, bt_contacts[c->job.supplier].name, T(c, "Du hast meine Ware weggeworfen? Das merk ich mir.", "You dumped my goods? I'll remember that."));
    }
    bt_log_job(c, BT_LOG_CANCEL);
    toast(c, TS_ICON_NONE, TS_SOUND_TICK_END, T(c, "Auftrag abgebrochen", "Job cancelled"),
          had ? T(c, "Die Ware ist entsorgt.", "The goods are dumped.") : T(c, "Der Lieferant sucht sich wen anders.", "The supplier finds someone else."));
    end_job(c);
}

float bt_escape_need(const BtCore *c) {
    float need = ((bt_has(c, BT_UP_JAMMER) ? 520.0f : BT_ESCAPE_M) - 80.0f * (float)bt_talent(c, BT_T_GETAWAY)) * bt_sf(c, BT_S_DRIVE, -0.025f) * bt_diff(c, 3);
    need *= bt_v4_escape_mult(c); /* 4.0: the car's talents, the stars */
    return need < 300.0f ? 300.0f : need;
}

static void start_chase(BtCore *c, int sting) {
    c->chase_from = c->stage == BT_STAGE_HANDOFF ? BT_STAGE_DROP : c->stage;
    c->stage = BT_STAGE_CHASE;
    c->stage_t = c->chase_t0 = c->t;
    c->chase_sting = sting;
    c->far_since = c->slow_since = c->close_since = 0.0;
    trail_reset(c);
    c->cop_s = c->car_s - (sting ? 45.0f : 180.0f);
    c->cop_speed = (27.0f + 1.5f * (float)c->police + 0.8f * c->wanted) * bt_sf(c, BT_S_DRIVE, -0.005f);
    bt_v4_chase_start(c); /* 4.0: faster cars, spike strips, roadblocks, the helicopter */
    c->st[BT_ST_CHASES]++;
    if (sting) c->st[BT_ST_STINGS]++;
    c->patrol_until = 0;
    clear_nav(c);
    sound(c, BT_SOUND_SIREN);
    toast(c, TS_ICON_NONE, 0, T(c, "POLIZEI!", "POLICE!"),
          sting ? T(c, "Das war eine Falle! Hau ab!", "It was a sting! Get away!")
                : T(c, "Du bist aufgefallen. Häng sie ab!", "You've been spotted. Shake them off!"));
    char text[TS_TEXT];
    snprintf(text, sizeof(text), T(c, "%s, sofort rechts ranfahren!", "%s, pull over now!"), c->car_name[0] ? c->car_name : T(c, "Fahrzeug", "Vehicle"));
    chat(c, 2, T(c, "Polizeifunk", "Police radio"), text);
}

static void busted(BtCore *c) {
    bt_log_job(c, BT_LOG_BUSTED);
    c->busts++;
    c->streak = 0;
    c->wanted = clampf(c->wanted + 1.0f, 0.0f, 6.0f);
    long long need = bt_xp_need(c->level);
    long long penalty = bt_has_conn(c, BT_C_JUDGE) ? 0 : need * (bt_has(c, BT_UP_LAWYER) ? 3 : 8) / 100;
    lose_xp(c, penalty);
    c->cooldown_until = c->t + (bt_has_conn(c, BT_C_JUDGE) ? 15.0 : bt_has(c, BT_UP_LAWYER) ? 30.0 : 90.0) * clampf(1.0f - 0.01f * (float)bt_fx(c, BT_FX_LIELOW), 0.2f, 1.0f);
    sound(c, BT_SOUND_BUST);
    char g[96], text[TS_TEXT];
    bt_cargo_text(c, &c->job, g, sizeof(g));
    snprintf(text, sizeof(text), T(c, "%s beschlagnahmt · -%lld XP · untertauchen", "%s seized · -%lld XP · lie low"), g, penalty);
    toast(c, TS_ICON_NONE, 0, T(c, "ERWISCHT!", "BUSTED!"), text);
    chat(c, 3, T(c, "Polizeifunk", "Police radio"), T(c, "Hände ans Lenkrad! Fahrer festgenommen.", "Hands on the wheel! Driver in custody."));
    TsCard k;
    memset(&k, 0, sizeof(k));
    k.kind = TS_CARD_SHIFT;
    k.secs = 9.0f;
    snprintf(k.title, sizeof(k.title), "%s", T(c, "ERWISCHT", "BUSTED"));
    snprintf(k.name, sizeof(k.name), "%.47s", g);
    bt_utf8_trim(k.name);
    snprintf(k.note, sizeof(k.note), "%s", T(c, "Die Ware ist weg. Tauch unter und fang neu an.", "The goods are gone. Lie low and start again."));
    k.money = -1, k.stars = -1, k.tier = -1;
    char v[24];
    snprintf(v, sizeof(v), "-%lld", penalty);
    card_pair(&k, "XP", v);
    bt_stars(c->wanted, v, sizeof(v));
    card_pair(&k, T(c, "Fahndung", "Wanted"), v);
    if (c->job_pay > 0) card_pair(&k, T(c, "Schon kassiert", "Already paid"), bt_cr(c, c->job_pay));
    bt_card_push(c, &k);
    end_job(c);
}

static void next_drop_or_finish(BtCore *c);

static void escaped(BtCore *c) {
    c->escapes++;
    c->job_xp += 40;
    if (!bt_has(c, BT_UP_BURNER)) c->wanted = clampf(c->wanted + 1.0f, 0.0f, 6.0f);
    c->heat = bt_has(c, BT_UP_BURNER) ? 15.0f : 35.0f;
    c->chase_extra += c->t - c->chase_t0;
    c->deadline += c->t - c->chase_t0; /* the buyer waits for you */
    sound(c, BT_SOUND_ESCAPE);
    if (c->chase_sting) {
        toast(c, TS_ICON_TROPHY, 0, T(c, "Abgehängt!", "Got away!"), T(c, "Die Falle ist geplatzt. Weiter.", "The sting failed. Move on."));
        c->stings_seen++;
        c->failed_drops++;
        c->stage = BT_STAGE_DROP;
        next_drop_or_finish(c);
        return;
    }
    toast(c, TS_ICON_TROPHY, 0, T(c, "Abgehängt!", "Got away!"), T(c, "Jetzt schnell weiter zum Kunden.", "Now on to the buyer, quick."));
    chat(c, 2, T(c, "Polizeifunk", "Police radio"), T(c, "Sichtkontakt verloren. Fahndung läuft.", "Lost visual. Search continues."));
    c->stage = c->chase_from;
    c->stage_t = c->t;
    nav_to_stage(c);
}

void bt_bribe_result(BtCore *c, int success) {
    if (!c->active || c->stage != BT_STAGE_CHASE) return;
    if (success) {
        float w = c->wanted;
        int esc = c->escapes;
        toast(c, TS_ICON_PAYOUT, 0, T(c, "Bestochen", "Bribed"), T(c, "Die Beamten haben nichts gesehen.", "The officers saw nothing."));
        escaped(c);
        c->wanted = w;
        c->escapes = esc;
        c->heat = 10.0f;
    } else {
        c->cop_speed += 3.0f;
        c->wanted = clampf(c->wanted + 0.5f, 0.0f, 6.0f);
        sound(c, BT_SOUND_SIREN);
        toast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Bestechung abgelehnt!", "Bribe refused!"), T(c, "Das Geld ist weg und sie geben Gas.", "The money's gone and they speed up."));
    }
}

static void chase_step(BtCore *c) {
    int v4 = bt_v4_chase_step(c); /* 4.0 */
    if (v4 == 1) return escaped(c);
    float gap = c->car_s - c->cop_s;
    float need = bt_escape_need(c);
    double t = c->t;
    if (v4 == 2) c->far_since = 0.0; /* the helicopter sees you */
    else if (gap > need) {
        if (c->far_since <= 0.0) c->far_since = t;
        if (t - c->far_since >= BT_ESCAPE_HOLD_S) return escaped(c);
    } else c->far_since = 0.0;
    if (gap < 30.0f && c->speed < 4.0f) {
        if (c->slow_since <= 0.0) c->slow_since = t;
        if (t - c->slow_since >= 2.5) return busted(c);
    } else c->slow_since = 0.0;
    if (gap < 10.0f) {
        if (c->close_since <= 0.0) c->close_since = t;
        if (t - c->close_since >= 4.0) return busted(c);
    } else c->close_since = 0.0;
    if (t - c->chase_t0 > BT_CHASE_MAX_S + (c->wanted >= 4.0f ? 60.0 : 0.0)) return gap > 300.0f && v4 != 2 ? escaped(c) : v4 == 2 && gap > 300.0f ? (void)(c->chase_t0 = t - BT_CHASE_MAX_S + 20.0) : busted(c);
    /* the siren again while they're close, the radio now and then */
    if (gap < 300.0f && (int)((t - c->chase_t0) / 12.0) != (int)((t - 0.1 - c->chase_t0) / 12.0)) sound(c, BT_SOUND_SIREN);
    if ((int)((t - c->chase_t0) / 25.0) != (int)((t - 0.1 - c->chase_t0) / 25.0)) {
        sound(c, BT_SOUND_RADIO);
        chat(c, 2, T(c, "Polizeifunk", "Police radio"), line_of(c, 3, L_RADIO, (int)(sizeof(L_RADIO) / sizeof(L_RADIO[0]))));
    }
}

static void finish_job(BtCore *c) {
    int all = c->failed_drops == 0;
    int ghost = c->heat_max < 25.0f && all;
    long long bonus = 0;
    if (ghost) bonus += c->job_pay * 15 / 100, c->clean_runs++;
    if (all) c->streak++;
    else c->streak = 0;
    if (c->streak > c->best_streak) c->best_streak = c->streak;
    int streak_pct = c->streak >= 3 ? 5 * (c->streak - 2 < 5 ? c->streak - 2 : 5) : 0;
    bonus += c->job_pay * streak_pct / 100;
    int late = c->t > c->deadline;
    if (c->job.kind == BT_JOB_EXPRESS && !late && all) bonus += c->job_pay * 20 / 100, c->express_done++;
    if (c->job.kind == BT_JOB_CARTEL && all) c->cartel_done++;
    /* 3.0: full-throttle jobs */
    if (c->job.kind == BT_JOB_RUSH && all) {
        double early = c->deadline - c->t;
        if (early > 0.0) {
            bonus += (long long)((double)c->job_pay * (early / c->job.limit_s) * 0.8);
            c->st[BT_ST_SECONDS_EARLY] += (long long)early;
        }
        c->st[BT_ST_RUSH]++;
    }
    if (c->job.kind == BT_JOB_HOTSHOT && all && c->quality >= 60.0f) c->st[BT_ST_HOTSHOT]++, bonus += c->job_pay * 15 / 100;
    if (c->job.kind == BT_JOB_HUNTED && all) c->st[BT_ST_HUNTED]++;
    int liked = c->job.mode == BT_MODE_CONTRACT && bt_client_likes(c, c->job.ctype) && c->paid_drops > 0;
    if (liked) bonus += c->job_pay * 20 / 100; /* 3.1: the right car for this buyer */
    c->wallet += bonus;
    long long total = c->job_pay + bonus;
    c->earned += total;
    if (total > c->best_pay) c->best_pay = (int)total;
    if (c->job.trip_m > c->longest_m) c->longest_m = c->job.trip_m;
    int transfer = c->job.mode == BT_MODE_TRANSFER;
    int legal = c->job.mode == BT_MODE_LEGAL;
    if (transfer && c->paid_drops) c->st[BT_ST_TRANSPORTS]++;
    if (c->job.mode == BT_MODE_OWN && c->paid_drops) c->st[BT_ST_OWN_SOLD]++, bt_daily_add(c, BT_D_OWN, -1, 1);
    if (c->paid_drops > 0 && !transfer) {
        c->deliveries++;
        if (c->job.mode == BT_MODE_CONTRACT) c->grams[c->job.drug] += (long long)c->job.grams * c->paid_drops / c->job.drops;
        else if (c->job.item < BT_DRUGS) c->grams[c->job.item] += c->job.amount;
    }
    /* XP: the offer's, by how it went */
    float q = c->quality / 100.0f;
    float xpf = (float)c->paid_drops / (float)c->job.drops * (0.6f + 0.4f * q) * (late ? 0.8f : 1.0f) * (ghost ? 1.25f : 1.0f);
    int xp = (int)((float)c->job.xp * xpf + 0.5f) + c->job_xp + (c->streak >= 3 ? 10 * (c->streak - 2) : 0);
    if (c->paid_drops == 0) xp = c->job_xp;
    xp = (int)((float)xp * bt_car_xp_mult(c) * (liked ? 1.25f : 1.0f) + 0.5f);
    if (all && c->paid_drops > 0 && (c->job.kind == BT_JOB_VIP || c->job.kind == BT_JOB_PARTY)) bt_vip_done(c, c->job.kind == BT_JOB_PARTY);
    int crit = c->paid_drops > 0 && (float)(rnd(c) % 1000u) < 10.0f * (float)bt_stat(c, BT_S_LUCK);
    if (crit) xp *= 2;
    if (c->paid_drops > 0 && !transfer) {
        bt_daily_add(c, BT_D_DELIVER, -1, 1);
        if (c->job.mode == BT_MODE_CONTRACT) bt_daily_add(c, BT_D_DRUG, c->job.drug, 1);
        bt_daily_add(c, BT_D_EARN, -1, (int)(total > 2000000000LL ? 2000000000LL : total));
        if (ghost) bt_daily_add(c, BT_D_GHOST, -1, 1);
        if (c->job.kind == BT_JOB_EXPRESS || c->job.kind == BT_JOB_RUSH || c->job.kind == BT_JOB_HOTSHOT || c->job.kind == BT_JOB_HUNTED)
            bt_daily_add(c, BT_D_FAST, -1, 1);
        if (c->job.mode == BT_MODE_CONTRACT) c->drug_cr[c->job.drug] += total;
        else if (c->job.item >= 0 && c->job.item < BT_DRUGS) c->drug_cr[c->job.item] += total;
        if (bt_police_free_here(c)) c->st[BT_ST_FREEZONE]++;
    }
    bt_daily_add(c, BT_D_CARGO_KM, -1, (int)(c->driven_m / 1000.0f));
    c->job_pay = total;
    c->job_xp = xp;
    bt_log_job(c, c->failed_drops == 0 ? BT_LOG_DONE : BT_LOG_PART);
    char text[TS_TEXT], g[96];
    bt_cargo_text(c, &c->job, g, sizeof(g));
    if (transfer) snprintf(text, sizeof(text), "%s · +%d XP", g, xp);
    else snprintf(text, sizeof(text), "%s · +%d XP%s%s", bt_cr(c, total), xp, ghost ? T(c, " · Unsichtbar!", " · Ghost!") : "",
                  crit ? T(c, " · GLÜCK: doppelte XP!", " · LUCK: double XP!") : "");
    toast(c, transfer ? TS_ICON_ROADS : TS_ICON_PAYOUT, transfer ? TS_SOUND_NOTIFY : TS_SOUND_PAYOUT,
          transfer ? T(c, "Transport erledigt", "Transport done") : legal && c->paid_drops ? T(c, "Auftrag erledigt", "Job done") : c->paid_drops ? T(c, "Deal abgeschlossen", "Deal done") : T(c, "Nichts verdient", "Nothing earned"), text);
    TsCard k;
    memset(&k, 0, sizeof(k));
    k.kind = TS_CARD_RIDE;
    k.secs = 9.0f;
    snprintf(k.title, sizeof(k.title), "%s", transfer ? T(c, "TRANSPORT ERLEDIGT", "TRANSPORT DONE") : legal && c->paid_drops ? T(c, "AUFTRAG ERLEDIGT", "JOB DONE") : c->paid_drops ? T(c, "DEAL ABGESCHLOSSEN", "DEAL DONE") : T(c, "AUFTRAG VORBEI", "JOB OVER"));
    snprintf(k.name, sizeof(k.name), "%.47s", g);
    bt_utf8_trim(k.name);
    if (ghost) snprintf(k.note, sizeof(k.note), "%s", T(c, "Unsichtbar: niemand hat was gemerkt (+15 %)", "Ghost: nobody noticed a thing (+15 %)"));
    else if (late) snprintf(k.note, sizeof(k.note), "%s", T(c, "Zu spät angekommen", "Arrived late"));
    else snprintf(k.note, sizeof(k.note), "%s", bt_kind_name(c, c->job.kind));
    k.money = transfer ? -1 : (int)total;
    k.stars = q >= 0.95f ? 5 : q >= 0.8f ? 4 : q >= 0.6f ? 3 : q >= 0.4f ? 2 : 1;
    k.tier = -1;
    char v[24];
    snprintf(v, sizeof(v), "+%d", xp);
    card_pair(&k, "XP", v);
    snprintf(v, sizeof(v), "%d%%", (int)(c->heat_max + 0.5f));
    card_pair(&k, T(c, "Heat max", "Max heat"), v);
    bt_time(v, sizeof(v), c->t - c->job_t0);
    card_pair(&k, T(c, "Zeit", "Time"), v);
    if (c->streak >= 2) {
        snprintf(v, sizeof(v), "%d", c->streak);
        card_pair(&k, T(c, "Serie", "Streak"), v);
    }
    bt_card_push(c, &k);
    end_job(c);
    gain_xp(c, xp);
}

static void next_drop_or_finish(BtCore *c) {
    if (c->drop_i + 1 >= c->job.drops) return finish_job(c);
    c->drop_i++;
    c->stage = BT_STAGE_DROP;
    c->stage_t = c->leg_t = c->t;
    nav_to_stage(c);
    char text[TS_TEXT];
    snprintf(text, sizeof(text), "%s %d/%d: %s", T(c, "Kunde", "Buyer"), c->drop_i + 1, c->job.drops, bt_place(c, c->job.dest[c->drop_i]));
    toast(c, TS_ICON_ROADS, TS_SOUND_NOTIFY, T(c, "Nächster Kunde", "Next buyer"), text);
}

static void handoff_done(BtCore *c) {
    if (c->job.mode == BT_MODE_TRANSFER) {
        bt_job_delivered(c);
        c->paid_drops++;
        next_drop_or_finish(c);
        return;
    }
    if (c->job.mode == BT_MODE_LEGAL) { /* 4.0: a legal job: pay, a tip, no gangs */
        double late = c->t - c->deadline;
        float lf = late > 0.0 ? clampf(1.0f - (float)late / 240.0f, 0.4f, 1.0f) : 1.0f;
        float q = 0.5f + 0.5f * c->quality / 100.0f;
        long long pay = (long long)((float)c->job.pay / (float)c->job.drops * q * lf + 0.5f) / 10 * 10;
        long long tip = late <= 0.0 && c->quality >= 90.0f ? pay / 10 / 10 * 10 : 0;
        c->job_pay += pay + tip;
        c->wallet += pay + tip;
        c->paid_drops++;
        sound(c, BT_SOUND_HANDOFF);
        static const char *const ok_de[4] = {"Danke, stimmt so!", "Perfekt, genau pünktlich.", "Super, bis zum nächsten Mal!", "Endlich! Danke dir."};
        static const char *const ok_en[4] = {"Thanks, keep the change!", "Perfect, right on time.", "Great, see you next time!", "Finally! Thanks."};
        static const char *const meh_de[3] = {"Na endlich. Kalt ist es auch.", "Hat ja gedauert ...", "Nächstes Mal schneller, ja?"};
        static const char *const meh_en[3] = {"About time. And it's cold.", "That took a while ...", "Faster next time, yes?"};
        int good = late <= 0.0 && c->quality >= 70.0f;
        chat(c, good ? 1 : 2, T(c, "Kunde", "Customer"), good ? (c->german ? ok_de[rnd_below(c, 4)] : ok_en[rnd_below(c, 4)]) : (c->german ? meh_de[rnd_below(c, 3)] : meh_en[rnd_below(c, 3)]));
        next_drop_or_finish(c);
        return;
    }
    int client = c->job.client[c->drop_i];
    double late_s = c->t - c->deadline;
    float late_f = 1.0f;
    if (late_s > 0.0) late_f = c->job.kind == BT_JOB_EXPRESS ? 0.5f : clampf(1.0f - (float)late_s / 300.0f, 0.5f, 1.0f);
    float q = 0.5f + 0.5f * c->quality / 100.0f;
    long long pay = (long long)((float)c->job.pay / (float)c->job.drops * q * late_f + 0.5f);
    pay = pay / 10 * 10;
    c->job_pay += pay;
    c->wallet += pay;
    c->paid_drops++;
    bt_gangs_sale(c, c->job.dest[c->drop_i], pay);
    if (c->trust[client] < 250) c->trust[client]++;
    if (c->trust[c->job.supplier] < 250 && c->drop_i + 1 >= c->job.drops) c->trust[c->job.supplier]++;
    sound(c, BT_SOUND_HANDOFF);
    int happy = c->quality >= 80.0f && late_s <= 0.0;
    chat(c, happy ? 1 : 2, bt_contacts[client].name,
         happy ? line_of(c, 1, L_HAPPY, (int)(sizeof(L_HAPPY) / sizeof(L_HAPPY[0]))) : line_of(c, 2, L_MEH, (int)(sizeof(L_MEH) / sizeof(L_MEH[0]))));
    next_drop_or_finish(c);
}

static void patrol_step(BtCore *c) {
    if (c->stage != BT_STAGE_DROP) return;
    if (c->patrol_until > 0.0 && c->t >= c->patrol_until) { /* a patrol ends */
        c->patrol_until = 0.0;
        if (c->heat - c->patrol_heat0 < 15.0f) {
            c->job_xp += 20;
            toast(c, TS_ICON_TROPHY, 0, T(c, "Die Streife biegt ab", "The patrol turns off"), T(c, "Cool geblieben: +20 XP", "Kept your cool: +20 XP"));
        }
    }
    if (c->patrol_next <= 0.0) c->patrol_next = c->t + rnd_range(c, 40.0f, 110.0f) / police_factor(c);
    if (c->patrol_warn_t > 0.0) { /* the spotter's warning: it comes now */
        if (c->t < c->patrol_warn_t) return;
        c->patrol_warn_t = 0.0;
        c->patrols++;
        c->patrol_until = c->t + 25.0;
        c->patrol_heat0 = c->heat;
        sound(c, BT_SOUND_RADIO);
        toast(c, TS_ICON_NONE, 0, T(c, "Streifenwagen hinter dir!", "Patrol car behind you!"), T(c, "Ganz normal fahren.", "Drive normally."));
        return;
    }
    if (c->t < c->patrol_next || c->patrol_until > 0.0 || bt_immune(c) || bt_police_free_here(c) || bt_job_legal(c)) return;
    c->patrol_next = c->t + rnd_range(c, 60.0f, 140.0f) / police_factor(c);
    float chance = 0.25f + 0.12f * (float)c->police + 0.07f * c->wanted;
    if (c->job.kind == BT_JOB_CARTEL && c->patrols == 0) chance = 1.0f;
    if (c->road == BT_ROAD_OFFROAD) chance *= 0.3f;
    if (rnd_unit(c) >= chance) return;
    if (c->spotters > 0 || bt_has_conn(c, BT_C_COP)) { /* warned 10 s before */
        c->patrol_warn_t = c->t + 10.0;
        toast(c, TS_ICON_NONE, BT_SOUND_RADIO, c->spotters > 0 ? T(c, "Späher meldet", "Spotter reports") : T(c, "Dein Kontakt bei der Polizei", "Your contact at the police"),
              T(c, "Streife kommt in 10 Sekunden! Runter vom Gas.", "Patrol in 10 seconds! Ease off."));
        return;
    }
    c->patrols++;
    c->st[BT_ST_PATROLS]++;
    c->patrol_until = c->t + 25.0;
    c->patrol_heat0 = c->heat;
    sound(c, BT_SOUND_RADIO);
    toast(c, TS_ICON_NONE, 0, T(c, "Streifenwagen hinter dir!", "Patrol car behind you!"),
          T(c, "25 Sekunden ganz normal fahren. Kein Tempo, keine Show.", "Drive normally for 25 seconds. No speeding, no show."));
}

static void heat_warnings(BtCore *c) {
    if (c->heat >= 50.0f && !(c->warned & 1)) {
        c->warned |= 1;
        sound(c, TS_SOUND_TICK);
        toast(c, TS_ICON_NONE, 0, T(c, "Du fällst auf", "You're drawing looks"), T(c, "Heat 50 %: fahr ruhiger!", "Heat 50 %: drive calmer!"));
    }
    if (c->heat >= 80.0f && !(c->warned & 2)) {
        c->warned |= 2;
        sound(c, TS_SOUND_ERROR);
        toast(c, TS_ICON_NONE, 0, T(c, "Die Polizei wird aufmerksam!", "The police are noticing!"),
              T(c, "Heat 80 %: runter vom Gas!", "Heat 80 %: ease off!"));
    }
    if (c->heat < 40.0f) c->warned &= ~1;
    if (c->heat < 65.0f) c->warned &= ~2;
    /* a checkpoint ahead */
    for (int i = 0; i < BT_CHECKPOINTS; ++i) {
        if (c->cp[i].place < 0 || c->t >= c->cp[i].until) continue;
        float d = bt_dist(c->car.pos, ts_places[c->cp[i].place].pos) - c->cp[i].radius;
        float warn = bt_has(c, BT_UP_SCANNER) ? 700.0f : 300.0f;
        if (d < warn && d > 0.0f && !(c->warned & (16 << i))) {
            c->warned |= 16 << i;
            char text[TS_TEXT];
            char km[24];
            bt_km(c, km, sizeof(km), d);
            snprintf(text, sizeof(text), T(c, "In %s · langsam (unter 40) durchfahren oder umfahren", "In %s · roll through slowly (under 40) or go round"), km);
            sound(c, BT_SOUND_RADIO);
            toast(c, TS_ICON_NONE, 0, T(c, "Polizeikontrolle voraus!", "Police checkpoint ahead!"), text);
        }
        if (d > warn + 400.0f) c->warned &= ~(16 << i);
    }
}

static void job_step(BtCore *c) {
    switch (c->stage) {
    case BT_STAGE_PICKUP:
        if (c->t > c->pickup_deadline) {
            toast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Zu spät", "Too late"), T(c, "Der Lieferant ist weg.", "The supplier has left."));
            bt_log_job(c, BT_LOG_LATE_PICKUP);
            c->streak = 0;
            end_job(c);
            return;
        }
        if (arrived_at(c, ts_places[c->job.pickup].pos) && c->speed < BT_STOPPED_SPEED) {
            c->stage = BT_STAGE_LOADING;
            c->stage_t = c->t;
        }
        break;
    case BT_STAGE_LOADING:
        if (c->speed > BT_LEAVE_SPEED) {
            c->stage = BT_STAGE_PICKUP;
            toast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Bleib stehen!", "Stay put!"), T(c, "Die Ware ist noch nicht drin.", "The goods aren't in yet."));
            break;
        }
        if (c->t - c->stage_t >= BT_LOAD_S) {
            char text[TS_TEXT];
            bt_job_loaded(c);
            c->picked_at = (double)c->now;
            if (c->job.mode != BT_MODE_CONTRACT && c->job.amount <= 0) {
                toast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Nichts mehr da", "Nothing left"), T(c, "Die Ware ist schon weg.", "The goods are gone already."));
                end_job(c);
                return;
            }
            if (c->job.mode == BT_MODE_CONTRACT) {
                snprintf(text, sizeof(text), line_of(c, 0, L_LOAD, (int)(sizeof(L_LOAD) / sizeof(L_LOAD[0]))), bt_drugs[c->job.drug].street);
                chat(c, 0, bt_contacts[c->job.supplier].name, text);
            } else {
                char what[96];
                bt_cargo_text(c, &c->job, what, sizeof(what));
                snprintf(text, sizeof(text), "%s %s", what, T(c, "eingeladen. Ruhig fahren.", "loaded. Drive calmly."));
                chat(c, 0, bt_pickup_name(c, &c->job), text);
            }
            c->stage = BT_STAGE_DROP;
            c->stage_t = c->leg_t = c->t;
            c->deadline = c->t + c->job.limit_s;
            c->patrol_next = 0.0;
            c->road = BT_ROAD_UNKNOWN; /* the limit at once */
            nav_to_stage(c);
            char what[96];
            bt_cargo_text(c, &c->job, what, sizeof(what));
            char tm[16];
            bt_time(tm, sizeof(tm), c->job.limit_s);
            snprintf(text, sizeof(text), "%s · %s %s · %s", what, T(c, "Zeit", "Time"), tm, bt_place(c, c->job.dest[0]));
            toast(c, TS_ICON_ROADS, TS_SOUND_NOTIFY, T(c, "Ware an Bord", "Goods on board"), text);
            if (bt_job_legal(c)) bt_story_banter(c, BT_BANTER_LEGAL);
            if (c->job.kind == BT_JOB_HUNTED) bt_story_banter(c, BT_BANTER_HUNTED);
            if (c->job.kind == BT_JOB_HOTSHOT) bt_story_banter(c, BT_BANTER_HOT);
            if (c->job.kind == BT_JOB_HOTSHOT)
                toast(c, TS_ICON_NONE, TS_SOUND_TICK, T(c, "Heiße Ware!", "Hot goods!"),
                      T(c, "Nach 25 Sekunden: unter 70 km/h verdirbt sie. Gib Gas!", "After 25 seconds: under 70 km/h it spoils. Floor it!"));
            if (c->job.kind == BT_JOB_HUNTED) {
                c->heat = 100.0f;
                return start_chase(c, 0);
            }
        }
        break;
    case BT_STAGE_DROP:
        heat_warnings(c);
        patrol_step(c);
        if (c->heat >= 100.0f) return start_chase(c, 0);
        if (c->t > c->deadline && !(c->warned & 8)) {
            c->warned |= 8;
            toast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Du bist zu spät", "You're late"),
                  c->job.kind == BT_JOB_EXPRESS ? T(c, "Eilauftrag: nur noch halbe Bezahlung.", "Express: half pay now.")
                                                : T(c, "Der Kunde zieht dir was ab.", "The buyer takes something off."));
        }
        if (arrived_at(c, ts_places[c->job.dest[c->drop_i]].pos) && c->speed < BT_STOPPED_SPEED) {
            c->stage = BT_STAGE_HANDOFF;
            c->stage_t = c->t;
        }
        break;
    case BT_STAGE_HANDOFF:
        if (c->speed > BT_LEAVE_SPEED) {
            c->stage = BT_STAGE_DROP;
            toast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Bleib stehen!", "Stay put!"), T(c, "Die Übergabe läuft noch.", "The handoff isn't done."));
            break;
        }
        if (c->job.kind == BT_JOB_DEADDROP && !bt_v4_on_foot(c)) { /* 4.0: the dead drop: out of the car */
            if (!(c->warned & 64)) {
                c->warned |= 64;
                toast(c, TS_ICON_NONE, TS_SOUND_TICK, T(c, "Toter Briefkasten", "Dead drop"),
                      T(c, "Aussteigen und zu Fuß ablegen (Gripline: F / LS+Y, sonst Stadt-Tab: Aussteigen).", "Get out and drop it on foot (Gripline: F / LS+Y, else City tab: get out)."));
            }
            c->stage_t = c->t;
            break;
        }
        if (c->job.sting == c->drop_i && bt_immune(c)) c->job.sting = -1; /* they know who protects you */
        if (c->job.sting == c->drop_i && c->t - c->stage_t >= 1.5) {
            chat(c, 3, bt_contacts[c->job.client[c->drop_i]].name, T(c, "Moment ... Polizei! Du bist festgenommen!", "Hold on ... police! You're under arrest!"));
            c->job.sting = -1;
            return start_chase(c, 1);
        }
        if (c->t - c->stage_t >= BT_HANDOFF_S) handoff_done(c);
        break;
    case BT_STAGE_CHASE:
        chase_step(c);
        break;
    }
}

void bt_step(BtCore *c) {
    double dt = c->step_last > 0.0 && c->t >= c->step_last ? c->t - c->step_last : 0.0;
    c->step_last = c->t > 0.0 ? c->t : 1e-9;
    bt_tele_step(c, dt);
    bt_v4_step(c, dt); /* 4.0 */
    bt_life_step(c);
    bt_gangs_step(c);
    bt_empire_step(c);
    road_step(c);
    checkpoint_step(c);
    card_step(c);
    if (c->active) {
        job_step(c);
    } else if (c->car_ok && c->t >= c->cooldown_until) {
        int stale = c->offer_count == 0 || c->t - c->offers_t > BT_OFFER_REFRESH_S;
        if (stale && c->t - c->offers_t > 6.0) {
            int had = c->offer_count;
            bt_refresh_offers(c);
            if (!had && c->offer_count && !c->phone_open) {
                char text[TS_TEXT];
                snprintf(text, sizeof(text), T(c, "%d neue Aufträge auf dem Wegwerfhandy", "%d new jobs on the burner"), c->offer_count);
                toast(c, TS_ICON_NONE, TS_SOUND_REQUEST, "Blow Taxi", text);
            }
        }
    }
}

/* ------------------------------------------------------------------ the phone's keys */

static int tab_items(const BtCore *c) {
    switch (c->tab) {
    case BT_TAB_JOBS: return c->offer_count;
    case BT_TAB_GOODS: return BT_DRUGS + BT_STRAINS + BT_JOB_KINDS;
    case BT_TAB_GARAGE: return c->odo_n;
    case BT_TAB_SHOP: return BT_UPGRADES;
    case BT_TAB_SETTINGS: return c->pick_row >= 0 ? c->setting_choices[c->pick_row] : c->setting_count;
    default: return 0;
    }
}

/* 2.0: the job page's extra button: a bribe in a chase, grease money when it gets hot */
int bt_job_action(const BtCore *c) {
    if (!c->active) return 0;
    if (c->stage == BT_STAGE_CHASE) return BT_BUY_BRIBE;
    if ((c->stage == BT_STAGE_DROP || c->stage == BT_STAGE_HANDOFF) && c->heat >= 40.0f) return BT_BUY_GREASE;
    return 0;
}

void bt_phone_toggle(BtCore *c) {
    c->phone_open = !c->phone_open;
    c->cancel_armed = 0;
    c->pick_row = -1;
    c->job_sel = 0;
    if (c->phone_open && !c->active && (!c->offer_count || c->t - c->offers_t > BT_OFFER_REFRESH_S)) bt_refresh_offers(c);
    if (c->phone_open) bt_renew_nav(c);
}

static void phone_move(BtCore *c, int dir) {
    c->cancel_armed = 0;
    if (c->active) {
        if (c->job_tab == 0 && bt_job_action(c)) c->job_sel = !c->job_sel;
        return;
    }
    if (c->tab == BT_TAB_EMPIRE) return bt_empire_next(c, dir);
    if (bt_v4_tab(c->tab)) return bt_v4_next(c, dir);
    if (bt_v3_tab(c->tab)) return bt_v3_next(c, dir);
    if (c->tab == BT_TAB_PROFILE) return bt_profile_next(c, dir);
    int n = tab_items(c);
    if (c->tab == BT_TAB_SETTINGS && c->pick_row >= 0) {
        if (n) c->pick_sel = (c->pick_sel + n + dir) % n;
        return;
    }
    if (n) c->sel = (c->sel + n + dir) % n;
}

void bt_phone_next(BtCore *c) {
    if (!c->phone_open) return bt_phone_toggle(c);
    phone_move(c, 1);
}

void bt_phone_prev(BtCore *c) {
    if (!c->phone_open) return;
    phone_move(c, -1);
}

void bt_phone_tab(BtCore *c, int direction) {
    if (!c->phone_open) return;
    c->cancel_armed = 0;
    if (c->active) {
        c->job_tab = !c->job_tab;
        return;
    }
    c->pick_row = -1;
    c->tab = (c->tab + BT_TABS + (direction < 0 ? -1 : 1)) % BT_TABS;
    c->sel = 0;
    c->emp_prop = -1, c->emp_pick = 0;
    c->prof_view = 0, c->prof_sel = 0;
    c->v_view = 0, c->v_sel = 0, c->v_item = 0;
    c->v4.city_view = c->v4.city_sel = 0, c->v4.gar_view = c->v4.gar_sel = 0;
}

void bt_phone_back(BtCore *c) {
    if (!c->phone_open) return;
    if (c->pick_row >= 0) {
        c->pick_row = -1;
        return;
    }
    if (!c->active && c->tab == BT_TAB_EMPIRE && bt_empire_back(c)) return;
    if (!c->active && c->tab == BT_TAB_PROFILE && bt_profile_back(c)) return;
    if (!c->active && bt_v4_tab(c->tab) && bt_v4_back(c)) return;
    if (!c->active && bt_v3_tab(c->tab) && bt_v3_back(c)) return;
    c->phone_open = 0;
    c->cancel_armed = 0;
}

void bt_phone_accept(BtCore *c) {
    if (!c->phone_open) return;
    if (c->active) {
        if (c->job_tab == 1) {
            c->map_zoom = (c->map_zoom + 1) % 3;
            return;
        }
        int action = bt_job_action(c);
        if (action && c->job_sel == 0) {
            bt_buy(c, action);
            return;
        }
        if (c->cancel_armed) bt_cancel(c);
        else c->cancel_armed = 1;
        return;
    }
    if (bt_v4_tab(c->tab)) {
        bt_v4_accept(c);
        return;
    }
    if (bt_v3_tab(c->tab)) {
        bt_v3_accept(c);
        return;
    }
    switch (c->tab) {
    case BT_TAB_JOBS:
        if (c->t < c->cooldown_until) {
            toast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Untertauchen", "Lie low"), T(c, "Gerade will niemand mit dir arbeiten.", "Nobody wants to work with you right now."));
            return;
        }
        if (!c->offer_count) bt_refresh_offers(c);
        else bt_take_offer(c, c->sel);
        break;
    case BT_TAB_EMPIRE: bt_empire_accept(c); break;
    case BT_TAB_PROFILE: bt_profile_accept(c); break;
    case BT_TAB_MAP: c->map_zoom = (c->map_zoom + 1) % 4; break;
    case BT_TAB_SHOP: bt_shop_buy(c, c->sel); break;
    case BT_TAB_SETTINGS:
        if (c->pick_row >= 0) {
            c->setting_want_row = c->pick_row, c->setting_want_value = c->pick_sel;
            c->pick_row = -1;
        } else if (c->sel >= 0 && c->sel < c->setting_count) {
            if (c->setting_choices[c->sel] > 2) {
                c->pick_row = c->sel;
                c->pick_sel = c->setting_index[c->sel];
            } else c->setting_pressed = c->sel;
        }
        break;
    default: break;
    }
}

/* ------------------------------------------------------------------ the shop */

long long bt_shop_cost(int item) { return item >= 0 && item < BT_UPGRADES ? shop_items[item].cost : 0; }
int bt_shop_level(int item) { return item >= 0 && item < BT_UPGRADES ? shop_items[item].level : 99; }
const char *bt_shop_name(const BtCore *c, int item) {
    if (item < 0 || item >= BT_UPGRADES) return "?";
    return c->german ? shop_items[item].de : shop_items[item].en;
}
const char *bt_shop_what(const BtCore *c, int item) {
    if (item < 0 || item >= BT_UPGRADES) return "";
    return c->german ? shop_items[item].what_de : shop_items[item].what_en;
}

void bt_shop_buy(BtCore *c, int item) {
    if (item < 0 || item >= BT_UPGRADES) return;
    if (bt_has(c, item)) {
        toast(c, TS_ICON_NONE, TS_SOUND_TICK, bt_shop_name(c, item), T(c, "Hast du schon.", "You have it already."));
        return;
    }
    char text[TS_TEXT];
    if (c->level < shop_items[item].level) {
        snprintf(text, sizeof(text), T(c, "Erst ab Level %d.", "From level %d."), shop_items[item].level);
        toast(c, TS_ICON_NONE, TS_SOUND_ERROR, bt_shop_name(c, item), text);
        return;
    }
    if (!c->credits_mode) {
        toast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Shop geht nicht", "No shop"),
              T(c, "Die Spielversion passt nicht (siehe Log).", "The game version doesn't match (see the log)."));
        return;
    }
    long long cost = bt_shop_cost(item);
    if (c->game_credits >= 0 && c->game_credits < cost) {
        snprintf(text, sizeof(text), T(c, "Kostet %s, du hast %s.", "Costs %s, you have %s."), bt_cr(c, cost), bt_cr(c, c->game_credits));
        toast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Zu wenig Credits", "Not enough credits"), text);
        return;
    }
    if (c->credit_buy_item >= 0) return; /* one at a time */
    c->credit_buy_item = item;
    c->credit_buy_cost = cost;
}

void bt_shop_credit_done(BtCore *c, int item, int ok, long long balance) {
    if (item != c->credit_buy_item) return;
    c->credit_buy_item = -1;
    if (balance >= 0) c->game_credits = balance;
    if (item >= BT_UPGRADES) return bt_empire_purchase_done(c, item, ok);
    if (!ok) {
        toast(c, TS_ICON_NONE, TS_SOUND_ERROR, bt_shop_name(c, item), T(c, "Nicht gekauft (Kontostand?).", "Not bought (balance?)."));
        return;
    }
    c->upgrades |= 1u << item;
    toast(c, TS_ICON_PAYOUT, TS_SOUND_PAYOUT, T(c, "Gekauft", "Bought"), bt_shop_name(c, item));
    save(c);
}

/* ------------------------------------------------------------------ 4.0: helpers for the v4 modules */

void bt_toast(BtCore *c, int icon, int snd, const char *title, const char *text) { toast(c, icon, snd, title, text); }
void bt_chat(BtCore *c, int style, const char *who, const char *text) { chat(c, style, who, text); }
void bt_sound(BtCore *c, int which) { sound(c, which); }
void bt_save_now(BtCore *c) { save(c); }
uint32_t bt_rnd(BtCore *c) { return rnd(c); }
float bt_rnd_unit(BtCore *c) { return rnd_unit(c); }
int bt_rnd_below(BtCore *c, int n) { return rnd_below(c, n); }
void bt_gain_xp(BtCore *c, int xp) { gain_xp(c, xp); }

void bt_fail_job(BtCore *c, const char *title, const char *text) {
    if (!c->active) return;
    c->streak = 0;
    if (c->job.mode == BT_MODE_CONTRACT && bt_carrying(c)) {
        int s = c->job.supplier;
        c->trust[s] = c->trust[s] > 3 ? (unsigned char)(c->trust[s] - 3) : 0;
    }
    if (c->stage == BT_STAGE_CHASE) c->wanted = clampf(c->wanted + 0.5f, 0.0f, 6.0f);
    bt_log_job(c, BT_LOG_CANCEL);
    toast(c, TS_ICON_NONE, TS_SOUND_ERROR, title, text);
    end_job(c);
}
int bt_pick_place(BtCore *c, const float from[3], float min_m, float max_m, const int *avoid, int n_avoid) {
    return pick_place(c, from, min_m, max_m, avoid, n_avoid);
}
