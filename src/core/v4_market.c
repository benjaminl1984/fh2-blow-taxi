/* Blow Taxi 4.0: the market, as in the old drug dealer games. Every area (the 9 territories: Nice, Sisteron,
   Castelletto ...) wants every drug differently and the demand drifts; events push it up or down. Wholesalers
   in each area sell cheap (more so when they have a lot), you sell dearer: through contracts, your own sales or
   your street dealers, whose price you set per place and drug. Too dear and nobody buys. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "blow_internal.h"

_Static_assert(BT_DRUGS <= 128, "demand arrays");
_Static_assert(BT_PRODUCTS <= 408 && BT_PROPS <= 24, "dealer price arrays");
_Static_assert(BT_TERRS == 9, "areas");

/* which drug a product sells as (a strain sells as its cannabis kind) */
static int as_drug(int product) {
    if (product < BT_DRUGS) return product;
    int s = product - BT_DRUGS;
    return s >= 0 && s < BT_STRAINS ? bt_strains[s].type : BT_HYBRID;
}

/* each area's taste: a town wants party drugs, the mountains want weed ... (fixed, then it drifts) */
static float taste(int terr, int d) {
    int cls = bt_drugs[d].cls;
    static const float by_cls[9][BT_CLASSES] = {
        /* canna stim  empath psy  disso opioid depr  mild  other */
        {1.0f, 1.4f, 1.3f, 0.9f, 1.2f, 1.1f, 1.1f, 1.0f, 0.8f},  /* Nizza: the city, money, clubs */
        {1.1f, 1.0f, 0.9f, 0.8f, 0.9f, 1.3f, 1.2f, 1.1f, 0.8f},  /* Nice outskirts */
        {1.3f, 0.7f, 0.7f, 1.1f, 0.6f, 0.8f, 0.9f, 1.2f, 1.1f},  /* Saint Martin: village, hippies */
        {1.1f, 1.1f, 0.8f, 0.8f, 0.8f, 1.2f, 1.3f, 1.0f, 0.8f},  /* Sisteron */
        {1.4f, 0.6f, 0.6f, 1.4f, 0.6f, 0.7f, 0.7f, 1.1f, 1.4f},  /* Alpes: mushrooms, nature */
        {1.0f, 1.3f, 1.4f, 1.0f, 1.0f, 0.8f, 0.9f, 1.1f, 0.9f},  /* Castelletto: beach, tourists */
        {1.1f, 0.9f, 0.8f, 0.9f, 0.8f, 1.1f, 1.2f, 1.3f, 0.9f},  /* Montellino */
        {0.9f, 1.2f, 1.0f, 1.2f, 1.1f, 0.9f, 1.0f, 1.0f, 1.2f},  /* San Giovanni: students, the museum crowd */
        {1.2f, 1.3f, 1.7f, 1.5f, 1.4f, 0.6f, 0.8f, 1.2f, 1.1f},  /* the festival: everything for the party */
    };
    float v = cls >= 0 && cls < BT_CLASSES ? by_cls[terr][cls] : 1.0f;
    /* a little noise per area and drug that stays */
    unsigned h = (unsigned)(terr * 131 + d * 7919) * 2654435761u;
    return v * (0.85f + 0.3f * (float)(h >> 24) / 255.0f);
}

void bt_market_init(BtCore *c) {
    for (int t = 0; t < BT_TERRS; ++t)
        for (int d = 0; d < BT_DRUGS; ++d) c->v4.demand[t][d] = taste(t, d), c->v4.supply[t][d] = 1.0f;
    c->v4.mk_ev_terr = -1;
}

float bt_market_demand(const BtCore *c, int terr, int product) {
    if (terr < 0 || terr >= BT_TERRS) return 1.0f;
    float v = c->v4.demand[terr][as_drug(product)];
    if (c->v4.mk_ev_terr == terr && c->v4.mk_ev_drug == as_drug(product) && c->t < c->v4.mk_ev_until) v *= c->v4.mk_ev_up ? 2.2f : 0.35f;
    return v < 0.1f ? 0.1f : v;
}

/* the street price per unit in an area */
long long bt_market_street(const BtCore *c, int terr, int product) {
    double v = bt_product_value(product) * (0.55 + 0.45 * bt_market_demand(c, terr, product));
    return (long long)(v + 0.5) < 1 ? 1 : (long long)(v + 0.5);
}
/* the wholesaler's price: much cheaper, cheaper still when he has plenty; Trade helps */
long long bt_market_wholesale(const BtCore *c, int terr, int product) {
    int d = as_drug(product);
    float sup = terr >= 0 && terr < BT_TERRS ? c->v4.supply[terr][d] : 1.0f;
    double v = bt_product_value(product) * (0.62 - 0.14 * (sup - 1.0f)) * bt_sf(c, BT_S_TRADE, -0.01f);
    if (bt_has_conn(c, BT_C_HARBOUR)) v *= 0.9;
    return (long long)(v + 0.5) < 1 ? 1 : (long long)(v + 0.5);
}
int bt_market_has(const BtCore *c, int terr, int drug) {
    if (drug < 0 || drug >= BT_DRUGS || !bt_drug_unlocked(c, drug) || drug <= BT_HYBRID) return 0; /* weed comes from the farms */
    /* not every wholesaler has everything: about two thirds per area */
    unsigned h = (unsigned)(terr * 977 + drug * 31) * 2654435761u;
    return (h >> 28) < 11u || drug == BT_KOKAIN || drug == BT_AMPHETAMIN;
}

int bt_dealer_price(const BtCore *c, int prop, int product) {
    int v = prop >= 0 && prop < BT_PROPS && product >= 0 && product < BT_PRODUCTS ? c->v4.dprice[prop][product] : 0;
    return v ? v : 100;
}
static const int presets[8] = {60, 80, 100, 120, 140, 170, 200, 250};
void bt_dealer_price_next(BtCore *c, int prop, int product) {
    int cur = bt_dealer_price(c, prop, product), i = 0;
    while (i < 8 && presets[i] <= cur) ++i;
    c->v4.dprice[prop][product] = (unsigned char)presets[i % 8];
}

/* a street dealer's round with one product: how much of the usual amount sells (0..2.5) and the price factor */
float bt_market_dealer(BtCore *c, int prop, int product, float *price_f) {
    int terr = bt_place_terr(bt_prop_place(prop));
    float dem = bt_market_demand(c, terr, product);
    float pf = (float)bt_dealer_price(c, prop, product) / 100.0f;
    *price_f = pf * (0.55f + 0.45f * dem);
    /* the higher your price over the street price, the fewer buyers; under it, more */
    float vol = dem * powf(pf, -2.2f) * bt_sf(c, BT_S_CHARISMA, 0.015f);
    if (pf >= 1.6f && bt_rnd_unit(c) < (pf - 1.4f)) vol = 0.0f; /* nobody pays that */
    return vol > 2.5f ? 2.5f : vol;
}
/* selling there lowers the demand a little (the market fills up) */
void bt_market_sold(BtCore *c, int terr, int product, int units) {
    if (terr < 0 || terr >= BT_TERRS) return;
    int d = as_drug(product);
    float v = (float)units / (bt_product_trips(product) ? 2500.0f : 400.0f);
    c->v4.demand[terr][d] -= 0.04f * (v > 1.0f ? 1.0f : v);
    if (c->v4.demand[terr][d] < 0.2f) c->v4.demand[terr][d] = 0.2f;
    c->v4.mk_sold += units;
}

static const char *tname(const BtCore *c, int t) { return t >= 0 && t < BT_TERRS ? (c->german ? bt_terrs[t].de : bt_terrs[t].en) : "?"; }

void bt_market_step(BtCore *c) {
    BtV4 *v = &c->v4;
    if (c->t < v->mk_t) return;
    v->mk_t = c->t + 30.0;
    /* drift back to the area's taste, with noise */
    for (int t = 0; t < BT_TERRS; ++t)
        for (int d = 0; d < BT_DRUGS; ++d) {
            float base = taste(t, d);
            v->demand[t][d] += (base - v->demand[t][d]) * 0.02f + (bt_rnd_unit(c) - 0.5f) * 0.05f;
            if (v->demand[t][d] < 0.2f) v->demand[t][d] = 0.2f;
            if (v->demand[t][d] > 2.5f) v->demand[t][d] = 2.5f;
            v->supply[t][d] += (1.0f - v->supply[t][d]) * 0.03f + (bt_rnd_unit(c) - 0.5f) * 0.08f;
            if (v->supply[t][d] < 0.3f) v->supply[t][d] = 0.3f;
            if (v->supply[t][d] > 2.0f) v->supply[t][d] = 2.0f;
        }
    /* now and then something happens: a festival, a police raid on the scene, a dry spell */
    if ((v->mk_ev_terr < 0 || c->t >= v->mk_ev_until) && bt_rnd_below(c, 12) == 0) {
        int t = bt_rnd_below(c, BT_TERRS), d;
        int tries = 20;
        do d = bt_rnd_below(c, BT_DRUGS);
        while (tries-- && !bt_drug_unlocked(c, d));
        if (!bt_drug_unlocked(c, d)) return;
        v->mk_ev_terr = t, v->mk_ev_drug = d, v->mk_ev_up = bt_rnd_below(c, 3) != 0;
        v->mk_ev_until = c->t + 300.0 + bt_rnd_below(c, 600);
        char text[TS_TEXT];
        static const char *const up_de[4] = {"Großes Fest in %s: alle wollen %s!", "In %s ist %s gerade knapp. Die Preise ziehen an!",
                                             "Studentenparty in %s: %s ist heiß begehrt.", "Ein Rapper hat in %s %s erwähnt. Alle wollen es."};
        static const char *const up_en[4] = {"Big party in %s: everyone wants %s!", "%s has run dry of %s. Prices are climbing!",
                                             "Student party in %s: %s is in hot demand.", "A rapper name-dropped %s in %s. Everyone wants it."};
        static const char *const dn_de[2] = {"Razzia in %s: niemand traut sich, %s zu kaufen.", "%s ist mit %s überschwemmt. Die Preise fallen."};
        static const char *const dn_en[2] = {"Raid in %s: nobody dares buy %s.", "%s is flooded with %s. Prices are falling."};
        int k = bt_rnd_below(c, v->mk_ev_up ? 4 : 2);
        if (v->mk_ev_up && k == 3 && !c->german) snprintf(text, sizeof(text), up_en[3], bt_drug_name(c, d), tname(c, t));
        else snprintf(text, sizeof(text), v->mk_ev_up ? (c->german ? up_de[k] : up_en[k]) : (c->german ? dn_de[k] : dn_en[k]), tname(c, t), bt_drug_name(c, d));
        bt_toast(c, TS_ICON_NONE, TS_SOUND_NOTIFY, T(c, "Marktlage", "Market news"), text);
    }
}

/* the best area to sell a product in now (for the phone) */
int bt_market_best_terr(const BtCore *c, int product) {
    int best = 0;
    for (int t = 1; t < BT_TERRS; ++t)
        if (bt_market_demand(c, t, product) > bt_market_demand(c, best, product)) best = t;
    return best;
}

/* a wholesale purchase: into one of your places with room (the nearest), paid with credits */
int bt_market_buy(BtCore *c, int terr, int drug, int amount) {
    int best = -1;
    float bd = 1e30f;
    int g = bt_weight(BT_CARGO_PRODUCT, drug, amount);
    for (int p = 0; p < BT_PROPS; ++p) {
        if (!c->props[p].owned || bt_prop_defs[p].cost == 0 || bt_prop_free(c, p) < g) continue;
        float d = c->car_ok ? bt_dist(c->car.pos, ts_places[bt_prop_place(p)].pos) : 0.0f;
        if (bt_place_terr(bt_prop_place(p)) == terr) d *= 0.3f; /* in the same area: preferred */
        if (d < bd) bd = d, best = p;
    }
    if (best < 0) {
        bt_toast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Kein Platz", "No room"),
                 T(c, "Du brauchst eine eigene Immobilie mit freiem Platz (Lager, Farm, Labor).", "You need a place of your own with room (warehouse, farm, lab)."));
        return 0;
    }
    c->v4.ws_terr = terr, c->v4.ws_drug = drug, c->v4.ws_amount = amount, c->v4.ws_prop = best;
    c->v4.ws_cost = bt_market_wholesale(c, terr, drug) * amount;
    bt_buy(c, BT_BUY_V4 + 450);
    return 1;
}

void bt_market_bought(BtCore *c, int ok) {
    BtV4 *v = &c->v4;
    if (!ok || v->ws_prop < 0) return;
    c->props[v->ws_prop].stock[v->ws_drug] += v->ws_amount;
    v->supply[v->ws_terr][v->ws_drug] -= 0.1f;
    if (v->supply[v->ws_terr][v->ws_drug] < 0.3f) v->supply[v->ws_terr][v->ws_drug] = 0.3f;
    v->mk_bought += v->ws_amount;
    c->empire_dirty = 1;
    char a[32], text[TS_TEXT];
    bt_amount_text(v->ws_drug, v->ws_amount, c->german, a, sizeof(a));
    snprintf(text, sizeof(text), "%s %s → %s", a, bt_drug_name(c, v->ws_drug), bt_prop_defs[v->ws_prop].name);
    bt_toast(c, TS_ICON_PAYOUT, TS_SOUND_PAYOUT, T(c, "Großhandel: geliefert", "Wholesale: delivered"), text);
    v->ws_prop = -1;
}
