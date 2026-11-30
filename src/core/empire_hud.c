/* Blow Taxi 2.0: the phone's Empire, Garage and Profile tabs (talents, connections, protection). */
#include "blow_internal.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static const char *kind_name(const BtCore *c, int kind) {
    static const char *const de[BT_PROP_KINDS] = {"Growshop", "Chemiehandel", "Farm", "Labor", "Lager"};
    static const char *const en[BT_PROP_KINDS] = {"Grow shop", "Chemical dealer", "Farm", "Lab", "Warehouse"};
    return c->german ? de[kind] : en[kind];
}

/* "2,3 / 8 kg" */
static void storage_text(const BtCore *c, int prop, char *out, size_t size) {
    char a[24], b[24];
    int used = bt_prop_used(c, prop), cap = used + bt_prop_free(c, prop);
    bt_grams_text(used, c->german, a, sizeof(a));
    bt_grams_text(cap, c->german, b, sizeof(b));
    snprintf(out, size, "%s / %s", a, b);
}

static void status_text(const BtCore *c, int i, char *out, size_t size) {
    const BtPropDef *d = &bt_prop_defs[i];
    const BtProp *p = &c->props[i];
    char tm[16];
    if (d->cost == 0) {
        snprintf(out, size, "%s", T(c, "offen", "open"));
    } else if (!p->owned) {
        if (c->level < d->level) snprintf(out, size, "%s %d", T(c, "ab Lvl", "Lvl"), d->level);
        else snprintf(out, size, "%s", bt_cr(c, d->cost));
    } else if (d->kind == BT_PROP_FARM && p->grow_plants > 0) {
        bt_time(tm, sizeof(tm), p->grow_end - c->t);
        snprintf(out, size, "%d\xC3\x97 %s", p->grow_plants, tm);
    } else if (d->kind == BT_PROP_LAB && p->lab_recipe >= 0) {
        bt_time(tm, sizeof(tm), p->lab_end - c->t);
        snprintf(out, size, "%s %s", bt_drug_name(c, bt_recipes[p->lab_recipe].product), tm);
    } else storage_text(c, i, out, size);
    bt_utf8_trim(out);
}

/* the biggest stocks at a place: "1,2 kg OG Kush, 400 g MDMA" */
static void stock_line(const BtCore *c, int prop, char *out, size_t size) {
    const BtProp *p = &c->props[prop];
    int used[2] = {-1, -1};
    out[0] = 0;
    for (int k = 0; k < 2; ++k) {
        long long best = 0;
        for (int i = 0; i < BT_PRODUCTS; ++i)
            if (i != used[0] && p->stock[i] > 0 && (long long)p->stock[i] * bt_product_value(i) > best) best = (long long)p->stock[i] * bt_product_value(i), used[k] = i;
    }
    size_t n = 0;
    for (int k = 0; k < 2; ++k) {
        if (used[k] < 0) continue;
        char a[24];
        bt_amount_text(used[k], p->stock[used[k]], c->german, a, sizeof(a));
        n += (size_t)snprintf(out + n, n < size ? size - n : 0, "%s%s %s", n ? ", " : "", a, bt_product_name(c, used[k]));
    }
    if (!out[0]) snprintf(out, size, "%s", T(c, "leer", "empty"));
    bt_utf8_trim(out);
}

static const char *action_label(const BtCore *c, int a) {
    switch (a) {
    case BT_A_BUY: return T(c, "Kaufen", "Buy");
    case BT_A_ORDER_SEEDS: return T(c, "Samen bestellen", "Order seeds");
    case BT_A_ORDER_CHEM: return T(c, "Einzelne Elemente bestellen", "Order single elements");
    case BT_A_SOW: return T(c, "Aussaat", "Sow");
    case BT_A_LAB: return T(c, "Charge kochen", "Cook a batch");
    case BT_A_MOVE: return T(c, "Ware umlagern", "Move goods");
    case BT_A_SELL: return T(c, "Ware verticken", "Sell goods");
    case BT_A_HIRE: return T(c, "Straßendealer anheuern", "Hire a street dealer");
    case BT_A_FIRE: return T(c, "Dealer entlassen", "Fire a dealer");
    case BT_A_COOK: return T(c, "Drogenkoch anheuern", "Hire a cook");
    case BT_A_ORDER_KIT: return T(c, "Bausatz für ein Rezept (alle Elemente)", "Kit for a recipe (every element)");
    case BT_A_UPGRADE: return T(c, "Ausbauen (nächste Stufe)", "Build up (next level)");
    default: return "";
    }
}

static void pick_rows(const BtCore *c, TsHud *h) {
    int ids[128], n = bt_emp_pick_list(c, ids), prop = c->emp_prop;
    const BtProp *p = &c->props[prop];
    char a[96], b[48];
    static const char *const q_de[9] = {"", "Welche Sorte?", "Welche Samen säen?", "Welches Element?", "Was kochen?", "Welche Ware?", "Wie viel?", "Wohin liefern?", "Bausatz für?"};
    static const char *const q_en[9] = {"", "Which strain?", "Which seeds to sow?", "Which element?", "What to cook?", "Which goods?", "How much?", "Deliver where?", "Kit for?"};
    row(h, c->german ? q_de[c->emp_pick] : q_en[c->emp_pick], bt_prop_defs[prop].name, 2);
    int base = h->row_count, sel = n ? c->emp_pick_sel % n : 0, first = ts_scroll_first(n, sel, 8 - base);
    for (int i = first; i < n && h->row_count < 8; ++i) {
        int v = ids[i];
        b[0] = 0;
        switch (c->emp_pick) {
        case BT_PK_STRAIN_SHOP:
            snprintf(a, sizeof(a), "%s", bt_strains[v].name);
            snprintf(b, sizeof(b), "%s", bt_cr(c, bt_order_cost(c, 0, v, 1)));
            break;
        case BT_PK_STRAIN_SOW:
            snprintf(a, sizeof(a), "%s", bt_strains[v].name);
            snprintf(b, sizeof(b), "%d %s", p->seeds[v], T(c, "Samen", "seeds"));
            break;
        case BT_PK_CHEM:
            snprintf(a, sizeof(a), "%s %s (%s)", bt_chems[v].sym, c->german ? bt_chems[v].de : bt_chems[v].en, bt_chems[v].form);
            snprintf(b, sizeof(b), "%s/Atom", bt_cr(c, bt_order_cost(c, 1, v, 1)));
            break;
        case BT_PK_KIT: {
            char f[64];
            bt_formula_pretty(bt_drugs[bt_recipes[v].product].formula, f, sizeof(f));
            snprintf(a, sizeof(a), "%s %s", bt_drug_name(c, bt_recipes[v].product), f);
            snprintf(b, sizeof(b), "%s", bt_cr(c, bt_order_cost(c, 2, v, 1)));
            break;
        }
        case BT_PK_RECIPE: {
            const BtRecipe *r = &bt_recipes[v];
            char f[64];
            bt_formula_pretty(bt_drugs[r->product].formula, f, sizeof(f));
            snprintf(a, sizeof(a), "%s %s", bt_drug_name(c, r->product), f);
            char tm[16];
            bt_time(tm, sizeof(tm), r->secs);
            snprintf(b, sizeof(b), "%s", tm);
            break;
        }
        case BT_PK_PRODUCT:
            snprintf(a, sizeof(a), "%s", bt_product_name(c, v));
            bt_amount_text(v, p->stock[v], c->german, b, sizeof(b));
            break;
        case BT_PK_AMOUNT:
            if (c->ctx_action == BT_A_ORDER_SEEDS) snprintf(a, sizeof(a), "%d %s", v, T(c, "Samen", "seeds"));
            else if (c->ctx_action == BT_A_ORDER_KIT) snprintf(a, sizeof(a), "%d %s", v, v == 1 ? T(c, "Schritt", "step") : T(c, "Schritte", "steps"));
            else snprintf(a, sizeof(a), "%d %s = %d %s", v, bt_chems[c->ctx_item].sym, (v + bt_chems[c->ctx_item].atoms - 1) / bt_chems[c->ctx_item].atoms,
                          c->german ? bt_chems[c->ctx_item].unit_de : bt_chems[c->ctx_item].unit_en);
            bt_utf8_trim(a);
            snprintf(b, sizeof(b), "%s", bt_cr(c, bt_order_cost(c, c->ctx_action == BT_A_ORDER_SEEDS ? 0 : c->ctx_action == BT_A_ORDER_KIT ? 2 : 1, c->ctx_item, v)));
            break;
        case BT_PK_DEST: {
            snprintf(a, sizeof(a), "%s", bt_prop_defs[v].name);
            char f[24];
            bt_grams_text(bt_prop_free(c, v), c->german, f, sizeof(f));
            snprintf(b, sizeof(b), "%s %s", f, T(c, "frei", "free"));
            break;
        }
        }
        row(h, a, b, 0);
    }
    h->row_selected = n ? base + sel - first : -1;
    /* the footer: what a recipe needs, how a strain grows */
    if (c->emp_pick == BT_PK_RECIPE && n) {
        const BtRecipe *r = &bt_recipes[ids[sel]];
        size_t k = 0;
        int mult = bt_prop_defs[prop].tier >= 4 ? 12 : bt_prop_defs[prop].tier == 3 ? 6 : bt_prop_defs[prop].tier == 2 ? 3 : 1;
        k += (size_t)snprintf(h->footer, sizeof(h->footer), "%s ", T(c, "Braucht:", "Needs:"));
        for (int i = 0; i < BT_CHEMS; ++i)
            if (r->need[i])
                k += (size_t)snprintf(h->footer + k, k < sizeof(h->footer) ? sizeof(h->footer) - k : 0, "%d %s (%d) ", r->need[i] * mult, bt_chems[i].sym, p->chem[i]);
    } else if ((c->emp_pick == BT_PK_STRAIN_SHOP || c->emp_pick == BT_PK_STRAIN_SOW) && n) {
        const BtStrain *st = &bt_strains[ids[sel]];
        static const char *const ty[3] = {"Sativa", "Indica", "Hybrid"};
        snprintf(h->footer, sizeof(h->footer), "%s · %d g/%s · %d:%02d · %d CR/g", ty[st->type], st->yield, T(c, "Pflanze", "plant"), st->grow_s / 60,
                 st->grow_s % 60, st->value);
    } else if (c->emp_pick == BT_PK_KIT && n) {
        char el[96];
        int cnt[BT_CHEMS];
        bt_formula_count(bt_drugs[bt_recipes[ids[sel]].product].formula, cnt);
        size_t k = 0;
        el[0] = 0;
        for (int e = 0; e < BT_CHEMS && k + 10 < sizeof(el); ++e)
            if (cnt[e]) k += (size_t)snprintf(el + k, sizeof(el) - k, "%d %s ", cnt[e], bt_chems[e].sym);
        snprintf(h->footer, sizeof(h->footer), "%s %s· %s", T(c, "Je Schritt:", "Per step:"), el, T(c, "15 % Aufpreis, dafür alles auf einmal.", "15 % extra, but all at once."));
    } else if (c->emp_pick == BT_PK_CHEM && n) {
        const BtChem *e = &bt_chems[ids[sel]];
        snprintf(h->footer, sizeof(h->footer), "Z %d · %.3f u · %s · %s", e->z, (double)e->mass, c->german ? e->state_de : e->state_en,
                 T(c, "Mehr im Lexikon (Periodensystem).", "More in the lexicon (periodic table)."));
    } else if (c->emp_pick == BT_PK_DEST)
        snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Du fährst die Ware selbst hin: abholen, ruhig fahren, einlagern.", "You drive it there yourself: pick up, drive calmly, store it."));
    else snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Enter wählt · Zurück = zurück", "Enter picks · Back = back"));
}

void bt_empire_hud(const BtCore *c, TsHud *h) {
    char a[96], b[64];
    if (c->emp_prop == -2) return bt_gangs_hud(c, h);
    if (c->emp_prop == -3) return bt_stock_hud(c, h);
    if (c->emp_prop >= 0 && c->emp_pick) {
        h->page = TS_PAGE_SETTINGS;
        pick_rows(c, h);
        return;
    }
    if (c->emp_prop >= 0) { /* a place's page */
        int i = c->emp_prop;
        const BtPropDef *d = &bt_prop_defs[i];
        const BtProp *p = &c->props[i];
        h->page = TS_PAGE_SETTINGS;
        int acts[8], na = bt_emp_actions(c, i, acts);
        snprintf(a, sizeof(a), "%s · %s", d->name, kind_name(c, d->kind));
        char lv[32] = "";
        if (d->cost > 0) snprintf(lv, sizeof(lv), "%s %d/%d", T(c, "Stufe", "Level"), bt_prop_lvl(c, i), BT_PROP_LVL_MAX);
        row(h, a, lv[0] ? lv : kind_name(c, d->kind), 2);
        row(h, d->name, "", 2);
        snprintf(h->info, sizeof(h->info), "%s", c->german ? bt_prop_flavor_de[i] : bt_prop_flavor_en[i]);
        int room = 8 - h->row_count - na;
        char tm[16];
        if (room > 0 && d->cost > 0 && p->owned) {
            storage_text(c, i, b, sizeof(b));
            stock_line(c, i, a, sizeof(a));
            char line[96];
            snprintf(line, sizeof(line), "%.30s · %.60s", b, a);
            bt_utf8_trim(line);
            row(h, line, "", 2), --room;
        }
        if (room > 0 && p->owned && d->kind == BT_PROP_FARM) {
            if (p->grow_plants > 0) {
                bt_time(tm, sizeof(tm), p->grow_end - c->t);
                snprintf(a, sizeof(a), "%d\xC3\x97 %s · %s %s", p->grow_plants, bt_strains[p->grow_strain].name, T(c, "Ernte in", "harvest in"), tm);
            } else {
                int seeds = 0;
                for (int k = 0; k < BT_STRAINS; ++k) seeds += p->seeds[k];
                snprintf(a, sizeof(a), "%d %s · %d %s", d->slots, T(c, "Plätze", "slots"), seeds, T(c, "Samen da", "seeds here"));
            }
            row(h, a, "", 2), --room;
        }
        if (room > 0 && p->owned && d->kind == BT_PROP_LAB) {
            if (p->lab_recipe >= 0) {
                bt_time(tm, sizeof(tm), p->lab_end - c->t);
                snprintf(a, sizeof(a), "%s · %s %s · %d %s", bt_drug_name(c, bt_recipes[p->lab_recipe].product), T(c, "fertig in", "done in"), tm, p->cooks,
                         T(c, "Köche", "cooks"));
            } else {
                size_t k = (size_t)snprintf(a, sizeof(a), "%s %d · ", T(c, "Stufe", "Tier"), d->tier);
                for (int x = 0; x < BT_CHEMS && k < sizeof(a); ++x) k += (size_t)snprintf(a + k, sizeof(a) - k, "%d%s", p->chem[x], x + 1 < BT_CHEMS ? "/" : "");
                snprintf(a + k, k < sizeof(a) ? sizeof(a) - k : 0, " · %d %s", p->cooks, T(c, "Köche", "cooks"));
            }
            row(h, a, "", 2), --room;
        }
        if (room > 0 && p->owned && d->kind == BT_PROP_WAREHOUSE) {
            snprintf(a, sizeof(a), "%d/3 %s", p->dealers, T(c, "Straßendealer verkaufen von hier", "street dealers sell from here"));
            row(h, a, "", 2), --room;
        }
        if (room > 0 && !p->owned) {
            snprintf(a, sizeof(a), "%s · %s %d", bt_place(c, bt_prop_place(i)), T(c, "ab Level", "from level"), d->level);
            row(h, a, "", 2), --room;
        }
        int base = h->row_count;
        for (int k = 0; k < na; ++k) {
            b[0] = 0;
            if (acts[k] == BT_A_BUY) snprintf(b, sizeof(b), "%s", bt_cr(c, d->cost));
            else if (acts[k] == BT_A_HIRE) snprintf(b, sizeof(b), "%s", bt_cr(c, bt_bribe_cost(c, BT_BUY_DEALER + i)));
            else if (acts[k] == BT_A_COOK) snprintf(b, sizeof(b), "%s", bt_cr(c, bt_bribe_cost(c, BT_BUY_COOK + i)));
            else if (acts[k] == BT_A_UPGRADE) snprintf(b, sizeof(b), "%d\xE2\x86\x92%d \xC2\xB7 %s", bt_prop_lvl(c, i), bt_prop_lvl(c, i) + 1, bt_cr(c, bt_propup_cost(c, i)));
            row(h, action_label(c, acts[k]), b, 0);
        }
        h->row_selected = na ? base + c->emp_sel % na : -1;
        static const char *const what_de[BT_PROP_KINDS] = {
            "Samen für deine Farmen. Bestellen, abholen, selbst hinbringen.", "Chemikalien für deine Labore. Bestellen, abholen, hinbringen.",
            "Pflanzen säen, wachsen lassen, Ernte abholen oder verkaufen.", "Chemikalien rein, Ware raus. Köche machen es schneller und starten selbst neu.",
            "Viel Platz. Straßendealer verkaufen von hier automatisch."};
        static const char *const what_en[BT_PROP_KINDS] = {
            "Seeds for your farms. Order, pick up, bring them there yourself.", "Chemicals for your labs. Order, pick up, bring them there.",
            "Sow, let it grow, collect or sell the harvest.", "Chemicals in, goods out. Cooks make it faster and restart by themselves.",
            "Lots of room. Street dealers sell from here automatically."};
        snprintf(h->footer, sizeof(h->footer), "%s", c->german ? what_de[d->kind] : what_en[d->kind]);
        return;
    }
    /* the list */
    h->page = TS_PAGE_SHOP;
    int owned = bt_count_owned(c, BT_PROP_FARM) + bt_count_owned(c, BT_PROP_LAB) + bt_count_owned(c, BT_PROP_WAREHOUSE);
    snprintf(b, sizeof(b), "%d %s", owned, T(c, "Immobilien", "properties"));
    row(h, T(c, "Dein Imperium", "Your empire"), b, 2);
    int base = h->row_count, sel = c->sel % (BT_PROPS + 2), first = ts_scroll_first(BT_PROPS + 2, sel, 8 - base);
    for (int i = first; i < BT_PROPS + 2 && h->row_count < 8; ++i) {
        if (i == BT_PROPS + 1) {
            row(h, T(c, "\xF0\x9F\x93\xA6 Lagerbestand", "\xF0\x9F\x93\xA6 Stock overview"), "\xE2\x80\xBA", 0);
            continue;
        }
        if (i == BT_PROPS) {
            snprintf(b, sizeof(b), "%d/%d ›", bt_terrs_owned(c), BT_TERRS);
            row(h, T(c, "⚔ Reviere, Gangs & Crew", "⚔ Territories, gangs & crew"), b, 0);
            continue;
        }
        const BtPropDef *d = &bt_prop_defs[i];
        int mine = c->props[i].owned && d->cost > 0;
        snprintf(a, sizeof(a), "%s%s", mine ? "\xE2\x98\x85 " : "", d->name);
        status_text(c, i, b, sizeof(b));
        row(h, a, b, 0);
    }
    h->row_selected = base + sel - first;
    if (sel == BT_PROPS + 1) {
        snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Alle Ware, Samen und Elemente auf einen Blick. Enter öffnet den Ort, an dem am meisten liegt.",
                                                      "All goods, seeds and elements at a glance. Enter opens the place holding the most."));
        return;
    }
    if (sel == BT_PROPS) {
        snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Vier Gangs, neun Reviere: verkaufe, kämpfe, erobere. Enter öffnet.", "Four gangs, nine territories: sell, fight, conquer. Enter opens."));
        return;
    }
    const BtPropDef *d = &bt_prop_defs[sel];
    char extra[48] = "";
    if (d->kind == BT_PROP_FARM) snprintf(extra, sizeof(extra), " · %d %s", d->slots, T(c, "Pflanzen", "plants"));
    else if (d->kind == BT_PROP_LAB) snprintf(extra, sizeof(extra), " · %s %d", T(c, "Stufe", "tier"), d->tier);
    else if (d->kind == BT_PROP_WAREHOUSE) {
        char g[24];
        bt_grams_text(d->storage, c->german, g, sizeof(g));
        snprintf(extra, sizeof(extra), " · %s", g);
    }
    snprintf(h->footer, sizeof(h->footer), "%s · %s%s · Enter %s", kind_name(c, d->kind), bt_place(c, bt_prop_place(sel)), extra, T(c, "öffnet", "opens"));
    bt_utf8_trim(h->footer);
}

/* ------------------------------------------------------------------ the garage: the odometer */

void bt_garage_hud(const BtCore *c, TsHud *h) {
    char a[64], b[32];
    h->page = TS_PAGE_SETTINGS;
    int order[BT_ODO], n = 0;
    double total = 0.0;
    for (int i = 0; i < c->odo_n; ++i) order[n++] = i, total += c->odo[i].metres;
    for (int i = 1; i < n; ++i) /* the most driven first */
        for (int k = i; k > 0 && c->odo[order[k]].metres > c->odo[order[k - 1]].metres; --k) {
            int t = order[k];
            order[k] = order[k - 1], order[k - 1] = t;
        }
    if (c->odo_i >= 0) {
        bt_odo_text(c, c->odo[c->odo_i].metres, b, sizeof(b));
        snprintf(a, sizeof(a), "%s: %.50s", T(c, "Jetzt", "Now"), c->car_name[0] ? c->car_name : c->car_media);
        bt_utf8_trim(a);
        row(h, a, b, 2);
    } else row(h, T(c, "Kein Auto erkannt", "No car yet"), "", 2);
    int base = h->row_count, sel = n ? c->sel % n : 0, first = ts_scroll_first(n, sel, 8 - base);
    for (int i = first; i < n && h->row_count < 8; ++i) {
        const BtOdo *o = &c->odo[order[i]];
        const TsCarInfo *car = ts_car_find(o->media);
        if (car && car->make[0]) snprintf(a, sizeof(a), "%s%s %s", order[i] == c->odo_i ? "\xE2\x96\xB6 " : "", car->make, car->model);
        else snprintf(a, sizeof(a), "%s%s", order[i] == c->odo_i ? "\xE2\x96\xB6 " : "", car ? car->model : o->media);
        bt_odo_text(c, o->metres, b, sizeof(b));
        row(h, a, b, 0);
    }
    if (!n) row(h, T(c, "Noch nichts gefahren", "Nothing driven yet"), "", 2);
    else h->row_selected = base + sel - first;
    bt_odo_text(c, total, b, sizeof(b));
    snprintf(h->footer, sizeof(h->footer), "%s: %s · %d %s · %s", T(c, "Gesamt", "Total"), b, n, T(c, "Autos", "cars"),
             T(c, "auf 100 m genau, gespeichert", "to 100 m, saved"));
}

/* ------------------------------------------------------------------ the profile: overview, talents, connections, protection */

static int prof_items(const BtCore *c) {
    switch (c->prof_view) {
    case 1: return BT_TALENTS;
    case 2: return BT_CONNECTIONS;
    case 3: return BT_IMMUNITY + 2;
    case 0: return 9;
    default: return bt_prof3_items(c, c->prof_view);
    }
}

void bt_profile_next(BtCore *c, int dir) {
    int n = prof_items(c);
    c->prof_sel = (c->prof_sel + n + dir) % n;
}

int bt_profile_back(BtCore *c) {
    if (!c->prof_view) return 0;
    c->prof_sel = c->prof_view - 1;
    c->prof_view = 0;
    return 1;
}

void bt_profile_accept(BtCore *c) {
    int s = c->prof_sel;
    switch (c->prof_view) {
    case 0: c->prof_view = s + 1, c->prof_sel = 0; break;
    case 1: bt_learn(c, s); break;
    case 2: bt_buy(c, BT_BUY_CONN + s); break;
    case 3: bt_buy(c, s < BT_IMMUNITY ? BT_BUY_IMMUNE + s : s == BT_IMMUNITY ? BT_BUY_WANTED : BT_BUY_SPOTTER); break;
    default: bt_prof3_accept(c, c->prof_view, s); break;
    }
}

void bt_profile_hud(const BtCore *c, TsHud *h) {
    char a[64], b[64];
    int sel = c->prof_sel;
    if (c->prof_view >= 4) return bt_prof3_hud(c, h, c->prof_view);
    if (c->prof_view == 1) {
        h->page = TS_PAGE_SETTINGS;
        snprintf(b, sizeof(b), "%d %s", bt_talent_points(c), T(c, "Punkte frei", "points free"));
        row(h, T(c, "Talentbaum", "Talent tree"), b, 2);
        static const char *const br_de[3] = {"Fahrer", "Händler", "Boss"}, *const br_en[3] = {"Driver", "Dealer", "Boss"};
        int base = h->row_count, first = ts_scroll_first(BT_TALENTS, sel, 8 - base);
        for (int i = first; i < BT_TALENTS && h->row_count < 8; ++i) {
            snprintf(a, sizeof(a), "%s · %s", c->german ? br_de[i / 4] : br_en[i / 4], c->german ? bt_talents[i].de : bt_talents[i].en);
            if (c->level < bt_talents[i].level) snprintf(b, sizeof(b), "%s %d", T(c, "ab Lvl", "Lvl"), bt_talents[i].level);
            else {
                size_t k = 0;
                for (int r = 0; r < BT_TALENT_MAX; ++r) k += (size_t)snprintf(b + k, sizeof(b) - k, "%s", r < c->talents[i] ? "\xE2\x97\x8F" : "\xE2\x97\x8B");
            }
            row(h, a, b, c->level < bt_talents[i].level ? 2 : 0);
        }
        h->row_selected = base + sel - first;
        snprintf(h->footer, sizeof(h->footer), "%s · %s", c->german ? bt_talents[sel].what_de : bt_talents[sel].what_en,
                 T(c, "Enter lernt eine Stufe", "Enter learns a rank"));
        return;
    }
    if (c->prof_view == 2) {
        h->page = TS_PAGE_SETTINGS;
        int have = 0;
        for (int i = 0; i < BT_CONNECTIONS; ++i) have += bt_has_conn(c, i);
        snprintf(b, sizeof(b), "%d / %d", have, BT_CONNECTIONS);
        row(h, "Connections", b, 2);
        int base = h->row_count, first = ts_scroll_first(BT_CONNECTIONS, sel, 8 - base);
        for (int i = first; i < BT_CONNECTIONS && h->row_count < 8; ++i) {
            const BtConnection *k = &bt_connections[i];
            if (bt_has_conn(c, i)) snprintf(b, sizeof(b), "%s", T(c, "auf deiner Seite", "on your side"));
            else if (c->level < k->level) snprintf(b, sizeof(b), "%s %d", T(c, "ab Lvl", "Lvl"), k->level);
            else snprintf(b, sizeof(b), "%s", bt_cr(c, k->cost));
            row(h, c->german ? k->de : k->en, b, c->level < k->level && !bt_has_conn(c, i) ? 2 : 0);
        }
        h->row_selected = base + sel - first;
        snprintf(h->footer, sizeof(h->footer), "%s", c->german ? bt_connections[sel].what_de : bt_connections[sel].what_en);
        return;
    }
    if (c->prof_view == 3) {
        h->page = TS_PAGE_SETTINGS;
        char stars[24], tm[16];
        bt_stars(c->wanted, stars, sizeof(stars));
        if (bt_immune(c)) {
            bt_time(tm, sizeof(tm), c->immune_until - c->t);
            snprintf(b, sizeof(b), "%s · %s %s", stars, T(c, "immun", "immune"), tm);
        } else snprintf(b, sizeof(b), "%s", stars);
        row(h, T(c, "Schutz & Bestechung", "Protection & bribes"), b, 2);
        int base = h->row_count;
        for (int i = 0; i < BT_IMMUNITY; ++i) {
            const BtImmunity *im = &bt_immunity[i];
            snprintf(a, sizeof(a), "%s (%d min)", c->german ? im->de : im->en, im->minutes);
            if (c->level < im->level) snprintf(b, sizeof(b), "%s %d", T(c, "ab Lvl", "Lvl"), im->level);
            else snprintf(b, sizeof(b), "%s", bt_cr(c, im->cost));
            row(h, a, b, c->level < im->level ? 2 : 0);
        }
        snprintf(b, sizeof(b), "%s", bt_cr(c, bt_bribe_cost(c, BT_BUY_WANTED)));
        row(h, T(c, "Akte verschwinden lassen (-1 Stern)", "Make a file vanish (-1 star)"), b, 0);
        int max = 1 + c->level / 10;
        if (max > BT_SPOTTERS_MAX) max = BT_SPOTTERS_MAX;
        snprintf(a, sizeof(a), "%s (%d/%d)", T(c, "Späher anheuern", "Hire a spotter"), c->spotters, max);
        snprintf(b, sizeof(b), "%s", c->level < 4 ? T(c, "ab Lvl 4", "Lvl 4") : bt_cr(c, bt_bribe_cost(c, BT_BUY_SPOTTER)));
        row(h, a, b, 0);
        h->row_selected = base + sel;
        if (sel < BT_IMMUNITY) snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Immunität: keine Heat, keine Kontrollen, keine Fallen, keine Razzien. Läuft in Spielzeit.",
                                                                              "Immunity: no heat, no checkpoints, no stings, no raids. Runs in game time."));
        else if (sel == BT_IMMUNITY) snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Ein Beamter verliert ein paar Seiten. Teurer, je höher die Fahndung.",
                                                                                   "An officer loses a few pages. Dearer the higher the wanted level."));
        else snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Späher sehen Kontrollen früher, warnen 10 s vor Streifen, ab 2 erkennen sie Fallen.",
                                                         "Spotters see checkpoints earlier, warn 10 s before patrols, from 2 they spot stings."));
        return;
    }
    /* the overview: the level, then the pages */
    h->page = TS_PAGE_ACCOUNT;
    long long from = bt_xp_for_level(c->level), need = bt_xp_need(c->level);
    snprintf(a, sizeof(a), "Level %d \xC2\xB7 %s", c->level, bt_rank_name(c->level, c->german));
    if (c->level >= BT_MAX_LEVEL) snprintf(b, sizeof(b), "MAX");
    else snprintf(b, sizeof(b), "%lld / %lld XP", c->xp - from, need);
    row(h, a, b, 0);
    row_meter(h, c->level >= BT_MAX_LEVEL ? 1.0f : (float)(c->xp - from) / (float)need, 0);
    int base = h->row_count, n = 9, first = ts_scroll_first(n, sel % n, 8 - base);
    for (int i = first; i < n && h->row_count < 8; ++i) {
        int have = 0;
        switch (i) {
        case 0: snprintf(b, sizeof(b), "%d %s", bt_talent_points(c), T(c, "Punkte", "points")), row(h, T(c, "Talentbaum", "Talent tree"), b, 0); break;
        case 1:
            for (int k = 0; k < BT_CONNECTIONS; ++k) have += bt_has_conn(c, k);
            snprintf(b, sizeof(b), "%d / %d", have, BT_CONNECTIONS), row(h, "Connections", b, 0);
            break;
        case 2: bt_stars(c->wanted, b, sizeof(b)), row(h, T(c, "Schutz & Bestechung", "Protection & bribes"), b, 0); break;
        case 3: snprintf(b, sizeof(b), "%d %s", bt_stat_points(c), T(c, "Punkte frei", "free")), row(h, T(c, "Attribute", "Attributes"), b, 0); break;
        case 4:
            for (int k = 0; k < BT_ACHS; ++k) have += bt_ach_have(c, k);
            snprintf(b, sizeof(b), "%d/%d", have, BT_ACHS), row(h, T(c, "Erfolge", "Achievements"), b, 0);
            break;
        case 5:
            for (int k = 0; k < BT_DAILY; ++k) have += c->daily_done >> k & 1;
            snprintf(b, sizeof(b), "%d/%d", have, BT_DAILY), row(h, T(c, "Tagesziele", "Daily goals"), b, 0);
            break;
        case 6: snprintf(b, sizeof(b), "%d", c->log_n), row(h, T(c, "Logbuch", "Logbook"), b, 0); break;
        case 7: snprintf(b, sizeof(b), "%d %s", c->deliveries, T(c, "Deals", "deals")), row(h, T(c, "Statistiken", "Statistics"), b, 0); break;
        default:
            snprintf(b, sizeof(b), "%s", c->high_drug >= 0 && c->t < c->high_until ? T(c, "im Rausch", "high") : c->load > 50.0f ? T(c, "angeschlagen", "worn") : T(c, "fit", "fine"));
            row(h, T(c, "K\xC3\xB6rper & Rausch", "Body & high"), b, 0);
            break;
        }
    }
    h->row_selected = base + sel % n - first;
    /* motivation: what the next levels bring */
    int next = -1;
    char what[96] = "";
    for (int l = c->level + 1; l <= BT_MAX_LEVEL && next < 0; ++l) {
        for (int d = 0; d < BT_DRUGS && next < 0; ++d)
            if (bt_drugs[d].level == l) next = l, snprintf(what, sizeof(what), "%s", bt_drug_name(c, d));
        for (int k = 0; k < BT_PROPS && next < 0; ++k)
            if (bt_prop_defs[k].level == l && bt_prop_defs[k].cost > 0) next = l, snprintf(what, sizeof(what), "%s", bt_prop_defs[k].name);
        for (int k = 0; k < BT_JOB_KINDS && next < 0; ++k)
            if (bt_kinds[k].level == l) next = l, snprintf(what, sizeof(what), "%s", bt_kind_name(c, k));
    }
    if (next > 0) snprintf(h->footer, sizeof(h->footer), "%s %d: %s \xC2\xB7 +%s \xC2\xB7 +2 %s", T(c, "Nächstes Level-Ziel: Lvl", "Next goal: lvl"), next, what,
                           bt_cr(c, bt_level_bonus(c->level + 1)), T(c, "Stat-Punkte je Level", "stat points per level"));
    else snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Alles freigeschaltet. Jetzt: alle Reviere, alle Erfolge.", "Everything unlocked. Now: every territory, every achievement."));
}
