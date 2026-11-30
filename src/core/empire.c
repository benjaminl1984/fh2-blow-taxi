/* Blow Taxi 2.0: the empire. You are the supplier now: buy seeds and base chemicals, grow and cook on your own
   places, store the goods in warehouses, sell them yourself or through street dealers. Plus the boss's tools:
   talents, connections, immunity, bribes, spotters and cooks, and an odometer per car.
   All places stand fixed on the map (real places of the game, looked up by name). Everything is a game: the
   chemicals are fictional categories, the recipes are only numbers. Pure C, tested in tests/test_blow.c. */
#include "blow_internal.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* ------------------------------------------------------------------ the tables */

BtStrain bt_strains[BT_STRAINS] = {
    /* name, type, level, seed CR, grow s, yield g/plant, CR/g */
    {"Skunk #1", BT_TYPE_HYBRID, 1, 150, 360, 40, 18},
    {"Northern Lights", BT_TYPE_INDICA, 1, 200, 420, 45, 20},
    {"White Widow", BT_TYPE_HYBRID, 2, 250, 420, 45, 22},
    {"Amnesia Haze", BT_TYPE_SATIVA, 3, 300, 540, 55, 24},
    {"Jack Herer", BT_TYPE_SATIVA, 4, 300, 500, 50, 24},
    {"AK-47", BT_TYPE_HYBRID, 5, 350, 450, 50, 25},
    {"Critical Mass", BT_TYPE_INDICA, 5, 300, 400, 65, 21},
    {"Super Silver Haze", BT_TYPE_SATIVA, 6, 400, 560, 55, 27},
    {"Purple Haze", BT_TYPE_SATIVA, 7, 450, 520, 45, 30},
    {"OG Kush", BT_TYPE_HYBRID, 8, 500, 480, 50, 30},
    {"Sour Diesel", BT_TYPE_SATIVA, 9, 550, 520, 50, 31},
    {"Blue Dream", BT_TYPE_HYBRID, 10, 550, 480, 60, 30},
    {"Bubba Kush", BT_TYPE_INDICA, 11, 600, 450, 50, 32},
    {"Granddaddy Purple", BT_TYPE_INDICA, 12, 650, 470, 55, 33},
    {"Lemon Haze", BT_TYPE_SATIVA, 13, 650, 520, 55, 33},
    {"Durban Poison", BT_TYPE_SATIVA, 14, 700, 500, 50, 35},
    {"Girl Scout Cookies", BT_TYPE_HYBRID, 16, 800, 480, 50, 38},
    {"Gorilla Glue #4", BT_TYPE_HYBRID, 18, 900, 500, 60, 38},
    {"Wedding Cake", BT_TYPE_HYBRID, 20, 1000, 520, 55, 42},
    {"Gelato", BT_TYPE_HYBRID, 22, 1100, 500, 55, 45},
};

/* 3.0: the elements (bt_chems) and the recipes from the real formulas live in chem.c */
static const int lab_batch[5] = {1, 1, 3, 6, 12}; /* by the lab's tier */

const BtPropDef bt_prop_defs[BT_PROPS] = {
    /* name, place, kind, tier, level, cost, storage g, slots, grow factor, yield factor */
    {"Green Paradise Growshop", "Nizza · Cimiez", BT_PROP_SEEDSHOP, 1, 1, 0, 0, 0, 1, 1},
    {"Semi della Toscana", "San Giovanni · Piazza della Cisterna", BT_PROP_SEEDSHOP, 1, 1, 0, 0, 0, 1, 1},
    {"Hanfhaus Sisteron", "Sisteron · Marché", BT_PROP_SEEDSHOP, 1, 1, 0, 0, 0, 1, 1},
    {"Chimie Dupont", "Nizza · Quai des Docks", BT_PROP_CHEMSHOP, 1, 1, 0, 0, 0, 1, 1},
    {"Laboratori Rossi", "Montellino · Piazza Grande", BT_PROP_CHEMSHOP, 1, 1, 0, 0, 0, 1, 1},
    {"Industriebedarf Durance", "Sisteron · Zone Artisanale", BT_PROP_CHEMSHOP, 1, 1, 0, 0, 0, 1, 1},
    {"Hinterhof-Grow", "Saint Martin · Lavoir", BT_PROP_FARM, 1, 4, 60000, 3000, 6, 1.00f, 1.00f},
    {"Waldlichtung", "Alpes de Haute · Refuge", BT_PROP_FARM, 1, 6, 110000, 6000, 14, 1.30f, 1.20f},
    {"Lavendelhof-Gewächshaus", "Alpes de Haute · Champs de Lavande", BT_PROP_FARM, 2, 9, 260000, 10000, 24, 1.00f, 1.10f},
    {"Fattoria del Sole", "Horizon Festival · Fattoria del Sole", BT_PROP_FARM, 3, 14, 650000, 25000, 50, 1.10f, 1.25f},
    {"Bunker-Plantage", "Saint Martin · Col de Braus", BT_PROP_FARM, 4, 20, 1400000, 40000, 90, 0.80f, 1.10f},
    {"Tenuta Sole Großfarm", "Montellino · Tenuta Sole", BT_PROP_FARM, 5, 28, 2800000, 80000, 160, 1.00f, 1.30f},
    {"Wohnwagen-Küche", "Bei Nizza · Camping Les Pins", BT_PROP_LAB, 1, 7, 90000, 3000, 0, 1, 1},
    {"Kellerlabor Saint-Roch", "Saint Martin · Chapelle Saint-Roch", BT_PROP_LAB, 2, 11, 300000, 8000, 0, 1, 1},
    {"Mulino-Labor", "Montellino · Mulino", BT_PROP_LAB, 3, 17, 900000, 20000, 0, 1, 1},
    {"Castello Nero Fabrik", "Horizon Festival · Castello Nero", BT_PROP_LAB, 4, 24, 2200000, 60000, 0, 1, 1},
    {"Garage Magnan", "Nizza · Magnan", BT_PROP_WAREHOUSE, 1, 3, 40000, 8000, 0, 1, 1},
    {"Lagerhalle Port du Var", "Bei Nizza · Port du Var", BT_PROP_WAREHOUSE, 2, 8, 220000, 40000, 0, 1, 1},
    {"Hafenlager Castelletto", "Castelletto · Molo", BT_PROP_WAREHOUSE, 3, 15, 700000, 120000, 0, 1, 1},
    {"Logistikzentrum Durance", "Sisteron · Gare", BT_PROP_WAREHOUSE, 4, 22, 1600000, 300000, 0, 1, 1},
    {"Weingut-Keller Vernaccia", "San Giovanni · Cantina Vernaccia", BT_PROP_WAREHOUSE, 5, 30, 3000000, 800000, 0, 1, 1},
    {"Olivenhain-Versteck", "Montellino · Uliveto", BT_PROP_WAREHOUSE, 2, 12, 350000, 60000, 0, 1, 1},
    {"Pineta-Grow", "Horizon Festival · Pineta", BT_PROP_FARM, 2, 12, 420000, 15000, 32, 1.20f, 1.20f},
    {"Faro-Labor", "Castelletto · Faro", BT_PROP_LAB, 2, 13, 380000, 10000, 0, 1, 1},
};

const BtTalent bt_talents[BT_TALENTS] = {
    {"Ruhige Hand", "Steady hand", "-10 % Heat durch harte Manöver je Stufe", "-10 % heat from harsh moves per rank", 1},
    {"Schleichfahrt", "Low profile", "+3 km/h Toleranz über dem Limit je Stufe", "+3 km/h leeway over the limit per rank", 3},
    {"Fluchtfahrer", "Getaway driver", "-80 m Abstand nötig zum Entkommen je Stufe", "-80 m gap needed to escape per rank", 8},
    {"Stoßdämpfer", "Shock absorber", "-15 % Schaden an der Ware je Stufe", "-15 % damage to the goods per rank", 5},
    {"Verhandler", "Haggler", "+5 % Bezahlung je Stufe", "+5 % pay per rank", 1},
    {"Großkunden", "Big buyers", "+15 % größere Mengen je Stufe", "+15 % bigger amounts per rank", 6},
    {"Stammkundschaft", "Regulars", "Kunden vertrauen dir doppelt so schnell (Stufe 1), mehr Bonus", "Buyers trust you twice as fast (rank 1), more bonus", 4},
    {"Marktgespür", "Market sense", "Hypes zahlen +10 % mehr je Stufe", "Hypes pay +10 % more per rank", 12},
    {"Grüner Daumen", "Green thumb", "-10 % Wachstumszeit, +10 % Ernte je Stufe", "-10 % grow time, +10 % harvest per rank", 4},
    {"Chemiker", "Chemist", "-10 % Laborzeit, +10 % Ausbeute je Stufe", "-10 % lab time, +10 % yield per rank", 9},
    {"Logistiker", "Logistics", "+20 % Lagerplatz überall je Stufe", "+20 % storage everywhere per rank", 7},
    {"Netzwerk", "Network", "-10 % Bestechung, Dealer, Köche, Späher je Stufe", "-10 % on bribes, dealers, cooks, spotters per rank", 15},
};

const BtConnection bt_connections[BT_CONNECTIONS] = {
    {"Korrupter Polizist", "Corrupt cop", "Bestechung 30 % billiger und klappt öfter; warnt vor Streifen.",
     "Bribes 30 % cheaper and work more often; warns of patrols.", 8, 150000},
    {"Saatgut-Züchter", "Seed breeder", "Samen 30 % billiger.", "Seeds 30 % cheaper.", 10, 120000},
    {"Hafenmeister", "Harbour master", "Eigene Ware bringt 15 % mehr.", "Own goods pay 15 % more.", 12, 250000},
    {"Club-Besitzer", "Club owner", "Partydrogen (MDMA, LSD, 2C-B, Ketamin, 3-MMC, 1P-LSD) +20 %.",
     "Party drugs (MDMA, LSD, 2C-B, ketamine, 3-MMC, 1P-LSD) +20 %.", 13, 300000},
    {"Pharma-Insider", "Pharma insider", "Chemikalien 25 % billiger.", "Chemicals 25 % cheaper.", 15, 350000},
    {"Bürgermeister", "Mayor", "Razzien 60 % seltener.", "Raids 60 % less often.", 20, 800000},
    {"Richter", "Judge", "Erwischt: kein XP-Verlust, nur kurz untertauchen.", "Busted: no XP lost, lie low only briefly.", 25, 1500000},
    {"Kartell-Boss", "Cartel boss", "Kartell-Deals öfter und 25 % besser bezahlt.", "Cartel deals more often and paid 25 % better.", 30, 2500000},
};

const BtImmunity bt_immunity[BT_IMMUNITY] = {
    {"Kleine Gefälligkeit", "Small favour", 5, 3, 50000},
    {"Schutzgeld", "Protection money", 12, 8, 200000},
    {"Freifahrtschein", "Free pass", 20, 15, 600000},
    {"Diplomatenstatus", "Diplomatic status", 30, 30, 1500000},
};

/* ------------------------------------------------------------------ helpers */

static int prop_places[BT_PROPS];
static int places_done;

static void find_places(void) {
    if (places_done) return;
    for (int i = 0; i < BT_PROPS; ++i) {
        prop_places[i] = -1;
        for (unsigned k = 0; k < ts_place_count; ++k)
            if (!strcmp(ts_places[k].name, bt_prop_defs[i].place)) {
                prop_places[i] = (int)k;
                break;
            }
        if (prop_places[i] < 0) prop_places[i] = (int)(i * 5 % ts_place_count); /* never happens with the game's data */
    }
    places_done = 1;
}

int bt_prop_place(int prop) {
    find_places();
    return prop >= 0 && prop < BT_PROPS ? prop_places[prop] : 0;
}

static uint32_t erng(BtCore *c) {
    uint32_t x = c->rng ? c->rng : 0x9E3779B9u;
    x ^= x << 13, x ^= x >> 17, x ^= x << 5;
    return c->rng = x;
}
static float eunit(BtCore *c) { return (float)(erng(c) >> 8) / 16777216.0f; }
static int ebelow(BtCore *c, int n) { return n <= 1 ? 0 : (int)(erng(c) % (uint32_t)n); }

static void etoast(BtCore *c, int icon, int sound, const char *title, const char *text) {
    if (c->event_count >= TS_MAX_EVENTS) {
        memmove(c->events, c->events + 1, sizeof(TsEvent) * (TS_MAX_EVENTS - 1));
        c->event_count = TS_MAX_EVENTS - 1;
    }
    TsEvent *e = &c->events[c->event_count++];
    memset(e, 0, sizeof(*e));
    e->kind = TS_EV_TOAST, e->icon = icon, e->sound = sound, e->speaker = -1;
    snprintf(e->title, sizeof(e->title), "%s", title);
    snprintf(e->text, sizeof(e->text), "%s", text);
    bt_utf8_trim(e->text);
}

static void esave(BtCore *c) {
    c->empire_dirty = 1;
    if (c->event_count < TS_MAX_EVENTS) {
        TsEvent *e = &c->events[c->event_count++];
        memset(e, 0, sizeof(*e));
        e->kind = TS_EV_SAVE, e->speaker = -1;
    }
}

int bt_talent(const BtCore *c, int t) { return t >= 0 && t < BT_TALENTS ? c->talents[t] : 0; }
int bt_has_conn(const BtCore *c, int conn) { return conn >= 0 && conn < BT_CONNECTIONS && (c->connections >> conn & 1u); }
int bt_immune(const BtCore *c) { return c->t < c->immune_until; }

int bt_talent_points(const BtCore *c) {
    int used = 0;
    for (int i = 0; i < BT_TALENTS; ++i) used += c->talents[i];
    return c->level - 1 - used;
}

int bt_learn(BtCore *c, int t) {
    if (t < 0 || t >= BT_TALENTS) return 0;
    char text[TS_TEXT];
    if (c->talents[t] >= BT_TALENT_MAX) {
        etoast(c, TS_ICON_NONE, TS_SOUND_TICK, c->german ? bt_talents[t].de : bt_talents[t].en, T(c, "Schon ausgebaut.", "Maxed out."));
        return 0;
    }
    if (c->level < bt_talents[t].level) {
        snprintf(text, sizeof(text), T(c, "Erst ab Level %d.", "From level %d."), bt_talents[t].level);
        etoast(c, TS_ICON_NONE, TS_SOUND_ERROR, c->german ? bt_talents[t].de : bt_talents[t].en, text);
        return 0;
    }
    if (bt_talent_points(c) <= 0) {
        etoast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Keine Talentpunkte", "No talent points"), T(c, "Ein Punkt pro Level-Aufstieg.", "One point per level up."));
        return 0;
    }
    c->talents[t]++;
    snprintf(text, sizeof(text), "%s %d/%d", T(c, "Stufe", "Rank"), c->talents[t], BT_TALENT_MAX);
    etoast(c, TS_ICON_TROPHY, TS_SOUND_NOTIFY, c->german ? bt_talents[t].de : bt_talents[t].en, text);
    esave(c);
    return 1;
}

/* ------------------------------------------------------------------ products */

const char *bt_product_name(const BtCore *c, int product) {
    if (product >= BT_DRUGS && product < BT_PRODUCTS) return bt_strains[product - BT_DRUGS].name;
    return bt_drug_name(c, product);
}
int bt_product_value(int product) {
    if (product >= BT_DRUGS && product < BT_PRODUCTS) return bt_strains[product - BT_DRUGS].value;
    return product >= 0 && product < BT_DRUGS ? bt_drugs[product].value : 0;
}
int bt_product_trips(int product) { /* counted in pieces (trips, pills, balloons), not grams */
    int u = bt_product_unit(product);
    return u == BT_U_TRIP || u == BT_U_PIECE;
}
int bt_product_level(int product) {
    if (product >= BT_DRUGS && product < BT_PRODUCTS) return bt_strains[product - BT_DRUGS].level;
    return product >= 0 && product < BT_DRUGS ? bt_drugs[product].level : 99;
}
int bt_product_unlocked(const BtCore *c, int product) { return c->level >= bt_product_level(product); }

/* the goods a strain counts as (its heat, its XP) */
static int product_drug(int product) {
    if (product < BT_DRUGS) return product;
    int ty = bt_strains[product - BT_DRUGS].type;
    return ty == BT_TYPE_SATIVA ? BT_SATIVA : ty == BT_TYPE_INDICA ? BT_INDICA : BT_HYBRID;
}

static void thousands(long long v, int german, char *out, size_t size) {
    char d[32];
    snprintf(d, sizeof(d), "%lld", v < 0 ? -v : v);
    size_t n = strlen(d), k = 0;
    if (v < 0 && k + 1 < size) out[k++] = '-';
    for (size_t i = 0; i < n && k + 2 < size; ++i) {
        out[k++] = d[i];
        if ((n - 1 - i) % 3 == 0 && i < n - 1) out[k++] = german ? '.' : ',';
    }
    out[k] = 0;
}

void bt_amount_text(int product, long long amount, int german, char *out, size_t size) {
    int u = bt_product_unit(product);
    if (u != BT_U_G) {
        char n[32];
        thousands(amount, german, n, sizeof(n));
        if (u == BT_U_ML && amount >= 1000) snprintf(out, size, "%.1f l", (double)amount / 1000.0);
        else snprintf(out, size, "%s %s", n, u == BT_U_TRIP ? "Trips" : u == BT_U_ML ? "ml" : german ? "Stück" : "pcs");
    } else bt_grams_text(amount, german, out, size);
}

int bt_weight(int cargo, int item, int amount) {
    if (cargo == BT_CARGO_LEGAL) return amount * 300;
    if (cargo == BT_CARGO_SEEDS) return amount; /* a gram a seed, with the packing */
    if (cargo == BT_CARGO_CHEM) return amount * (item >= 0 && item < BT_CHEMS ? bt_chems[item].weight : 500);
    if (cargo == BT_CARGO_KIT) {
        if (item < 0 || item >= BT_RECIPES) return amount * 500;
        int w = 0;
        for (int k = 0; k < BT_CHEMS; ++k) w += bt_recipes[item].need[k] * bt_chems[k].weight;
        return w * amount;
    }
    int u = bt_product_unit(item);
    return u == BT_U_TRIP ? (amount + 19) / 20 : u == BT_U_PIECE ? (amount + 1) / 2 : amount; /* blotters weigh next to nothing, pills half a gram */
}

void bt_cargo_text(const BtCore *c, const BtOffer *o, char *out, size_t size) {
    char a[32];
    if (o->mode == BT_MODE_CONTRACT) {
        bt_amount_text(o->drug, o->grams, c->german, a, sizeof(a));
        snprintf(out, size, "%s %s", a, bt_drug_name(c, o->drug));
    } else if (o->cargo == BT_CARGO_SEEDS) {
        snprintf(out, size, "%d %s %s", o->amount, T(c, "Samen", "seeds"), bt_strains[o->item].name);
    } else if (o->cargo == BT_CARGO_CHEM) {
        int k = o->item;
        snprintf(out, size, "%d %s (%d× %s)", o->amount, c->german ? bt_chems[k].de : bt_chems[k].en, (o->amount + bt_chems[k].atoms - 1) / bt_chems[k].atoms,
                 bt_chems[k].form);
    } else if (o->cargo == BT_CARGO_LEGAL) {
        snprintf(out, size, "%d %s", o->amount, bt_legal_goods_name(c, o->item, o->amount != 1));
    } else if (o->cargo == BT_CARGO_KIT) {
        snprintf(out, size, "%s %s ×%d", T(c, "Bausatz", "Kit"), o->item >= 0 && o->item < BT_RECIPES ? bt_drug_name(c, bt_recipes[o->item].product) : "?", o->amount);
    } else {
        bt_amount_text(o->item, o->amount, c->german, a, sizeof(a));
        snprintf(out, size, "%s %s", a, bt_product_name(c, o->item));
    }
    bt_utf8_trim(out);
}

static int storage_of(const BtCore *c, int prop) {
    return (int)((float)bt_prop_defs[prop].storage * (1.0f + 0.2f * (float)bt_talent(c, BT_T_LOGISTICS)) * (1.0f + 0.01f * (float)bt_fx(c, BT_FX_STORAGE)) *
                 (1.0f + 0.4f * (float)(bt_prop_lvl(c, prop) - 1)));
}

int bt_prop_used(const BtCore *c, int prop) {
    const BtProp *p = &c->props[prop];
    int w = 0;
    for (int i = 0; i < BT_PRODUCTS; ++i) w += bt_weight(BT_CARGO_PRODUCT, i, p->stock[i]);
    for (int i = 0; i < BT_STRAINS; ++i) w += bt_weight(BT_CARGO_SEEDS, i, p->seeds[i]);
    for (int i = 0; i < BT_CHEMS; ++i) w += bt_weight(BT_CARGO_CHEM, i, p->chem[i]);
    return w;
}
int bt_prop_free(const BtCore *c, int prop) {
    int f = storage_of(c, prop) - bt_prop_used(c, prop);
    return f > 0 ? f : 0;
}

long long bt_stock_total(const BtCore *c, int product) {
    long long n = 0;
    for (int i = 0; i < BT_PROPS; ++i)
        if (c->props[i].owned) n += c->props[i].stock[product];
    return n;
}

/* the most a cargo of `amount` can be: by the room at `to` (in units) */
static int fit_units(int cargo, int item, int amount, int free_g) {
    while (amount > 0 && bt_weight(cargo, item, amount) > free_g) amount = amount * 9 / 10 - (amount < 10);
    return amount < 0 ? 0 : amount;
}

static float market_mult(const BtCore *c, int product) {
    float m = c->market[product] > 0.1f ? c->market[product] : 1.0f;
    if (product == c->market_hot) m *= 1.0f + 0.1f * (float)bt_talent(c, BT_T_MARKET);
    return m;
}

static int party_drug(int p) { return p == BT_MDMA || p == BT_LSD || p == BT_2CB || p == BT_KETAMIN || p == BT_3MMC || p == BT_1PLSD; }

/* the price own goods fetch */
static long long own_price(const BtCore *c, int product, int amount) {
    double v = (double)amount * bt_product_value(product) * market_mult(c, product) * c->pay_percent / 100.0;
    v *= 1.0 + 0.05 * bt_talent(c, BT_T_HAGGLE);
    if (bt_has_conn(c, BT_C_HARBOUR)) v *= 1.15;
    if (bt_has_conn(c, BT_C_CLUB) && party_drug(product)) v *= 1.2;
    return (long long)(v / 10.0 + 0.5) * 10;
}

/* ------------------------------------------------------------------ the odometer */

double bt_odo_metres(const BtCore *c, const char *media) {
    for (int i = 0; i < c->odo_n; ++i)
        if (!strcmp(c->odo[i].media, media)) return c->odo[i].metres;
    return 0.0;
}

void bt_odo_text(const BtCore *c, double metres, char *out, size_t size) {
    long long tenths = (long long)(metres / 100.0); /* 100 m steps, cut, as an odometer */
    char n[32];
    thousands(tenths / 10, c->german, n, sizeof(n));
    snprintf(out, size, "%s%c%lld km", n, c->german ? ',' : '.', tenths % 10);
}

/* ------------------------------------------------------------------ setup */

void bt_empire_init(BtCore *c) {
    find_places();
    for (int i = 0; i < BT_PRODUCTS; ++i) c->market[i] = 1.0f;
    c->market_hot = -1;
    c->market_t = 60.0;
    c->raid_t = 300.0;
    c->dealer_t = 60.0;
    c->dealer_toast_t = 300.0;
    c->emp_prop = -1;
    c->odo_i = -1;
    for (int i = 0; i < BT_PROPS; ++i) {
        c->props[i].grow_strain = -1;
        c->props[i].lab_recipe = -1;
        if (bt_prop_defs[i].cost == 0) c->props[i].owned = 1; /* the shops: you can always go there */
    }
}

/* ------------------------------------------------------------------ production, dealers, market, raids */

static void harvest(BtCore *c, int i) {
    BtProp *p = &c->props[i];
    const BtPropDef *d = &bt_prop_defs[i];
    int s = p->grow_strain;
    if (s < 0 || p->grow_plants <= 0) return;
    int grams = (int)((float)(p->grow_plants * bt_strains[s].yield) * bt_strain_yield_mult(s, i) * d->yield * (1.0f + 0.1f * (float)bt_talent(c, BT_T_GREEN)) *
                      bt_sf(c, BT_S_BOTANY, 0.03f) * (1.0f + 0.01f * (float)bt_fx(c, BT_FX_GROW_YIELD)));
    int room = bt_prop_free(c, i), got = grams < room ? grams : room;
    if (got < grams && !p->blocked) { /* no room: the plants wait (a while), you get a warning */
        p->blocked = 1;
        p->grow_end = c->t + 30.0;
        etoast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Lager voll", "Storage full"), d->name);
        return;
    }
    if (got < grams) { /* still full: keep waiting, quietly */
        p->grow_end = c->t + 30.0;
        if (got <= 0) return;
        grams = got;
    }
    p->blocked = 0;
    p->stock[BT_DRUGS + s] += got;
    c->st[BT_ST_HARVESTS]++;
    c->st[BT_ST_PLANTS] += p->grow_plants;
    bt_daily_add(c, BT_D_HARVEST, -1, 1);
    p->grow_plants = 0;
    p->grow_strain = -1;
    char a[32], text[TS_TEXT];
    bt_grams_text(got, c->german, a, sizeof(a));
    snprintf(text, sizeof(text), "%s %s · %s", a, bt_strains[s].name, d->name);
    etoast(c, TS_ICON_TROPHY, TS_SOUND_NOTIFY, T(c, "Ernte fertig", "Harvest ready"), text);
    esave(c);
}

int bt_prop_lvl(const BtCore *c, int prop) { return prop >= 0 && prop < BT_PROPS && c->props[prop].lvl > 1 ? (c->props[prop].lvl > BT_PROP_LVL_MAX ? BT_PROP_LVL_MAX : c->props[prop].lvl) : 1; }
long long bt_propup_cost(const BtCore *c, int prop) { return bt_prop_defs[prop].cost * (long long)bt_prop_lvl(c, prop) / 2 / 1000 * 1000; }
static const BtCore *mult_core; /* the batch size grows with the lab's level */
static int recipe_mult(int prop) {
    int base = lab_batch[bt_prop_defs[prop].tier > 4 ? 4 : bt_prop_defs[prop].tier];
    int lv = mult_core ? bt_prop_lvl(mult_core, prop) : 1;
    return base + base * (lv - 1) / 2;
}

static int lab_try_start(BtCore *c, int prop, int r, int quiet);
void bt_empire_move_to(BtCore *c, int dest);

static void lab_done(BtCore *c, int i) {
    BtProp *p = &c->props[i];
    int r = p->lab_recipe;
    if (r < 0) return;
    const BtRecipe *rc = &bt_recipes[r];
    int out = (int)((float)(rc->out * p->lab_mult) * (1.0f + 0.1f * (float)bt_talent(c, BT_T_CHEMIST)) * (1.0f + 0.1f * (float)p->cooks) *
                    bt_sf(c, BT_S_CHEM, 0.03f) * (1.0f + 0.01f * (float)bt_fx(c, BT_FX_LAB_YIELD)));
    int room = bt_prop_free(c, i);
    int fit = fit_units(BT_CARGO_PRODUCT, rc->product, out, room);
    if (fit < out) { /* no room: the batch waits until there is */
        p->lab_end = c->t + 30.0;
        if (!p->blocked) {
            p->blocked = 1;
            etoast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Labor voll", "Lab full"), T(c, "Hol Ware ab, dann geht die Charge raus.", "Collect goods, then the batch comes out."));
        }
        return;
    }
    p->blocked = 0;
    p->stock[rc->product] += fit;
    c->st[BT_ST_BATCHES]++;
    bt_daily_add(c, BT_D_HARVEST, -1, 1);
    p->lab_recipe = -1;
    char a[32], text[TS_TEXT];
    bt_amount_text(rc->product, fit, c->german, a, sizeof(a));
    snprintf(text, sizeof(text), "%s %s · %s", a, bt_drug_name(c, rc->product), bt_prop_defs[i].name);
    etoast(c, TS_ICON_TROPHY, TS_SOUND_NOTIFY, T(c, "Charge fertig", "Batch done"), text);
    if (p->cooks > 0) lab_try_start(c, i, r, 1); /* the cooks go on */
    esave(c);
}

static void production(BtCore *c) {
    for (int i = 0; i < BT_PROPS; ++i) {
        BtProp *p = &c->props[i];
        if (!p->owned) continue;
        if (p->grow_plants > 0 && c->t >= p->grow_end) harvest(c, i);
        if (p->lab_recipe >= 0 && c->t >= p->lab_end) lab_done(c, i);
    }
}

static float pf(const BtCore *c) { return c->police == 0 ? 0.6f : c->police == 2 ? 1.4f : 1.0f; }

static void dealers(BtCore *c) {
    if (c->t < c->dealer_t) return;
    c->dealer_t = c->t + 60.0;
    for (int i = 0; i < BT_PROPS; ++i) {
        BtProp *p = &c->props[i];
        if (!p->owned || p->dealers <= 0) continue;
        for (int d = 0; d < p->dealers; ++d) {
            /* 4.0: the product that brings most at your price and the area's demand */
            int best = -1;
            double bv = 0;
            float bvol = 0, bpf = 1;
            for (int k = 0; k < BT_PRODUCTS; ++k) {
                if (p->stock[k] <= 0) continue;
                float pf, vol = bt_market_dealer(c, i, k, &pf);
                double v = (double)bt_product_value(k) * (bt_product_trips(k) ? 10 : 1) * vol * pf;
                if (v > bv) bv = v, best = k, bvol = vol, bpf = pf;
            }
            if (best < 0) {
                c->v4.no_demand++;
                break;
            }
            int units = (int)((float)(bt_product_trips(best) ? 250 : 25) * bvol + 0.5f);
            if (units < 1) units = 1;
            if (units > p->stock[best]) units = p->stock[best];
            p->stock[best] -= units;
            bt_market_sold(c, bt_place_terr(bt_prop_place(i)), best, units);
            long long money = (long long)((double)(own_price(c, best, units) * 65 / 100) * bt_sf(c, BT_S_CHARISMA, 0.02f) *
                                          (1.0 + 0.01 * bt_fx(c, BT_FX_DEALER)) * bpf);
            c->st[BT_ST_DEALER_CR] += money;
            c->wallet += money;
            c->earned += money;
            c->dealer_income += money;
            if (best < BT_DRUGS) c->grams[best] += units;
            c->empire_dirty = 1;
        }
        /* a dealer can get caught */
        float chance = 0.004f * (1.0f + c->wanted) * pf(c) * (float)p->dealers;
        if (!bt_immune(c) && eunit(c) < chance) {
            p->dealers--;
            c->wanted = clampf(c->wanted + 0.3f, 0.0f, 6.0f);
            char text[TS_TEXT];
            snprintf(text, sizeof(text), T(c, "Ein Straßendealer von %s wurde festgenommen.", "A street dealer of %s was arrested."), bt_prop_defs[i].name);
            etoast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Dealer verhaftet", "Dealer arrested"), text);
            esave(c);
        }
    }
    if (c->t >= c->dealer_toast_t) {
        c->dealer_toast_t = c->t + 300.0;
        if (c->dealer_income > 0) {
            char text[TS_TEXT];
            snprintf(text, sizeof(text), T(c, "+%s in den letzten 5 Minuten", "+%s in the last 5 minutes"), bt_cr(c, c->dealer_income));
            etoast(c, TS_ICON_PAYOUT, TS_SOUND_PAYOUT, T(c, "Deine Straßendealer", "Your street dealers"), text);
            c->dealer_income = 0;
            esave(c);
        }
    }
}

static void market(BtCore *c) {
    if (c->t < c->market_t) return;
    c->market_t = c->t + 420.0;
    for (int i = 0; i < BT_PRODUCTS; ++i) {
        float m = c->market[i] > 0.1f ? c->market[i] : 1.0f;
        m *= 0.92f + 0.16f * eunit(c);
        m += (1.0f - m) * 0.25f; /* back towards normal */
        c->market[i] = clampf(m, 0.6f, 1.6f);
    }
    /* a hype: something everyone wants now */
    int tries = 0, p;
    do p = ebelow(c, BT_PRODUCTS);
    while (!bt_product_unlocked(c, p) && ++tries < 40);
    if (!bt_product_unlocked(c, p)) return;
    c->market_hot = p;
    c->market[p] = clampf(c->market[p] * 1.45f, 1.2f, 2.0f);
    char text[TS_TEXT];
    static const char *const why_de[4] = {"Festival-Wochenende", "Ein Konkurrent wurde hochgenommen", "Die Clubs sind voll", "Lieferengpass"};
    static const char *const why_en[4] = {"Festival weekend", "A rival got busted", "The clubs are packed", "Supply shortage"};
    int w = ebelow(c, 4);
    snprintf(text, sizeof(text), T(c, "%s: %s gefragt (x%.1f)", "%s: %s in demand (x%.1f)"), c->german ? why_de[w] : why_en[w], bt_product_name(c, p),
             (double)market_mult(c, p));
    etoast(c, TS_ICON_ROADS, TS_SOUND_NOTIFY, T(c, "Marktlage", "Market"), text);
    c->empire_dirty = 1;
}

static void raid_execute(BtCore *c, int i) {
    BtProp *p = &c->props[i];
    if (!p->owned || bt_immune(c)) return;
    int keep = bt_has(c, BT_UP_LAWYER) ? 70 : 40; /* percent left */
    int had = bt_prop_used(c, i) > 200;
    for (int k = 0; k < BT_PRODUCTS; ++k) p->stock[k] = p->stock[k] * keep / 100;
    for (int k = 0; k < BT_CHEMS; ++k) p->chem[k] = p->chem[k] * keep / 100;
    if (p->dealers > 0) p->dealers--;
    c->wanted = clampf(c->wanted + 0.5f, 0.0f, 6.0f);
    char text[TS_TEXT];
    if (had) snprintf(text, sizeof(text), T(c, "%s: %d %% der Ware beschlagnahmt.", "%s: %d %% of the goods seized."), bt_prop_defs[i].name, 100 - keep);
    else snprintf(text, sizeof(text), T(c, "%s: Die Polizei findet nur leere Regale. Gut gemacht!", "%s: the police find only empty shelves. Well done!"), bt_prop_defs[i].name);
    etoast(c, TS_ICON_NONE, BT_SOUND_SIREN, T(c, "RAZZIA!", "RAID!"), text);
    esave(c);
}

/* 3.1: a raid is announced first: move the goods away in time (your own job: from here to another place) */
static void raids(BtCore *c) {
    if (c->raid_prop >= 0 && c->t >= c->raid_at) {
        int i = c->raid_prop;
        c->raid_prop = -1;
        raid_execute(c, i);
    }
    if (c->t < c->raid_t) return;
    c->raid_t = c->t + 300.0;
    if (bt_immune(c) || c->raid_prop >= 0) return;
    for (int i = 0; i < BT_PROPS; ++i) {
        BtProp *p = &c->props[i];
        if (!p->owned || bt_prop_defs[i].cost == 0) continue;
        int used = bt_prop_used(c, i);
        if (used < 500) continue;
        float chance = 0.015f * (1.0f + c->wanted) * pf(c) * (bt_has_conn(c, BT_C_MAYOR) ? 0.4f : 1.0f) * bt_sf(c, BT_S_LUCK, -0.03f) *
                       clampf(1.0f - 0.01f * (float)bt_fx(c, BT_FX_RAID), 0.2f, 1.0f) * bt_diff(c, 4);
        if (eunit(c) >= chance) continue;
        int informed = bt_has(c, BT_UP_RADIO) || c->spotters > 0 || bt_has_conn(c, BT_C_COP) || bt_fx(c, BT_FX_SCOUT) > 0;
        c->raid_prop = i;
        c->raid_at = c->t + (informed ? 180.0 : 75.0);
        char text[TS_TEXT];
        snprintf(text, sizeof(text), T(c, "Razzia bei %s in %s! Hol die Ware raus und bring sie woanders hin (Imperium \xE2\x80\xBA Ware umlagern).",
                                         "Raid at %s in %s! Get the goods out and take them somewhere else (empire \xE2\x80\xBA move goods)."),
                 bt_prop_defs[i].name, informed ? T(c, "3 Minuten", "3 minutes") : T(c, "75 Sekunden", "75 seconds"));
        etoast(c, TS_ICON_NONE, BT_SOUND_RADIO, informed ? T(c, "Lulu: Polizeifunk!", "Lulu: police radio!") : T(c, "Ein Nachbar ruft an", "A neighbour calls"), text);
        return;
    }
}

void bt_empire_step(BtCore *c) {
    production(c);
    dealers(c);
    market(c);
    raids(c);
}

/* ------------------------------------------------------------------ sowing, cooking */

static int sow(BtCore *c, int prop, int strain) {
    BtProp *p = &c->props[prop];
    const BtPropDef *d = &bt_prop_defs[prop];
    if (p->grow_plants > 0) return 0;
    int slots = d->slots + d->slots * (bt_prop_lvl(c, prop) - 1) / 2; /* +50 % per level */
    int n = p->seeds[strain] < slots ? p->seeds[strain] : slots;
    if (n <= 0) {
        etoast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Keine Samen", "No seeds"), T(c, "Bestell Samen im Growshop und lass sie herbringen.", "Order seeds at a grow shop and bring them here."));
        return 0;
    }
    p->seeds[strain] -= n;
    p->grow_strain = strain;
    p->grow_plants = n;
    float secs = (float)bt_strains[strain].grow_s * bt_strain_time_mult(strain, prop) * d->grow * (1.0f - 0.1f * (float)bt_talent(c, BT_T_GREEN)) * bt_sf(c, BT_S_BOTANY, -0.015f) *
                 clampf(1.0f - 0.01f * (float)bt_fx(c, BT_FX_GROW_SPEED), 0.3f, 1.0f);
    p->grow_end = c->t + secs;
    char text[TS_TEXT], tm[16];
    bt_time(tm, sizeof(tm), secs);
    snprintf(text, sizeof(text), "%d %s %s · %s %s", n, T(c, "Pflanzen", "plants"), bt_strains[strain].name, T(c, "Ernte in", "harvest in"), tm);
    etoast(c, TS_ICON_ROADS, TS_SOUND_NOTIFY, d->name, text);
    esave(c);
    return 1;
}

static int lab_try_start(BtCore *c, int prop, int r, int quiet) {
    BtProp *p = &c->props[prop];
    const BtRecipe *rc = &bt_recipes[r];
    if (p->lab_recipe >= 0) return 0;
    mult_core = c;
    int mult = recipe_mult(prop);
    for (int k = 0; k < BT_CHEMS; ++k)
        if (p->chem[k] < rc->need[k] * mult) {
            if (!quiet) {
                char text[TS_TEXT];
                snprintf(text, sizeof(text), T(c, "Es fehlt: %d %s %s (da: %d)", "Missing: %d %s %s (here: %d)"), rc->need[k] * mult,
                         c->german ? bt_chems[k].unit_de : bt_chems[k].unit_en, c->german ? bt_chems[k].de : bt_chems[k].en, p->chem[k]);
                etoast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Zu wenig Chemikalien", "Not enough chemicals"), text);
            } else etoast(c, TS_ICON_NONE, 0, bt_prop_defs[prop].name, T(c, "Die Köche haben keine Chemikalien mehr.", "The cooks ran out of chemicals."));
            return 0;
        }
    for (int k = 0; k < BT_CHEMS; ++k) p->chem[k] -= rc->need[k] * mult;
    p->lab_recipe = r;
    p->lab_mult = mult;
    float secs = (float)rc->secs * (1.0f - 0.1f * (float)bt_talent(c, BT_T_CHEMIST)) * (1.0f - 0.15f * (float)p->cooks) * bt_sf(c, BT_S_CHEM, -0.015f) *
                 clampf(1.0f - 0.01f * (float)bt_fx(c, BT_FX_LAB_SPEED), 0.3f, 1.0f);
    p->lab_end = c->t + secs;
    if (!quiet) {
        char text[TS_TEXT], tm[16];
        bt_time(tm, sizeof(tm), secs);
        snprintf(text, sizeof(text), "%s · %s %s", bt_drug_name(c, rc->product), T(c, "fertig in", "done in"), tm);
        etoast(c, TS_ICON_ROADS, TS_SOUND_NOTIFY, bt_prop_defs[prop].name, text);
    }
    esave(c);
    return 1;
}

/* ------------------------------------------------------------------ jobs with own goods */

static void fill_trip(BtCore *c, BtOffer *o, float avg, float extra) {
    o->trip_m = bt_dist(ts_places[o->pickup].pos, ts_places[o->dest[0]].pos) * BT_ROAD_FACTOR;
    o->pickup_m = c->car_ok ? bt_dist(c->car.pos, ts_places[o->pickup].pos) : 0.0f;
    o->limit_s = (o->trip_m / avg) * c->time_factor + extra;
    if (o->limit_s < 120.0f) o->limit_s = 120.0f;
}

int bt_start_transfer(BtCore *c, int from, int to, int cargo, int item, int amount) {
    if (c->active || from < 0 || to < 0 || amount <= 0) return 0;
    BtOffer o;
    memset(&o, 0, sizeof(o));
    o.mode = BT_MODE_TRANSFER;
    o.kind = BT_JOB_STANDARD;
    o.cargo = cargo, o.item = item, o.amount = amount;
    o.from_prop = from, o.to_prop = to;
    o.drug = cargo == BT_CARGO_PRODUCT ? product_drug(item) : cargo == BT_CARGO_CHEM || cargo == BT_CARGO_KIT ? BT_AMPHETAMIN : BT_SATIVA;
    o.heat_mult = cargo == BT_CARGO_SEEDS ? 0.25f : cargo == BT_CARGO_CHEM || cargo == BT_CARGO_KIT ? 0.6f : 1.0f;
    o.grams = bt_weight(cargo, item, amount);
    o.pickup = bt_prop_place(from);
    o.drops = 1;
    o.dest[0] = bt_prop_place(to);
    o.sting = -1;
    o.supplier = 0;
    o.client[0] = SUPPLIERS_FIRST_BUYER;
    fill_trip(c, &o, 12.0f, 90.0f);
    o.xp = (int)(15.0f + 6.0f * o.trip_m / 1000.0f);
    o.pay = 0;
    return bt_begin_job(c, &o);
}

/* the best own goods to sell at `prop`, -1 none */
static int best_product_at(const BtCore *c, int prop) {
    int best = -1;
    long long bv = 0;
    for (int k = 0; k < BT_PRODUCTS; ++k) {
        int n = c->props[prop].stock[k];
        if (n < (bt_product_trips(k) ? 100 : 20)) continue;
        long long v = own_price(c, k, n);
        if (v > bv) bv = v, best = k;
    }
    return best;
}

static void make_sale(BtCore *c, BtOffer *o, int prop, int product) {
    memset(o, 0, sizeof(*o));
    o->mode = BT_MODE_OWN;
    o->kind = BT_JOB_STANDARD;
    o->cargo = BT_CARGO_PRODUCT, o->item = product;
    o->from_prop = prop, o->to_prop = -1;
    o->drug = product_drug(product);
    o->heat_mult = 1.0f;
    int demand = (int)((200.0f + 60.0f * (float)c->level) * (0.6f + 0.8f * eunit(c)) * (1.0f + 0.15f * (float)bt_talent(c, BT_T_BULK)));
    if (bt_product_trips(product)) demand *= 10;
    int have = c->props[prop].stock[product];
    int amount = demand < have ? demand : have;
    amount = fit_units(BT_CARGO_PRODUCT, product, amount, bt_capacity(c));
    o->amount = amount;
    o->grams = bt_weight(BT_CARGO_PRODUCT, product, amount);
    o->pickup = bt_prop_place(prop);
    o->drops = 1;
    o->sting = -1;
    /* a buyer somewhere 1.5 - 6 km away */
    int best = -1;
    for (int tries = 0; tries < 60 && best < 0; ++tries) {
        int p = ebelow(c, (int)ts_place_count);
        float d = bt_dist(ts_places[o->pickup].pos, ts_places[p].pos);
        if (d > 1500.0f && d < 6000.0f) best = p;
    }
    o->dest[0] = best >= 0 ? best : (o->pickup + 7) % (int)ts_place_count;
    o->client[0] = SUPPLIERS_FIRST_BUYER + ebelow(c, BT_CONTACTS - SUPPLIERS_FIRST_BUYER);
    fill_trip(c, o, 14.0f, 25.0f);
    o->pay = (int)own_price(c, product, amount);
    float km = o->trip_m / 1000.0f;
    o->xp = (int)((40.0f + 12.0f * km) * bt_drugs[o->drug].xp * (1.0f + 0.04f * (float)c->level) * 0.9f + 0.5f);
    if (c->level >= 3 && eunit(c) < 0.03f + 0.02f * c->wanted) o->sting = 0;
    o->risk = clampf((bt_drugs[o->drug].risk - 0.6f) / 1.3f + 0.08f * c->wanted, 0.0f, 1.0f);
}

int bt_own_offer(BtCore *c, BtOffer *o) {
    int props[BT_PROPS], n = 0;
    for (int i = 0; i < BT_PROPS; ++i)
        if (c->props[i].owned && bt_prop_defs[i].cost > 0 && best_product_at(c, i) >= 0) props[n++] = i;
    if (!n) return 0;
    int prop = props[ebelow(c, n)];
    make_sale(c, o, prop, best_product_at(c, prop));
    return o->amount > 0;
}

int bt_start_sale(BtCore *c, int prop, int product) {
    if (c->active) return 0;
    if (c->props[prop].stock[product] <= 0) return 0;
    BtOffer o;
    make_sale(c, &o, prop, product);
    if (o.amount <= 0) {
        etoast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Passt nicht", "Won't fit"), T(c, "Dein Auto hat keinen Platz dafür.", "Your car has no room for it."));
        return 0;
    }
    return bt_begin_job(c, &o);
}

/* the job's goods leave their place (own goods; a transport from your own place). Returns 0 = nothing there */
void bt_job_loaded(BtCore *c) {
    BtOffer *o = &c->job;
    if (o->mode == BT_MODE_CONTRACT || o->from_prop < 0 || bt_prop_defs[o->from_prop].cost == 0) return;
    BtProp *p = &c->props[o->from_prop];
    int *have = o->cargo == BT_CARGO_SEEDS ? &p->seeds[o->item] : o->cargo == BT_CARGO_CHEM ? &p->chem[o->item] : &p->stock[o->item];
    int take = o->amount < *have ? o->amount : *have;
    if (take < o->amount && o->amount > 0) o->pay = (int)((long long)o->pay * take / o->amount);
    *have -= take;
    o->amount = take;
    o->grams = bt_weight(o->cargo, o->item, take);
    c->empire_dirty = 1;
}

void bt_job_delivered(BtCore *c) {
    BtOffer *o = &c->job;
    if (o->mode != BT_MODE_TRANSFER || o->to_prop < 0) return;
    BtProp *p = &c->props[o->to_prop];
    int fit = fit_units(o->cargo, o->item, o->amount, bt_prop_free(c, o->to_prop));
    if (o->cargo == BT_CARGO_KIT) {
        for (int k = 0; k < BT_CHEMS && o->item >= 0 && o->item < BT_RECIPES; ++k) p->chem[k] += bt_recipes[o->item].need[k] * fit;
    } else {
        int *into = o->cargo == BT_CARGO_SEEDS ? &p->seeds[o->item] : o->cargo == BT_CARGO_CHEM ? &p->chem[o->item] : &p->stock[o->item];
        *into += fit;
    }
    char text[TS_TEXT], what[96];
    BtOffer shown = *o;
    shown.amount = fit;
    bt_cargo_text(c, &shown, what, sizeof(what));
    snprintf(text, sizeof(text), "%s → %s%s", what, bt_prop_defs[o->to_prop].name, fit < o->amount ? T(c, " · Lager voll, Rest weg!", " · storage full, the rest is lost!") : "");
    etoast(c, TS_ICON_ROADS, BT_SOUND_HANDOFF, T(c, "Eingelagert", "Stored"), text);
    esave(c);
}

/* ------------------------------------------------------------------ credit purchases */

static long long discount(const BtCore *c, long long v) { return (long long)((double)v * (1.0 - 0.1 * bt_talent(c, BT_T_NETWORK))); }

long long bt_bribe_cost(const BtCore *c, int what) {
    long long v = 0;
    if (what == BT_BUY_BRIBE) v = (long long)((4000.0 + 1500.0 * c->level) * (1.0 + 0.3 * c->wanted));
    else if (what == BT_BUY_GREASE) v = 2000 + 800LL * c->level;
    else if (what == BT_BUY_WANTED) v = (long long)((15000.0 + 3000.0 * c->level) * (1.0 + 0.5 * floor(c->wanted)));
    else if (what == BT_BUY_SPOTTER) v = 25000LL * (1 + c->spotters);
    else if (what >= BT_BUY_COOK && what < BT_BUY_COOK + BT_PROPS) {
        int p = what - BT_BUY_COOK;
        v = 30000LL * bt_prop_defs[p].tier * (1 + c->props[p].cooks);
    } else if (what >= BT_BUY_DEALER && what < BT_BUY_DEALER + BT_PROPS) v = 20000LL * (1 + c->props[what - BT_BUY_DEALER].dealers);
    else if (what == BT_BUY_TRUCE) v = 40000 + 6000LL * c->level;
    else if (what == BT_BUY_RESPEC) v = 25000 + 4000LL * c->level;
    else if (what == BT_BUY_CLINIC) v = (long long)(15000.0 + 1500.0 * c->level + 400.0 * (c->load + c->craving));
    else if (what >= BT_BUY_GUARDS && what < BT_BUY_GUARDS + BT_TERRS) return bt_guard_cost(c, what - BT_BUY_GUARDS);
    else if (what >= BT_BUY_WAR && what < BT_BUY_WAR + BT_TERRS) return bt_war_cost(c, what - BT_BUY_WAR);
    if ((what == BT_BUY_BRIBE || what == BT_BUY_GREASE) && bt_has_conn(c, BT_C_COP)) v = v * 7 / 10;
    v = (long long)((double)v * clampf(1.0f - 0.02f * (float)bt_stat(c, BT_S_CHARISMA), 0.5f, 1.3f));
    return discount(c, v) / 100 * 100;
}

static long long purchase_cost(const BtCore *c, int code) {
    if (code < BT_UPGRADES) return bt_shop_cost(code);
    if (code >= BT_BUY_PROP && code < BT_BUY_PROP + BT_PROPS) return bt_prop_defs[code - BT_BUY_PROP].cost;
    if (code == BT_BUY_ORDER) return c->order.cost;
    if (code >= BT_BUY_CONN && code < BT_BUY_CONN + BT_CONNECTIONS) return bt_connections[code - BT_BUY_CONN].cost;
    if (code >= BT_BUY_IMMUNE && code < BT_BUY_IMMUNE + BT_IMMUNITY) return bt_immunity[code - BT_BUY_IMMUNE].cost;
    if (code >= BT_BUY_ITEM && code < BT_BUY_ITEM + BT_ITEMS) return bt_item_cost(c, code - BT_BUY_ITEM);
    if (code >= BT_BUY_PROPUP && code < BT_BUY_PROPUP + BT_PROPS) return bt_propup_cost(c, code - BT_BUY_PROPUP);
    if (code == BT_BUY_CREW || code == BT_BUY_CREWGEAR) return bt_crew_cost(c, code);
    return bt_bribe_cost(c, code);
}

void bt_buy(BtCore *c, int code) {
    char text[TS_TEXT];
    if (code < BT_UPGRADES) return bt_shop_buy(c, code);
    if (code >= BT_BUY_V4) { /* 4.0: businesses, training, plantations, the casino, wholesale */
        bt_v4_buy(c, code);
        return;
    }
    int need_level = 1;
    if (code >= BT_BUY_PROP && code < BT_BUY_PROP + BT_PROPS) {
        if (c->props[code - BT_BUY_PROP].owned) return;
        need_level = bt_prop_defs[code - BT_BUY_PROP].level;
    } else if (code >= BT_BUY_CONN && code < BT_BUY_CONN + BT_CONNECTIONS) {
        if (bt_has_conn(c, code - BT_BUY_CONN)) {
            etoast(c, TS_ICON_NONE, TS_SOUND_TICK, c->german ? bt_connections[code - BT_BUY_CONN].de : bt_connections[code - BT_BUY_CONN].en,
                   T(c, "Kennst du schon.", "You know them already."));
            return;
        }
        need_level = bt_connections[code - BT_BUY_CONN].level;
    } else if (code >= BT_BUY_IMMUNE && code < BT_BUY_IMMUNE + BT_IMMUNITY) need_level = bt_immunity[code - BT_BUY_IMMUNE].level;
    else if (code == BT_BUY_SPOTTER) {
        int max = 1 + c->level / 10;
        if (max > BT_SPOTTERS_MAX) max = BT_SPOTTERS_MAX;
        if (c->spotters >= max) {
            snprintf(text, sizeof(text), T(c, "Höchstens %d Späher auf deinem Level.", "At most %d spotters at your level."), max);
            etoast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Späher", "Spotters"), text);
            return;
        }
        need_level = 4;
    } else if (code == BT_BUY_WANTED && c->wanted < 1.0f) {
        etoast(c, TS_ICON_NONE, TS_SOUND_TICK, T(c, "Fahndung", "Wanted"), T(c, "Gerade sucht dich keiner.", "Nobody's looking for you right now."));
        return;
    } else if (code == BT_BUY_BRIBE && !(c->active && c->stage == BT_STAGE_CHASE)) return;
    else if (code >= BT_BUY_ITEM && code < BT_BUY_ITEM + BT_ITEMS) {
        const BtItem *it = &bt_items[code - BT_BUY_ITEM];
        if (c->items[code - BT_BUY_ITEM] >= it->maxlvl) {
            etoast(c, TS_ICON_NONE, TS_SOUND_TICK, c->german ? it->de : it->en,
                   it->maxlvl > 1 ? T(c, "Voll ausgebaut.", "Fully upgraded.") : T(c, "Hast du schon.", "You have it already."));
            return;
        }
        need_level = it->level + 2 * c->items[code - BT_BUY_ITEM]; /* each level a little later */
    } else if (code >= BT_BUY_GUARDS && code < BT_BUY_GUARDS + BT_TERRS) {
        int t = code - BT_BUY_GUARDS;
        if (c->guards[t] >= BT_GUARDS_MAX) {
            etoast(c, TS_ICON_NONE, TS_SOUND_TICK, T(c, "Wachen", "Guards"), T(c, "Mehr Leute passen da nicht hin.", "No room for more people there."));
            return;
        }
        need_level = 6;
    } else if (code >= BT_BUY_WAR && code < BT_BUY_WAR + BT_TERRS) {
        int t = code - BT_BUY_WAR;
        if (c->war_terr >= 0) {
            etoast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Revierkampf", "Turf war"), T(c, "Es läuft schon einer.", "One is running already."));
            return;
        }
        if (c->owner[t] == BT_GANGS) {
            etoast(c, TS_ICON_NONE, TS_SOUND_TICK, T(c, "Revierkampf", "Turf war"), T(c, "Das Revier gehört schon dir.", "That territory is yours already."));
            return;
        }
        need_level = 8;
    } else if (code >= BT_BUY_PROPUP && code < BT_BUY_PROPUP + BT_PROPS) {
        int pr = code - BT_BUY_PROPUP;
        if (!c->props[pr].owned || bt_prop_lvl(c, pr) >= BT_PROP_LVL_MAX) return;
        need_level = bt_prop_defs[pr].level + 3 * bt_prop_lvl(c, pr);
    } else if (code == BT_BUY_CREW) {
        if (c->crew_n >= BT_CREW_MAX) {
            etoast(c, TS_ICON_NONE, TS_SOUND_TICK, T(c, "Crew", "Crew"), T(c, "Deine Crew ist komplett.", "Your crew is complete."));
            return;
        }
        need_level = 6;
    } else if (code == BT_BUY_CREWGEAR) {
        if (c->crew_gear >= BT_CREW_GEAR || c->crew_n < 3) {
            etoast(c, TS_ICON_NONE, TS_SOUND_TICK, T(c, "Ausrüstung", "Equipment"),
                   c->crew_n < 3 ? T(c, "Erst mindestens 3 Leute anheuern.", "Hire at least 3 people first.") : T(c, "Alles ausgerüstet.", "Fully equipped."));
            return;
        }
        need_level = 8 + 5 * c->crew_gear;
    } else if (code == BT_BUY_TRUCE) need_level = 10;
    else if (code == BT_BUY_RESPEC) {
        int spent = 0;
        for (int k = 0; k < BT_STATS; ++k) spent += c->stats[k];
        if (!spent) {
            etoast(c, TS_ICON_NONE, TS_SOUND_TICK, T(c, "Coach", "Coach"), T(c, "Noch keine Punkte verteilt.", "No points handed out yet."));
            return;
        }
    } else if (code == BT_BUY_CLINIC && c->load < 5.0f && c->craving < 5.0f) {
        etoast(c, TS_ICON_NONE, TS_SOUND_TICK, T(c, "Privatklinik", "Private clinic"), T(c, "Du bist fit. Nichts zu behandeln.", "You're fine. Nothing to treat."));
        return;
    }
    if (c->level < need_level) {
        snprintf(text, sizeof(text), T(c, "Erst ab Level %d.", "From level %d."), need_level);
        etoast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Noch nicht", "Not yet"), text);
        return;
    }
    long long cost = purchase_cost(c, code);
    if (!c->credits_mode) {
        etoast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Geht nicht", "Not possible"), T(c, "Die Spielversion passt nicht (siehe Log).", "The game version doesn't match (see the log)."));
        return;
    }
    if (c->game_credits >= 0 && c->game_credits < cost) {
        snprintf(text, sizeof(text), T(c, "Kostet %s, du hast %s.", "Costs %s, you have %s."), bt_cr(c, cost), bt_cr(c, c->game_credits));
        etoast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Zu wenig Credits", "Not enough credits"), text);
        return;
    }
    if (c->credit_buy_item >= 0) return;
    c->credit_buy_item = code;
    c->credit_buy_cost = cost;
}

void bt_empire_purchase_done(BtCore *c, int code, int ok) {
    char text[TS_TEXT];
    if (code >= BT_BUY_V4) {
        bt_v4_purchase_done(c, code, ok);
        return;
    }
    if (!ok) {
        if (code == BT_BUY_ORDER) c->order.active = 0;
        etoast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Nicht bezahlt", "Not paid"), T(c, "Der Kontostand reicht nicht.", "The balance isn't enough."));
        return;
    }
    if (code >= BT_BUY_PROP && code < BT_BUY_PROP + BT_PROPS) {
        int p = code - BT_BUY_PROP;
        c->props[p].owned = 1;
        c->st[BT_ST_SPENT_PROPS] += bt_prop_defs[p].cost;
        snprintf(text, sizeof(text), "%s · %s", bt_prop_defs[p].name, bt_place(c, bt_prop_place(p)));
        etoast(c, TS_ICON_TROPHY, TS_SOUND_PAYOUT, T(c, "Immobilie gekauft", "Property bought"), text);
    } else if (code >= BT_BUY_DEALER && code < BT_BUY_DEALER + BT_PROPS) {
        c->props[code - BT_BUY_DEALER].dealers++;
        etoast(c, TS_ICON_TROPHY, TS_SOUND_PAYOUT, T(c, "Straßendealer angeheuert", "Street dealer hired"), bt_prop_defs[code - BT_BUY_DEALER].name);
    } else if (code >= BT_BUY_COOK && code < BT_BUY_COOK + BT_PROPS) {
        c->props[code - BT_BUY_COOK].cooks++;
        etoast(c, TS_ICON_TROPHY, TS_SOUND_PAYOUT, T(c, "Drogenkoch angeheuert", "Cook hired"), bt_prop_defs[code - BT_BUY_COOK].name);
    } else if (code == BT_BUY_ORDER && c->order.active) {
        c->order.active = 0;
        if (c->order.cargo == BT_CARGO_CHEM) c->el_bought |= 1u << c->order.item, c->st[BT_ST_ATOMS] += c->order.amount;
        if (c->order.cargo == BT_CARGO_KIT)
            for (int k = 0; k < BT_CHEMS; ++k)
                if (bt_recipes[c->order.item].need[k]) c->el_bought |= 1u << k, c->st[BT_ST_ATOMS] += (long long)bt_recipes[c->order.item].need[k] * c->order.amount;
        if (!bt_start_transfer(c, c->order.shop, c->order.to, c->order.cargo, c->order.item, c->order.amount)) {
            /* a job runs or the car is too small: the shop's courier brings it (slowly, but it gets there) */
            BtProp *p = &c->props[c->order.to];
            int fit = fit_units(c->order.cargo, c->order.item, c->order.amount, bt_prop_free(c, c->order.to));
            if (c->order.cargo == BT_CARGO_KIT) {
                for (int k = 0; k < BT_CHEMS; ++k) p->chem[k] += bt_recipes[c->order.item].need[k] * fit;
            } else {
                int *into = c->order.cargo == BT_CARGO_SEEDS ? &p->seeds[c->order.item] : &p->chem[c->order.item];
                *into += fit;
            }
            etoast(c, TS_ICON_ROADS, TS_SOUND_NOTIFY, T(c, "Lieferservice", "Delivery service"), bt_prop_defs[c->order.to].name);
        }
    } else if (code >= BT_BUY_CONN && code < BT_BUY_CONN + BT_CONNECTIONS) {
        c->connections |= 1u << (code - BT_BUY_CONN);
        etoast(c, TS_ICON_TROPHY, TS_SOUND_PAYOUT, T(c, "Neue Connection", "New connection"),
               c->german ? bt_connections[code - BT_BUY_CONN].de : bt_connections[code - BT_BUY_CONN].en);
    } else if (code >= BT_BUY_IMMUNE && code < BT_BUY_IMMUNE + BT_IMMUNITY) {
        const BtImmunity *im = &bt_immunity[code - BT_BUY_IMMUNE];
        c->immune_until = (c->immune_until > c->t ? c->immune_until : c->t) + im->minutes * 60.0;
        c->heat = 0.0f;
        snprintf(text, sizeof(text), T(c, "%d Minuten: keine Heat, keine Kontrollen, keine Razzien", "%d minutes: no heat, no checkpoints, no raids"), im->minutes);
        etoast(c, TS_ICON_TROPHY, TS_SOUND_PAYOUT, c->german ? im->de : im->en, text);
    } else if (code == BT_BUY_BRIBE) {
        c->st[BT_ST_BRIBES]++;
        c->st[BT_ST_BRIBE_CR] += c->credit_buy_cost;
        float chance = 0.02f * (float)bt_stat(c, BT_S_CHARISMA) + clampf(0.55f + (bt_has_conn(c, BT_C_COP) ? 0.25f : 0.0f) + 0.05f * (float)bt_talent(c, BT_T_NETWORK) - 0.06f * c->wanted, 0.2f, 0.95f);
        bt_bribe_result(c, eunit(c) < chance);
    } else if (code == BT_BUY_GREASE) {
        c->heat = c->heat > 50.0f ? c->heat - 50.0f : 0.0f;
        etoast(c, TS_ICON_PAYOUT, 0, T(c, "Schmiergeld bezahlt", "Grease money paid"), T(c, "Ein paar Leute schauen weg: Heat -50.", "A few people look away: heat -50."));
    } else if (code == BT_BUY_WANTED) {
        c->wanted = c->wanted > 1.0f ? c->wanted - 1.0f : 0.0f;
        etoast(c, TS_ICON_PAYOUT, 0, T(c, "Akte verschwunden", "File vanished"), T(c, "Fahndung: ein Stern weniger.", "Wanted level: one star less."));
    } else if (code >= BT_BUY_ITEM && code < BT_BUY_ITEM + BT_ITEMS) {
        bt_item_done(c, code - BT_BUY_ITEM);
    } else if (code >= BT_BUY_PROPUP && code < BT_BUY_PROPUP + BT_PROPS) {
        int pr = code - BT_BUY_PROPUP;
        c->props[pr].lvl = bt_prop_lvl(c, pr) + 1;
        snprintf(text, sizeof(text), "%s \xC2\xB7 %s %d/%d", bt_prop_defs[pr].name, T(c, "Stufe", "level"), c->props[pr].lvl, BT_PROP_LVL_MAX);
        etoast(c, TS_ICON_TROPHY, TS_SOUND_PAYOUT, T(c, "Ausgebaut", "Built up"), text);
    } else if (code == BT_BUY_CREW) {
        c->crew_n++;
        static const char *const names[12] = {"Toni", "Dario", "Yasmin", "Kofi", "Jules", "Mila", "Ronny", "Sasha", "Enzo", "Leila", "Boris", "Nina"};
        snprintf(text, sizeof(text), T(c, "%s ist dabei. Deine Crew: %d Leute.", "%s is in. Your crew: %d people."), names[c->crew_n % 12], c->crew_n);
        etoast(c, TS_ICON_TROPHY, TS_SOUND_PAYOUT, T(c, "Neues Crew-Mitglied", "New crew member"), text);
    } else if (code == BT_BUY_CREWGEAR) {
        snprintf(text, sizeof(text), "%s", c->german ? bt_crew_gear_de[c->crew_gear] : bt_crew_gear_en[c->crew_gear]);
        c->crew_gear++;
        etoast(c, TS_ICON_TROPHY, TS_SOUND_PAYOUT, T(c, "Crew ausgerüstet", "Crew equipped"), text);
    } else if (code >= BT_BUY_GUARDS && code < BT_BUY_GUARDS + BT_TERRS) {
        bt_gangs_guards_paid(c, code - BT_BUY_GUARDS);
    } else if (code >= BT_BUY_WAR && code < BT_BUY_WAR + BT_TERRS) {
        bt_gangs_war_paid(c, code - BT_BUY_WAR);
    } else if (code == BT_BUY_TRUCE) {
        bt_gangs_truce_paid(c);
    } else if (code == BT_BUY_RESPEC) {
        memset(c->stats, 0, sizeof(c->stats));
        etoast(c, TS_ICON_PAYOUT, TS_SOUND_PAYOUT, T(c, "Coach", "Coach"), T(c, "Alle Stat-Punkte sind wieder frei.", "All stat points are free again."));
    } else if (code == BT_BUY_CLINIC) {
        c->load = 0.0f, c->craving = 0.0f;
        c->high_drug = -1, c->high_until = c->come_until = 0.0;
        for (int d = 0; d < BT_DRUGS; ++d) c->tol[d] *= 0.3f;
        etoast(c, TS_ICON_PAYOUT, TS_SOUND_PAYOUT, T(c, "Privatklinik", "Private clinic"),
               T(c, "Entgiftet, ausgeschlafen, Verlangen weg. Diskret wie immer.", "Detoxed, rested, craving gone. Discreet as always."));
    } else if (code == BT_BUY_SPOTTER) {
        c->spotters++;
        snprintf(text, sizeof(text), T(c, "Du hast jetzt %d Späher.", "You have %d spotters now."), c->spotters);
        etoast(c, TS_ICON_TROPHY, TS_SOUND_PAYOUT, T(c, "Späher angeheuert", "Spotter hired"), text);
    }
    esave(c);
}

int bt_load_from_v3; /* 4.0: the file being loaded is from 3.x */
int bt_load_odo_base;

/* ------------------------------------------------------------------ the empire file */

size_t bt_empire_save(const BtCore *c, char *out, size_t cap) {
    size_t n = 0;
#define PUT(...)                                                                                                       \
    do {                                                                                                               \
        int w_ = snprintf(out + n, n < cap ? cap - n : 0, __VA_ARGS__);                                                \
        if (w_ > 0) n += (size_t)w_;                                                                                   \
    } while (0)
    PUT("BLOWTAXI 4\n");
    PUT("B %u %d %.0f %u\n", c->connections, c->spotters, c->immune_until > c->t ? c->immune_until - c->t : 0.0, 0u);
    PUT("T");
    for (int i = 0; i < BT_TALENTS; ++i) PUT(" %d", c->talents[i]);
    PUT("\n");
    for (int i = 0; i < BT_PROPS; ++i) {
        const BtProp *p = &c->props[i];
        if (!p->owned || bt_prop_defs[i].cost == 0) continue;
        PUT("P %d %d %d %d %.0f %d %d %.0f %d\n", i, p->dealers, p->grow_strain, p->grow_plants, p->grow_plants ? p->grow_end - c->t : 0.0,
            p->lab_recipe, p->lab_mult, p->lab_recipe >= 0 ? p->lab_end - c->t : 0.0, p->cooks);
        for (int k = 0; k < BT_PRODUCTS; ++k)
            if (p->stock[k]) PUT("S %d %d %d\n", i, k, p->stock[k]);
        for (int k = 0; k < BT_STRAINS; ++k)
            if (p->seeds[k]) PUT("D %d %d %d\n", i, k, p->seeds[k]);
        for (int k = 0; k < BT_CHEMS; ++k)
            if (p->chem[k]) PUT("C %d %d %d\n", i, k, p->chem[k]);
    }
    for (int k = 0; k < BT_PRODUCTS; ++k)
        if (fabsf(c->market[k] - 1.0f) > 0.001f) PUT("M %d %d\n", k, (int)(c->market[k] * 1000.0f + 0.5f));
    if (c->market_hot >= 0) PUT("H %d\n", c->market_hot);
    for (int i = 0; i < c->odo_n; ++i) PUT("O %.0f %s\n", c->odo[i].metres, c->odo[i].media);
#undef PUT
    bt_v3_save(c, out, cap, &n);
    bt_v4_save(c, out, cap, &n);
    if (cap) out[n < cap ? n : cap - 1] = 0;
    return n < cap ? n : 0;
}

void bt_empire_load(BtCore *c, const char *text) {
    if (!text) return;
    const char *line = text;
    int v2 = !strncmp(text, "BLOWTAXI 2", 10);
    int v3 = !strncmp(text, "BLOWTAXI 3", 10); /* 4.0: 3.x counted 51 goods, the strains moved behind the new ones */
    bt_load_from_v3 = v3;
    bt_load_odo_base = c->odo_n; /* 4.0: the cars' careers count from the file's first odometer line */
    /* 2.0 counted 16 goods: the strains come after the new ones now; the old recipes made these */
    static const int old_recipe_product[13] = {BT_AMPHETAMIN, BT_KETAMIN, BT_3MMC, BT_MDMA, BT_2CB, BT_CRACK, BT_METH, BT_LSD, BT_1PLSD, BT_DMT, BT_KOKAIN, BT_HEROIN, BT_OPIUM};
#define PRODUCT_V(x) (v2 && (x) >= BT_DRUGS_V2 ? (x) + (BT_DRUGS - BT_DRUGS_V2) : v3 && (x) >= BT_DRUGS_V3 ? (x) + (BT_DRUGS - BT_DRUGS_V3) : (x))
    while (*line) {
        const char *end = strchr(line, '\n');
        size_t len = end ? (size_t)(end - line) : strlen(line);
        char buf[640];
        if (len >= sizeof(buf)) len = sizeof(buf) - 1;
        memcpy(buf, line, len);
        buf[len] = 0;
        if (len && buf[len - 1] == '\r') buf[--len] = 0;
        int a, b, d, e, f, g, h;
        double x, y;
        unsigned u;
        if (buf[0] == 'B' && sscanf(buf, "B %u %d %lf", &u, &a, &x) == 3) {
            c->connections = u & ((1u << BT_CONNECTIONS) - 1);
            c->spotters = a >= 0 && a <= BT_SPOTTERS_MAX ? a : 0;
            c->immune_until = x > 0 ? c->t + x : 0.0;
        } else if (buf[0] == 'T') {
            const char *q = buf + 1;
            for (int i = 0; i < BT_TALENTS; ++i) {
                char *next;
                long v = strtol(q, &next, 10);
                if (next == q) break;
                c->talents[i] = (unsigned char)(v >= 0 && v <= BT_TALENT_MAX ? v : 0);
                q = next;
            }
        } else if (buf[0] == 'P' && sscanf(buf, "P %d %d %d %d %lf %d %d %lf %d", &a, &b, &d, &e, &x, &f, &g, &y, &h) == 9 && a >= 0 && a < BT_PROPS) {
            BtProp *p = &c->props[a];
            p->owned = 1;
            p->dealers = b >= 0 && b < 10 ? b : 0;
            p->grow_strain = d >= 0 && d < BT_STRAINS ? d : -1;
            p->grow_plants = p->grow_strain >= 0 && e > 0 ? e : 0;
            p->grow_end = c->t + x;
            p->lab_recipe = v2 ? (f >= 0 && f < 13 ? bt_recipe_of(old_recipe_product[f]) : -1) : f >= 0 && f < BT_RECIPES ? f : -1;
            p->lab_mult = g > 0 ? g : 1;
            p->lab_end = c->t + y;
            p->cooks = h >= 0 && h < 10 ? h : 0;
        } else if ((buf[0] == 'S' || buf[0] == 'D' || buf[0] == 'C') && sscanf(buf + 1, "%d %d %d", &a, &b, &d) == 3 && a >= 0 && a < BT_PROPS && d >= 0) {
            BtProp *p = &c->props[a];
            if (buf[0] == 'S' && b >= 0 && PRODUCT_V(b) < BT_PRODUCTS) p->stock[PRODUCT_V(b)] = d;
            if (buf[0] == 'D' && b >= 0 && b < BT_STRAINS) p->seeds[b] = d;
            if (buf[0] == 'C' && !v2 && b >= 0 && b < BT_CHEMS) p->chem[b] = d; /* 2.0's made-up chemicals are gone */
        } else if (buf[0] == 'M' && sscanf(buf, "M %d %d", &a, &b) == 2 && a >= 0 && PRODUCT_V(a) < BT_PRODUCTS) {
            c->market[PRODUCT_V(a)] = clampf((float)b / 1000.0f, 0.5f, 2.0f);
        } else if (buf[0] == 'H' && sscanf(buf, "H %d", &a) == 1 && a >= -1 && PRODUCT_V(a) < BT_PRODUCTS) {
            c->market_hot = a >= 0 ? PRODUCT_V(a) : -1;
        } else if (buf[0] == 'O' && sscanf(buf, "O %lf", &x) == 1 && c->odo_n < BT_ODO) {
            const char *m = strchr(buf + 2, ' ');
            if (m && m[1]) {
                snprintf(c->odo[c->odo_n].media, sizeof(c->odo[0].media), "%s", m + 1);
                c->odo[c->odo_n].metres = x > 0 ? x : 0;
                c->odo_n++;
            }
        } else if (!bt_v4_load_line(c, buf)) bt_v3_load_line(c, buf);
        if (!end) break;
        line = end + 1;
    }
#undef PRODUCT_V
    c->odo_i = -1;
    for (int i = 0; i < c->odo_n; ++i)
        if (!strcmp(c->odo[i].media, c->car_media)) c->odo_i = i;
}

/* ------------------------------------------------------------------ the phone's empire tab: lists and actions */

enum { A_BUY = 1, A_ORDER_SEEDS, A_ORDER_CHEM, A_SOW, A_LAB, A_MOVE, A_SELL, A_HIRE, A_FIRE, A_COOK, A_ORDER_KIT, A_UPGRADE };
enum { PK_NONE = 0, PK_STRAIN_SHOP, PK_STRAIN_SOW, PK_CHEM, PK_RECIPE, PK_PRODUCT, PK_AMOUNT, PK_DEST, PK_KIT };

int bt_emp_actions(const BtCore *c, int prop, int *out); /* also blow_hud's */
int bt_emp_actions(const BtCore *c, int prop, int *out) {
    const BtPropDef *d = &bt_prop_defs[prop];
    const BtProp *p = &c->props[prop];
    int n = 0;
    if (d->kind == BT_PROP_SEEDSHOP) {
        out[n++] = A_ORDER_SEEDS;
        return n;
    }
    if (d->kind == BT_PROP_CHEMSHOP) {
        out[n++] = A_ORDER_KIT;
        out[n++] = A_ORDER_CHEM;
        return n;
    }
    if (!p->owned) {
        out[n++] = A_BUY;
        return n;
    }
    int stock = 0;
    for (int k = 0; k < BT_PRODUCTS; ++k) stock |= p->stock[k] > 0;
    if (d->kind == BT_PROP_FARM && p->grow_plants == 0) out[n++] = A_SOW;
    if (d->kind == BT_PROP_LAB && p->lab_recipe < 0) out[n++] = A_LAB;
    if (d->kind == BT_PROP_LAB && p->cooks < d->tier) out[n++] = A_COOK;
    if (stock) out[n++] = A_SELL;
    if (stock) out[n++] = A_MOVE;
    if (d->kind == BT_PROP_WAREHOUSE && p->dealers < 3) out[n++] = A_HIRE;
    if (d->kind == BT_PROP_WAREHOUSE && p->dealers > 0) out[n++] = A_FIRE;
    if (bt_prop_lvl(c, prop) < BT_PROP_LVL_MAX) out[n++] = A_UPGRADE;
    return n;
}

static const int seed_amounts[4] = {10, 25, 50, 100}, chem_amounts[4] = {20, 50, 100, 250}, kit_amounts[4] = {1, 3, 6, 12};

int bt_emp_pick_list(const BtCore *c, int *ids); /* also blow_hud's */
int bt_emp_pick_list(const BtCore *c, int *ids) {
    int n = 0, prop = c->emp_prop;
    switch (c->emp_pick) {
    case PK_STRAIN_SHOP:
        for (int s = 0; s < BT_STRAINS; ++s)
            if (c->level >= bt_strains[s].level) ids[n++] = s;
        break;
    case PK_STRAIN_SOW:
        for (int s = 0; s < BT_STRAINS; ++s)
            if (c->props[prop].seeds[s] > 0) ids[n++] = s;
        break;
    case PK_CHEM: { /* what this shop sells */
        int bit = prop >= 3 && prop <= 5 ? 1 << (prop - 3) : 7;
        for (int k = 0; k < BT_CHEMS; ++k)
            if (bt_chems[k].shops & (unsigned)bit) ids[n++] = k;
        break;
    }
    case PK_KIT:
        for (int r = 0; r < BT_RECIPES; ++r)
            if (bt_drug_unlocked(c, bt_recipes[r].product)) ids[n++] = r;
        break;
    case PK_RECIPE:
        for (int r = 0; r < BT_RECIPES; ++r)
            if (bt_recipes[r].tier <= bt_prop_defs[prop].tier && bt_drug_unlocked(c, bt_recipes[r].product)) ids[n++] = r;
        break;
    case PK_PRODUCT:
        for (int k = 0; k < BT_PRODUCTS; ++k)
            if (c->props[prop].stock[k] > 0) ids[n++] = k;
        break;
    case PK_AMOUNT:
        for (int i = 0; i < 4; ++i) ids[n++] = c->ctx_action == A_ORDER_SEEDS ? seed_amounts[i] : c->ctx_action == A_ORDER_KIT ? kit_amounts[i] : chem_amounts[i];
        break;
    case PK_DEST:
        for (int i = 0; i < BT_PROPS; ++i) {
            if (!c->props[i].owned || bt_prop_defs[i].cost == 0 || i == prop) continue;
            int k = bt_prop_defs[i].kind;
            if (c->ctx_action == A_ORDER_SEEDS ? k == BT_PROP_FARM || k == BT_PROP_WAREHOUSE
                : c->ctx_action == A_ORDER_CHEM || c->ctx_action == A_ORDER_KIT ? k == BT_PROP_LAB || k == BT_PROP_WAREHOUSE
                                                : k == BT_PROP_WAREHOUSE || k == BT_PROP_LAB)
                ids[n++] = i;
        }
        break;
    default: break;
    }
    return n;
}

static long long order_cost(const BtCore *c, int action, int item, int amount) {
    double v;
    if (action == A_ORDER_SEEDS) v = (double)bt_strains[item].seed_cost * amount * (bt_has_conn(c, BT_C_SEEDS) ? 0.7 : 1.0);
    else if (action == A_ORDER_KIT) {
        v = 0.0;
        for (int k = 0; k < BT_CHEMS && item >= 0 && item < BT_RECIPES; ++k) v += (double)bt_recipes[item].need[k] * bt_chems[k].cost;
        v *= amount * 1.15 * (bt_has_conn(c, BT_C_PHARMA) ? 0.75 : 1.0); /* the shop gets the rest for you: 15 % on top */
    } else v = (double)bt_chems[item].cost * amount * (bt_has_conn(c, BT_C_PHARMA) ? 0.75 : 1.0);
    return (long long)(v / 10.0 + 0.5) * 10;
}
long long bt_order_cost(const BtCore *c, int action, int item, int amount); /* blow_hud's */
long long bt_order_cost(const BtCore *c, int action, int item, int amount) {
    return order_cost(c, action == 0 ? A_ORDER_SEEDS : action == 2 ? A_ORDER_KIT : A_ORDER_CHEM, item, amount);
}

static int count_owned(const BtCore *c, int kind) {
    int n = 0;
    for (int i = 0; i < BT_PROPS; ++i) n += c->props[i].owned && bt_prop_defs[i].kind == kind && bt_prop_defs[i].cost > 0;
    return n;
}

void bt_gangs_nav_next(BtCore *c, int dir);
void bt_gangs_nav_accept(BtCore *c);
int bt_gangs_nav_back(BtCore *c);

void bt_stock_nav_next(BtCore *c, int dir);
void bt_stock_nav_accept(BtCore *c);

void bt_empire_next(BtCore *c, int dir) {
    if (c->emp_prop == -2) return bt_gangs_nav_next(c, dir);
    if (c->emp_prop == -3) return bt_stock_nav_next(c, dir);
    if (c->emp_pick) {
        int ids[128], n = bt_emp_pick_list(c, ids);
        if (n) c->emp_pick_sel = (c->emp_pick_sel + n + dir) % n;
    } else if (c->emp_prop >= 0) {
        int acts[8], n = bt_emp_actions(c, c->emp_prop, acts);
        if (n) c->emp_sel = (c->emp_sel + n + dir) % n;
    } else c->sel = (c->sel + BT_PROPS + 2 + dir) % (BT_PROPS + 2); /* the last entries: territories and gangs, the stock */
}

int bt_empire_back(BtCore *c) {
    if (c->emp_prop == -2) {
        if (bt_gangs_nav_back(c)) return 1;
        c->emp_prop = -1;
        return 1;
    }
    if (c->emp_prop == -3) {
        c->emp_prop = -1;
        return 1;
    }
    if (c->emp_pick) {
        c->emp_pick = PK_NONE;
        return 1;
    }
    if (c->emp_prop >= 0) {
        c->emp_prop = -1;
        return 1;
    }
    return 0;
}

static void open_pick(BtCore *c, int pick) {
    c->emp_pick = pick;
    c->emp_pick_sel = 0;
    int ids[128];
    if (!bt_emp_pick_list(c, ids)) {
        c->emp_pick = PK_NONE;
        const char *why = pick == PK_DEST ? T(c, "Du brauchst erst eine passende Immobilie (Farm, Labor oder Lager).", "You need a fitting property first (farm, lab or warehouse).")
                        : pick == PK_STRAIN_SOW ? T(c, "Keine Samen hier. Bestell welche im Growshop.", "No seeds here. Order some at a grow shop.")
                        : pick == PK_RECIPE ? T(c, "Noch kein Rezept freigeschaltet (Level).", "No recipe unlocked yet (level).")
                                            : T(c, "Nichts da.", "Nothing there.");
        etoast(c, TS_ICON_NONE, TS_SOUND_ERROR, bt_prop_defs[c->emp_prop].name, why);
    }
}

void bt_empire_accept(BtCore *c) {
    if (c->emp_prop == -2) return bt_gangs_nav_accept(c);
    if (c->emp_prop == -3) return bt_stock_nav_accept(c);
    if (c->emp_prop < 0 && c->sel % (BT_PROPS + 2) >= BT_PROPS) {
        c->emp_prop = c->sel % (BT_PROPS + 2) == BT_PROPS ? -2 : -3;
        c->v_view = 0, c->v_sel = 0;
        return;
    }
    if (c->emp_prop < 0) {
        c->emp_prop = c->sel;
        c->emp_sel = 0;
        c->emp_pick = PK_NONE;
        return;
    }
    int prop = c->emp_prop;
    if (c->emp_pick) {
        int ids[128], n = bt_emp_pick_list(c, ids);
        if (!n) return;
        int v = ids[c->emp_pick_sel % n];
        switch (c->emp_pick) {
        case PK_STRAIN_SHOP:
        case PK_KIT:
        case PK_CHEM: c->ctx_item = v; open_pick(c, PK_AMOUNT); break;
        case PK_AMOUNT: c->ctx_amount = v; open_pick(c, PK_DEST); break;
        case PK_DEST:
            if (c->ctx_action == A_MOVE) {
                c->emp_pick = PK_NONE;
                bt_empire_move_to(c, v);
                break;
            }
            if (c->active || c->order.active || c->credit_buy_item >= 0) {
                etoast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Später", "Later"), T(c, "Erst den laufenden Auftrag beenden.", "Finish the running job first."));
                c->emp_pick = PK_NONE;
                return;
            }
            c->order.active = 1;
            c->order.shop = prop, c->order.to = v;
            c->order.cargo = c->ctx_action == A_ORDER_SEEDS ? BT_CARGO_SEEDS : c->ctx_action == A_ORDER_KIT ? BT_CARGO_KIT : BT_CARGO_CHEM;
            c->order.item = c->ctx_item, c->order.amount = c->ctx_amount;
            c->order.cost = order_cost(c, c->ctx_action, c->ctx_item, c->ctx_amount);
            c->emp_pick = PK_NONE;
            bt_buy(c, BT_BUY_ORDER);
            if (c->credit_buy_item != BT_BUY_ORDER) c->order.active = 0;
            else c->phone_open = 0;
            break;
        case PK_STRAIN_SOW: sow(c, prop, v); c->emp_pick = PK_NONE; break;
        case PK_RECIPE: lab_try_start(c, prop, v, 0); c->emp_pick = PK_NONE; break;
        case PK_PRODUCT:
            c->ctx_item = v;
            if (c->ctx_action == A_SELL) {
                c->emp_pick = PK_NONE;
                if (bt_start_sale(c, prop, v)) c->phone_open = 0;
            } else open_pick(c, PK_DEST);
            break;
        }
        return;
    }
    int acts[8], n = bt_emp_actions(c, prop, acts);
    if (!n) return;
    int a = acts[c->emp_sel % n];
    c->ctx_action = a;
    switch (a) {
    case A_BUY: bt_buy(c, BT_BUY_PROP + prop); break;
    case A_ORDER_SEEDS: open_pick(c, PK_STRAIN_SHOP); break;
    case A_ORDER_CHEM: open_pick(c, PK_CHEM); break;
    case A_ORDER_KIT: open_pick(c, PK_KIT); break;
    case A_SOW: open_pick(c, PK_STRAIN_SOW); break;
    case A_LAB: open_pick(c, PK_RECIPE); break;
    case A_SELL:
    case A_MOVE: open_pick(c, PK_PRODUCT); break;
    case A_HIRE: bt_buy(c, BT_BUY_DEALER + prop); break;
    case A_COOK: bt_buy(c, BT_BUY_COOK + prop); break;
    case A_UPGRADE: bt_buy(c, BT_BUY_PROPUP + prop); break;
    case A_FIRE:
        c->props[prop].dealers--;
        etoast(c, TS_ICON_NONE, TS_SOUND_TICK, bt_prop_defs[prop].name, T(c, "Ein Dealer weniger.", "One dealer less."));
        esave(c);
        break;
    }
}

/* a move's last step: the destination picked */
void bt_empire_move_to(BtCore *c, int dest) {
    int prop = c->emp_prop, product = c->ctx_item;
    int amount = c->props[prop].stock[product];
    amount = fit_units(BT_CARGO_PRODUCT, product, amount, bt_capacity(c));
    amount = fit_units(BT_CARGO_PRODUCT, product, amount, bt_prop_free(c, dest));
    if (amount <= 0) {
        etoast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Kein Platz", "No room"), T(c, "Im Auto oder am Ziel ist kein Platz.", "No room in the car or at the destination."));
        return;
    }
    if (bt_start_transfer(c, prop, dest, BT_CARGO_PRODUCT, product, amount)) c->phone_open = 0;
}

int bt_count_owned(const BtCore *c, int kind); /* blow_hud's */
int bt_count_owned(const BtCore *c, int kind) { return count_owned(c, kind); }
