/* Blow Taxi 3.0: the phone's new pages. The goods tab is a lexicon (every drug with its formula, elements and
   description, every strain, the periodic table of the elements used), the shop has categories (upgrades, luxury,
   furniture, grow and lab equipment, storage), the garage shows each car's telemetry, the empire tab the
   territories and gangs, the profile attributes, achievements, daily goals, the logbook, statistics and the body.
   Also the 3.0 part of the empire file. Pure C, tested in tests/test_blow.c and tests/preview_blow.c. */
#include "blow_internal.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *const size_name[5] = {"S", "M", "L", "XL", "XXL"};

int bt_v3_tab(int tab) { return tab == BT_TAB_GOODS || tab == BT_TAB_SHOP || tab == BT_TAB_GARAGE; }

static void info(TsHud *h, const char *s) { snprintf(h->info, sizeof(h->info), "%s", s); }

static void lvl_text(const BtCore *c, int level, char *out, size_t size) { snprintf(out, size, "%s %d", T(c, "ab Lvl", "Lvl"), level); }

/* ------------------------------------------------------------------ the lexicon */

static int lex_count(void) { return 1 + BT_PRODUCTS + BT_JOB_KINDS; }

static const char *kind_what(const BtCore *c, int k) {
    static const char *const de[BT_JOB_KINDS] = {
        "Ein Paket, ein Kunde.", "Schnell! Nur Sportwagen, Supersportler, Rallye. Tempo zählt weniger, die Uhr mehr.",
        "Mehrere Kunden hintereinander.", "Quer über die Karte.", "Viel Ware: Geländewagen, Van oder Bus. Ware ist empfindlich.",
        "Ein Promi: nur feine Autos. Sehr diskret fahren.", "Der große Deal: viel Ware, weite Strecke, Streife garantiert.",
        "Gegen die Uhr, jedes Auto: Tempo kostet kaum Heat, jede Sekunde zu früh gibt Bonus.",
        "Heiße Ware: nach 25 s unter 70 km/h verdirbt sie. Vollgas ist Pflicht.",
        "Gejagt: die Polizei ist ab der Abholung hinter dir. Erst abhängen, dann liefern. Doppelte Bezahlung."};
    static const char *const en[BT_JOB_KINDS] = {
        "One package, one buyer.", "Fast! Only sports cars, supercars, rally. Speed counts less, the clock more.",
        "Several buyers in a row.", "Across the map.", "Lots of goods: off-roader, van or bus. The goods are fragile.",
        "A celebrity: only fine cars. Drive very discreetly.", "The big deal: lots of goods, a long way, a patrol for sure.",
        "Against the clock, any car: speed costs little heat, every second early pays a bonus.",
        "Hot goods: after 25 s under 70 km/h they spoil. Full throttle is a must.",
        "Hunted: the police are behind you from the pickup. Shake them, then deliver. Double pay."};
    return k >= 0 && k < BT_JOB_KINDS ? (c->german ? de[k] : en[k]) : "";
}

static void elements_line(const char *formula, char *out, size_t size) {
    int n[BT_CHEMS];
    bt_formula_count(formula, n);
    size_t k = 0;
    out[0] = 0;
    for (int e = 0; e < BT_CHEMS && k + 12 < size; ++e)
        if (n[e]) k += (size_t)snprintf(out + k, size - k, "%s%d %s", k ? " \xC2\xB7 " : "", n[e], bt_chems[e].sym);
}

static void effect_text(const BtCore *c, int cls, char *out, size_t size) {
    /* the same table life.c uses: what a high does to the attributes */
    const signed char (*fx)[BT_STATS] = bt_high_fx;
    size_t k = (size_t)snprintf(out, size, "%s ", T(c, "Im Spiel:", "In game:"));
    for (int s = 0; s < BT_STATS && k + 16 < size; ++s)
        if (fx[cls][s]) k += (size_t)snprintf(out + k, size - k, "%s%s %+d", k > 9 ? ", " : "", bt_stat_name(c, s), fx[cls][s]);
}

static void lexicon_hud(const BtCore *c, TsHud *h) {
    char a[96], b[64], f[64], el[96], txt[700];
    if (c->v_view == 1) { /* a drug */
        int d = c->v_item;
        const BtDrug *g = &bt_drugs[d];
        h->page = TS_PAGE_SETTINGS;
        row(h, bt_drug_name(c, d), bt_class_name(c, g->cls), 2);
        snprintf(a, sizeof(a), "%s \xC2\xB7 \"%s\"", bt_drug_name(c, d), g->street);
        row(h, a, "", 2);
        bt_formula_pretty(g->formula, f, sizeof(f));
        elements_line(g->formula, el, sizeof(el));
        snprintf(a, sizeof(a), "%s %s", T(c, "Summenformel", "Formula"), f);
        row(h, a, "", 2);
        snprintf(a, sizeof(a), "%.60s", el);
        bt_utf8_trim(a);
        row(h, a, "", 2);
        float m = c->market[d] > 0.1f ? c->market[d] : 1.0f;
        int r = bt_recipe_of(d);
        if (r >= 0) snprintf(a, sizeof(a), "%s %d \xC2\xB7 %d %s/%s", T(c, "Labor Stufe", "Lab tier"), bt_recipes[r].tier, bt_recipes[r].out,
                             bt_unit_name(c, g->unit, 1), T(c, "Schritt", "step"));
        else snprintf(a, sizeof(a), "%s", T(c, "Von der Farm (Sorten)", "From the farm (strains)"));
        snprintf(b, sizeof(b), "%d CR/%s%s", (int)((float)g->value * m + 0.5f), bt_unit_name(c, g->unit, 0), d == c->market_hot ? " HYPE" : "");
        row(h, a, b, 2);
        char st[24], del[24];
        bt_amount_text(d, bt_stock_total(c, d), c->german, st, sizeof(st));
        bt_amount_text(d, c->grams[d], c->german, del, sizeof(del));
        snprintf(a, sizeof(a), "%s %s \xC2\xB7 %s %s", T(c, "Lager", "Stock"), st, T(c, "geliefert", "delivered"), del);
        row(h, a, bt_cr(c, c->drug_cr[d]), 2);
        int base = h->row_count;
        snprintf(b, sizeof(b), "%s %d %%", T(c, "Toleranz", "Tolerance"), (int)(c->tol[d] * 100.0f + 0.5f));
        row(h, T(c, "Eine Einheit konsumieren", "Consume one unit"), b, 0);
        h->row_selected = base;
        char fx[200];
        effect_text(c, g->cls, fx, sizeof(fx));
        snprintf(txt, sizeof(txt), "%s\n%s. %s", c->german ? g->desc_de : g->desc_en, fx,
                 T(c, "Mehr Einheiten: stärker, länger, mehr Belastung. Mischen ist doppelt riskant.",
                   "More units: stronger, longer, more strain. Mixing is twice the risk."));
        info(h, txt);
        snprintf(h->footer, sizeof(h->footer), "%s %d \xC2\xB7 XP x%.2f \xC2\xB7 %s x%.2f", T(c, "Freigeschaltet ab Level", "Unlocked at level"), g->level,
                 (double)g->xp, T(c, "Risiko", "risk"), (double)g->risk);
        return;
    }
    if (c->v_view == 2) { /* a strain */
        int s = c->v_item;
        const BtStrain *st = &bt_strains[s];
        static const char *const ty[3] = {"Sativa", "Indica", "Hybrid"};
        h->page = TS_PAGE_SETTINGS;
        row(h, ty[st->type], st->name, 2);
        snprintf(a, sizeof(a), "%s: %.50s", ty[st->type], bt_strain_genes[s]);
        bt_utf8_trim(a);
        row(h, a, "", 2);
        bt_formula_pretty("C21H30O2", f, sizeof(f));
        snprintf(a, sizeof(a), "%s: THC %s", T(c, "Wirkstoff", "Active"), f);
        row(h, a, "", 2);
        snprintf(a, sizeof(a), "%s %d CR \xC2\xB7 %s %d g/%s", T(c, "Samen", "Seed"), st->seed_cost, T(c, "Ernte", "harvest"), st->yield, T(c, "Pflanze", "plant"));
        snprintf(b, sizeof(b), "%d CR/g", st->value);
        row(h, a, b, 2);
        char inst[24];
        bt_grams_text(bt_stock_total(c, BT_DRUGS + s), c->german, inst, sizeof(inst));
        snprintf(a, sizeof(a), "%s %d:%02d \xC2\xB7 %s %s", T(c, "Wachstum", "Grows"), st->grow_s / 60, st->grow_s % 60, T(c, "im Lager", "in stock"), inst);
        lvl_text(c, st->level, b, sizeof(b));
        row(h, a, b, 2);
        info(h, c->german ? bt_strain_de[s] : bt_strain_en[s]);
        snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Samen gibt es im Growshop (Imperium). Konsum: als Cannabis der Sorte.", "Seeds at a grow shop (empire)."));
        return;
    }
    if (c->v_view == 3 || c->v_view == 4) { /* the elements */
        if (c->v_view == 4) {
            const BtChem *e = &bt_chems[c->v_item];
            h->page = TS_PAGE_SETTINGS;
            snprintf(b, sizeof(b), "%s \xC2\xB7 %s", e->sym, c->german ? e->de : e->en);
            row(h, "", b, 2);
            snprintf(a, sizeof(a), "Z %d \xC2\xB7 %.3f u \xC2\xB7 %s %d, %s %d", e->z, (double)e->mass, T(c, "Gruppe", "group"), e->group,
                     T(c, "Periode", "period"), e->period);
            row(h, a, "", 2);
            snprintf(a, sizeof(a), "%s", c->german ? e->state_de : e->state_en);
            row(h, a, e->density, 2);
            if (e->melt == e->boil) snprintf(a, sizeof(a), "%s %.0f \xC2\xB0""C", T(c, "Sublimiert bei", "Sublimes at"), (double)e->melt);
            else snprintf(a, sizeof(a), "%s %.2f \xC2\xB0""C \xC2\xB7 %s %.2f \xC2\xB0""C", T(c, "Schmilzt", "Melts"), (double)e->melt, T(c, "siedet", "boils"), (double)e->boil);
            row(h, a, "", 2);
            snprintf(a, sizeof(a), "%s: %d\xC3\x97 %s", T(c, "Im Handel", "Sold"), e->atoms, e->form);
            snprintf(b, sizeof(b), "%d CR/%s", e->cost, T(c, "Atom", "atom"));
            row(h, a, b, 2);
            static const char *const shop[3] = {"Chimie Dupont", "Laboratori Rossi", "Industriebedarf Durance"};
            size_t k = 0;
            a[0] = 0;
            for (int i = 0; i < 3; ++i)
                if (e->shops >> i & 1u) k += (size_t)snprintf(a + k, sizeof(a) - k, "%s%s", k ? ", " : "", shop[i]);
            row(h, a, "", 2);
            snprintf(txt, sizeof(txt), "%s: %s.\n%s", T(c, "Entdeckt", "Discovered"), c->german ? e->found_de : e->found_en, c->german ? e->fact_de : e->fact_en);
            info(h, txt);
            snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Die Atome eines Elements zählen im Labor einzeln: die Summenformel sagt, wie viele.",
                                                          "Atoms count one by one in the lab: the formula says how many."));
            return;
        }
        h->page = TS_PAGE_SETTINGS;
        row(h, T(c, "Periodensystem", "Periodic table"), T(c, "10 Elemente", "10 elements"), 2);
        int base = h->row_count, sel = c->v_sel % BT_CHEMS, first = ts_scroll_first(BT_CHEMS, sel, 8 - base);
        for (int i = first; i < BT_CHEMS && h->row_count < 8; ++i) {
            const BtChem *e = &bt_chems[i];
            snprintf(a, sizeof(a), "%2d  %s  %s", e->z, e->sym, c->german ? e->de : e->en);
            snprintf(b, sizeof(b), "%.3f u%s", (double)e->mass, c->el_bought >> i & 1u ? " \xE2\x9C\x93" : "");
            row(h, a, b, 0);
        }
        h->row_selected = base + sel - first;
        int users = 0, n[BT_CHEMS];
        for (int d = 0; d < BT_DRUGS; ++d) {
            bt_formula_count(bt_drugs[d].formula, n);
            users += n[sel] > 0;
        }
        snprintf(h->footer, sizeof(h->footer), T(c, "%s steckt in %d der %d Drogen. Enter: Steckbrief", "%s is in %d of the %d drugs. Enter: profile"),
                 c->german ? bt_chems[sel].de : bt_chems[sel].en, users, BT_DRUGS);
        return;
    }
    /* the list */
    h->page = TS_PAGE_BUS;
    snprintf(b, sizeof(b), "Level %d", c->level);
    row(h, T(c, "Lexikon", "Lexicon"), b, 2);
    int n = lex_count(), base = h->row_count, sel = c->v_sel % n, first = ts_scroll_first(n, sel, 8 - base);
    for (int i = first; i < n && h->row_count < 8; ++i) {
        if (i == 0) {
            row(h, T(c, "Periodensystem der Elemente", "Periodic table of the elements"), "\xE2\x80\xBA", 0);
            h->row_icon[h->row_count - 1] = ((uint32_t)TS_ICO_FLASK << 24) | 0x3FA9E0;
            continue;
        }
        int p = i - 1;
        if (p < BT_PRODUCTS) {
            int open = bt_product_unlocked(c, p);
            float m = c->market[p] > 0.1f ? c->market[p] : 1.0f;
            if (open) snprintf(b, sizeof(b), "%d CR/%s%s", (int)((float)bt_product_value(p) * m + 0.5f), bt_unit_name(c, bt_product_unit(p), 0),
                               p == c->market_hot ? " HYPE" : m > 1.15f ? " \xE2\x86\x91" : m < 0.87f ? " \xE2\x86\x93" : "");
            else lvl_text(c, bt_product_level(p), b, sizeof(b));
            if (p >= BT_DRUGS) snprintf(a, sizeof(a), "%s (%s)", bt_product_name(c, p), T(c, "Sorte", "strain"));
            else {
                bt_formula_pretty(bt_drugs[p].formula, f, sizeof(f));
                snprintf(a, sizeof(a), "%s  %s", bt_product_name(c, p), f);
            }
            row(h, a, b, open ? 0 : 2);
            if (h->row_count <= 9) h->row_icon[h->row_count - 1] = bt_product_icon(p); /* 4.0 */
        } else {
            int k = p - BT_PRODUCTS, open = bt_kind_unlocked(c, k);
            snprintf(a, sizeof(a), "%s: %s", T(c, "Auftrag", "Job"), bt_kind_name(c, k));
            if (open) snprintf(b, sizeof(b), "%s", T(c, "frei", "open"));
            else lvl_text(c, bt_kinds[k].level, b, sizeof(b));
            row(h, a, b, open ? 0 : 2);
        }
    }
    h->row_selected = base + sel - first;
    if (sel == 0) snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Alle Elemente, aus denen deine Drogen gebaut sind, mit echten Daten.", "Every element your drugs are made of, with real data."));
    else if (sel - 1 < BT_DRUGS) snprintf(h->footer, sizeof(h->footer), "%s \xC2\xB7 %s", bt_class_name(c, bt_drugs[sel - 1].cls), T(c, "Enter: Beschreibung, Formel, Konsum", "Enter: description, formula, consume"));
    else if (sel - 1 < BT_PRODUCTS) snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Enter: Beschreibung und Genetik", "Enter: description and genetics"));
    else {
        int k = sel - 1 - BT_PRODUCTS;
        snprintf(h->footer, sizeof(h->footer), "%s \xC2\xB7 %s x%.1f", kind_what(c, k), T(c, "Geld", "pay"), (double)bt_kinds[k].pay);
    }
}

/* ------------------------------------------------------------------ the shop */

static const char *cat_name(const BtCore *c, int cat) {
    static const char *const de[BT_ITEM_CATS] = {"Luxus", "Möbel & Einrichtung", "Grow-Geräte", "Labor-Geräte", "Lager & Logistik",
                                                 "Spezialgeräte", "Wohnungen, Häuser & Villen", "Bücher & Zeitschriften", "Sicherheit (Auto & Immobilien)"};
    static const char *const en[BT_ITEM_CATS] = {"Luxury", "Furniture", "Grow equipment", "Lab equipment", "Storage & logistics",
                                                 "Special gear", "Flats, houses & villas", "Books & magazines", "Security (car & properties)"};
    return cat >= 0 && cat < BT_ITEM_CATS ? (c->german ? de[cat] : en[cat]) : "?";
}

static int cat_items(int cat, int *ids) {
    int n = 0;
    for (int i = 0; i < BT_ITEMS; ++i)
        if (bt_items[i].cat == cat) ids[n++] = i;
    return n;
}

static void item_value(const BtCore *c, int i, char *b, size_t bs) {
    const BtItem *it = &bt_items[i];
    int lv = c->items[i];
    if (lv >= it->maxlvl) snprintf(b, bs, "%s", it->maxlvl > 1 ? "MAX" : it->cat == BT_IC_BOOK ? T(c, "lesen \xE2\x80\xBA", "read \xE2\x80\xBA") : T(c, "gekauft", "owned"));
    else if (c->level < it->level + 2 * lv) snprintf(b, bs, "%s %d", T(c, "ab Lvl", "Lvl"), it->level + 2 * lv);
    else if (c->credit_buy_item == BT_BUY_ITEM + i) snprintf(b, bs, "%s", T(c, "zahle ...", "paying ..."));
    else snprintf(b, bs, "%s", bt_cr(c, bt_item_cost(c, i)));
}

static void shop_hud(const BtCore *c, TsHud *h) {
    char a[96], b[64];
    h->page = TS_PAGE_SHOP;
    if (c->game_credits >= 0) snprintf(b, sizeof(b), "%s", bt_cr(c, c->game_credits));
    else snprintf(b, sizeof(b), "... CR");
    if (c->v_view == 0) {
        row(h, T(c, "Spielkonto", "Game account"), b, 2);
        int n = 1 + BT_ITEM_CATS, base = h->row_count, sel = c->v_sel % n, first = ts_scroll_first(n, sel, 8 - base);
        for (int k = first; k < n && h->row_count < 8; ++k) {
            if (k == 0) {
                int have = 0;
                for (int i = 0; i < BT_UPGRADES; ++i) have += bt_has(c, i);
                snprintf(b, sizeof(b), "%d/%d \xE2\x80\xBA", have, BT_UPGRADES);
                row(h, T(c, "Upgrades fürs Geschäft", "Business upgrades"), b, 0);
                continue;
            }
            int ids[BT_ITEMS], m = cat_items(k - 1, ids), own = 0;
            for (int i = 0; i < m; ++i) own += c->items[ids[i]] != 0;
            snprintf(b, sizeof(b), "%d/%d \xE2\x80\xBA", own, m);
            row(h, cat_name(c, k - 1), b, 0);
        }
        h->row_selected = base + sel - first;
        static const char *const de[1 + BT_ITEM_CATS] = {"Scanner, Geheimfach, Polizeifunk ...", "Respekt, Charisma, Glück: zeig, wer du bist.",
                                                          "Für deine Leute: Dealer, Razzia-Schutz, Nerven.", "Für alle deine Farmen: schneller, mehr Ernte.",
                                                          "Für alle deine Labore: mehr Ausbeute, kürzere Zeit.", "Mehr Platz im Lager und im Auto.",
                                                          "Drohnen, Krypto-Handys, Leibwächter, eine eigene Bank.", "Echte Orte auf der Karte, je bis Stufe 5 ausbaubar.",
                                                          "Zum Lesen: Hanf-Journal, Chemiebücher, Marketing. Wissen bleibt.", "Panzerglas, Wachhund, Fluchttunnel, Tresor."};
        static const char *const en[1 + BT_ITEM_CATS] = {"Scanner, compartment, police radio ...", "Respect, charisma, luck: show who you are.",
                                                          "For your people: dealers, raid protection, nerves.", "For all your farms: faster, more harvest.",
                                                          "For all your labs: more yield, less time.", "More room in storage and in the car.",
                                                          "Drones, encrypted phones, a bodyguard, your own bank.", "Real places on the map, each up to level 5.",
                                                          "To read: hemp journal, chemistry books, marketing. Knowledge stays.", "Armoured glass, guard dog, escape tunnel, vault."};
        snprintf(h->footer, sizeof(h->footer), "%s %s", c->german ? de[sel] : en[sel], T(c, "Alles kostet echte Spiel-Credits.", "Everything costs real game credits."));
        return;
    }
    if (c->v_view == 2) { /* reading */
        int it = c->v_item, bk = bt_book_index(it), pg = c->v_sel % BT_BOOK_PAGES;
        h->page = TS_PAGE_SETTINGS;
        snprintf(b, sizeof(b), "%s %d/%d", T(c, "Seite", "Page"), pg + 1, BT_BOOK_PAGES);
        row(h, "", b, 2);
        row(h, c->german ? bt_items[it].de : bt_items[it].en, "", 2);
        int base = h->row_count;
        row(h, pg + 1 < BT_BOOK_PAGES ? T(c, "Weiterblättern", "Turn the page") : T(c, "Von vorn", "From the start"), "", 0);
        h->row_selected = base;
        if (bk >= 0) snprintf(h->info, sizeof(h->info), "%s", c->german ? bt_book_de[bk][pg] : bt_book_en[bk][pg]);
        snprintf(h->footer, sizeof(h->footer), "%s", c->german ? bt_items[it].what_de : bt_items[it].what_en);
        return;
    }
    if (c->v_item == 0) { /* the upgrades of 1.0 / 2.0 */
        row(h, T(c, "Upgrades", "Upgrades"), b, 2);
        int n = BT_UPGRADES, base = h->row_count, sel = c->v_sel % n, first = ts_scroll_first(n, sel, 8 - base);
        for (int i = first; i < n && h->row_count < 8; ++i) {
            if (bt_has(c, i)) snprintf(b, sizeof(b), "%s", T(c, "gekauft", "owned"));
            else if (c->level < bt_shop_level(i)) lvl_text(c, bt_shop_level(i), b, sizeof(b));
            else if (c->credit_buy_item == i) snprintf(b, sizeof(b), "%s", T(c, "zahle ...", "paying ..."));
            else snprintf(b, sizeof(b), "%s", bt_cr(c, bt_shop_cost(i)));
            row(h, bt_shop_name(c, i), b, c->level < bt_shop_level(i) && !bt_has(c, i) ? 2 : 0);
        }
        h->row_selected = base + sel - first;
        snprintf(h->footer, sizeof(h->footer), "%s", bt_shop_what(c, sel));
        return;
    }
    int cat = c->v_item - 1, ids[BT_ITEMS], n = cat_items(cat, ids);
    row(h, cat_name(c, cat), b, 2);
    int base = h->row_count, sel = n ? c->v_sel % n : 0, first = ts_scroll_first(n, sel, 8 - base);
    for (int k = first; k < n && h->row_count < 8; ++k) {
        const BtItem *it = &bt_items[ids[k]];
        int lv = c->items[ids[k]];
        if (it->maxlvl > 1 && lv) snprintf(a, sizeof(a), "\xE2\x98\x85 %s [%d/%d]", c->german ? it->de : it->en, lv, it->maxlvl);
        else snprintf(a, sizeof(a), "%s%s [%s]", lv ? "\xE2\x98\x85 " : "", c->german ? it->de : it->en, size_name[it->size]);
        bt_utf8_trim(a);
        item_value(c, ids[k], b, sizeof(b));
        row(h, a, b, c->level < it->level && !lv ? 2 : 0);
    }
    h->row_selected = n ? base + sel - first : -1;
    if (n) {
        int i = ids[sel];
        const BtItem *it = &bt_items[i];
        char where[96] = "";
        if (it->place) snprintf(where, sizeof(where), " %s: %s.", T(c, "Lage", "Location"), it->place);
        snprintf(h->info, sizeof(h->info), "%s%s", c->german ? bt_item_flavor_de[i] : bt_item_flavor_en[i], where);
        if (it->maxlvl > 1) snprintf(h->footer, sizeof(h->footer), "%s %s %d/%d (%s)", c->german ? it->what_de : it->what_en, T(c, "Stufe", "Level"),
                                     c->items[i], it->maxlvl, T(c, "Wirkung mal Stufe", "effect times level"));
        else snprintf(h->footer, sizeof(h->footer), "%s", c->german ? it->what_de : it->what_en);
    }
}

/* ------------------------------------------------------------------ the stock overview (the empire tab's last entry) */

static int stock_list(const BtCore *c, int *ids) { /* products, then seeds (BT_PRODUCTS + s), then elements (BT_PRODUCTS + BT_STRAINS + k) */
    int n = 0;
    for (int k = 0; k < BT_PRODUCTS; ++k)
        if (bt_stock_total(c, k) > 0) ids[n++] = k;
    for (int s = 0; s < BT_STRAINS; ++s) {
        long long t = 0;
        for (int i = 0; i < BT_PROPS; ++i) t += c->props[i].owned ? c->props[i].seeds[s] : 0;
        if (t > 0) ids[n++] = BT_PRODUCTS + s;
    }
    for (int k = 0; k < BT_CHEMS; ++k) {
        long long t = 0;
        for (int i = 0; i < BT_PROPS; ++i) t += c->props[i].owned ? c->props[i].chem[k] : 0;
        if (t > 0) ids[n++] = BT_PRODUCTS + BT_STRAINS + k;
    }
    return n;
}

static long long held(const BtCore *c, int id, int prop) {
    const BtProp *p = &c->props[prop];
    if (!p->owned) return 0;
    return id < BT_PRODUCTS ? p->stock[id] : id < BT_PRODUCTS + BT_STRAINS ? p->seeds[id - BT_PRODUCTS] : p->chem[id - BT_PRODUCTS - BT_STRAINS];
}

void bt_stock_hud(const BtCore *c, TsHud *h) {
    char a[96], b[64];
    int ids[BT_PRODUCTS + BT_STRAINS + BT_CHEMS], n = stock_list(c, ids);
    h->page = TS_PAGE_SETTINGS;
    long long value = 0;
    for (int k = 0; k < BT_PRODUCTS; ++k) value += bt_stock_total(c, k) * bt_product_value(k);
    row(h, T(c, "Lagerbestand", "Stock"), bt_cr(c, value), 2);
    if (!n) {
        row(h, T(c, "Alles leer", "All empty"), "", 2);
        snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Kauf eine Immobilie und fang an.", "Buy a property and get started."));
        return;
    }
    int base = h->row_count, sel = c->v_sel % n, first = ts_scroll_first(n, sel, 8 - base);
    for (int i = first; i < n && h->row_count < 8; ++i) {
        int id = ids[i];
        long long t = 0;
        for (int p = 0; p < BT_PROPS; ++p) t += held(c, id, p);
        if (id < BT_PRODUCTS) snprintf(a, sizeof(a), "%s", bt_product_name(c, id)), bt_amount_text(id, t, c->german, b, sizeof(b));
        else if (id < BT_PRODUCTS + BT_STRAINS) snprintf(a, sizeof(a), "%s %s", T(c, "Samen", "Seeds"), bt_strains[id - BT_PRODUCTS].name), snprintf(b, sizeof(b), "%lld", t);
        else {
            const BtChem *e = &bt_chems[id - BT_PRODUCTS - BT_STRAINS];
            snprintf(a, sizeof(a), "%s %s", e->sym, c->german ? e->de : e->en), snprintf(b, sizeof(b), "%lld %s", t, T(c, "Atome", "atoms"));
        }
        row(h, a, b, 0);
    }
    h->row_selected = base + sel - first;
    size_t k = 0;
    int id = ids[sel];
    for (int p = 0; p < BT_PROPS && k + 60 < sizeof(h->info); ++p) {
        long long v = held(c, id, p);
        if (!v) continue;
        char amt[32];
        if (id < BT_PRODUCTS) bt_amount_text(id, v, c->german, amt, sizeof(amt));
        else snprintf(amt, sizeof(amt), "%lld", v);
        k += (size_t)snprintf(h->info + k, sizeof(h->info) - k, "%s%s: %s%s", k ? "\n" : "", bt_prop_defs[p].name, amt,
                              c->raid_prop == p ? T(c, "  \xE2\x9A\xA0 RAZZIA DROHT!", "  \xE2\x9A\xA0 RAID COMING!") : "");
    }
    snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Enter: zum Ort mit dem meisten Bestand (umlagern, verkaufen).", "Enter: to the place holding the most (move, sell)."));
}

void bt_stock_nav_next(BtCore *c, int dir);
void bt_stock_nav_next(BtCore *c, int dir) {
    int ids[BT_PRODUCTS + BT_STRAINS + BT_CHEMS], n = stock_list(c, ids);
    if (n) c->v_sel = (c->v_sel % n + n + dir) % n;
}
void bt_stock_nav_accept(BtCore *c);
void bt_stock_nav_accept(BtCore *c) {
    int ids[BT_PRODUCTS + BT_STRAINS + BT_CHEMS], n = stock_list(c, ids);
    if (!n) return;
    int id = ids[c->v_sel % n], best = -1;
    long long bv = 0;
    for (int p = 0; p < BT_PROPS; ++p)
        if (held(c, id, p) > bv) bv = held(c, id, p), best = p;
    if (best < 0) return;
    c->emp_prop = best, c->emp_sel = 0, c->emp_pick = 0, c->sel = best;
}

/* ------------------------------------------------------------------ the garage: odometer and telemetry */

static int odo_order(const BtCore *c, int *order) {
    int n = 0;
    for (int i = 0; i < c->odo_n; ++i) order[n++] = i;
    for (int i = 1; i < n; ++i)
        for (int k = i; k > 0 && c->odo[order[k]].metres > c->odo[order[k - 1]].metres; --k) {
            int t = order[k];
            order[k] = order[k - 1], order[k - 1] = t;
        }
    return n;
}

static void car_label(const BtCore *c, int i, char *out, size_t size) { bt_car_label(c->odo[i].media, out, size); }

static void garage_hud2(const BtCore *c, TsHud *h, int view, int item) {
    char a[96], b[64], txt[700];
    int order[BT_ODO], n = odo_order(c, order);
    if (view == 1 && item >= 0 && item < c->odo_n) {
        int i = item;
        const BtTele *s = &c->tele[i];
        h->page = TS_PAGE_SETTINGS;
        car_label(c, i, a, sizeof(a));
        int id = bt_car_id(c, c->odo[i].media);
        if (id > 0 && id < 90000) snprintf(b, sizeof(b), "ID %d", id);
        else snprintf(b, sizeof(b), "%s", T(c, "ID ?", "ID ?"));
        bt_utf8_trim(a);
        row(h, "", b, 2);
        row(h, a, "", 2);
        bt_odo_text(c, c->odo[i].metres, b, sizeof(b));
        char t1[16], t2[16];
        bt_time(t1, sizeof(t1), s->drive_s);
        bt_time(t2, sizeof(t2), s->total_s);
        snprintf(a, sizeof(a), "%s %s / %s %s", T(c, "Fahrzeit", "Driving"), t1, T(c, "gesamt", "total"), t2);
        row(h, a, b, 2);
        float avg = s->drive_s > 1.0 ? (float)(c->odo[i].metres / s->drive_s * 3.6) : 0.0f;
        snprintf(a, sizeof(a), "Top %d %s \xC2\xB7 \xC3\x98 %d %s", bt_speed_shown(c, (int)(s->top + 0.5f)), bt_speed_unit(c), bt_speed_shown(c, (int)(avg + 0.5f)),
                 bt_speed_unit(c));
        snprintf(b, sizeof(b), "%d %s", s->segs, T(c, "Fahrten", "drives"));
        row(h, a, b, 2);
        snprintf(a, sizeof(a), "G %s %.2f \xC2\xB7 %s %.2f \xC2\xB7 %s %.2f", T(c, "quer", "lat"), (double)s->gt, T(c, "vor", "acc"), (double)s->gl,
                 T(c, "brems", "brake"), (double)s->gb);
        row(h, a, "", 2);
        bt_time(t1, sizeof(t1), s->dd);
        snprintf(a, sizeof(a), "Drift max %.0f\xC2\xB0 \xC2\xB7 %s %s", (double)s->dm, T(c, "über 15\xC2\xB0:", "over 15\xC2\xB0:"), t1);
        row(h, a, "", 2);
        /* the histogram as bars */
        float mx = 0.0f, sum = 0.0f;
        int best = 0;
        for (int k = 0; k < BT_HIST; ++k) {
            sum += s->hist[k];
            if (s->hist[k] > mx) mx = s->hist[k], best = k;
        }
        size_t k = (size_t)snprintf(txt, sizeof(txt), "%s\n", T(c, "Tempo-Verteilung (Fahrzeit je 20 km/h):", "Speed spread (driving time per 20 km/h):"));
        static const char *const bars[9] = {" ", "\xE2\x96\x81", "\xE2\x96\x82", "\xE2\x96\x83", "\xE2\x96\x84", "\xE2\x96\x85", "\xE2\x96\x86", "\xE2\x96\x87", "\xE2\x96\x88"};
        int last = 0;
        for (int q = 0; q < BT_HIST; ++q) if (s->hist[q] > 0.0f) last = q;
        for (int q = 0; q <= last && k + 8 < sizeof(txt); ++q) k += (size_t)snprintf(txt + k, sizeof(txt) - k, "%s", bars[mx > 0 ? (int)(s->hist[q] / mx * 8.0f + 0.5f) : 0]);
        if (sum > 0.0f)
            snprintf(txt + k, sizeof(txt) - k, "\n0 \xE2\x80\xA6 %d km/h \xC2\xB7 %s %d-%d km/h (%d %%)", (last + 1) * 20, T(c, "meist", "mostly"), best * 20, best * 20 + 20,
                     (int)(mx / sum * 100.0f + 0.5f));
        info(h, txt);
        snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Gezählt wie im FH2-Telemetrie-Tool. Die CSV-Dateien im Ordner telemetry kann es direkt lesen.",
                                                      "Counted like the FH2 telemetry tool. It reads the CSV files in the telemetry folder directly."));
        return;
    }
    h->page = TS_PAGE_SETTINGS;
    if (c->odo_i >= 0) {
        bt_odo_text(c, c->odo[c->odo_i].metres, b, sizeof(b));
        car_label(c, c->odo_i, a, sizeof(a));
        char line[96];
        snprintf(line, sizeof(line), "%s: %.60s", T(c, "Jetzt", "Now"), a);
        bt_utf8_trim(line);
        row(h, line, b, 2);
    } else row(h, T(c, "Kein Auto erkannt", "No car yet"), "", 2);
    double total = 0.0;
    for (int i = 0; i < c->odo_n; ++i) total += c->odo[i].metres;
    int base = h->row_count, sel = n ? c->v_sel % n : 0, first = ts_scroll_first(n, sel, 8 - base);
    for (int i = first; i < n && h->row_count < 8; ++i) {
        char lab[80];
        car_label(c, order[i], lab, sizeof(lab));
        snprintf(a, sizeof(a), "%s%s", order[i] == c->odo_i ? "\xE2\x96\xB6 " : "", lab);
        bt_utf8_trim(a);
        bt_odo_text(c, c->odo[order[i]].metres, b, sizeof(b));
        row(h, a, b, 0);
    }
    if (!n) row(h, T(c, "Noch nichts gefahren", "Nothing driven yet"), "", 2);
    else h->row_selected = base + sel - first;
    bt_odo_text(c, total, b, sizeof(b));
    snprintf(h->footer, sizeof(h->footer), "%s: %s \xC2\xB7 %d %s \xC2\xB7 %s", T(c, "Gesamt", "Total"), b, n, T(c, "Autos", "cars"),
             T(c, "Enter: Telemetrie des Autos", "Enter: the car's telemetry"));
}

static void garage_hud(const BtCore *c, TsHud *h) { garage_hud2(c, h, c->v_view, c->v_item); }
void bt_garage_tele(const BtCore *c, TsHud *h, int odo) { garage_hud2(c, h, 1, odo); }

/* ------------------------------------------------------------------ the tabs' keys */

static int v3_count(const BtCore *c) {
    switch (c->tab) {
    case BT_TAB_GOODS: return c->v_view == 0 ? lex_count() : c->v_view == 3 ? BT_CHEMS : 1;
    case BT_TAB_SHOP:
        if (c->v_view == 0) return 1 + BT_ITEM_CATS;
        if (c->v_view == 2) return BT_BOOK_PAGES;
        if (c->v_item == 0) return BT_UPGRADES;
        {
            int ids[BT_ITEMS];
            return cat_items(c->v_item - 1, ids);
        }
    case BT_TAB_GARAGE: return c->v_view == 0 ? c->odo_n : 1;
    default: return 1;
    }
}

void bt_v3_next(BtCore *c, int dir) {
    int n = v3_count(c);
    if (n > 0) c->v_sel = (c->v_sel % n + n + dir) % n;
}

int bt_v3_back(BtCore *c) {
    if (c->v_view == 0) return 0;
    if (c->tab == BT_TAB_GOODS && c->v_view == 4) {
        c->v_view = 3, c->v_sel = c->v_item;
        return 1;
    }
    if (c->tab == BT_TAB_SHOP && c->v_view == 2) {
        c->v_view = 1, c->v_item = c->shop_back_cat, c->v_sel = c->shop_back_sel;
        return 1;
    }
    if (c->tab == BT_TAB_GOODS) c->v_sel = c->v_view == 3 ? 0 : c->v_view == 1 ? 1 + c->v_item : 1 + BT_DRUGS + c->v_item;
    else if (c->tab == BT_TAB_SHOP) c->v_sel = c->v_item;
    else if (c->tab == BT_TAB_GARAGE) {
        int order[BT_ODO], n = odo_order(c, order);
        c->v_sel = 0;
        for (int i = 0; i < n; ++i)
            if (order[i] == c->v_item) c->v_sel = i;
    }
    c->v_view = 0;
    return 1;
}

void bt_v3_accept(BtCore *c) {
    int n = v3_count(c), sel = n ? c->v_sel % n : 0;
    switch (c->tab) {
    case BT_TAB_GOODS:
        if (c->v_view == 0) {
            if (sel == 0) c->v_view = 3, c->v_sel = 0;
            else if (sel - 1 < BT_DRUGS) c->v_view = 1, c->v_item = sel - 1, c->v_sel = 0;
            else if (sel - 1 < BT_PRODUCTS) c->v_view = 2, c->v_item = sel - 1 - BT_DRUGS, c->v_sel = 0;
        } else if (c->v_view == 1) bt_consume(c, c->v_item);
        else if (c->v_view == 3) c->v_view = 4, c->v_item = sel;
        break;
    case BT_TAB_SHOP:
        if (c->v_view == 0) c->v_view = 1, c->v_item = sel, c->v_sel = 0;
        else if (c->v_view == 2) c->v_sel = (c->v_sel + 1) % BT_BOOK_PAGES; /* turn the page */
        else if (c->v_item == 0) bt_shop_buy(c, sel);
        else {
            int ids[BT_ITEMS], m = cat_items(c->v_item - 1, ids);
            if (!m) break;
            int it = ids[sel % m];
            if (bt_items[it].cat == BT_IC_BOOK && c->items[it]) { /* read it */
                c->shop_back_sel = sel, c->shop_back_cat = c->v_item;
                c->v_view = 2, c->v_item = it, c->v_sel = 0;
            } else bt_buy(c, BT_BUY_ITEM + it);
        }
        break;
    case BT_TAB_GARAGE:
        if (c->v_view == 0 && c->odo_n) {
            int order[BT_ODO];
            odo_order(c, order);
            c->v_view = 1, c->v_item = order[sel];
        }
        break;
    default: break;
    }
}

void bt_v3_hud(const BtCore *c, TsHud *h) {
    switch (c->tab) {
    case BT_TAB_GOODS: lexicon_hud(c, h); break;
    case BT_TAB_SHOP: shop_hud(c, h); break;
    case BT_TAB_GARAGE: garage_hud(c, h); break;
    default: break;
    }
}

/* ------------------------------------------------------------------ territories (the empire tab's last entry) */

static const char *who(const BtCore *c, int g) { return g == BT_GANGS ? T(c, "Du", "You") : g >= 0 && g < BT_GANGS ? bt_gangs[g].name : T(c, "niemand", "nobody"); }

int bt_gangs_items(const BtCore *c) { return c->v_view == 0 ? BT_TERRS + 1 : c->v_view == 2 ? 2 : 3; }

void bt_gangs_hud(const BtCore *c, TsHud *h) {
    char a[96], b[64], txt[700];
    h->page = TS_PAGE_SETTINGS;
    if (c->v_view == 2) { /* your own gang */
        snprintf(b, sizeof(b), "%d %s", c->crew_n, T(c, "Leute", "people"));
        row(h, T(c, "Deine Crew", "Your crew"), b, 2);
        snprintf(a, sizeof(a), "%s: %s", T(c, "Ausrüstung", "Equipment"),
                 c->crew_gear ? (c->german ? bt_crew_gear_de[c->crew_gear - 1] : bt_crew_gear_en[c->crew_gear - 1]) : T(c, "keine", "none"));
        snprintf(b, sizeof(b), "%s %.0f", T(c, "Stärke", "Strength"), (double)bt_crew_power(c));
        row(h, a, b, 2);
        int base = h->row_count;
        snprintf(a, sizeof(a), "%s (%d/%d)", T(c, "Mitglied anheuern", "Hire a member"), c->crew_n, BT_CREW_MAX);
        row(h, a, c->crew_n >= BT_CREW_MAX ? "MAX" : bt_cr(c, bt_crew_cost(c, BT_BUY_CREW)), 0);
        if (c->crew_gear < BT_CREW_GEAR) snprintf(a, sizeof(a), "%s: %s", T(c, "Ausrüsten", "Equip"), c->german ? bt_crew_gear_de[c->crew_gear] : bt_crew_gear_en[c->crew_gear]);
        else snprintf(a, sizeof(a), "%s", T(c, "Voll ausgerüstet", "Fully equipped"));
        row(h, a, c->crew_gear >= BT_CREW_GEAR ? "MAX" : bt_cr(c, bt_crew_cost(c, BT_BUY_CREWGEAR)), 0);
        h->row_selected = base + c->v_sel % 2;
        snprintf(h->info, sizeof(h->info), "%s", T(c, "Deine eigene Gang. Die Crew zeigt in deinen Revieren Präsenz (Einfluss steigt von selbst), wehrt Angriffe ab, "
                                                     "gewinnt Revierkämpfe öfter und hilft bei Überfällen. Stärke = Leute \xC3\x97 Ausrüstung.",
                                                     "Your own gang. The crew shows presence in your territories (influence grows by itself), fights off attacks, "
                                                     "wins turf wars more often and helps in ambushes. Strength = people \xC3\x97 equipment."));
        snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Ab Level 6. Ausrüstung ab 3 Leuten.", "From level 6. Equipment from 3 people."));
        return;
    }
    if (c->v_view == 1) {
        int t = c->v_item;
        row(h, "", c->german ? bt_terrs[t].de : bt_terrs[t].en, 2);
        snprintf(a, sizeof(a), "%s: %s", T(c, "Revier von", "Held by"), who(c, c->owner[t]));
        row(h, a, "", 2);
        for (int g = BT_GANGS; g >= 0 && h->row_count < 4; --g) {
            /* you first, then the strongest gangs */
            if (g != BT_GANGS) break;
            snprintf(b, sizeof(b), "%.0f %%", (double)c->infl[t][BT_GANGS]);
            row(h, T(c, "Dein Einfluss", "Your influence"), b, 2);
            row_meter(h, c->infl[t][BT_GANGS] / 100.0f, 0);
        }
        int top = -1;
        for (int g = 0; g < BT_GANGS; ++g)
            if (top < 0 || c->infl[t][g] > c->infl[t][top]) top = g;
        snprintf(a, sizeof(a), "%s (%s)", bt_gangs[top].name, bt_gangs[top].boss);
        snprintf(b, sizeof(b), "%.0f %%", (double)c->infl[t][top]);
        row(h, a, b, 2);
        int base = h->row_count;
        snprintf(b, sizeof(b), "%s \xC2\xB7 %d %%", bt_cr(c, bt_war_cost(c, t)), (int)(bt_war_chance(c, t) * 100.0f + 0.5f));
        row(h, c->war_terr == t ? T(c, "Revierkampf läuft ...", "Turf war running ...") : T(c, "Revierkampf starten", "Start a turf war"), b, 0);
        snprintf(a, sizeof(a), "%s (%d/%d)", T(c, "Leute stationieren", "Station people"), c->guards[t], BT_GUARDS_MAX);
        row(h, a, c->guards[t] >= BT_GUARDS_MAX ? "MAX" : bt_cr(c, bt_guard_cost(c, t)), 0);
        if (c->t < c->truce_until) {
            char tm[16];
            bt_time(tm, sizeof(tm), c->truce_until - c->t);
            snprintf(b, sizeof(b), "%s %s", T(c, "noch", "for"), tm);
        } else snprintf(b, sizeof(b), "%s", bt_cr(c, bt_bribe_cost(c, BT_BUY_TRUCE)));
        row(h, T(c, "Waffenstillstand (alle Gangs)", "Truce (all gangs)"), b, 0);
        h->row_selected = base + c->v_sel % 3;
        size_t k = (size_t)snprintf(txt, sizeof(txt), "%s\n", T(c, "Einfluss:", "Influence:"));
        for (int g = 0; g <= BT_GANGS && k + 40 < sizeof(txt); ++g)
            k += (size_t)snprintf(txt + k, sizeof(txt) - k, "%s %.0f %%%s", who(c, g), (double)c->infl[t][g], g < BT_GANGS ? " \xC2\xB7 " : "");
        snprintf(txt + k, sizeof(txt) - k, "%s",
                 T(c, "\nVerkaufen erhöht deinen Einfluss hier. Über 50 % gehört dir das Revier: +15 % auf Verkäufe, Schutzgeld, weniger Heat. "
                      "Gangs greifen an, Leute vor Ort halten dagegen.",
                   "\nSelling raises your influence here. Over 50 % it is yours: +15 % on sales, protection money, less heat. "
                   "Gangs attack, people on site hold them off."));
        info(h, txt);
        static const char *const de[3] = {"Bezahlte Kämpfer rücken ein. Gewinnen: +30 % Einfluss. Verlieren: Fahndung und Leute weg.",
                                          "Leute halten Angriffe ab, verbessern Revierkämpfe und Schutzgeld.",
                                          "20 Minuten keine Angriffe und keine Überfälle, überall."};
        static const char *const en[3] = {"Paid fighters move in. Win: +30 % influence. Lose: wanted level and people gone.",
                                          "People hold off attacks, improve turf wars and protection money.", "20 minutes without attacks or ambushes, everywhere."};
        snprintf(h->footer, sizeof(h->footer), "%s", c->german ? de[c->v_sel % 3] : en[c->v_sel % 3]);
        return;
    }
    snprintf(b, sizeof(b), "%d/%d %s", bt_terrs_owned(c), BT_TERRS, T(c, "deine", "yours"));
    row(h, T(c, "Reviere & Gangs", "Territories & gangs"), b, 2);
    int base = h->row_count, sel = c->v_sel % (BT_TERRS + 1), first = ts_scroll_first(BT_TERRS + 1, sel, 8 - base);
    for (int r = first; r < BT_TERRS + 1 && h->row_count < 8; ++r) {
        if (r == 0) {
            snprintf(b, sizeof(b), "%d %s \xE2\x80\xBA", c->crew_n, T(c, "Leute", "people"));
            row(h, T(c, "\xF0\x9F\x91\x8A Deine Crew", "\xF0\x9F\x91\x8A Your crew"), b, 0);
            continue;
        }
        int t = r - 1;
        int o = c->owner[t];
        snprintf(a, sizeof(a), "%s%s%s", o == BT_GANGS ? "\xE2\x98\x85 " : "", c->german ? bt_terrs[t].de : bt_terrs[t].en,
                 c->free_terr == t && c->t < c->free_until && bt_has(c, BT_UP_RADIO) ? T(c, " \xC2\xB7 polizeifrei", " \xC2\xB7 police-free") : "");
        snprintf(b, sizeof(b), "%.0f %% \xC2\xB7 %.14s", (double)c->infl[t][BT_GANGS], o == BT_GANGS ? T(c, "deins", "yours") : who(c, o));
        bt_utf8_trim(b);
        row(h, a, b, 0);
        row_meter(h, c->infl[t][BT_GANGS] / 100.0f, 0);
    }
    h->row_selected = base + sel - first;
    if (sel == 0) {
        snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Bau deine eigene Gang auf und rüste sie aus.", "Build up your own gang and equip it."));
        return;
    }
    int o = c->owner[sel - 1];
    if (o >= 0 && o < BT_GANGS) snprintf(h->footer, sizeof(h->footer), "%s: %s \xC2\xB7 %s", T(c, "Boss", "Boss"), bt_gangs[o].boss, T(c, "Enter: Revier", "Enter: territory"));
    else snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Dein Revier. Halte es mit Leuten vor Ort.", "Your territory. Hold it with people on site."));
}

void bt_gangs_nav_next(BtCore *c, int dir);
void bt_gangs_nav_next(BtCore *c, int dir) {
    int n = bt_gangs_items(c);
    c->v_sel = (c->v_sel % n + n + dir) % n;
}
void bt_gangs_nav_accept(BtCore *c);
void bt_gangs_nav_accept(BtCore *c) {
    if (c->v_view == 0) {
        int sel = c->v_sel % (BT_TERRS + 1);
        if (sel == 0) c->v_view = 2, c->v_sel = 0;
        else c->v_item = sel - 1, c->v_view = 1, c->v_sel = 0;
        return;
    }
    if (c->v_view == 2) {
        bt_buy(c, c->v_sel % 2 ? BT_BUY_CREWGEAR : BT_BUY_CREW);
        return;
    }
    int t = c->v_item, s = c->v_sel % 3;
    if (s == 0) bt_buy(c, BT_BUY_WAR + t);
    else if (s == 1) bt_buy(c, BT_BUY_GUARDS + t);
    else if (c->t >= c->truce_until) bt_buy(c, BT_BUY_TRUCE);
}
int bt_gangs_nav_back(BtCore *c);
int bt_gangs_nav_back(BtCore *c) {
    if (c->v_view == 1) {
        c->v_view = 0, c->v_sel = c->v_item + 1;
        return 1;
    }
    if (c->v_view == 2) {
        c->v_view = 0, c->v_sel = 0;
        return 1;
    }
    return 0;
}

/* ------------------------------------------------------------------ the profile's 3.0 pages (views 4..9) */

int bt_prof3_items(const BtCore *c, int view) {
    switch (view) {
    case 4: return BT_STATS + 1;
    case 5: return BT_ACHS;
    case 6: return BT_DAILY;
    case 7: return c->log_n > 0 ? c->log_n : 1;
    case 8: return BT_ST_N + 8;
    case 9: return 1;
    default: return 1;
    }
}

void bt_prof3_accept(BtCore *c, int view, int sel) {
    if (view == 4) {
        if (sel < BT_STATS) bt_stat_raise(c, sel);
        else bt_buy(c, BT_BUY_RESPEC);
    } else if (view == 9) bt_buy(c, BT_BUY_CLINIC);
    else if (view == 7 && c->log_n) c->log_map = !c->log_map;
}

static const BtLog *log_at(const BtCore *c, int i) { /* 0 = the newest */
    if (i < 0 || i >= c->log_n) return NULL;
    return &c->log[(c->log_head - 1 - i + 2 * BT_LOG) % BT_LOG];
}

static void clock_text(long long secs, int with_date, char *out, size_t size) {
    if (secs <= 0) {
        snprintf(out, size, "--:--");
        return;
    }
    long long days = secs / 86400, rem = secs % 86400;
    long long z = days + 719468, era = z / 146097;
    unsigned doe = (unsigned)(z - era * 146097), yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100), mp = (5 * doy + 2) / 153;
    int d = (int)(doy - (153 * mp + 2) / 5 + 1), m = (int)(mp < 10 ? mp + 3 : mp - 9);
    if (with_date) snprintf(out, size, "%02d.%02d. %02d:%02d", d, m, (int)(rem / 3600), (int)(rem % 3600 / 60));
    else snprintf(out, size, "%02d:%02d", (int)(rem / 3600), (int)(rem % 3600 / 60));
}

static void career_row(const BtCore *c, int i, char *a, size_t as, char *b, size_t bs) {
    switch (i) {
    case 0: snprintf(a, as, "%s", T(c, "Lieferungen", "Deliveries")), snprintf(b, bs, "%d", c->deliveries); break;
    case 1: snprintf(a, as, "%s", T(c, "Verdient", "Earned")), snprintf(b, bs, "%s", bt_cr(c, c->earned)); break;
    case 2: snprintf(a, as, "%s", T(c, "Erwischt", "Busted")), snprintf(b, bs, "%d", c->busts); break;
    case 3: snprintf(a, as, "%s", T(c, "Entkommen", "Escaped")), snprintf(b, bs, "%d", c->escapes); break;
    case 4: snprintf(a, as, "%s", T(c, "Unsichtbare Fahrten", "Ghost runs")), snprintf(b, bs, "%d", c->clean_runs); break;
    case 5: snprintf(a, as, "%s", T(c, "Beste Serie", "Best streak")), snprintf(b, bs, "%d", c->best_streak); break;
    case 6: snprintf(a, as, "%s", T(c, "Bester Deal", "Best deal")), snprintf(b, bs, "%s", bt_cr(c, c->best_pay)); break;
    default: snprintf(a, as, "%s", T(c, "Gefahren", "Driven")), bt_km(c, b, bs, (float)(c->km_total * 1000.0)); break;
    }
}

void bt_prof3_hud(const BtCore *c, TsHud *h, int view) {
    char a[96], b[64], txt[700];
    int n = bt_prof3_items(c, view), sel = c->prof_sel % (n > 0 ? n : 1);
    h->page = TS_PAGE_SETTINGS;
    if (view == 4) {
        snprintf(b, sizeof(b), "%d %s", bt_stat_points(c), T(c, "Punkte frei", "points free"));
        row(h, T(c, "Attribute", "Attributes"), b, 2);
        int base = h->row_count, first = ts_scroll_first(n, sel, 8 - base);
        for (int i = first; i < n && h->row_count < 8; ++i) {
            if (i == BT_STATS) {
                row(h, T(c, "Coach: alle Punkte neu verteilen", "Coach: hand out all points anew"), bt_cr(c, bt_bribe_cost(c, BT_BUY_RESPEC)), 0);
                continue;
            }
            int eff = bt_stat(c, i), base_pts = c->stats[i];
            if (eff != base_pts) snprintf(b, sizeof(b), "%d (%+d)", base_pts, eff - base_pts);
            else snprintf(b, sizeof(b), "%d/%d", base_pts, BT_STAT_MAX);
            row(h, bt_stat_name(c, i), b, 0);
            row_meter(h, (float)base_pts / (float)BT_STAT_MAX, 0);
        }
        h->row_selected = base + sel - first;
        snprintf(h->footer, sizeof(h->footer), "%s", sel < BT_STATS ? bt_stat_what(c, sel) : T(c, "Alle verteilten Punkte kommen zurück.", "Every point handed out comes back."));
        char tr[96], txt2[600];
        bt_car_traits_text(c, tr, sizeof(tr));
        snprintf(txt2, sizeof(txt2), T(c, "Heat steigt \xC3\x97%.2f \xC2\xB7 sinkt \xC3\x97%.2f (Tarnung, Nerven, Auto, Dinge, Schwierigkeit).\nDein Auto: %s.\n"
                                          "2 Punkte pro Level, dazu Erfolge und Tagesziele. Klammern: Dinge, Auto, Rausch.",
                                          "Heat rises \xC3\x97%.2f \xC2\xB7 falls \xC3\x97%.2f (stealth, nerves, car, things, difficulty).\nYour car: %s.\n"
                                          "2 points per level, plus achievements and daily goals. Brackets: things, car, highs."),
                 (double)bt_heat_rise(c), (double)bt_heat_fall(c), tr);
        info(h, txt2);
        return;
    }
    if (view == 5) {
        int have = 0;
        for (int i = 0; i < BT_ACHS; ++i) have += bt_ach_have(c, i);
        snprintf(b, sizeof(b), "%d/%d", have, BT_ACHS);
        row(h, T(c, "Erfolge", "Achievements"), b, 2);
        int base = h->row_count, first = ts_scroll_first(n, sel, 8 - base);
        for (int i = first; i < n && h->row_count < 8; ++i) {
            bt_ach_progress(c, i, b, sizeof(b));
            snprintf(a, sizeof(a), "%s%s", bt_ach_have(c, i) ? "\xE2\x98\x85 " : "", c->german ? bt_achs[i].de : bt_achs[i].en);
            row(h, a, b, bt_ach_have(c, i) ? 0 : 2);
        }
        h->row_selected = base + sel - first;
        snprintf(h->footer, sizeof(h->footer), "%s \xC2\xB7 +%d XP%s", c->german ? bt_achs[sel].what_de : bt_achs[sel].what_en, bt_achs[sel].xp,
                 bt_achs[sel].points ? T(c, " \xC2\xB7 +Stat-Punkte", " \xC2\xB7 +stat points") : "");
        return;
    }
    if (view == 6) {
        snprintf(b, sizeof(b), "%s %d (%s %d)", T(c, "Serie", "Streak"), c->daily_streak, T(c, "beste", "best"), c->daily_best);
        row(h, T(c, "Tagesziele", "Daily goals"), b, 2);
        int base = h->row_count;
        for (int i = 0; i < BT_DAILY; ++i) {
            char g[96];
            bt_daily_text(c, i, g, sizeof(g));
            snprintf(a, sizeof(a), "%s%.80s", c->daily_done >> i & 1 ? "\xE2\x9C\x93 " : "", g);
            bt_utf8_trim(a);
            int have = c->daily_have[i] < c->daily_goal[i] ? c->daily_have[i] : c->daily_goal[i];
            if (c->daily_kind[i] == BT_D_EARN) snprintf(b, sizeof(b), "%d %%", c->daily_goal[i] ? (int)((long long)have * 100 / c->daily_goal[i]) : 0);
            else snprintf(b, sizeof(b), "%d/%d", have, c->daily_goal[i]);
            row(h, a, b, 0);
            row_meter(h, c->daily_goal[i] ? (float)have / (float)c->daily_goal[i] : 0.0f, 1);
        }
        h->row_selected = base + sel;
        snprintf(h->footer, sizeof(h->footer), "%s", c->now > 0 ? T(c, "Je Ziel XP und Credits. Alle drei: +1 Stat-Punkt. Neue Ziele um Mitternacht.",
                                                                    "XP and credits per goal. All three: +1 stat point. New goals at midnight.")
                                                                 : T(c, "Die Uhr des PCs ist noch nicht bekannt.", "The PC's clock isn't known yet."));
        return;
    }
    if (view == 7 && c->log_map && c->log_n) { /* the selected job's route on the map */
        const BtLog *l = log_at(c, sel);
        h->page = TS_PAGE_MAP;
        h->map_on = 1, h->map_keys = TS_MAPKEYS_TAB;
        float x0 = 1e9f, x1 = -1e9f, z0 = 1e9f, z1 = -1e9f;
        for (int i = 0; i < l->rn && h->map_pin_count < TS_MAP_PINS - 2; ++i) {
            TsMapPin *m = &h->map_pin[h->map_pin_count++];
            memset(m, 0, sizeof(*m));
            m->x = l->rx[i], m->z = l->rz[i];
            m->kind = TS_PIN_STOP_DONE, m->route = i ? TS_ROUTE_MAIN : TS_ROUTE_START;
            x0 = m->x < x0 ? m->x : x0, x1 = m->x > x1 ? m->x : x1, z0 = m->z < z0 ? m->z : z0, z1 = m->z > z1 ? m->z : z1;
        }
        const int ends[2] = {l->pickup, l->dest};
        for (int k = 0; k < 2 && h->map_pin_count < TS_MAP_PINS; ++k) {
            if (ends[k] < 0 || ends[k] >= (int)ts_place_count) continue;
            TsMapPin *m = &h->map_pin[h->map_pin_count++];
            memset(m, 0, sizeof(*m));
            m->x = ts_places[ends[k]].pos[0], m->z = ts_places[ends[k]].pos[2];
            m->kind = k ? TS_PIN_DEST : TS_PIN_PICKUP;
            snprintf(m->label, sizeof(m->label), "%.31s", bt_place(c, ends[k]));
            bt_utf8_trim(m->label);
            x0 = m->x < x0 ? m->x : x0, x1 = m->x > x1 ? m->x : x1, z0 = m->z < z0 ? m->z : z0, z1 = m->z > z1 ? m->z : z1;
        }
        if (x1 >= x0) h->map_x = (x0 + x1) / 2, h->map_z = (z0 + z1) / 2, h->map_w = (x1 - x0) * 1.3f + 600.0f, h->map_h = (z1 - z0) * 1.3f + 600.0f;
        char when[24], km[24];
        clock_text(l->when, 1, when, sizeof(when));
        bt_km(c, km, sizeof(km), l->metres);
        row(h, when, km, 2);
        snprintf(h->footer, sizeof(h->footer), "%s \xE2\x86\x92 %s \xC2\xB7 %s", bt_place(c, l->pickup), bt_place(c, l->dest), T(c, "Enter: zurück zur Liste", "Enter: back to the list"));
        return;
    }
    if (view == 7) {
        snprintf(b, sizeof(b), "%d %s", c->log_n, T(c, "Einträge", "entries"));
        row(h, T(c, "Logbuch", "Logbook"), b, 2);
        if (!c->log_n) {
            row(h, T(c, "Noch keine Aufträge", "No jobs yet"), "", 2);
            snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Jeder Auftrag landet hier und in BlowTaxi-Logbuch.csv.", "Every job lands here and in BlowTaxi-Logbook.csv."));
            return;
        }
        int base = h->row_count, first = ts_scroll_first(n, sel, 8 - base);
        static const char *const res_de[5] = {"\xE2\x9C\x93", "\xC2\xBD", "\xE2\x9C\x97 erwischt", "abgebr.", "zu spät"};
        static const char *const res_en[5] = {"\xE2\x9C\x93", "\xC2\xBD", "\xE2\x9C\x97 busted", "cancel", "late"};
        for (int i = first; i < n && h->row_count < 8; ++i) {
            const BtLog *l = log_at(c, i);
            char when[24], g[32];
            clock_text(l->when, 1, when, sizeof(when));
            if (l->product >= 0) bt_amount_text(l->product, l->amount, c->german, g, sizeof(g));
            else snprintf(g, sizeof(g), "%d", l->amount);
            snprintf(a, sizeof(a), "%s %s %.30s", when, g, l->product >= 0 ? bt_product_name(c, l->product) : l->product <= -10 ? bt_legal_goods_name(c, -10 - l->product, 1) : l->product == -2 ? T(c, "Samen", "seeds") : T(c, "Chemie", "chemicals"));
            bt_utf8_trim(a);
            if (l->pay > 0) snprintf(b, sizeof(b), "%s %s", c->german ? res_de[l->result % 5] : res_en[l->result % 5], bt_cr(c, l->pay));
            else snprintf(b, sizeof(b), "%s", c->german ? res_de[l->result % 5] : res_en[l->result % 5]);
            row(h, a, b, l->result >= BT_LOG_BUSTED ? 2 : 0);
        }
        h->row_selected = base + sel - first;
        const BtLog *l = log_at(c, sel);
        char p1[16], p2[16], km[24], tm[16];
        clock_text(l->picked, 0, p1, sizeof(p1));
        clock_text(l->when, 0, p2, sizeof(p2));
        bt_km(c, km, sizeof(km), l->metres);
        bt_time(tm, sizeof(tm), l->secs);
        snprintf(txt, sizeof(txt), "%s: %s %s %s\n%s: %s %s %s\n%s %s \xC2\xB7 %s %s \xC2\xB7 Top %d %s \xC2\xB7 Heat %d %% \xC2\xB7 %s %d %%\n%s \xC2\xB7 +%d XP \xC2\xB7 %s",
                 T(c, "Abgeholt", "Picked up"), p1, T(c, "in", "at"), bt_place(c, l->pickup), T(c, "Abgegeben", "Delivered"), p2, T(c, "in", "at"), bt_place(c, l->dest),
                 km, T(c, "gefahren", "driven"), tm, T(c, "gesamt", "total"), bt_speed_shown(c, (int)l->top_kmh), bt_speed_unit(c), (int)l->heat_max,
                 T(c, "Qualität", "quality"), l->quality, bt_kind_name(c, l->kind), l->xp, l->car);
        info(h, txt);
        snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Enter: gefahrene Route auf der Karte. Alles auch in BlowTaxi-Logbuch.csv.", "Enter: the route driven on the map. Everything also in BlowTaxi-Logbook.csv."));
        return;
    }
    if (view == 8) {
        snprintf(b, sizeof(b), "%d %s", c->deliveries, T(c, "Deals", "deals"));
        row(h, T(c, "Statistiken", "Statistics"), b, 2);
        int base = h->row_count, first = ts_scroll_first(n, sel, 8 - base);
        for (int i = first; i < n && h->row_count < 8; ++i) {
            if (i < 8) career_row(c, i, a, sizeof(a), b, sizeof(b));
            else snprintf(a, sizeof(a), "%s", bt_stat_label(c, i - 8)), bt_stat_value(c, i - 8, b, sizeof(b));
            row(h, a, b, 0);
        }
        h->row_selected = base + sel - first;
        /* the favourite hour and day, the best drugs */
        int bh = 0, bd = 0, d1 = -1, d2 = -1, d3 = -1;
        for (int i = 1; i < 24; ++i) if (c->hours[i] > c->hours[bh]) bh = i;
        for (int i = 1; i < 7; ++i) if (c->days[i] > c->days[bd]) bd = i;
        for (int d = 0; d < BT_DRUGS; ++d) {
            if (!c->drug_cr[d]) continue;
            if (d1 < 0 || c->drug_cr[d] > c->drug_cr[d1]) d3 = d2, d2 = d1, d1 = d;
            else if (d2 < 0 || c->drug_cr[d] > c->drug_cr[d2]) d3 = d2, d2 = d;
            else if (d3 < 0 || c->drug_cr[d] > c->drug_cr[d3]) d3 = d;
        }
        static const char *const wd_de[7] = {"Montag", "Dienstag", "Mittwoch", "Donnerstag", "Freitag", "Samstag", "Sonntag"};
        static const char *const wd_en[7] = {"Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"};
        size_t k = (size_t)snprintf(txt, sizeof(txt), "%s %02d-%02d %s \xC2\xB7 %s %s\n%s ", T(c, "Lieblingszeit", "Favourite time"), bh, (bh + 1) % 24,
                                    T(c, "Uhr", "h"), T(c, "Lieblingstag", "favourite day"), c->german ? wd_de[bd] : wd_en[bd], T(c, "Top-Ware:", "Top goods:"));
        int tops[3] = {d1, d2, d3};
        for (int i = 0; i < 3 && k + 60 < sizeof(txt); ++i)
            if (tops[i] >= 0) k += (size_t)snprintf(txt + k, sizeof(txt) - k, "%s%s %s", i ? ", " : "", bt_drug_name(c, tops[i]), bt_cr(c, c->drug_cr[tops[i]]));
        static const char *const bars[9] = {" ", "\xE2\x96\x81", "\xE2\x96\x82", "\xE2\x96\x83", "\xE2\x96\x84", "\xE2\x96\x85", "\xE2\x96\x86", "\xE2\x96\x87", "\xE2\x96\x88"};
        unsigned mx = 1;
        for (int i = 0; i < 24; ++i) mx = c->hours[i] > mx ? c->hours[i] : mx;
        k += (size_t)snprintf(txt + k, sizeof(txt) - k, "\n%s 0-24: ", T(c, "Lieferungen je Stunde", "Deliveries per hour"));
        for (int i = 0; i < 24 && k + 4 < sizeof(txt); ++i) k += (size_t)snprintf(txt + k, sizeof(txt) - k, "%s", bars[c->hours[i] * 8 / mx]);
        info(h, txt);
        snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Alles wird gespeichert.", "Everything is saved."));
        return;
    }
    /* view 9: the body */
    row(h, T(c, "Körper & Rausch", "Body & high"), T(c, "Körper & Rausch", "Body & high"), 2);
    if (c->high_drug >= 0 && c->t < c->high_until) {
        char tm[16];
        bt_time(tm, sizeof(tm), c->high_until - c->t);
        snprintf(a, sizeof(a), "%s \xC3\x97%.0f", bt_drug_name(c, c->high_drug), (double)c->high_units);
        snprintf(b, sizeof(b), "%s %s", T(c, "noch", "for"), tm);
    } else if (c->high_drug >= 0 && c->t < c->come_until) {
        snprintf(a, sizeof(a), "%s", T(c, "Kater / Comedown", "Comedown"));
        bt_time(b, sizeof(b), c->come_until - c->t);
    } else snprintf(a, sizeof(a), "%s", T(c, "Nüchtern", "Sober")), b[0] = 0;
    row(h, a, b, 2);
    snprintf(b, sizeof(b), "%d %%", (int)(c->load + 0.5f));
    row(h, T(c, "Belastung", "Body load"), b, 2);
    row_meter(h, clampf(c->load / 100.0f, 0.0f, 1.0f), 1);
    snprintf(b, sizeof(b), "%d %%", (int)(c->craving + 0.5f));
    row(h, T(c, "Verlangen", "Craving"), b, 2);
    row_meter(h, c->craving / 100.0f, 1);
    int base = h->row_count;
    row(h, T(c, "Privatklinik (alles zurücksetzen)", "Private clinic (reset everything)"), bt_cr(c, bt_bribe_cost(c, BT_BUY_CLINIC)), 0);
    h->row_selected = base;
    snprintf(h->footer, sizeof(h->footer), "%s %d \xC2\xB7 %s %d", T(c, "Konsumiert", "Consumed"), (int)c->st[BT_ST_CONSUMED], T(c, "Zusammenbrüche", "Collapses"),
             (int)c->st[BT_ST_COLLAPSES]);
    info(h, T(c, "Konsum ist im Spiel eine Mechanik: kurz bessere oder schlechtere Werte, danach ein Tief, Toleranz und Verlangen. "
                 "Über 100 % Belastung: Notaufnahme. Im echten Leben gibt es keine Privatklinik-Taste. Hilfe: drugcom.de, 0221 89 20 31.",
               "Consuming is a game mechanic here: briefly better or worse attributes, then a low, tolerance and craving. "
               "Over 100 % load: the emergency room. Real life has no clinic button. Help: your local drug service."));
}

/* ------------------------------------------------------------------ the empire file's 3.0 lines (lowercase letters) */

void bt_v3_save(const BtCore *c, char *out, size_t cap, size_t *pn) {
    size_t n = *pn;
#define PUT(...)                                                                                                       \
    do {                                                                                                               \
        int w_ = snprintf(out + n, n < cap ? cap - n : 0, __VA_ARGS__);                                                \
        if (w_ > 0) n += (size_t)w_;                                                                                   \
    } while (0)
    PUT("a");
    for (int s = 0; s < BT_STATS; ++s) PUT(" %d", c->stats[s]);
    PUT(" %d\n", c->bonus_points);
    PUT("h %d %.2f %.0f %.0f %.2f %.2f %u\n", c->high_drug, (double)c->high_units, c->high_drug >= 0 ? c->high_until - c->t : 0.0,
        c->high_drug >= 0 ? c->come_until - c->t : 0.0, (double)c->load, (double)c->craving, c->el_bought);
    PUT("y");
    for (int d = 0; d < BT_DRUGS; ++d) PUT(" %d", (int)(c->tol[d] * 1000.0f + 0.5f));
    PUT("\n");
    PUT("I");
    for (int i = 0; i < BT_ITEMS; ++i)
        if (c->items[i]) PUT(" %d %d", i, c->items[i]);
    PUT("\n");
    PUT("z %u %d %d %d\n", c->story_done, c->crew_n, c->crew_gear, c->vip_met);
    for (int i = 0; i < BT_PROPS; ++i)
        if (c->props[i].lvl > 1) PUT("v %d %d\n", i, c->props[i].lvl);
    PUT("q %llx\n", (unsigned long long)c->achs);
    for (int t = 0; t < BT_TERRS; ++t)
        PUT("g %d %.2f %.2f %.2f %.2f %.2f %d %d\n", t, (double)c->infl[t][0], (double)c->infl[t][1], (double)c->infl[t][2], (double)c->infl[t][3],
            (double)c->infl[t][4], c->owner[t], c->guards[t]);
    PUT("w %.0f\n", c->truce_until > c->t ? c->truce_until - c->t : 0.0);
    for (int s = 0; s < BT_ST_N; ++s)
        if (c->st[s]) PUT("s %d %lld\n", s, c->st[s]);
    PUT("u");
    for (int i = 0; i < 24; ++i) PUT(" %u", c->hours[i]);
    for (int i = 0; i < 7; ++i) PUT(" %u", c->days[i]);
    PUT("\n");
    for (int d = 0; d < BT_DRUGS; ++d)
        if (c->drug_cr[d]) PUT("r %d %lld\n", d, c->drug_cr[d]);
    PUT("e %d %d %d %d", c->daily_day, c->daily_done, c->daily_streak, c->daily_best);
    for (int i = 0; i < BT_DAILY; ++i) PUT(" %d %d %d %d", c->daily_kind[i], c->daily_item[i], c->daily_goal[i], c->daily_have[i]);
    PUT("\n");
    for (int i = 0; i < c->odo_n; ++i) {
        const BtTele *s = &c->tele[i];
        if (s->total_s <= 0.0) continue;
        PUT("k %d %.1f %.1f %.1f %.3f %.3f %.3f %.1f %.1f %d", i, s->drive_s, s->total_s, (double)s->top, (double)s->gl, (double)s->gb, (double)s->gt, (double)s->dm,
            (double)s->dd, s->segs);
        for (int k = 0; k < BT_HIST; ++k) PUT(" %.0f", (double)s->hist[k]);
        PUT("\n");
    }
    for (int i = c->log_n - 1; i >= 0; --i) { /* the oldest first */
        const BtLog *l = log_at(c, i);
        PUT("l %lld %lld %d %d %d %d %d %d %.0f %.0f %.0f %.0f %d %d %u %u %u %s\n", l->when, l->picked, l->kind, l->mode, l->product, l->amount, l->pickup, l->dest,
            (double)l->metres, (double)l->secs, (double)l->top_kmh, (double)l->heat_max, l->pay, l->xp, l->result, l->drops, l->quality, l->car);
        if (l->rn) {
            PUT("x");
            for (int k = 0; k < l->rn; ++k) PUT(" %d %d", l->rx[k], l->rz[k]);
            PUT("\n");
        }
    }
#undef PUT
    if (cap) out[n < cap ? n : cap - 1] = 0;
    *pn = n < cap ? n : cap - 1;
}

int bt_v3_load_line(BtCore *c, const char *buf) {
    const char *q = buf + 1;
    char *next;
    switch (buf[0]) {
    case 'a':
        for (int s = 0; s < BT_STATS; ++s) {
            long v = strtol(q, &next, 10);
            if (next == q) return 1;
            c->stats[s] = (unsigned char)(v >= 0 && v <= BT_STAT_MAX ? v : 0), q = next;
        }
        c->bonus_points = (int)strtol(q, &next, 10);
        return 1;
    case 'h': {
        int d;
        double u, a, b, l, cr;
        unsigned el = 0;
        if (sscanf(buf, "h %d %lf %lf %lf %lf %lf %u", &d, &u, &a, &b, &l, &cr, &el) >= 6) {
            c->high_drug = d >= 0 && d < BT_DRUGS ? d : -1;
            c->high_units = (float)u;
            c->high_t0 = c->t;
            c->high_until = c->t + a, c->come_until = c->t + b;
            c->load = clampf((float)l, 0.0f, 150.0f), c->craving = clampf((float)cr, 0.0f, 100.0f);
            c->el_bought = el;
        }
        return 1;
    }
    case 'y':
        for (int d = 0; d < BT_DRUGS; ++d) {
            long v = strtol(q, &next, 10);
            if (next == q) break;
            c->tol[d] = clampf((float)v / 1000.0f, 0.0f, 0.9f), q = next;
        }
        return 1;
    case 'i':
        for (;;) {
            long v = strtol(q, &next, 10);
            if (next == q) break;
            if (v >= 0 && v < BT_ITEMS) c->items[v] = 1;
            q = next;
        }
        return 1;
    case 'I':
        for (;;) {
            long v = strtol(q, &next, 10);
            if (next == q) break;
            q = next;
            long lv = strtol(q, &next, 10);
            if (next == q) break;
            q = next;
            if (v >= 0 && v < BT_ITEMS) c->items[v] = (unsigned char)(lv < 1 ? 1 : lv > bt_items[v].maxlvl ? bt_items[v].maxlvl : lv);
        }
        return 1;
    case 'z': {
        unsigned sd;
        int a, b, d;
        if (sscanf(buf, "z %u %d %d %d", &sd, &a, &b, &d) == 4) {
            c->story_done = sd;
            c->crew_n = a >= 0 && a <= BT_CREW_MAX ? a : 0;
            c->crew_gear = b >= 0 && b <= BT_CREW_GEAR ? b : 0;
            c->vip_met = d >= 0 ? d : 0;
        }
        return 1;
    }
    case 'v': {
        int i, lv;
        if (sscanf(buf, "v %d %d", &i, &lv) == 2 && i >= 0 && i < BT_PROPS) c->props[i].lvl = lv >= 1 && lv <= BT_PROP_LVL_MAX ? lv : 1;
        return 1;
    }
    case 'x': { /* the route of the log entry just read */
        if (!c->log_n) return 1;
        BtLog *l = &c->log[(c->log_head - 1 + BT_LOG) % BT_LOG];
        l->rn = 0;
        for (int k = 0; k < 40; ++k) {
            long x = strtol(q, &next, 10);
            if (next == q) break;
            q = next;
            long z = strtol(q, &next, 10);
            if (next == q) break;
            q = next;
            l->rx[k] = (short)x, l->rz[k] = (short)z, l->rn = (unsigned char)(k + 1);
        }
        return 1;
    }
    case 'q': {
        unsigned long long v;
        if (sscanf(buf, "q %llx", &v) == 1) c->achs = v;
        return 1;
    }
    case 'g': {
        int t, o, g;
        double f[5];
        if (sscanf(buf, "g %d %lf %lf %lf %lf %lf %d %d", &t, &f[0], &f[1], &f[2], &f[3], &f[4], &o, &g) == 8 && t >= 0 && t < BT_TERRS) {
            for (int k = 0; k <= BT_GANGS; ++k) c->infl[t][k] = clampf((float)f[k], 0.0f, 100.0f);
            c->owner[t] = o >= -1 && o <= BT_GANGS ? o : -1;
            c->guards[t] = g >= 0 && g <= BT_GUARDS_MAX ? g : 0;
        }
        return 1;
    }
    case 'w': {
        double x;
        if (sscanf(buf, "w %lf", &x) == 1) c->truce_until = x > 0 ? c->t + x : 0.0;
        return 1;
    }
    case 's': {
        int s;
        long long v;
        if (sscanf(buf, "s %d %lld", &s, &v) == 2 && s >= 0 && s < BT_ST_N) c->st[s] = v;
        return 1;
    }
    case 'u':
        for (int i = 0; i < 31; ++i) {
            unsigned long v = strtoul(q, &next, 10);
            if (next == q) break;
            if (i < 24) c->hours[i] = (unsigned)v;
            else c->days[i - 24] = (unsigned)v;
            q = next;
        }
        return 1;
    case 'r': {
        int d;
        long long v;
        if (sscanf(buf, "r %d %lld", &d, &v) == 2 && d >= 0 && d < BT_DRUGS) c->drug_cr[d] = v;
        return 1;
    }
    case 'e': {
        int v[4 + 4 * BT_DAILY], k = 0;
        for (; k < 4 + 4 * BT_DAILY; ++k) {
            long x = strtol(q, &next, 10);
            if (next == q) break;
            v[k] = (int)x, q = next;
        }
        if (k == 4 + 4 * BT_DAILY) {
            c->daily_day = v[0], c->daily_done = v[1], c->daily_streak = v[2], c->daily_best = v[3];
            for (int i = 0; i < BT_DAILY; ++i) {
                c->daily_kind[i] = v[4 + 4 * i] >= 0 && v[4 + 4 * i] < BT_D_KINDS ? v[4 + 4 * i] : 0;
                c->daily_item[i] = v[5 + 4 * i] >= -1 && v[5 + 4 * i] < BT_DRUGS ? v[5 + 4 * i] : -1;
                c->daily_goal[i] = v[6 + 4 * i] > 0 ? v[6 + 4 * i] : 1;
                c->daily_have[i] = v[7 + 4 * i] >= 0 ? v[7 + 4 * i] : 0;
            }
        }
        return 1;
    }
    case 'k': {
        int i, segs;
        double dr, tot, top, gl, gb, gt, dm, dd;
        int used = 0;
        if (sscanf(buf, "k %d %lf %lf %lf %lf %lf %lf %lf %lf %d%n", &i, &dr, &tot, &top, &gl, &gb, &gt, &dm, &dd, &segs, &used) >= 10 && i >= 0 && i < BT_ODO) {
            BtTele *s = &c->tele[i];
            s->drive_s = dr, s->total_s = tot, s->top = (float)top, s->gl = (float)gl, s->gb = (float)gb, s->gt = (float)gt, s->dm = (float)dm, s->dd = (float)dd;
            s->segs = segs;
            q = buf + used;
            for (int k = 0; k < BT_HIST; ++k) {
                double v = strtod(q, &next);
                if (next == q) break;
                s->hist[k] = (float)v, q = next;
            }
        }
        return 1;
    }
    case 'l': {
        BtLog l;
        memset(&l, 0, sizeof(l));
        int pk, ds, res, dr, ql, used = 0;
        double m, sc, top, hm;
        if (sscanf(buf, "l %lld %lld %d %d %d %d %d %d %lf %lf %lf %lf %d %d %d %d %d %n", &l.when, &l.picked, &l.kind, &l.mode, &l.product, &l.amount, &pk, &ds, &m,
                   &sc, &top, &hm, &l.pay, &l.xp, &res, &dr, &ql, &used) >= 17) {
            l.pickup = (short)(pk >= 0 && pk < (int)ts_place_count ? pk : 0), l.dest = (short)(ds >= 0 && ds < (int)ts_place_count ? ds : 0);
            if (l.kind < 0 || l.kind >= BT_JOB_KINDS) l.kind = 0;
            if (bt_load_from_v3 && l.product >= BT_DRUGS_V3 && l.product < BT_DRUGS_V3 + BT_STRAINS_V3) l.product += BT_DRUGS - BT_DRUGS_V3; /* 4.0 */
            if (l.product >= BT_PRODUCTS || (l.product < -3 && (l.product > -10 || l.product <= -10 - BT_LEGAL_GOODS))) l.product = 0;
            l.metres = (float)m, l.secs = (float)sc, l.top_kmh = (float)top, l.heat_max = (float)hm;
            l.result = (unsigned char)(res % 5), l.drops = (unsigned char)dr, l.quality = (unsigned char)ql;
            if (used > 0) snprintf(l.car, sizeof(l.car), "%s", buf + used);
            c->log[c->log_head] = l;
            c->log_head = (c->log_head + 1) % BT_LOG;
            if (c->log_n < BT_LOG) c->log_n++;
        }
        return 1;
    }
    default: return 0;
    }
}
