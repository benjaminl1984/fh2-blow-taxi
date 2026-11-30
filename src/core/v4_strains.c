/* Blow Taxi 4.0: hundreds of cannabis strains. The first 20 are the hand-made ones of 3.x; the rest are bred
   here from them once at start (always the same, from a fixed seed): a name, parents, flowering time, indoor or
   outdoor, THC and CBD, the level its seeds come at. Plus the icons for every good, strain and intermediate. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "blow_internal.h"

BtStrainX bt_strainx[BT_STRAINS];
static char names[BT_STRAINS][40];
static char genes[BT_STRAINS][80];
static char de_txt[BT_STRAINS][300], en_txt[BT_STRAINS][300];

static const char *const pre[] = {"Purple", "Lemon", "Blue", "Golden", "Northern", "Swiss", "Royal", "Cosmic", "Frosty", "Mango", "Cherry", "Black",
                                  "Silver", "Tangie", "Alpine", "Riviera", "Midnight", "Sour", "Sweet", "Wild", "Crystal", "Velvet", "Sunset",
                                  "Lavender", "Provence", "Toscana", "Atomic", "Jungle", "Desert", "Ice", "Strawberry", "Pineapple", "Grape",
                                  "Banana", "Mint", "Ginger", "Fire", "Ghost", "Dragon", "Tiger", "Monaco", "Côte", "Sicilian", "Moroccan", "Thai",
                                  "Kashmir", "Hawaiian", "Colombian", "Afghan", "Nepal", "Durban", "Malawi", "Nordic", "Galactic", "Electric"};
static const char *const core_[] = {"Kush", "Haze", "Dream", "Glue", "Cookies", "Diesel", "Widow", "Skunk", "Cheese", "Gelato", "Cake", "Runtz",
                                    "OG", "Punch", "Zkittlez", "Sherbet", "Express", "Lights", "Thunder", "Queen", "Mist", "Bliss", "Fuel", "Breath",
                                    "Kief", "Berry", "Truffle", "Mints", "Pie", "Wreck", "Jack", "Crack", "Bomb", "Magic", "Sorbet", "Funk", "Candy"};
static const char *const suf[] = {"", "", "", "", " Auto", " #1", " #4", " XXL", " F1", " Reserve", " Kush", " Haze", " x Skunk", " BX2", " S1"};
static const char *const aroma_de[] = {"Zitrone", "Diesel", "Beeren", "Erde und Pinie", "Trauben", "Mango", "Käse", "Vanille", "Minze", "Lavendel",
                                       "Kiefernharz", "Tropenfrüchte", "Kaffee", "Gewürze", "Kirsche", "Grapefruit", "Honig", "Leder"};
static const char *const aroma_en[] = {"lemon", "diesel", "berries", "earth and pine", "grapes", "mango", "cheese", "vanilla", "mint", "lavender",
                                       "pine resin", "tropical fruit", "coffee", "spice", "cherry", "grapefruit", "honey", "leather"};
#define N(a) ((int)(sizeof(a) / sizeof(a[0])))

static uint32_t seed = 0xB10E7A11u;
static uint32_t rnd(void) {
    seed ^= seed << 13, seed ^= seed >> 17, seed ^= seed << 5;
    return seed;
}
static int below(int n) { return (int)(rnd() % (uint32_t)n); }

static int name_used(int upto, const char *s) {
    for (int i = 0; i < upto; ++i)
        if (!strcmp(bt_strains[i].name, s)) return 1;
    return 0;
}

void bt_strains_setup(void) {
    static int done;
    if (done) return;
    done = 1;
    /* the hand-made ones: their facts */
    for (int s = 0; s < BT_STRAINS_V3; ++s) {
        BtStrainX *x = &bt_strainx[s];
        int ty = bt_strains[s].type;
        x->sativa = ty == BT_TYPE_SATIVA ? 75 : ty == BT_TYPE_INDICA ? 25 : 50;
        x->flower_days = 50 + bt_strains[s].grow_s / 30;
        x->env = ty == BT_TYPE_SATIVA ? 1 : ty == BT_TYPE_INDICA ? 0 : 2;
        x->thc = 14.0f + 0.6f * (float)bt_strains[s].level;
        x->cbd = s % 5 == 0 ? 1.0f : 0.2f;
    }
    for (int s = BT_STRAINS_V3; s < BT_STRAINS; ++s) {
        BtStrain *st = &bt_strains[s];
        BtStrainX *x = &bt_strainx[s];
        /* a unique name */
        for (int tries = 0; tries < 50; ++tries) {
            snprintf(names[s], sizeof(names[s]), "%s %s%s", pre[below(N(pre))], core_[below(N(core_))], suf[below(N(suf))]);
            if (!name_used(s, names[s])) break;
        }
        st->name = names[s];
        int pa = below(s), pb = below(s);
        if (pb == pa) pb = (pa + 1) % s;
        snprintf(genes[s], sizeof(genes[s]), "%.36s × %.36s", bt_strains[pa].name, bt_strains[pb].name);
        bt_strain_genes[s] = genes[s];
        x->autoflower = strstr(names[s], " Auto") != NULL;
        x->sativa = (bt_strainx[pa].sativa + bt_strainx[pb].sativa) / 2 + below(41) - 20;
        if (x->sativa < 5) x->sativa = 5;
        if (x->sativa > 95) x->sativa = 95;
        st->type = x->sativa >= 65 ? BT_TYPE_SATIVA : x->sativa <= 35 ? BT_TYPE_INDICA : BT_TYPE_HYBRID;
        x->flower_days = x->autoflower ? 0 : 45 + x->sativa / 2 + below(15);
        x->env = below(10) < 3 ? 0 : below(10) < 5 ? 1 : 2;
        int cbd_strain = below(12) == 0;
        x->thc = cbd_strain ? 4.0f + (float)below(60) / 10.0f : 15.0f + (float)below(130) / 10.0f;
        x->cbd = cbd_strain ? 8.0f + (float)below(100) / 10.0f : (float)below(15) / 10.0f;
        /* the level: spread out to level 800, a few at a time */
        int k = s - BT_STRAINS_V3;
        st->level = 23 + (int)(777.0 * pow((double)k / (BT_STRAINS - BT_STRAINS_V3 - 1), 1.4));
        float q = (float)st->level;
        st->seed_cost = (int)(800.0f + 18.0f * q) / 50 * 50;
        int days = x->autoflower ? 70 : x->flower_days + 30;
        st->grow_s = 240 + days * 4;
        st->yield = 35 + below(35) + (x->env == 1 ? 15 : 0);
        st->value = (int)(28.0f + 0.10f * q + (x->thc - 15.0f) * 1.2f + (cbd_strain ? 8.0f : 0.0f));
        if (st->value < 20) st->value = 20;
        int ar = below(N(aroma_de)), ar2 = below(N(aroma_de));
        static const char *const env_de[3] = {"nur indoor", "outdoor", "indoor und outdoor"}, *const env_en[3] = {"indoor only", "outdoor", "indoor and outdoor"};
        char fl_de[48], fl_en[48];
        if (x->autoflower) snprintf(fl_de, sizeof(fl_de), "Autoflower, rund 10 Wochen von Samen bis Ernte"), snprintf(fl_en, sizeof(fl_en), "autoflower, about 10 weeks seed to harvest");
        else snprintf(fl_de, sizeof(fl_de), "Blütezeit %d Tage", x->flower_days), snprintf(fl_en, sizeof(fl_en), "flowering %d days", x->flower_days);
        snprintf(de_txt[s], sizeof(de_txt[s]), "%d %% Sativa, %d %% Indica. %s, %s. THC %.1f %%, CBD %.1f %%. Aroma: %s, %s.%s Gezüchtet in deinem Spiel aus %s.",
                 x->sativa, 100 - x->sativa, fl_de, env_de[x->env], (double)x->thc, (double)x->cbd, aroma_de[ar], aroma_de[ar2],
                 cbd_strain ? " Eine CBD-Sorte: wenig Rausch, viel Ruhe." : "", genes[s]);
        snprintf(en_txt[s], sizeof(en_txt[s]), "%d %% sativa, %d %% indica. %s, %s. THC %.1f %%, CBD %.1f %%. Aroma: %s, %s.%s Bred in your game from %s.",
                 x->sativa, 100 - x->sativa, fl_en, env_en[x->env], (double)x->thc, (double)x->cbd, aroma_en[ar], aroma_en[ar2],
                 cbd_strain ? " A CBD strain: little high, lots of calm." : "", genes[s]);
        bt_strain_de[s] = de_txt[s];
        bt_strain_en[s] = en_txt[s];
    }
}

/* the farms' environment: by name (3.x's places) */
int bt_farm_env(int prop) {
    if (prop < 0 || prop >= BT_PROPS || bt_prop_defs[prop].kind != BT_PROP_FARM) return 2;
    const char *n = bt_prop_defs[prop].name;
    if (strstr(n, "Gewächshaus") || strstr(n, "Fattoria")) return 2;
    if (strstr(n, "Waldlichtung") || strstr(n, "Feld") || strstr(n, "Terrass") || strstr(n, "Lichtung")) return 1;
    return 0;
}
float bt_strain_time_mult(int strain, int prop) {
    if (strain < 0 || strain >= BT_STRAINS) return 1.0f;
    int f = bt_farm_env(prop), e = bt_strainx[strain].env;
    if (bt_strainx[strain].autoflower) return 0.85f;
    if (e == 2 || f == 2) return 1.0f;
    return e == f ? 0.9f : 1.3f;
}
float bt_strain_yield_mult(int strain, int prop) {
    if (strain < 0 || strain >= BT_STRAINS) return 1.0f;
    int f = bt_farm_env(prop), e = bt_strainx[strain].env;
    float m = bt_strainx[strain].autoflower ? 0.8f : 1.0f;
    if (e == 2 || f == 2) return m;
    return m * (e == f ? 1.15f : 0.75f);
}

/* ------------------------------------------------------------------ icons: (shape << 24) | colour */

#define IC(shape, rgb) (((uint32_t)(shape) << 24) | (uint32_t)(rgb))
static uint32_t hue(int i, float s, float v) { /* a colour from a number */
    float h = fmodf((float)i * 0.61803f, 1.0f) * 6.0f;
    int k = (int)h;
    float f = h - (float)k, p = v * (1 - s), q = v * (1 - s * f), t = v * (1 - s * (1 - f)), r, g, b;
    switch (k % 6) {
    case 0: r = v, g = t, b = p; break;
    case 1: r = q, g = v, b = p; break;
    case 2: r = p, g = v, b = t; break;
    case 3: r = p, g = q, b = v; break;
    case 4: r = t, g = p, b = v; break;
    default: r = v, g = p, b = q; break;
    }
    return ((uint32_t)(r * 255) << 16) | ((uint32_t)(g * 255) << 8) | (uint32_t)(b * 255);
}

uint32_t bt_product_icon(int p) {
    if (p >= BT_DRUGS && p < BT_PRODUCTS) { /* a strain: a leaf in its own green, purple ones purple */
        int s = p - BT_DRUGS;
        const char *n = bt_strains[s].name;
        uint32_t col = strstr(n, "Purple") || strstr(n, "Grape") || strstr(n, "Lavender") ? 0x9B59D6
                       : strstr(n, "Blue") || strstr(n, "Ice") ? 0x3FA9E0
                       : strstr(n, "Lemon") || strstr(n, "Golden") || strstr(n, "Banana") ? 0xD8C33A
                       : strstr(n, "Cherry") || strstr(n, "Fire") || strstr(n, "Strawberry") ? 0xE0523F
                       : bt_strains[s].type == BT_TYPE_SATIVA ? 0x7CCB3C : bt_strains[s].type == BT_TYPE_INDICA ? 0x3E9A4E : 0x58B848;
        return IC(TS_ICO_LEAF, col);
    }
    if (p < 0 || p >= BT_DRUGS) return 0;
    switch (p) {
    case BT_SATIVA: return IC(TS_ICO_LEAF, 0x7CCB3C);
    case BT_INDICA: return IC(TS_ICO_LEAF, 0x3E9A4E);
    case BT_HYBRID: return IC(TS_ICO_LEAF, 0x58B848);
    case BT_HASCH: return IC(TS_ICO_BRICK, 0x8A5A2B);
    case BT_WAX: case BT_ROSIN: return IC(TS_ICO_DROP, 0xE8B43A);
    case BT_KIEF: return IC(TS_ICO_POWDER, 0xB9C46A);
    case BT_EDIBLES: return IC(TS_ICO_GUMMY, 0xE84D8A);
    case BT_KOKAIN: return IC(TS_ICO_POWDER, 0xF4F6FA);
    case BT_KOKAPASTE: return IC(TS_ICO_BRICK, 0xD9CBA0);
    case BT_KOKABLATT: return IC(TS_ICO_COCA, 0x4FA34A);
    case BT_CRACK: return IC(TS_ICO_ROCK, 0xEDE3C8);
    case BT_METH: return IC(TS_ICO_CRYSTAL, 0x9FE3F5);
    case BT_AMPHETAMIN: return IC(TS_ICO_POWDER, 0xF2E3B3);
    case BT_HEROIN: return IC(TS_ICO_POWDER, 0xB08A5E);
    case BT_OPIUM: case BT_ROHOPIUM: return IC(TS_ICO_BRICK, 0x5A3A22);
    case BT_MOHNSTROH: return IC(TS_ICO_POPPY, 0xD9A441);
    case BT_MDMA: case BT_MDA: case BT_METHYLON: return IC(TS_ICO_TABLET, p == BT_MDMA ? 0xF06BB5 : 0x78C8F0);
    case BT_LSD: case BT_1PLSD: case BT_1CPLSD: case BT_25I: return IC(TS_ICO_BLOTTER, hue(p, 0.6f, 0.95f));
    case BT_KETAMIN: case BT_2FDCK: case BT_DCK: case BT_3MEOPCP: case BT_PCP: return IC(TS_ICO_CRYSTAL, p == BT_KETAMIN ? 0xE6E9EE : hue(p, 0.35f, 0.95f));
    case BT_LACHGAS: return IC(TS_ICO_GAS, 0xC0C6CF);
    case BT_POPPERS: case BT_GHB: case BT_GBL: case BT_ETHYLPHEN: return IC(TS_ICO_VIAL, hue(p, 0.5f, 0.9f));
    case BT_ETHANOL: case BT_ABSINTH: case BT_KAVA: case BT_AYAHUASCA: return IC(TS_ICO_CUP, p == BT_ABSINTH ? 0x8BD14A : 0xC48A3A);
    case BT_TABAK: return IC(TS_ICO_LEAF, 0xA67C43);
    case BT_KOFFEIN: return IC(TS_ICO_CUP, 0x6F4A2E);
    case BT_FENTANYL: return IC(TS_ICO_PATCH, 0xF0D7C0);
    case BT_HHC: case BT_THCVAPE: case BT_DMTVAPE: case BT_NIKOTINVAPE: return IC(TS_ICO_VAPE, hue(p, 0.7f, 0.95f));
    case BT_MESKALIN: return IC(TS_ICO_CACTUS, 0x5FAE5A);
    case BT_IBOGAIN: case BT_KRATOM: case BT_KHAT: case BT_SALVIA: return IC(p == BT_IBOGAIN ? TS_ICO_ROOT : TS_ICO_LEAF, p == BT_SALVIA ? 0x6AA88A : 0x7A9B3C);
    case BT_SPICE: return IC(TS_ICO_LEAF, 0xD46A2A);
    default: break;
    }
    if (p == BT_PILZE || (p >= BT_P_CUBENSIS && p <= BT_P_CINCTULUS)) return IC(TS_ICO_MUSHROOM, p == BT_P_ALBINO ? 0xF2EEE6 : p == BT_P_TAMPANENSIS || p == BT_P_MEXICANA ? 0xA88A5C : hue(p, 0.45f, 0.8f));
    if (p >= BT_OXYCODON && p <= BT_PROMETHAZIN) {
        if (p == BT_PROMETHAZIN || p == BT_METHADON) return IC(TS_ICO_VIAL, p == BT_PROMETHAZIN ? 0x8E44AD : 0xE9C46A);
        return IC(TS_ICO_BLISTER, hue(p, 0.55f, 0.95f));
    }
    int cls = bt_drugs[p].cls;
    if (cls == BT_CL_DEPR || cls == BT_CL_OPIOID) return IC(TS_ICO_PILL, hue(p, 0.5f, 0.95f));
    if (cls == BT_CL_STIM || cls == BT_CL_EMPATH) return IC(TS_ICO_CRYSTAL, hue(p, 0.4f, 0.98f));
    if (cls == BT_CL_PSY) return IC(TS_ICO_TABLET, hue(p, 0.6f, 0.95f));
    return IC(TS_ICO_FLASK, hue(p, 0.5f, 0.9f));
}

uint32_t bt_biz_icon(int type) {
    switch (type) {
    case BT_BZ_KIOSK: return IC(TS_ICO_NEWS, 0xE8E2D0);
    case BT_BZ_PIZZA: case BT_BZ_RESTAURANT: case BT_BZ_IMBISS: case BT_BZ_SUSHI: case BT_BZ_BAKERY: return IC(TS_ICO_FORK, 0xF2A33A);
    case BT_BZ_PARCEL: return IC(TS_ICO_BOX, 0xC9935A);
    case BT_BZ_TAXI: return IC(TS_ICO_TAXI, 0xF5C518);
    case BT_BZ_LIMO: return IC(TS_ICO_CAR, 0x202630);
    case BT_BZ_GYM: case BT_BZ_BOXING: case BT_BZ_DOJO: return IC(TS_ICO_DUMBBELL, 0xE05050);
    case BT_BZ_DRIVING: return IC(TS_ICO_CAR, 0x3FA9E0);
    case BT_BZ_LIBRARY: return IC(TS_ICO_BOOK, 0x5C7CFA);
    case BT_BZ_GARDEN: return IC(TS_ICO_POT, 0x58B848);
    case BT_BZ_PHARMACY: return IC(TS_ICO_BLISTER, 0x2FD27A);
    case BT_BZ_WORKSHOP: case BT_BZ_JDM: return IC(TS_ICO_WRENCH, type == BT_BZ_JDM ? 0xE0523F : 0xA0A8B4);
    case BT_BZ_CARWASH: return IC(TS_ICO_DROP, 0x3FA9E0);
    case BT_BZ_BAR: case BT_BZ_CLUB: return IC(TS_ICO_COCKTAIL, type == BT_BZ_CLUB ? 0xD45AE0 : 0xF2A33A);
    case BT_BZ_FLOWERS: return IC(TS_ICO_FLOWER, 0xF06BB5);
    case BT_BZ_CASINO: return IC(TS_ICO_CHIP, 0xE0523F);
    case BT_BZ_SALON: return IC(TS_ICO_SCISSORS, 0xC0C6CF);
    default: return IC(TS_ICO_SHOP, 0xA0A8B4);
    }
}
