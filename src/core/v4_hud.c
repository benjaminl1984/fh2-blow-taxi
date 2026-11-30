/* Blow Taxi 4.0: the phone's new pages. The CITY tab (businesses, plantations and kitchens, the market and the
   wholesalers, your dealers' prices, the wanted level and safe houses, what the next levels bring, the pharmacy),
   the GARAGE with every car's level, skills, talent tree, driving talents, records and what it drove for, and the
   CASINO tab (v4_casino.c). */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "blow_internal.h"

#define MORE "\xE2\x80\xBA" /* a row that opens a page: shown as a list entry with its icon */

static const char *tname(const BtCore *c, int t) { return t >= 0 && t < BT_TERRS ? (c->german ? bt_terrs[t].de : bt_terrs[t].en) : "?"; }
static void icon_last(TsHud *h, uint32_t ic) {
    if (h->row_count > 0 && h->row_count <= 9) h->row_icon[h->row_count - 1] = ic;
}
static int wrap(int sel, int n) { return n > 0 ? (sel % n + n) % n : 0; }

/* ------------------------------------------------------------------ the city */

enum { CV_MENU = 0, CV_BIZ, CV_SITES, CV_MARKET, CV_DEALERS, CV_WANTED, CV_PLAN, CV_BIZ1 = 11, CV_SITE1, CV_AREA, CV_DEALER1, CV_AREABUY = 23 };
enum { M_BIZ = 0, M_SITES, M_MARKET, M_DEALERS, M_WANTED, M_PLAN, M_PHARMA, M_FOOT, M_ITEMS };

static int dealer_props(const BtCore *c, int *ids) {
    int n = 0;
    for (int p = 0; p < BT_PROPS; ++p)
        if (c->props[p].owned && bt_prop_defs[p].cost > 0) ids[n++] = p;
    return n;
}
static int stock_list(const BtCore *c, int prop, int *ids) {
    int n = 0;
    for (int k = 0; k < BT_PRODUCTS && n < 420; ++k)
        if (c->props[prop].stock[k] > 0) ids[n++] = k;
    return n;
}
static int area_drugs(const BtCore *c, int terr, int *ids) {
    int n = 0;
    for (int d = 0; d < BT_DRUGS; ++d)
        if (bt_drug_unlocked(c, d) && d > BT_HYBRID) ids[n++] = d;
    (void)terr;
    return n;
}
static const int buy_amounts_g[4] = {50, 250, 1000, 5000}, buy_amounts_u[4] = {100, 500, 2000, 10000};
static int buy_amount(int drug, int i) { return bt_product_unit(drug) == BT_U_G ? buy_amounts_g[i] : buy_amounts_u[i]; }

static int city_count(const BtCore *c) {
    const BtV4 *v = &c->v4;
    int ids[420];
    switch (v->city_view) {
    case CV_MENU: return M_ITEMS;
    case CV_BIZ: return BT_BIZ;
    case CV_SITES: return BT_SITES;
    case CV_MARKET: return BT_TERRS;
    case CV_DEALERS: return dealer_props(c, ids);
    case CV_WANTED: return 1;
    case CV_PLAN: return 1;
    case CV_BIZ1: return 2;
    case CV_SITE1: return bt_sites[v->city_item].raw < 0 && v->site[v->city_item] ? 2 : 1;
    case CV_AREA: return area_drugs(c, v->city_item, ids);
    case CV_DEALER1: return stock_list(c, v->city_item, ids);
    case CV_AREABUY: return 4;
    default: return 1;
    }
}

static void city_hud(const BtCore *c, TsHud *h) {
    const BtV4 *v = &c->v4;
    char a[96], b[64], txt[720];
    int n = city_count(c), sel = wrap(v->city_sel, n);
    h->page = TS_PAGE_SETTINGS;
    switch (v->city_view) {
    case CV_MENU: {
        int owned = 0, sites = 0;
        for (int i = 0; i < BT_BIZ; ++i) owned += v->biz[i] > 0;
        for (int i = 0; i < BT_SITES; ++i) sites += v->site[i] > 0;
        row(h, "", T(c, "Stadt & Gewerbe", "City & business"), 2);
        snprintf(b, sizeof(b), "%d/%d", owned, BT_BIZ);
        row(h, T(c, "Läden, Restaurants, Studios", "Shops, restaurants, gyms"), b, 0), icon_last(h, ((uint32_t)TS_ICO_SHOP << 24) | 0xF2A33A);
        snprintf(b, sizeof(b), "%d/%d", sites, BT_SITES);
        row(h, T(c, "Plantagen & Küchen", "Plantations & kitchens"), b, 0), icon_last(h, ((uint32_t)TS_ICO_FIELD << 24) | 0x58B848);
        row(h, T(c, "Markt & Großhandel", "Market & wholesale"), MORE, 0), icon_last(h, ((uint32_t)TS_ICO_BOX << 24) | 0xE8B43A);
        row(h, T(c, "Preise deiner Dealer", "Your dealers' prices"), MORE, 0), icon_last(h, ((uint32_t)TS_ICO_CHIP << 24) | 0x2FD27A);
        bt_stars(c->wanted, b, sizeof(b));
        row(h, T(c, "Fahndung & Unterschlupf", "Wanted & safe houses"), c->wanted >= 0.5f ? b : "-", 0), icon_last(h, ((uint32_t)TS_ICO_SHIELD << 24) | 0x3FA9E0);
        row(h, T(c, "Was die nächsten Level bringen", "What the next levels bring"), MORE, 0), icon_last(h, ((uint32_t)TS_ICO_STAR << 24) | 0xF5C518);
        row(h, T(c, "Apotheke: Medikamente kaufen", "Pharmacy: buy medicines"), MORE, 0), icon_last(h, ((uint32_t)TS_ICO_BLISTER << 24) | 0x2FD27A);
        row(h, v->on_foot ? T(c, "Wieder einsteigen", "Get back in") : T(c, "Aussteigen (zu Fuß)", "Get out (on foot)"), v->gripline ? "Gripline" : MORE, 0);
        icon_last(h, ((uint32_t)TS_ICO_CAR << 24) | 0xA0A8B4);
        h->row_selected = 1 + sel;
        static const char *const de[M_ITEMS] = {"Kaufe Kioske, Pizzerien, Restaurants, Fitnessstudios, eine Spielbank ... Sie zahlen sauberes Geld, geben legale Aufträge und du trainierst dort (hinfahren, anhalten).",
                                                "Mohnfelder, Kokaplantagen, Pilzzuchten liefern Rohstoffe; Küchen und Labore machen daraus Ware für deine Lager.",
                                                "Nachfrage und Preise in jedem Gebiet. Billig beim Großhändler kaufen, teuer verkaufen.",
                                                "Leg für jede Droge an jedem Ort den Preis deiner Straßendealer fest. Zu teuer: niemand kauft.",
                                                "Bis 6 Sterne: Nagelbänder, Straßensperren, Hubschrauber, schnellere Polizei. Deine Orte sind Unterschlüpfe.",
                                                "Jedes Level bringt etwas: Waren, Sorten, Geschäfte, Plantagen, Herausforderungen, längere Fahrten.",
                                                "Mit eigener Apotheke, vor einer Apotheke oder mit dem Pharmavertreter: Blisterpackungen fürs Lager.",
                                                "Mit Gripline läufst du wirklich (F / LS+Y). Übergaben zu Fuß: +10 %, toter Briefkasten nur zu Fuß."};
        static const char *const en[M_ITEMS] = {"Buy kiosks, pizzerias, restaurants, gyms, a casino ... They pay clean money, give legal jobs and you train there (drive there, stop).",
                                                "Poppy fields, coca plantations, mushroom farms give raw goods; kitchens and labs turn them into goods for your stores.",
                                                "Demand and prices in every area. Buy cheap from the wholesaler, sell dear.",
                                                "Set your street dealers' price for every drug at every place. Too dear: nobody buys.",
                                                "Up to 6 stars: spike strips, roadblocks, helicopters, faster police. Your places are safe houses.",
                                                "Every level brings something: goods, strains, businesses, plantations, challenges, longer drives.",
                                                "With your own pharmacy, in front of one or with the pharma rep: blister packs for your store.",
                                                "With Gripline you really walk (F / LS+Y). Handoffs on foot: +10 %, dead drops on foot only."};
        snprintf(h->info, sizeof(h->info), "%s", c->german ? de[sel] : en[sel]);
        snprintf(b, sizeof(b), "%s", bt_cr(c, v->biz_earned));
        snprintf(h->footer, sizeof(h->footer), "%s %s · %d %s", T(c, "Gewerbe-Einnahmen bisher:", "Business income so far:"), b, v->legal_done, T(c, "legale Jobs", "legal jobs"));
        return;
    }
    case CV_BIZ: {
        row(h, "", T(c, "Geschäfte", "Businesses"), 2);
        int first = ts_scroll_first(n, sel, 8);
        for (int i = first; i < n && h->row_count < 9; ++i) {
            int l = v->biz[i];
            if (l) snprintf(b, sizeof(b), "%s %d", T(c, "Stufe", "Lv"), l);
            else if (c->level < bt_biz[i].level) snprintf(b, sizeof(b), "Lv %d", bt_biz[i].level);
            else snprintf(b, sizeof(b), "%s", bt_cr(c, bt_biz[i].cost));
            row(h, bt_biz[i].name, b, !l && c->level < bt_biz[i].level ? 2 : 0);
            icon_last(h, bt_biz_icon(bt_biz[i].type));
        }
        h->row_selected = 1 + sel - first;
        const BtBizDef *d = &bt_biz[sel];
        const BtBizType *t = &bt_biz_types[d->type];
        snprintf(h->info, sizeof(h->info), "%s · %s\n%s", c->german ? t->de : t->en, bt_place(c, bt_biz_place(sel)), c->german ? t->what_de : t->what_en);
        snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Enter: Details, kaufen, ausbauen, trainieren", "Enter: details, buy, upgrade, train"));
        return;
    }
    case CV_BIZ1: {
        int i = v->city_item, l = v->biz[i];
        const BtBizDef *d = &bt_biz[i];
        const BtBizType *t = &bt_biz_types[d->type];
        row(h, "", c->german ? t->de : t->en, 2);
        row(h, d->name, "", 2), icon_last(h, bt_biz_icon(d->type));
        if (l >= BT_BIZ_LVL_MAX) row(h, T(c, "Voll ausgebaut", "Fully upgraded"), "10/10", 2);
        else {
            snprintf(a, sizeof(a), "%s", l ? T(c, "Ausbauen", "Upgrade") : T(c, "Kaufen", "Buy"));
            snprintf(b, sizeof(b), "%s", bt_cr(c, bt_biz_cost(c, i)));
            row(h, a, b, 0);
        }
        if (t->train != -1) {
            if (t->train >= 0) snprintf(a, sizeof(a), "%s: %s (+%d/10)", T(c, "Training", "Training"), bt_stat_name(c, t->train), v->train[t->train]);
            else snprintf(a, sizeof(a), "%s", T(c, "Talentpunkt fürs Auto", "Talent point for the car"));
            row(h, a, bt_cr(c, bt_train_cost(c, i)), bt_biz_near(c, i) ? 0 : 2);
        } else row(h, T(c, "Kein Training hier", "No training here"), "", 2);
        h->row_selected = 3 + sel;
        long long inc = (long long)((double)d->income * (1.0 + 0.5 * ((l ? l : 1) - 1)));
        snprintf(txt, sizeof(txt), "%s\n%s %s/h%s · %s: %s%s", c->german ? t->what_de : t->what_en, T(c, "Einnahmen", "Income"), bt_cr(c, inc), l ? "" : T(c, " (gekauft)", " (when owned)"),
                 T(c, "Ort", "Place"), bt_place(c, bt_biz_place(i)), t->job >= 0 ? T(c, "\nEigene Läden: legale Aufträge zahlen +15 % je Stufe.", "\nOwn shops: legal jobs pay +15 % per level.") : "");
        snprintf(h->info, sizeof(h->info), "%s", txt);
        snprintf(h->footer, sizeof(h->footer), "%s", bt_biz_near(c, i) ? T(c, "Du stehst davor: trainieren geht.", "You're right here: you can train.")
                                                                        : T(c, "Zum Trainieren hinfahren und anhalten (Karte: Ziel).", "To train, drive there and stop."));
        return;
    }
    case CV_SITES: {
        row(h, "", T(c, "Plantagen & Küchen", "Plantations & kitchens"), 2);
        int first = ts_scroll_first(n, sel, 8);
        for (int i = first; i < n && h->row_count < 9; ++i) {
            const BtSiteDef *d = &bt_sites[i];
            if (v->site[i]) {
                int left = (int)(v->site_end[i] - c->t);
                snprintf(b, sizeof(b), "%s %d · %d:%02d", T(c, "St.", "Lv"), v->site[i], left > 0 ? left / 60 : 0, left > 0 ? left % 60 : 0);
            } else if (c->level < d->level) snprintf(b, sizeof(b), "Lv %d", d->level);
            else snprintf(b, sizeof(b), "%s", bt_cr(c, d->cost));
            row(h, c->german ? d->de : d->en, b, !v->site[i] && c->level < d->level ? 2 : 0);
            icon_last(h, d->kind == BT_SITE_FIELD ? bt_product_icon(d->raw) : bt_product_icon(d->product));
        }
        h->row_selected = 1 + sel - first;
        const BtSiteDef *d = &bt_sites[sel];
        snprintf(h->info, sizeof(h->info), "%s\n%s", c->german ? d->what_de : d->what_en, bt_place(c, bt_site_place(sel)));
        snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Felder ernten von selbst, Küchen holen sich die Rohware aus Feldern und Lagern.", "Fields harvest by themselves, kitchens take the raw goods from fields and stores."));
        return;
    }
    case CV_SITE1: {
        int i = v->city_item;
        const BtSiteDef *d = &bt_sites[i];
        row(h, "", d->kind == BT_SITE_FIELD ? T(c, "Plantage", "Plantation") : T(c, "Küche", "Kitchen"), 2);
        row(h, c->german ? d->de : d->en, "", 2), icon_last(h, bt_product_icon(d->kind == BT_SITE_FIELD ? d->raw : d->product));
        if (v->site[i] >= BT_SITE_LVL_MAX) row(h, T(c, "Voll ausgebaut", "Fully upgraded"), "10/10", 2);
        else row(h, v->site[i] ? T(c, "Ausbauen", "Upgrade") : T(c, "Kaufen", "Buy"), bt_cr(c, bt_site_cost(c, i)), 0);
        if (d->raw < 0 && v->site[i]) row(h, T(c, "Chemie-Set (5 Ansätze)", "Chemical set (5 batches)"), bt_cr(c, bt_v4_cost(c, BT_BUY_SITE + 50 + i)), 0);
        h->row_selected = 3 + sel;
        char am[32], am2[32];
        if (d->kind == BT_SITE_FIELD) {
            bt_amount_text(d->raw, v->site_raw[i], c->german, am, sizeof(am));
            snprintf(txt, sizeof(txt), "%s\n%s: %s %s · %s %d:%02d", c->german ? d->what_de : d->what_en, T(c, "Vorrat", "In stock"), am, bt_product_name(c, d->raw),
                     T(c, "Ernte alle", "Harvest every"), d->grow_s / 60, d->grow_s % 60);
        } else {
            if (d->raw >= 0) {
                extern int bt_site_raw_have(const BtCore *c, int s);
                bt_amount_text(d->raw, bt_site_raw_have(c, i), c->german, am, sizeof(am));
            } else snprintf(am, sizeof(am), "%d %s", v->site_raw[i], T(c, "Ansätze", "batches"));
            bt_amount_text(d->product, v->site_out[i], c->german, am2, sizeof(am2));
            snprintf(txt, sizeof(txt), "%s\n%s: %s%s%s · %s: %s %s%s", c->german ? d->what_de : d->what_en, T(c, "Rohware", "Raw"), am, d->raw >= 0 ? " " : "",
                     d->raw >= 0 ? bt_product_name(c, d->raw) : "", T(c, "macht", "makes"), bt_product_name(c, d->product),
                     v->site_out[i] ? T(c, "· wartet: ", "· waiting: ") : "", v->site_out[i] ? am2 : "");
        }
        snprintf(h->info, sizeof(h->info), "%s", txt);
        return;
    }
    case CV_MARKET: {
        row(h, "", T(c, "Markt: Gebiete", "Market: areas"), 2);
        for (int t = 0; t < BT_TERRS && h->row_count < 9; ++t) {
            /* the hottest drug there */
            int best = -1;
            float bd = 0;
            for (int d = BT_AMPHETAMIN; d < BT_DRUGS; ++d)
                if (bt_drug_unlocked(c, d) && bt_market_demand(c, t, d) > bd) bd = bt_market_demand(c, t, d), best = d;
            snprintf(b, sizeof(b), "%.20s %s", best >= 0 ? bt_drug_name(c, best) : "-", bd > 1.4f ? "\xE2\x96\xB2" : "");
            row(h, tname(c, t), b, 0);
        }
        h->row_selected = 1 + sel;
        if (v->mk_ev_terr >= 0 && c->t < v->mk_ev_until)
            snprintf(h->info, sizeof(h->info), "%s: %s %s %s.", T(c, "Gerade", "Right now"), tname(c, v->mk_ev_terr), v->mk_ev_up ? T(c, "will dringend", "is crying out for") : T(c, "will kein", "wants no"),
                     bt_drug_name(c, v->mk_ev_drug));
        else snprintf(h->info, sizeof(h->info), "%s", T(c, "Jedes Gebiet will etwas anderes. Die Nachfrage wandert, Feste und Razzien verschieben sie.", "Every area wants something else. Demand drifts; parties and raids move it."));
        snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Enter: Preise und Großhändler im Gebiet", "Enter: prices and the wholesaler there"));
        return;
    }
    case CV_AREA: {
        int ids[128], m = area_drugs(c, v->city_item, ids), t = v->city_item;
        snprintf(a, sizeof(a), "%s", tname(c, t));
        row(h, "", a, 2);
        int first = ts_scroll_first(m, sel, 8);
        for (int i = first; i < m && h->row_count < 9; ++i) {
            int d = ids[i];
            float dem = bt_market_demand(c, t, d);
            const char *arrow = dem > 1.35f ? "\xE2\x96\xB2" : dem < 0.7f ? "\xE2\x96\xBC" : "";
            if (bt_market_has(c, t, d)) snprintf(b, sizeof(b), "%lld / %lld %s", bt_market_wholesale(c, t, d), bt_market_street(c, t, d), arrow);
            else snprintf(b, sizeof(b), "- / %lld %s", bt_market_street(c, t, d), arrow);
            row(h, bt_drug_name(c, d), b, 0);
            icon_last(h, bt_product_icon(d));
        }
        h->row_selected = 1 + sel - first;
        if (m) {
            int d = ids[sel];
            snprintf(h->info, sizeof(h->info), "%s: %s %lld CR, %s %lld CR %s %s.\n%s: %d %%. %s %s.", bt_drug_name(c, d), T(c, "Großhandel", "Wholesale"), bt_market_wholesale(c, t, d),
                     T(c, "Straße", "street"), bt_market_street(c, t, d), T(c, "je", "per"), bt_unit_name(c, bt_product_unit(d), 0), T(c, "Nachfrage", "Demand"),
                     (int)(bt_market_demand(c, t, d) * 100.0f + 0.5f), T(c, "Am meisten zahlt gerade:", "Paying most now:"), tname(c, bt_market_best_terr(c, d)));
        }
        snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Großhandel / Straßenpreis je Einheit. Enter: beim Großhändler kaufen.", "Wholesale / street price per unit. Enter: buy from the wholesaler."));
        return;
    }
    case CV_AREABUY: {
        int d = v->city_item % 1000, t = v->city_item / 1000;
        snprintf(a, sizeof(a), "%s · %s", bt_drug_name(c, d), tname(c, t));
        row(h, "", a, 2);
        for (int i = 0; i < 4; ++i) {
            int am = buy_amount(d, i);
            char at[32];
            bt_amount_text(d, am, c->german, at, sizeof(at));
            row(h, at, bt_cr(c, bt_market_wholesale(c, t, d) * am), 0);
        }
        h->row_selected = 1 + sel;
        snprintf(h->info, sizeof(h->info), "%s", T(c, "Der Großhändler liefert in deine nächste Immobilie mit freiem Platz. Danach selbst verkaufen oder deine Dealer machen lassen.",
                                                  "The wholesaler delivers to your nearest place with room. Then sell it yourself or let your dealers do it."));
        return;
    }
    case CV_DEALERS: {
        int ids[BT_PROPS], m = dealer_props(c, ids);
        row(h, "", T(c, "Dealerpreise: deine Orte", "Dealer prices: your places"), 2);
        for (int i = 0; i < m && h->row_count < 9; ++i) {
            snprintf(b, sizeof(b), "%d %s", c->props[ids[i]].dealers, T(c, "Dealer", "dealers"));
            row(h, bt_prop_defs[ids[i]].name, b, 0);
        }
        if (!m) row(h, T(c, "Noch keine eigene Immobilie", "No property of your own yet"), "", 2);
        else h->row_selected = 1 + sel;
        snprintf(h->info, sizeof(h->info), "%s", T(c, "Straßendealer verkaufen alle 60 s aus dem Lager ihres Ortes. Dein Preis gilt pro Ort und Ware: 100 % = Straßenpreis des Gebiets.",
                                                  "Street dealers sell from their place's stock every 60 s. Your price is per place and good: 100 % = the area's street price."));
        return;
    }
    case CV_DEALER1: {
        int ids[420], m = stock_list(c, v->city_item, ids), p = v->city_item;
        row(h, "", bt_prop_defs[p].name, 2);
        int first = ts_scroll_first(m, sel, 8);
        for (int i = first; i < m && h->row_count < 9; ++i) {
            char at[32];
            bt_amount_text(ids[i], c->props[p].stock[ids[i]], c->german, at, sizeof(at));
            snprintf(a, sizeof(a), "%.40s · %s", bt_product_name(c, ids[i]), at);
            snprintf(b, sizeof(b), "%d %%", bt_dealer_price(c, p, ids[i]));
            row(h, a, b, 0);
            icon_last(h, bt_product_icon(ids[i]));
        }
        if (!m) row(h, T(c, "Lager leer", "Store empty"), "", 2);
        else {
            h->row_selected = 1 + sel - first;
            int terr = bt_place_terr(bt_prop_place(p)), k = ids[sel];
            float dem = bt_market_demand(c, terr, k);
            float pf = (float)bt_dealer_price(c, p, k) / 100.0f;
            float vol = dem * powf(pf, -2.2f);
            snprintf(h->info, sizeof(h->info), "%s %s: %d %%. %s %lld CR %s %d %%: %s.", T(c, "Nachfrage in", "Demand in"), tname(c, terr), (int)(dem * 100.0f + 0.5f),
                     T(c, "Straßenpreis", "Street price"), bt_market_street(c, terr, k), T(c, "· bei", "· at"), bt_dealer_price(c, p, k),
                     pf >= 1.6f ? T(c, "fast niemand kauft", "hardly anyone buys") : vol >= 1.3f ? T(c, "geht weg wie warme Semmeln", "sells like hot cakes")
                     : vol >= 0.7f ? T(c, "läuft ordentlich", "sells fine") : T(c, "läuft schleppend", "sells slowly"));
        }
        snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Enter: Preis ändern (60 bis 250 %)", "Enter: change the price (60 to 250 %)"));
        return;
    }
    case CV_WANTED: {
        bt_stars(c->wanted, b, sizeof(b));
        row(h, "", T(c, "Fahndung", "Wanted"), 2);
        row(h, T(c, "Fahndungsstufe", "Wanted level"), c->wanted >= 0.5f ? b : T(c, "keine", "none"), 2);
        int safe = bt_v4_safe_near(c, 80.0f);
        row(h, T(c, "Untertauchen (neue Papiere)", "Go to ground (new papers)"), bt_cr(c, bt_v4_cost(c, BT_BUY_SAFE)), safe >= 0 && c->wanted >= 0.5f ? 0 : 2);
        h->row_selected = 3;
        snprintf(txt, sizeof(txt), "%s\n%s %.1f · %s %d · %s %d · %s %d · %s %d",
                 T(c, "★★ Nagelbänder · ★★★ Straßensperren · ★★★★ Hubschrauber · ★★★★★ Abfangjäger · ★★★★★★ Sondereinheit. In einem deiner Orte (Immobilie, Geschäft, Wohnung) 15 s stillstehen: ein Stern weniger.",
                   "★★ spike strips · ★★★ roadblocks · ★★★★ helicopter · ★★★★★ interceptors · ★★★★★★ special unit. Stand still 15 s at one of your places (property, business, home): one star less."),
                 T(c, "Höchste Fahndung", "Highest"), (double)v->stars_max, T(c, "Hubschrauber", "Helicopters"), v->heli_n, T(c, "Sperren", "Roadblocks"), v->blocks_n,
                 T(c, "Nagelbänder", "Spikes"), v->spikes_n, T(c, "untergetaucht", "lain low"), v->safe_uses);
        snprintf(h->info, sizeof(h->info), "%s", txt);
        snprintf(h->footer, sizeof(h->footer), "%s", safe >= 0 ? bt_place(c, safe) : T(c, "Kein Unterschlupf in der Nähe", "No safe house nearby"));
        return;
    }
    case CV_PLAN: {
        row(h, "", T(c, "Level-Plan", "Level plan"), 2);
        size_t k = 0;
        txt[0] = 0;
        for (int l = c->level + 1; l <= c->level + 6 && l <= BT_MAX_LEVEL && k + 40 < sizeof(txt); ++l) {
            char un[300];
            un[0] = 0;
            for (int d = 0; d < BT_DRUGS; ++d)
                if (bt_drugs[d].level == l) {
                    size_t u = strlen(un);
                    snprintf(un + u, sizeof(un) - u, "%s%s", u ? ", " : "", bt_drug_name(c, d));
                }
            for (int j = 0; j < BT_JOB_KINDS; ++j)
                if (bt_kinds[j].level == l) {
                    size_t u = strlen(un);
                    snprintf(un + u, sizeof(un) - u, "%s%s", u ? ", " : "", bt_kind_name(c, j));
                }
            bt_v4_unlock_text(c, l, un, sizeof(un));
            k += (size_t)snprintf(txt + k, sizeof(txt) - k, "Lv %d: %.110s\n", l, un);
        }
        snprintf(a, sizeof(a), "%s %d / %d", T(c, "Dein Level", "Your level"), c->level, BT_MAX_LEVEL);
        long long need = bt_xp_for_level(c->level + 1) - c->xp;
        row(h, a, "", 2);
        snprintf(h->info, sizeof(h->info), "%s", txt);
        snprintf(h->footer, sizeof(h->footer), "%s %lld XP · %s %d km", T(c, "Bis zum nächsten Level:", "To the next level:"), need > 0 ? need : 0,
                 T(c, "Reichweite der Fahrten bis", "Drives reach up to"), bt_v4_route_max(c) / 1000);
        return;
    }
    default: break;
    }
}

static void city_accept(BtCore *c) {
    BtV4 *v = &c->v4;
    int n = city_count(c), sel = wrap(v->city_sel, n);
    int ids[420];
    switch (v->city_view) {
    case CV_MENU:
        switch (sel) {
        case M_BIZ: v->city_view = CV_BIZ, v->city_sel = 0; break;
        case M_SITES: v->city_view = CV_SITES, v->city_sel = 0; break;
        case M_MARKET: v->city_view = CV_MARKET, v->city_sel = c->car_ok && bt_terr_at(c->car.pos) >= 0 ? bt_terr_at(c->car.pos) : 0; break;
        case M_DEALERS: v->city_view = CV_DEALERS, v->city_sel = 0; break;
        case M_WANTED: v->city_view = CV_WANTED, v->city_sel = 0; break;
        case M_PLAN: v->city_view = CV_PLAN, v->city_sel = 0; break;
        case M_PHARMA: bt_buy(c, BT_BUY_BLISTER); break;
        case M_FOOT: bt_v4_foot_key(c); break;
        default: break;
        }
        break;
    case CV_BIZ: v->city_item = sel, v->city_view = CV_BIZ1, v->city_sel = 0; break;
    case CV_BIZ1: bt_buy(c, (sel == 0 ? BT_BUY_BIZ : BT_BUY_TRAIN) + v->city_item); break;
    case CV_SITES: v->city_item = sel, v->city_view = CV_SITE1, v->city_sel = 0; break;
    case CV_SITE1: bt_buy(c, (sel == 0 ? BT_BUY_SITE : BT_BUY_SITE + 50) + v->city_item); break;
    case CV_MARKET: v->city_item = sel, v->city_view = CV_AREA, v->city_sel = 0; break;
    case CV_AREA: {
        int m = area_drugs(c, v->city_item, ids);
        if (!m) break;
        if (!bt_market_has(c, v->city_item, ids[sel])) {
            bt_toast(c, TS_ICON_NONE, TS_SOUND_ERROR, T(c, "Großhandel", "Wholesale"), T(c, "Hier hat das gerade keiner im Angebot.", "Nobody here has that right now."));
            break;
        }
        v->city_item = v->city_item * 1000 + ids[sel], v->city_view = CV_AREABUY, v->city_sel = 1;
        break;
    }
    case CV_AREABUY: {
        int d = v->city_item % 1000, t = v->city_item / 1000;
        bt_market_buy(c, t, d, buy_amount(d, sel));
        break;
    }
    case CV_DEALERS: {
        int m = dealer_props(c, ids);
        if (m) v->city_item = ids[sel], v->city_view = CV_DEALER1, v->city_sel = 0;
        break;
    }
    case CV_DEALER1: {
        int m = stock_list(c, v->city_item, ids);
        if (m) bt_dealer_price_next(c, v->city_item, ids[sel]), c->empire_dirty = 1;
        break;
    }
    case CV_WANTED: bt_buy(c, BT_BUY_SAFE); break;
    default: break;
    }
}

static int city_back(BtCore *c) {
    BtV4 *v = &c->v4;
    switch (v->city_view) {
    case CV_MENU: return 0;
    case CV_BIZ1: v->city_view = CV_BIZ, v->city_sel = v->city_item; return 1;
    case CV_SITE1: v->city_view = CV_SITES, v->city_sel = v->city_item; return 1;
    case CV_AREA: v->city_view = CV_MARKET, v->city_sel = v->city_item; return 1;
    case CV_AREABUY: v->city_view = CV_AREA, v->city_item /= 1000, v->city_sel = 0; return 1;
    case CV_DEALER1: v->city_view = CV_DEALERS, v->city_sel = 0; return 1;
    default: {
        static const int back_sel[7] = {0, M_BIZ, M_SITES, M_MARKET, M_DEALERS, M_WANTED, M_PLAN};
        v->city_sel = v->city_view < 7 ? back_sel[v->city_view] : 0;
        v->city_view = CV_MENU;
        return 1;
    }
    }
}

/* ------------------------------------------------------------------ the garage */

enum { GV_LIST = 0, GV_CAR, GV_SKILLS, GV_TALENTS, GV_TREE, GV_RECORDS, GV_MODES, GV_TELE };

static int odo_sorted(const BtCore *c, int *order) {
    int n = 0;
    for (int i = 0; i < c->odo_n; ++i) order[n++] = i;
    for (int i = 1; i < n; ++i)
        for (int k = i; k > 0; --k) {
            const BtCarProf *a = &c->v4.carp[order[k]], *b = &c->v4.carp[order[k - 1]];
            if (a->xp < b->xp || (a->xp == b->xp && c->odo[order[k]].metres <= c->odo[order[k - 1]].metres)) break;
            int t = order[k];
            order[k] = order[k - 1], order[k - 1] = t;
        }
    return n;
}

static int gar_count(const BtCore *c) {
    switch (c->v4.gar_view) {
    case GV_LIST: return c->odo_n;
    case GV_CAR: return 6;
    case GV_SKILLS: return BT_CAR_SKILLS;
    case GV_TALENTS: return BT_CAR_TAL;
    case GV_TREE: return 6;
    default: return 1;
    }
}

static void car_title(const BtCore *c, int odo, char *out, size_t size) { bt_car_label(c->odo[odo].media, out, size); }

static void gar_hud(const BtCore *c, TsHud *h) {
    const BtV4 *v = &c->v4;
    char a[96], b[64], txt[720];
    int n = gar_count(c), sel = wrap(v->gar_sel, n);
    h->page = TS_PAGE_SETTINGS;
    int o = v->gar_item;
    const BtCarProf *p = o >= 0 && o < BT_ODO ? &v->carp[o] : NULL;
    const TsCarInfo *ci = v->gar_view != GV_LIST && o >= 0 && o < c->odo_n ? ts_car_find(c->odo[o].media) : NULL;
    int idx = ci ? (int)(ci - ts_cars) : -1;
    switch (v->gar_view) {
    case GV_LIST: {
        int order[BT_ODO], m = odo_sorted(c, order);
        row(h, "", T(c, "Garage", "Garage"), 2);
        int first = ts_scroll_first(m, sel, 8);
        for (int i = first; i < m && h->row_count < 9; ++i) {
            char lab[80];
            car_title(c, order[i], lab, sizeof(lab));
            snprintf(a, sizeof(a), "%s%s", order[i] == c->odo_i ? "\xE2\x96\xB6 " : "", lab);
            bt_utf8_trim(a);
            const TsCarInfo *k = ts_car_find(c->odo[order[i]].media);
            snprintf(b, sizeof(b), "Lv %d \xC2\xB7 %s", bt_car_level(&v->carp[order[i]]), k ? bt_pc_name(bt_car_class((int)(k - ts_cars))) : "?");
            row(h, a, b, 0);
            icon_last(h, ((uint32_t)TS_ICO_CAR << 24) | (k && bt_car_origin((int)(k - ts_cars)) == BT_OR_JP ? 0xE0523F : 0x3FA9E0));
        }
        if (!m) row(h, T(c, "Noch nichts gefahren", "Nothing driven yet"), "", 2);
        else h->row_selected = 1 + sel - first;
        double km[BT_TMODES];
        for (int k = 0; k < BT_TMODES; ++k) km[k] = v->tmode_m[k] / 1000.0;
        snprintf(h->info, sizeof(h->info), "%s %.0f km · %s %.0f km · %s %.0f km · %s %.0f km · %s %.1f km", bt_tm_name(c, 0), km[0], bt_tm_name(c, 1), km[1], bt_tm_name(c, 2), km[2],
                 bt_tm_name(c, 3), km[3], bt_tm_name(c, 4), km[4]);
        snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Enter: Fahrzeugkarte mit Level, Talenten, Rekorden", "Enter: the car's card with levels, talents, records"));
        return;
    }
    case GV_CAR: {
        car_title(c, o, a, sizeof(a));
        row(h, "", T(c, "Fahrzeugkarte", "Car card"), 2);
        row(h, a, "", 2);
        int L = bt_car_level(p);
        long long into = p->xp - bt_car_xp_at(L), need = bt_car_xp_need(L);
        snprintf(b, sizeof(b), "Lv %d / %d", L, BT_CAR_MAX_LEVEL);
        row(h, T(c, "Unterlevel (10 Bereiche)", "Skills (10 areas)"), b, 0);
        row_meter(h, L >= BT_CAR_MAX_LEVEL ? 1.0f : (float)into / (float)(need > 0 ? need : 1), 0);
        snprintf(b, sizeof(b), "%d %s", bt_car_tal_points(p), T(c, "frei", "free"));
        row(h, T(c, "Talentbaum", "Talent tree"), b, 0);
        int got = 0;
        for (int bb = 0, bit = 0; bb < 6; ++bb)
            for (int k = 0; k < bt_tree_nodes(bb); ++k, ++bit) got += (int)(p->tele_nodes >> bit & 1u);
        snprintf(b, sizeof(b), "%d/32", got);
        row(h, T(c, "Fahrtalente (Telemetrie)", "Driving talents (telemetry)"), b, 0);
        row(h, T(c, "Rekorde (0-100, Viertelmeile ...)", "Records (0-100, quarter mile ...)"), p->rec[BT_REC_0_100] > 0 ? "\xE2\x9C\x93" : "", 0);
        row(h, T(c, "Strecken nach Zweck", "Distance by purpose"), MORE, 0);
        row(h, T(c, "Telemetrie & Tempo-Verteilung", "Telemetry & speed spread"), MORE, 0);
        h->row_selected = 3 + sel;
        int id = bt_car_id(c, c->odo[o].media);
        snprintf(txt, sizeof(txt), "%s %s \xC2\xB7 %s \xC2\xB7 %s \xC2\xB7 ID %d\n%s %d \xC2\xB7 %s %d \xC2\xB7 %s %d \xC2\xB7 %s %s\n%s",
                 T(c, "Klasse", "Class"), idx >= 0 ? bt_pc_name(bt_car_class(idx)) : "?", idx >= 0 ? bt_origin_name(c, bt_car_origin(idx)) : "?",
                 idx >= 0 ? ts_group_name(ts_cars[idx].group, c->german) : "?", id < 90000 ? id : 0, T(c, "Drogenjobs", "Drug jobs"), p->jobs_ill, T(c, "legal", "legal"), p->jobs_leg,
                 T(c, "gescheitert", "failed"), p->jobs_fail + p->busts, T(c, "verdient", "earned"), bt_cr(c, p->earned),
                 T(c, "Manche Aufträge gibt es nur mit genug Auto-Level oder Unterlevel (z. B. Dealer 50).", "Some jobs need a car level or skill (e.g. Dealer 50)."));
        snprintf(h->info, sizeof(h->info), "%s", txt);
        snprintf(h->footer, sizeof(h->footer), "%s %lld / %lld XP", T(c, "Auto-XP:", "Car XP:"), into, need);
        return;
    }
    case GV_SKILLS: {
        row(h, "", T(c, "Unterlevel", "Skills"), 2);
        int first = ts_scroll_first(n, sel, 8);
        for (int s = first; s < n && h->row_count < 9; ++s) {
            int l = bt_car_skill(p, s);
            snprintf(b, sizeof(b), "%d", l);
            row(h, bt_car_skill_name(c, s), b, 0);
            long long into = p->sxp[s] - bt_car_xp_at(l), need = bt_car_xp_need(l);
            row_meter(h, l >= BT_CAR_MAX_LEVEL ? 1.0f : (float)into / (float)(need > 0 ? need : 1), 0);
        }
        h->row_selected = 1 + sel - first;
        static const char *const de[BT_CAR_SKILLS] = {"Jede Lieferung", "Drogendeals für Kunden", "Große Mengen, Transporte, Kartell", "Abgehängte Verfolgungen",
                                                      "Zeit über 150 km/h, Rekorde", "Zeit über 15 Grad Drift", "Kilometer", "Jobs ohne aufzufallen",
                                                      "VIPs, Partys, Chauffeur", "Legale Jobs"};
        static const char *const en[BT_CAR_SKILLS] = {"Every delivery", "Drug deals for buyers", "Big loads, transports, cartel", "Chases shaken off",
                                                      "Time over 150 km/h, records", "Time over 15 degrees of drift", "Kilometres", "Jobs without being noticed",
                                                      "VIPs, parties, chauffeur", "Legal jobs"};
        snprintf(h->info, sizeof(h->info), "%s: %s.\n%s", bt_car_skill_name(c, sel), c->german ? de[sel] : en[sel],
                 T(c, "Jeder Bereich bis 1000. Bestimmte Aufträge verlangen einen Mindestwert.", "Each up to 1000. Some jobs need a minimum."));
        return;
    }
    case GV_TALENTS: {
        snprintf(b, sizeof(b), "%d %s", bt_car_tal_points(p), T(c, "Punkte", "points"));
        row(h, T(c, "Talentbaum", "Talent tree"), b, 2);
        int first = ts_scroll_first(n, sel, 8);
        static const char *const br_de[4] = {"Schmuggler", "Renner", "Händler", "Kurier"}, *const br_en[4] = {"Smuggler", "Runner", "Dealer", "Courier"};
        for (int t = first; t < n && h->row_count < 9; ++t) {
            snprintf(a, sizeof(a), "%s \xC2\xB7 %s", c->german ? br_de[t / 5] : br_en[t / 5], bt_car_tal_name(c, t));
            int lock = bt_car_level(p) < bt_car_tal_req(t);
            if (lock) snprintf(b, sizeof(b), "Lv %d", bt_car_tal_req(t));
            else snprintf(b, sizeof(b), "%d/%d", p->tal[t], BT_CAR_TAL_MAX);
            row(h, a, b, lock ? 2 : 0);
            icon_last(h, ((uint32_t)TS_ICO_STAR << 24) | (t < 5 ? 0x8A5A2B : t < 10 ? 0xE0523F : t < 15 ? 0x2FD27A : 0x3FA9E0));
        }
        h->row_selected = 1 + sel - first;
        snprintf(h->info, sizeof(h->info), "%s: %s\n%s", bt_car_tal_name(c, sel), bt_car_tal_what(c, sel),
                 T(c, "Ein Punkt alle 5 Auto-Level, mehr in der Tuning-Werkstatt. Gilt nur für dieses Auto.", "A point every 5 car levels, more at the tuning workshop. For this car only."));
        snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Enter: einen Punkt setzen", "Enter: spend a point"));
        return;
    }
    case GV_TREE: {
        row(h, "", T(c, "Fahrtalente", "Driving talents"), 2);
        static const char *const bn_de[6] = {"Tempo", "Ausdauer", "Grip", "Drift", "Antritt", "Bremse"}, *const bn_en[6] = {"Speed", "Endurance", "Grip", "Drift", "Launch", "Braking"};
        for (int bb = 0; bb < 6; ++bb) {
            int got = 0, bit0 = 0;
            for (int q = 0; q < bb; ++q) bit0 += bt_tree_nodes(q);
            for (int k = 0; k < bt_tree_nodes(bb); ++k) got += (int)(p->tele_nodes >> (bit0 + k) & 1u);
            snprintf(a, sizeof(a), "%s%s%s", c->german ? bn_de[bb] : bn_en[bb], got ? " \xC2\xB7 " : "", got ? bt_tree_name(c, bb, got - 1) : "");
            snprintf(b, sizeof(b), "%d/%d", got, bt_tree_nodes(bb));
            row(h, a, b, 0);
            float val = bt_tree_value(c, o, bb), need = got < bt_tree_nodes(bb) ? bt_tree_need(bb, got) : bt_tree_need(bb, got - 1);
            row_meter(h, need > 0 ? (val / need > 1.0f ? 1.0f : val / need) : 1.0f, 0);
        }
        h->row_selected = 1 + sel;
        int got = 0, bit0 = 0;
        for (int q = 0; q < sel; ++q) bit0 += bt_tree_nodes(q);
        for (int k = 0; k < bt_tree_nodes(sel); ++k) got += (int)(p->tele_nodes >> (bit0 + k) & 1u);
        if (got < bt_tree_nodes(sel)) {
            float val = bt_tree_value(c, o, sel), need = bt_tree_need(sel, got);
            if (sel == 1) snprintf(h->info, sizeof(h->info), "%s: %s · %.1f / %.0f km", T(c, "Nächstes", "Next"), bt_tree_name(c, sel, got), (double)val / 1000.0, (double)need / 1000.0);
            else snprintf(h->info, sizeof(h->info), "%s: %s · %.2f / %.2f", T(c, "Nächstes", "Next"), bt_tree_name(c, sel, got), (double)val, (double)need);
        } else snprintf(h->info, sizeof(h->info), "%s", T(c, "Zweig voll!", "Branch complete!"));
        snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Wie im FH2-Telemetrie-Tool: schalten sich von selbst frei. Je 25 Auto-XP.", "As in the FH2 telemetry tool: they unlock by themselves. 25 car XP each."));
        return;
    }
    case GV_RECORDS: {
        row(h, "", T(c, "Rekorde", "Records"), 2);
        static const char *const de[BT_RECS] = {"0-100 km/h", "0-200 km/h", "Viertelmeile", "Viertelmeile Endtempo", "Bremsweg 100-0", "Höchsttempo"};
        static const char *const en[BT_RECS] = {"0-100 km/h", "0-200 km/h", "Quarter mile", "Quarter mile speed", "Braking 100-0", "Top speed"};
        for (int r = 0; r < BT_RECS; ++r) {
            float x = p->rec[r];
            if (x <= 0) snprintf(b, sizeof(b), "-");
            else if (r == BT_REC_BRAKE) snprintf(b, sizeof(b), "%.1f m", (double)x);
            else if (r == BT_REC_QM_KMH || r == BT_REC_TOP) snprintf(b, sizeof(b), "%.0f km/h", (double)x);
            else snprintf(b, sizeof(b), "%.2f s", (double)x);
            row(h, c->german ? de[r] : en[r], b, 0);
        }
        size_t k = (size_t)snprintf(txt, sizeof(txt), "%s\n", T(c, "Allzeit-Rekorde (alle Autos):", "All-time records (all cars):"));
        for (int r = 0; r < BT_RECS && k + 80 < sizeof(txt); ++r) {
            if (v->grec[r] <= 0) continue;
            char who[64] = "";
            if (v->grec_car[r] >= 0 && v->grec_car[r] < c->odo_n) bt_car_label(c->odo[v->grec_car[r]].media, who, sizeof(who));
            k += (size_t)snprintf(txt + k, sizeof(txt) - k, "%s %.2f %.30s\n", c->german ? de[r] : en[r], (double)v->grec[r], who);
        }
        snprintf(h->info, sizeof(h->info), "%s", txt);
        snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Gemessen wie Gripline: aus dem Stand, Bremsen ab 100 km/h bis Stillstand.", "Measured like Gripline: from standstill, braking from 100 km/h to a stop."));
        return;
    }
    case GV_MODES: {
        row(h, "", T(c, "Strecken nach Zweck", "Distance by purpose"), 2);
        for (int m = 0; m < BT_TMODES; ++m) {
            char km[24], tm[16];
            bt_km(c, km, sizeof(km), p->mode_m[m]);
            bt_time(tm, sizeof(tm), p->mode_s[m]);
            snprintf(b, sizeof(b), "%s \xC2\xB7 %s", km, tm);
            row(h, bt_tm_name(c, m), b, 0);
        }
        snprintf(h->info, sizeof(h->info), "%s %.0f %% · %s %d · %s %.1f\n%s",
                 T(c, "Heat max", "Heat max"), (double)p->max_heat, T(c, "Unfälle", "Crashes"), p->crashes, T(c, "Fahndung max", "Wanted max"), (double)p->max_stars,
                 T(c, "Die Telemetrie-CSV hat dafür die Spalte \"mode\" (free, drugs, legal, flight, foot).", "The telemetry CSV has the column \"mode\" for it (free, drugs, legal, flight, foot)."));
        return;
    }
    case GV_TELE: bt_garage_tele(c, h, o); return;
    default: break;
    }
}

static void gar_accept(BtCore *c) {
    BtV4 *v = &c->v4;
    int n = gar_count(c), sel = wrap(v->gar_sel, n);
    switch (v->gar_view) {
    case GV_LIST: {
        int order[BT_ODO], m = odo_sorted(c, order);
        if (m) v->gar_item = order[sel], v->gar_view = GV_CAR, v->gar_sel = 0;
        break;
    }
    case GV_CAR: {
        static const int to[6] = {GV_SKILLS, GV_TALENTS, GV_TREE, GV_RECORDS, GV_MODES, GV_TELE};
        v->gar_view = to[sel], v->gar_sel = 0;
        break;
    }
    case GV_TALENTS: {
        BtCarProf *p = &v->carp[v->gar_item];
        char text[TS_TEXT];
        if (bt_car_level(p) < bt_car_tal_req(sel)) {
            snprintf(text, sizeof(text), T(c, "Braucht Auto-Level %d.", "Needs car level %d."), bt_car_tal_req(sel));
            bt_toast(c, TS_ICON_NONE, TS_SOUND_ERROR, bt_car_tal_name(c, sel), text);
        } else if (p->tal[sel] >= BT_CAR_TAL_MAX) bt_toast(c, TS_ICON_NONE, TS_SOUND_TICK, bt_car_tal_name(c, sel), T(c, "Schon voll.", "Already maxed."));
        else if (bt_car_tal_points(p) <= 0) bt_toast(c, TS_ICON_NONE, TS_SOUND_ERROR, bt_car_tal_name(c, sel), T(c, "Keine Punkte frei.", "No points free."));
        else {
            p->tal[sel]++;
            snprintf(text, sizeof(text), "%d/%d · %s", p->tal[sel], BT_CAR_TAL_MAX, bt_car_tal_what(c, sel));
            bt_toast(c, TS_ICON_TROPHY, TS_SOUND_PAYOUT, bt_car_tal_name(c, sel), text);
            c->empire_dirty = 1;
        }
        break;
    }
    default: break;
    }
}

static int gar_back(BtCore *c) {
    BtV4 *v = &c->v4;
    if (v->gar_view == GV_LIST) return 0;
    if (v->gar_view == GV_CAR) {
        int order[BT_ODO], m = odo_sorted(c, order);
        v->gar_view = GV_LIST, v->gar_sel = 0;
        for (int i = 0; i < m; ++i)
            if (order[i] == v->gar_item) v->gar_sel = i;
        return 1;
    }
    static const int back[8] = {0, 0, 0, 1, 2, 3, 4, 5};
    v->gar_sel = back[v->gar_view];
    v->gar_view = GV_CAR;
    return 1;
}

/* ------------------------------------------------------------------ the dispatch */

int bt_v4_tab(int tab) { return tab == BT_TAB_CITY || tab == BT_TAB_GARAGE || tab == BT_TAB_CASINO; }

void bt_v4_hud(const BtCore *c, TsHud *h) {
    switch (c->tab) {
    case BT_TAB_CITY: city_hud(c, h); break;
    case BT_TAB_GARAGE: gar_hud(c, h); break;
    case BT_TAB_CASINO: bt_cas_hud(c, h); break;
    default: break;
    }
}
void bt_v4_next(BtCore *c, int dir) {
    switch (c->tab) {
    case BT_TAB_CITY: {
        int n = city_count(c);
        if (n) c->v4.city_sel = wrap(c->v4.city_sel + dir, n);
        break;
    }
    case BT_TAB_GARAGE: {
        int n = gar_count(c);
        if (n) c->v4.gar_sel = wrap(c->v4.gar_sel + dir, n);
        break;
    }
    case BT_TAB_CASINO: bt_cas_next(c, dir); break;
    default: break;
    }
}
void bt_v4_accept(BtCore *c) {
    switch (c->tab) {
    case BT_TAB_CITY: city_accept(c); break;
    case BT_TAB_GARAGE: gar_accept(c); break;
    case BT_TAB_CASINO: bt_cas_accept(c); break;
    default: break;
    }
}
int bt_v4_back(BtCore *c) {
    switch (c->tab) {
    case BT_TAB_CITY: return city_back(c);
    case BT_TAB_GARAGE: return gar_back(c);
    case BT_TAB_CASINO: return bt_cas_back(c);
    default: return 0;
    }
}
