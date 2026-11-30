/* Blow Taxi: the game's logic, tested without the game. A little driving simulator moves the car in straight
   lines (30 samples a second, a step every 100 ms) and checks what happens. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "blow.h"
#include "stops.h"
#include "cars.h"
#include "blow_internal.h"

static int checks, failures;
#define CHECK(cond, ...)                                                                                               \
    do {                                                                                                               \
        ++checks;                                                                                                      \
        if (!(cond)) {                                                                                                 \
            ++failures;                                                                                                \
            printf("FAIL %s:%d: ", __FILE__, __LINE__);                                                                \
            printf(__VA_ARGS__);                                                                                       \
            printf("\n");                                                                                              \
        }                                                                                                              \
    } while (0)

static BtCore core;
static int samples;

static void sample(BtCore *c, const float pos[3], const float vel[3]) {
    TsCar car;
    memset(&car, 0, sizeof(car));
    for (int i = 0; i < 3; ++i) car.pos[i] = pos[i], car.vel[i] = vel[i];
    float v = sqrtf(vel[0] * vel[0] + vel[2] * vel[2]);
    if (v > 0.1f) car.fwd[0] = vel[0] / v, car.fwd[2] = vel[2] / v;
    else car.fwd[2] = 1.0f;
    car.right[0] = car.fwd[2], car.right[2] = -car.fwd[0];
    bt_car_sample(c, 1.0f / 30.0f, &car);
    if (++samples % 3 == 0) bt_step(c);
}

static float at[3];

/* stands still for `secs` */
static void wait(BtCore *c, double secs) {
    float v[3] = {0, 0, 0};
    for (int i = 0; i < (int)(secs * 30.0); ++i) sample(c, at, v);
}

/* drives straight to `to` at `speed` m/s (accelerating gently), stops there; returns 0 if `stop_if` stage is reached */
static int drive(BtCore *c, const float to[3], float speed, int stop_stage) {
    float v = c->speed, ux = 0.0f, uz = 1.0f;
    for (int guard = 0; guard < 30 * 3600; ++guard) {
        float dx = to[0] - at[0], dz = to[2] - at[2], d = sqrtf(dx * dx + dz * dz);
        if (d < 3.0f) break;
        if (v < speed) v += 2.0f / 30.0f; /* 2 m/s^2 */
        float brake = sqrtf(2.0f * 3.0f * d) + 1.0f; /* 3 m/s^2 to stop there */
        if (v > brake) v -= 3.0f / 30.0f;
        float step = v / 30.0f;
        if (step > d) step = d;
        ux = dx / d, uz = dz / d;
        at[0] += dx / d * step, at[2] += dz / d * step;
        float vel[3] = {dx / d * v, 0, dz / d * v};
        sample(c, at, vel);
        if (stop_stage >= 0 && c->active && c->stage == stop_stage) return 0;
        if (stop_stage == -2 && !c->active) return 0;
    }
    float zero[3] = {0, 0, 0};
    while (v > 0.0f) { /* the last bit to a stop */
        v -= 3.0f / 30.0f;
        float vv = v > 0 ? v : 0, vel[3] = {ux * vv, 0, uz * vv};
        sample(c, at, vel);
    }
    for (int i = 0; i < 10; ++i) sample(c, at, zero);
    return 1;
}

/* away from where we are, at `speed`, for `secs` (the chase) */
static void flee(BtCore *c, float speed, double secs, float dir_x, float dir_z) {
    float n = sqrtf(dir_x * dir_x + dir_z * dir_z);
    dir_x /= n, dir_z /= n;
    for (int i = 0; i < (int)(secs * 30.0) && c->active && c->stage == BT_STAGE_CHASE; ++i) {
        at[0] += dir_x * speed / 30.0f, at[2] += dir_z * speed / 30.0f;
        float vel[3] = {dir_x * speed, 0, dir_z * speed};
        sample(c, at, vel);
    }
}

static void put_car(BtCore *c, int place) {
    at[0] = ts_places[place].pos[0], at[1] = ts_places[place].pos[1], at[2] = ts_places[place].pos[2];
    wait(c, 0.5);
}

static int car_of_group(int group) {
    for (unsigned i = 0; i < ts_car_count; ++i)
        if (ts_cars[i].group == group) return (int)i;
    return -1;
}

static void fresh(int level, uint32_t seed) {
    bt_init(&core, seed, 1);
    core.cards_on = 1;
    core.game_credits = 500000;
    core.xp = bt_xp_for_level(level);
    core.level = level;
    samples = 0;
    bt_set_car(&core, ts_cars[car_of_group(TS_GROUP_SALOON)].media);
    put_car(&core, 5); /* Nizza */
}

static int valid_utf8(const char *s) {
    const unsigned char *p = (const unsigned char *)s;
    while (*p) {
        int n = *p < 0x80 ? 0 : (*p & 0xE0) == 0xC0 ? 1 : (*p & 0xF0) == 0xE0 ? 2 : (*p & 0xF8) == 0xF0 ? 3 : -1;
        if (n < 0) return 0;
        ++p;
        for (int k = 0; k < n; ++k, ++p)
            if ((*p & 0xC0) != 0x80) return 0;
    }
    return 1;
}

static void check_hud(const char *what) {
    TsHud h;
    bt_hud(&core, &h);
    CHECK(h.row_count <= 9, "%s: %d rows", what, h.row_count);
    CHECK(valid_utf8(h.footer), "%s: footer not UTF-8: %s", what, h.footer);
    for (int i = 0; i < h.row_count; ++i) CHECK(valid_utf8(h.row_label[i]) && valid_utf8(h.row_value[i]), "%s: row %d not UTF-8", what, i);
    CHECK(valid_utf8(h.chip0) && valid_utf8(h.chip1) && valid_utf8(h.chip2) && valid_utf8(h.chip3) && valid_utf8(h.corner), "%s: chips", what);
    CHECK(valid_utf8(h.trip_label) && valid_utf8(h.trip_to), "%s: trip", what);
    if (core.phone_open) CHECK(h.panel && h.row_count >= 1, "%s: the phone shows nothing", what);
    if (h.row_selected >= 0) CHECK(h.row_selected < h.row_count, "%s: selection %d of %d", what, h.row_selected, h.row_count);
    CHECK(h.map_pin_count <= TS_MAP_PINS, "%s: pins", what);
}

static void events_ok(const char *what) {
    TsEvent e[TS_MAX_EVENTS];
    int n = bt_take_events(&core, e, TS_MAX_EVENTS);
    for (int i = 0; i < n; ++i) CHECK(valid_utf8(e[i].title) && valid_utf8(e[i].text), "%s: event %d not UTF-8: %s / %s", what, i, e[i].title, e[i].text);
}


/* drives a whole job calmly; returns 1 if it ended with a payout */
static int calm_job(int index, float speed) {
    long long wallet = core.wallet;
    CHECK(bt_take_offer(&core, index), "take offer %d (active %d, count %d, fits %d, kind %d, t %.0f, cooldown %.0f)", index, core.active,
          core.offer_count, bt_car_fits(&core, &core.offers[index]), core.offers[index].kind, core.t, core.cooldown_until);
    CHECK(core.active && core.stage == BT_STAGE_PICKUP, "stage pickup");
    CHECK(core.nav_on, "the GPS is set");
    drive(&core, ts_places[core.job.pickup].pos, speed, -1);
    wait(&core, 0.3);
    CHECK(core.stage == BT_STAGE_LOADING, "loading at the pickup (stage %d)", core.stage);
    wait(&core, BT_LOAD_S + 0.5);
    CHECK(core.stage == BT_STAGE_DROP, "goods on board (stage %d)", core.stage);
    for (int d = 0; d < core.job.drops && core.active; ++d) {
        drive(&core, ts_places[core.job.dest[core.drop_i]].pos, speed, -1);
        int dead = core.job.kind == BT_JOB_DEADDROP && core.drop_i + 1 == core.job.drops; /* 4.0: on foot */
        if (dead) wait(&core, 1.0), bt_v4_foot_key(&core);
        wait(&core, BT_HANDOFF_S + 0.5);
        if (core.v4.on_foot) bt_v4_foot_key(&core);
        events_ok("calm job");
    }
    CHECK(!core.active, "the job is over");
    return core.wallet > wallet;
}

/* 2.0: a purchase through the glue's credits (always paid) */
static void pay(void) {
    if (core.credit_buy_item >= 0) {
        core.game_credits -= core.credit_buy_cost;
        bt_shop_credit_done(&core, core.credit_buy_item, 1, core.game_credits);
    }
}

/* 2.0: drives the running job (a transport or own goods) to its end */
static void run_job(float speed) {
    if (!core.active) return;
    drive(&core, ts_places[core.job.pickup].pos, speed, -1);
    wait(&core, BT_LOAD_S + 0.5);
    for (int d = 0; d < core.job.drops && core.active; ++d) {
        drive(&core, ts_places[core.job.dest[core.drop_i]].pos, speed, -1);
        wait(&core, BT_HANDOFF_S + 0.5);
    }
}

static int prop_named(const char *name) {
    for (int i = 0; i < BT_PROPS; ++i)
        if (!strcmp(bt_prop_defs[i].name, name)) return i;
    return -1;
}

/* the empire tab: open a place, pick an action by its number */
static int emp_action(int prop, int action) {
    core.phone_open = 1, core.tab = BT_TAB_EMPIRE, core.emp_prop = -1, core.emp_pick = 0, core.sel = prop;
    bt_phone_accept(&core); /* opens the place */
    int acts[8], n = bt_emp_actions(&core, prop, acts);
    for (int i = 0; i < n; ++i)
        if (acts[i] == action) {
            core.emp_sel = i;
            check_hud("empire place");
            bt_phone_accept(&core);
            return 1;
        }
    return 0;
}

static void pick(int index) {
    check_hud("empire pick");
    core.emp_pick_sel = index;
    bt_phone_accept(&core);
}

int main(void) {
    /* ---- the level curve */
    CHECK(bt_xp_for_level(1) == 0, "level 1 starts at 0");
    for (int l = 1; l < BT_MAX_LEVEL; ++l) {
        CHECK(bt_xp_for_level(l + 1) > bt_xp_for_level(l), "curve rises at %d", l);
        CHECK(bt_level_for_xp(bt_xp_for_level(l)) == l, "level for its own XP %d", l);
        CHECK(bt_level_for_xp(bt_xp_for_level(l + 1) - 1) == l, "one XP short of %d", l + 1);
    }
    printf("XP to level 10: %lld, 25: %lld, 50: %lld\n", bt_xp_for_level(10), bt_xp_for_level(25), bt_xp_for_level(50));

    /* ---- unlocks */
    fresh(1, 1);
    CHECK(bt_drug_unlocked(&core, BT_SATIVA) && !bt_drug_unlocked(&core, BT_INDICA), "level 1: only Sativa");
    CHECK(bt_kind_unlocked(&core, BT_JOB_STANDARD) && !bt_kind_unlocked(&core, BT_JOB_EXPRESS), "level 1: only deliveries");
    core.level = 20;
    for (int d = 0; d < BT_DRUGS; ++d) CHECK(bt_drug_unlocked(&core, d) == (bt_drugs[d].level <= 20), "level 20: drug %d", d);
    CHECK(!bt_kind_unlocked(&core, BT_JOB_CARTEL), "cartel later");

    /* ---- offers at level 1 */
    fresh(1, 2);
    bt_refresh_offers(&core);
    CHECK(core.offer_count == BT_OFFERS, "3 offers (%d)", core.offer_count);
    for (int i = 0; i < core.offer_count; ++i) {
        CHECK((core.offers[i].kind == BT_JOB_STANDARD && core.offers[i].drug == BT_SATIVA) || core.offers[i].mode == BT_MODE_LEGAL, "level 1 offer %d", i);
        CHECK(core.offers[i].pay > 0 && core.offers[i].xp > 0, "offer %d pays", i);
        CHECK(core.offers[i].pickup >= 0 && core.offers[i].dest[0] >= 0 && core.offers[i].dest[0] != core.offers[i].pickup, "offer %d places", i);
        CHECK(core.offers[i].sting < 0, "no stings at level 1");
    }
    CHECK(bt_car_fits(&core, &core.offers[0]), "the first offer fits the car");
    printf("level 1 offer: %d g, %.1f km, %d CR, %d XP, %.0f s\n", core.offers[0].grams, core.offers[0].trip_m / 1000.0, core.offers[0].pay,
           core.offers[0].xp, core.offers[0].limit_s);

    /* ---- the phone's tabs */
    bt_phone_toggle(&core);
    for (int t = 0; t < BT_TABS; ++t) {
        for (int k = 0; k < 20; ++k) {
            check_hud("tab");
            bt_phone_next(&core);
        }
        bt_phone_tab(&core, 1);
    }
    bt_phone_back(&core);
    CHECK(!core.phone_open, "back closes the phone");

    /* ---- a calm delivery */
    fresh(1, 3);
    core.cp_next = 1e9; /* no checkpoints in the way */
    bt_refresh_offers(&core);
    {
        int paid = calm_job(0, 11.0f); /* 40 km/h */
        CHECK(paid, "a calm job pays");
        CHECK(core.deliveries == 1, "one delivery");
        CHECK(core.xp > 0, "XP for it (%lld)", core.xp);
        CHECK(core.heat_max < 1.0f, "no heat at 40 km/h (%.1f, crashes %d, harsh %d, patrols %d)", core.heat_max, core.crashes, core.harsh_moments, core.patrols);
        CHECK(core.clean_runs == 1, "a ghost run");
        CHECK(core.card.kind == TS_CARD_RIDE || core.card.kind == TS_CARD_TIER, "a card after it (%d)", core.card.kind);
        CHECK(core.grams[BT_SATIVA] > 0, "grams counted");
        CHECK(!core.nav_on, "the GPS is cleared");
        printf("first delivery: %lld CR, %lld XP, level %d, achievements %llx\n", core.wallet, core.xp, core.level, (unsigned long long)core.achs);
    }

    /* ---- speeding: the heat rises, the police come, escape at 60 m/s */
    fresh(5, 4);
    bt_refresh_offers(&core);
    CHECK(bt_take_offer(&core, 0), "take");
    drive(&core, ts_places[core.job.pickup].pos, 11.0f, -1);
    wait(&core, BT_LOAD_S + 0.5);
    CHECK(core.stage == BT_STAGE_DROP, "loaded");
    {
        /* far too fast, to a place far away */
        int far = -1;
        float best = 0;
        for (unsigned i = 0; i < ts_place_count; ++i) {
            float d = sqrtf((ts_places[i].pos[0] - at[0]) * (ts_places[i].pos[0] - at[0]) + (ts_places[i].pos[2] - at[2]) * (ts_places[i].pos[2] - at[2]));
            if (d > best) best = d, far = (int)i;
        }
        drive(&core, ts_places[far].pos, 50.0f, BT_STAGE_CHASE);
        CHECK(core.stage == BT_STAGE_CHASE, "speeding starts a chase (heat %.0f)", core.heat);
        check_hud("chase");
        core.phone_open = 1, core.job_tab = 1;
        check_hud("chase map");
        core.phone_open = 0, core.job_tab = 0;
        flee(&core, 60.0f, 120.0, 1.0f, 0.3f);
        CHECK(core.active && core.stage == BT_STAGE_DROP, "escaped back to the drop (stage %d, active %d)", core.stage, core.active);
        CHECK(core.escapes == 1, "an escape counted");
        CHECK(core.wanted >= 0.9f, "wanted level up (%.2f)", core.wanted);
        CHECK(core.nav_on, "the GPS back on the buyer");
    }
    events_ok("chase");

    /* ---- a chase lost: stop and get caught */
    fresh(5, 5);
    bt_refresh_offers(&core);
    CHECK(bt_take_offer(&core, 0), "take");
    drive(&core, ts_places[core.job.pickup].pos, 11.0f, -1);
    wait(&core, BT_LOAD_S + 0.5);
    core.heat = 100.0f;
    core.heat_rise_t = core.t;
    wait(&core, 0.3);
    CHECK(core.stage == BT_STAGE_CHASE, "heat 100 = chase");
    {
        core.xp += 300;
        long long xp = core.xp;
        wait(&core, 12.0);
        CHECK(!core.active, "standing still: busted");
        CHECK(core.busts == 1, "a bust counted");
        CHECK(core.xp < xp && core.xp >= bt_xp_for_level(core.level), "XP lost, but no level (%lld -> %lld)", xp, core.xp);
        CHECK(core.t < core.cooldown_until, "lie low");
        bt_refresh_offers(&core);
        CHECK(core.offer_count == 0, "no offers while lying low");
        core.phone_open = 1;
        check_hud("cooldown");
        core.phone_open = 0;
        wait(&core, 95.0);
        CHECK(core.offer_count > 0, "offers again after lying low (%d)", core.offer_count);
    }
    events_ok("bust");

    /* ---- a sting: the buyer is the police */
    fresh(10, 6);
    bt_refresh_offers(&core);
    core.offers[0].sting = 0;
    CHECK(bt_take_offer(&core, 0), "take");
    drive(&core, ts_places[core.job.pickup].pos, 11.0f, -1);
    wait(&core, BT_LOAD_S + 0.5);
    drive(&core, ts_places[core.job.dest[0]].pos, 11.0f, -1);
    wait(&core, 2.0);
    CHECK(core.stage == BT_STAGE_CHASE && core.chase_sting, "the sting starts a chase (stage %d)", core.stage);
    flee(&core, 60.0f, 120.0, -0.4f, 1.0f);
    CHECK(core.escapes == 1, "got away from the sting");
    CHECK(core.stings_seen == 1, "sting survived");
    events_ok("sting");

    /* ---- the shop with the game's credits */
    fresh(20, 7);
    bt_shop_buy(&core, BT_UP_SCANNER);
    CHECK(core.credit_buy_item == BT_UP_SCANNER && core.credit_buy_cost == bt_shop_cost(BT_UP_SCANNER), "a purchase waits for the glue");
    bt_shop_credit_done(&core, BT_UP_SCANNER, 1, 475000);
    CHECK(bt_has(&core, BT_UP_SCANNER) && core.game_credits == 475000, "bought");
    core.game_credits = 10;
    bt_shop_buy(&core, BT_UP_JAMMER);
    CHECK(core.credit_buy_item < 0, "too expensive: nothing waits");
    fresh(1, 8);
    bt_shop_buy(&core, BT_UP_JAMMER);
    CHECK(core.credit_buy_item < 0, "level too low");
    events_ok("shop");

    /* ---- cars: express needs a fast car, bulk the room */
    fresh(12, 9);
    {
        BtOffer o;
        memset(&o, 0, sizeof(o));
        o.kind = BT_JOB_EXPRESS, o.grams = 50;
        bt_set_car(&core, ts_cars[car_of_group(TS_GROUP_SALOON)].media);
        CHECK(!bt_car_fits(&core, &o), "express: not in a saloon");
        bt_set_car(&core, ts_cars[car_of_group(TS_GROUP_SUPER)].media);
        CHECK(bt_car_fits(&core, &o), "express: in a supercar");
        o.kind = BT_JOB_BULK, o.grams = 6000;
        CHECK(!bt_car_fits(&core, &o), "bulk: not in a supercar");
        bt_set_car(&core, ts_cars[car_of_group(TS_GROUP_OFFROAD)].media);
        CHECK(bt_car_fits(&core, &o), "bulk: in an off-roader (room %d)", bt_capacity(&core));
        CHECK(bt_car_stealth(&core) < 1.0f, "off-roaders blend in");
    }

    /* ---- many jobs at many levels: they all work, the pay grows */
    {
        int levels[6] = {1, 5, 10, 20, 30, 50};
        for (int li = 0; li < 6; ++li) {
            fresh(levels[li], 100 + (uint32_t)li);
            bt_set_car(&core, ts_cars[car_of_group(TS_GROUP_OFFROAD)].media);
            long long pay_sum = 0;
            int n = 0, xp_sum = 0;
            for (int k = 0; k < 40; ++k) {
                bt_refresh_offers(&core);
                for (int i = 0; i < core.offer_count; ++i, ++n) pay_sum += core.offers[i].pay, xp_sum += core.offers[i].xp;
            }
            printf("level %2d: average offer %7lld CR, %4d XP; XP to the next level %lld\n", levels[li], pay_sum / n, xp_sum / n,
                   bt_xp_need(levels[li]));
            CHECK(pay_sum / n > 1500, "level %d pays something", levels[li]);
        }
    }
    {   /* a tour and a long haul to the end at level 30 in an off-roader */
        fresh(30, 200);
        bt_set_car(&core, ts_cars[car_of_group(TS_GROUP_OFFROAD)].media);
        int done = 0;
        for (int tries = 0; tries < 40 && done < 6; ++tries) {
            bt_refresh_offers(&core);
            int pick = tries % core.offer_count;
            if (!bt_car_fits(&core, &core.offers[pick]) || core.offers[pick].kind == BT_JOB_HUNTED) continue;
            core.offers[pick].sting = -1;
            int kind = core.offers[pick].kind, drops = core.offers[pick].drops;
            int lvl = core.level;
            int paid = calm_job(pick, 14.0f);
            CHECK(paid, "level 30 job kind %d with %d drops pays (busts %d, heat max %.0f, quality %.0f, ambush %lld)", kind, drops, core.busts, core.heat_max, core.quality,
                  core.st[BT_ST_AMBUSH]);
            CHECK(core.level >= lvl, "no level lost");
            ++done;
        }
        CHECK(done >= 4, "jobs done at level 30: %d", done);
        printf("level 30 after %d jobs: level %d, %lld CR\n", done, core.level, core.wallet);
    }

    /* ---- level ups from the start: about how many jobs to level 10 */
    {
        fresh(1, 300);
        int jobs = 0;
        while (core.level < 10 && jobs < 200) {
            bt_refresh_offers(&core);
            core.offers[0].sting = -1;
            if (!bt_car_fits(&core, &core.offers[0])) {
                bt_set_car(&core, ts_cars[car_of_group(TS_GROUP_OFFROAD)].media);
                continue;
            }
            calm_job(0, 10.5f);
            events_ok("career");
            ++jobs;
        }
        CHECK(core.level >= 10, "level 10 reached (%d after %d jobs)", core.level, jobs);
        printf("level 10 after %d calm jobs, %lld CR earned\n", jobs, core.earned);
    }

    /* ---- the patrol and checkpoints exist */
    {
        fresh(25, 400);
        core.police = 2;
        for (int i = 0; i < 300; ++i) wait(&core, 1.0);
        int active = 0;
        for (int i = 0; i < BT_CHECKPOINTS; ++i) active += core.cp[i].place >= 0;
        CHECK(active >= 2, "checkpoints are out (%d)", active);
        core.upgrades |= 1u << BT_UP_SCANNER;
        core.phone_open = 1, core.tab = BT_TAB_MAP;
        TsHud h;
        bt_hud(&core, &h);
        int police = 0;
        for (int i = 0; i < h.map_pin_count; ++i) police += h.map_pin[i].kind == TS_PIN_POLICE;
        CHECK(police >= 2, "the scanner shows them (%d)", police);
    }


    /* ================================================================== 2.0: the empire */
    {
        fresh(30, 900);
        core.game_credits = 50000000;
        core.police = 0;
        core.cp_next = 1e9;
        bt_set_car(&core, ts_cars[car_of_group(TS_GROUP_OFFROAD)].media);
        for (int i = 0; i < BT_PROPS; ++i) CHECK(bt_prop_place(i) >= 0 && strcmp(ts_places[bt_prop_place(i)].name, bt_prop_defs[i].place) == 0,
                                                 "property %d stands at its place (%s)", i, bt_prop_defs[i].place);
        int farm = prop_named("Hinterhof-Grow"), store = prop_named("Garage Magnan"), lab = prop_named("Wohnwagen-Küche");
        int seedshop = prop_named("Green Paradise Growshop");
        CHECK(farm >= 0 && store >= 0 && lab >= 0 && seedshop >= 0, "places found");
        /* buy a farm and a warehouse through the phone */
        CHECK(emp_action(farm, BT_A_BUY), "the farm can be bought");
        CHECK(core.credit_buy_item == BT_BUY_PROP + farm, "the purchase waits for the glue (%d)", core.credit_buy_item);
        pay();
        CHECK(core.props[farm].owned, "farm owned");
        emp_action(store, BT_A_BUY);
        pay();
        CHECK(core.props[store].owned, "warehouse owned");
        /* order seeds: strain, amount, destination; then drive them there */
        CHECK(emp_action(seedshop, BT_A_ORDER_SEEDS), "seed shop");
        CHECK(core.emp_pick == BT_PK_STRAIN_SHOP, "pick a strain");
        pick(9); /* OG Kush (level 8) */
        CHECK(core.emp_pick == BT_PK_AMOUNT, "pick the amount");
        pick(1); /* 25 */
        CHECK(core.emp_pick == BT_PK_DEST, "pick the destination");
        int ids[64], n = bt_emp_pick_list(&core, ids), ai = 0;
        for (int i = 0; i < n; ++i)
            if (ids[i] == farm) ai = i;
        pick(ai);
        CHECK(core.credit_buy_item == BT_BUY_ORDER, "the order waits for payment");
        pay();
        CHECK(core.active && core.job.mode == BT_MODE_TRANSFER && core.job.cargo == BT_CARGO_SEEDS, "the seeds are a transport job");
        run_job(10.5f);
        CHECK(!core.active, "transport done");
        int strain = core.job.item;
        CHECK(core.props[farm].seeds[strain] == 25, "25 seeds at the farm (%d)", core.props[farm].seeds[strain]);
        /* sow */
        CHECK(emp_action(farm, BT_A_SOW), "sow action");
        pick(0);
        CHECK(core.props[farm].grow_plants == bt_prop_defs[farm].slots, "all slots planted (%d)", core.props[farm].grow_plants);
        CHECK(core.props[farm].seeds[strain] == 25 - bt_prop_defs[farm].slots, "seeds used");
        core.phone_open = 1;
        check_hud("empire growing");
        wait(&core, bt_strains[strain].grow_s * bt_prop_defs[farm].grow + 5.0);
        int grams = core.props[farm].stock[BT_DRUGS + strain];
        CHECK(grams > 0 && core.props[farm].grow_plants == 0, "harvested (%d g)", grams);
        events_ok("harvest");
        /* move the harvest to the warehouse */
        CHECK(emp_action(farm, BT_A_MOVE), "move action");
        pick(0);
        n = bt_emp_pick_list(&core, ids), ai = 0;
        for (int i = 0; i < n; ++i)
            if (ids[i] == store) ai = i;
        pick(ai);
        CHECK(core.active && core.job.mode == BT_MODE_TRANSFER && core.job.to_prop == store, "a move job");
        run_job(10.5f);
        CHECK(core.props[store].stock[BT_DRUGS + strain] == grams && core.props[farm].stock[BT_DRUGS + strain] == 0, "moved to the warehouse (%d)",
              core.props[store].stock[BT_DRUGS + strain]);
        /* sell it yourself */
        long long wallet = core.wallet;
        BtOffer own;
        CHECK(bt_own_offer(&core, &own) && own.mode == BT_MODE_OWN && own.from_prop == store, "an offer for own goods");
        CHECK(bt_start_sale(&core, store, BT_DRUGS + strain), "sale starts");
        core.job.sting = -1;
        run_job(10.5f);
        CHECK(core.wallet > wallet, "own goods pay (%lld)", core.wallet - wallet);
        CHECK(core.props[store].stock[BT_DRUGS + strain] < grams, "stock went down");
        events_ok("own sale");
        /* a lab: chemicals in, amphetamine out; a cook restarts it */
        emp_action(lab, BT_A_BUY);
        pay();
        CHECK(core.props[lab].owned, "lab owned");
        core.props[lab].chem[BT_EL_C] = 27, core.props[lab].chem[BT_EL_H] = 39, core.props[lab].chem[BT_EL_N] = 3; /* C9H13N, three steps */
        CHECK(emp_action(lab, BT_A_LAB), "lab action");
        pick(0); /* amphetamine */
        CHECK(core.props[lab].lab_recipe == 0, "the batch runs");
        emp_action(lab, BT_A_COOK);
        pay();
        CHECK(core.props[lab].cooks == 1, "a cook");
        wait(&core, bt_recipes[0].secs + 5.0);
        CHECK(core.props[lab].stock[BT_AMPHETAMIN] > 0, "amphetamine made (%d)", core.props[lab].stock[BT_AMPHETAMIN]);
        CHECK(core.props[lab].lab_recipe == 0, "the cook started the next batch");
        /* street dealers sell from the warehouse */
        core.props[store].stock[BT_KOKAIN] = 2000;
        emp_action(store, BT_A_HIRE);
        pay();
        CHECK(core.props[store].dealers >= 1 || core.props[store].stock[BT_KOKAIN] < 2000, "a dealer");
        wallet = core.wallet;
        wait(&core, 130.0);
        CHECK(core.wallet > wallet && core.props[store].stock[BT_KOKAIN] < 2000, "dealers earn (%lld)", core.wallet - wallet);
        events_ok("dealers");
        /* the market moves, a hype comes */
        wait(&core, 450.0);
        CHECK(core.market_hot >= 0, "a hype");
        /* every view of the new tabs */
        core.phone_open = 1;
        for (int t = 0; t < BT_TABS; ++t) {
            core.tab = t, core.emp_prop = -1, core.prof_view = 0;
            for (int k = 0; k < 30; ++k) {
                check_hud("2.0 tabs");
                bt_phone_next(&core);
            }
        }
        core.tab = BT_TAB_PROFILE;
        for (int v = 0; v < 4; ++v) {
            core.prof_view = v;
            for (int k = 0; k < 15; ++k) check_hud("profile views"), bt_phone_next(&core);
        }
        core.tab = BT_TAB_EMPIRE;
        for (int pi = 0; pi < BT_PROPS; ++pi) {
            core.emp_prop = pi, core.emp_pick = 0;
            for (int k = 0; k < 8; ++k) check_hud("every place"), bt_phone_next(&core);
        }
        core.phone_open = 0, core.emp_prop = -1;

        /* talents */
        int points = bt_talent_points(&core);
        CHECK(points == core.level - 1, "a point per level (%d)", points);
        CHECK(bt_learn(&core, BT_T_SNEAK) && bt_talent(&core, BT_T_SNEAK) == 1, "learn a talent");
        CHECK(bt_talent_points(&core) == points - 1, "a point spent");
        bt_learn(&core, BT_T_SNEAK), bt_learn(&core, BT_T_SNEAK);
        CHECK(!bt_learn(&core, BT_T_SNEAK), "max 3 ranks");
        /* a connection */
        bt_buy(&core, BT_BUY_CONN + BT_C_COP);
        pay();
        CHECK(bt_has_conn(&core, BT_C_COP), "the corrupt cop");
        /* immunity: speeding raises no heat */
        bt_buy(&core, BT_BUY_IMMUNE + 3);
        pay();
        CHECK(bt_immune(&core), "immune");
        bt_refresh_offers(&core);
        int pi = 0;
        while (pi < core.offer_count - 1 && (!bt_car_fits(&core, &core.offers[pi]) || core.offers[pi].kind == BT_JOB_HUNTED)) ++pi;
        core.offers[pi].kind = core.offers[pi].kind == BT_JOB_HUNTED ? BT_JOB_STANDARD : core.offers[pi].kind;
        CHECK(bt_take_offer(&core, pi), "take");
        drive(&core, ts_places[core.job.pickup].pos, 11.0f, -1);
        wait(&core, BT_LOAD_S + 0.5);
        float far[3] = {at[0] + 2500.0f, 0.0f, at[2] + 300.0f};
        drive(&core, far, 50.0f, BT_STAGE_CHASE);
        CHECK(core.heat < 1.0f && core.stage != BT_STAGE_CHASE, "immune: no heat at 180 km/h (%.1f)", core.heat);
        /* a bribe ends a chase */
        core.immune_until = 0.0;
        core.heat = 100.0f, core.heat_rise_t = core.t;
        wait(&core, 0.3);
        CHECK(core.stage == BT_STAGE_CHASE, "chase");
        core.phone_open = 1;
        CHECK(bt_job_action(&core) == BT_BUY_BRIBE, "the job page offers a bribe");
        check_hud("bribe row");
        float w = core.wanted;
        bt_bribe_result(&core, 1);
        CHECK(core.stage == BT_STAGE_DROP && core.wanted == w, "bribed: back to the drop, no new star");
        core.heat = 60.0f;
        CHECK(bt_job_action(&core) == BT_BUY_GREASE, "grease money when hot");
        bt_buy(&core, BT_BUY_GREASE);
        pay();
        CHECK(core.heat <= 10.5f, "grease money: heat -50 (%.1f)", core.heat);
        core.phone_open = 0;
        bt_cancel(&core);
        /* spotters */
        bt_buy(&core, BT_BUY_SPOTTER);
        pay();
        CHECK(core.spotters == 1, "a spotter");
        events_ok("boss");

        /* save and load the empire */
        static char text[65536];
        size_t len = bt_empire_save(&core, text, sizeof(text));
        CHECK(len > 0, "saved (%zu bytes)", len);
        static BtCore again;
        bt_init(&again, 5, 1);
        again.level = core.level;
        bt_empire_load(&again, text);
        CHECK(again.props[farm].owned && again.props[store].owned && again.props[lab].owned, "places loaded");
        CHECK(again.props[store].stock[BT_DRUGS + strain] == core.props[store].stock[BT_DRUGS + strain], "stock loaded");
        CHECK(again.props[lab].cooks == 1 && again.props[lab].lab_recipe == core.props[lab].lab_recipe, "lab loaded");
        CHECK(again.talents[BT_T_SNEAK] == 3 && bt_has_conn(&again, BT_C_COP) && again.spotters == 1, "boss loaded");
        CHECK(again.odo_n == core.odo_n, "odometer loaded");
        size_t len2 = bt_empire_save(&again, text, sizeof(text));
        CHECK(len2 > 0, "saved again");
    }

    /* ---- the odometer: per car, to 100 m */
    {
        fresh(1, 950);
        core.cp_next = 1e9;
        int a = car_of_group(TS_GROUP_SMALL), b = car_of_group(TS_GROUP_SUPER);
        bt_set_car(&core, ts_cars[a].media);
        float to[3] = {at[0] + 1234.0f, 0, at[2]};
        drive(&core, to, 20.0f, -1);
        bt_set_car(&core, ts_cars[b].media);
        float back[3] = {at[0] - 500.0f, 0, at[2]};
        drive(&core, back, 20.0f, -1);
        double ma = bt_odo_metres(&core, ts_cars[a].media), mb = bt_odo_metres(&core, ts_cars[b].media);
        CHECK(fabs(ma - 1234.0) < 25.0 && fabs(mb - 500.0) < 25.0, "metres per car (%.0f, %.0f)", ma, mb);
        char km[32];
        core.german = 1;
        bt_odo_text(&core, 123456.0, km, sizeof(km));
        CHECK(!strcmp(km, "123,4 km"), "odometer text (%s)", km);
        bt_odo_text(&core, 1234599.0, km, sizeof(km));
        CHECK(!strcmp(km, "1.234,5 km"), "odometer thousands (%s)", km);
        core.phone_open = 1, core.tab = BT_TAB_GARAGE;
        check_hud("garage");
    }

    /* ---- 3.0: formulas and elements */
    {
        int n[BT_CHEMS];
        CHECK(bt_formula_count("H2O", n) == 3 && n[BT_EL_H] == 2 && n[BT_EL_O] == 1, "water: 2 H, 1 O");
        CHECK(bt_formula_count("C17H21NO4", n) == 43 && n[BT_EL_C] == 17 && n[BT_EL_H] == 21 && n[BT_EL_N] == 1 && n[BT_EL_O] == 4, "cocaine base");
        CHECK(bt_formula_count("C13H16ClNO", n) == 32 && n[BT_EL_CL] == 1 && n[BT_EL_C] == 13, "ketamine: Cl is chlorine, not C + l");
        CHECK(bt_formula_count("C10H14BrNO2", n) && n[BT_EL_BR] == 1, "2C-B: bromine");
        CHECK(bt_formula_count("C12H17N2O4P", n) && n[BT_EL_P] == 1, "psilocybin: phosphorus");
        CHECK(bt_formula_count("C15H15NO2S", n) && n[BT_EL_S] == 1, "modafinil: sulphur");
        CHECK(bt_formula_count("C10H14INO2", n) && n[BT_EL_I] == 1 && n[BT_EL_N] == 1, "2C-I: iodine and nitrogen");
        CHECK(bt_formula_count("C9H12FN", n) && n[BT_EL_F] == 1, "4-FA: fluorine");
        for (int d = 0; d < BT_DRUGS; ++d) {
            int all = bt_formula_count(bt_drugs[d].formula, n), known = 0;
            for (int k = 0; k < BT_CHEMS; ++k) known += n[k];
            CHECK(all > 0 && all == known, "drug %d: formula %s only known elements", d, bt_drugs[d].formula);
            CHECK(bt_drugs[d].desc_de && strlen(bt_drugs[d].desc_de) > 60 && bt_drugs[d].desc_en && strlen(bt_drugs[d].desc_en) > 60, "drug %d described", d);
            CHECK(valid_utf8(bt_drugs[d].desc_de) && valid_utf8(bt_drugs[d].desc_en), "drug %d text UTF-8", d);
            CHECK(bt_drugs[d].cls >= 0 && bt_drugs[d].cls < BT_CLASSES && bt_drugs[d].pay > 0.5f, "drug %d class/pay", d);
            if (d > BT_HYBRID) {
                int r = bt_recipe_of(d);
                CHECK(r >= 0 && bt_recipes[r].product == d && bt_recipes[r].out > 0, "drug %d has a recipe", d);
                for (int k = 0; r >= 0 && k < BT_CHEMS; ++k) CHECK(bt_recipes[r].need[k] == n[k], "recipe %d needs the formula's atoms", r);
            }
        }
        for (int s = 0; s < BT_STRAINS; ++s) CHECK(strlen(bt_strain_de[s]) > 40 && strlen(bt_strain_en[s]) > 40 && valid_utf8(bt_strain_genes[s]), "strain %d described", s);
        for (int k = 0; k < BT_CHEMS; ++k) CHECK(bt_chems[k].z > 0 && bt_chems[k].mass > 0.9f && bt_chems[k].shops && bt_chems[k].atoms > 0, "element %d data", k);
        char f[64];
        bt_formula_pretty("C11H15NO2", f, sizeof(f));
        CHECK(valid_utf8(f) && !strcmp(f, "C\xE2\x82\x81\xE2\x82\x81H\xE2\x82\x81\xE2\x82\x85NO\xE2\x82\x82"), "subscripts (%s)", f);
    }

    /* ---- 3.0: attributes and consumption */
    {
        fresh(10, 1200);
        CHECK(bt_stat_points(&core) == 3 + 18 + core.bonus_points, "points by level (%d)", bt_stat_points(&core));
        int cap = bt_capacity(&core);
        for (int i = 0; i < 5; ++i) bt_stat_raise(&core, BT_S_STRENGTH);
        CHECK(core.stats[BT_S_STRENGTH] == 5 && bt_capacity(&core) > cap, "packing: more room (%d > %d)", bt_capacity(&core), cap);
        core.props[16].owned = 1, core.props[16].stock[BT_MDMA] = 3;
        CHECK(bt_consume(&core, BT_MDMA) && core.props[16].stock[BT_MDMA] == 2, "one unit consumed");
        CHECK(!bt_consume(&core, BT_HEROIN), "nothing to consume");
        wait(&core, 30.0);
        CHECK(bt_stat(&core, BT_S_CHARISMA) > 0 && bt_trip_level(&core) > 0.0f, "high: charisma up (%d), the screen effect", bt_stat(&core, BT_S_CHARISMA));
        uint32_t px[32 * 18];
        bt_trip_render(&core, px, 32, 18, core.t);
        int lit = 0;
        for (int i = 0; i < 32 * 18; ++i) lit += px[i] >> 24 != 0;
        CHECK(lit > 100, "the overlay draws (%d)", lit);
        float one = bt_trip_level(&core);
        bt_consume(&core, BT_MDMA);
        wait(&core, 25.0);
        CHECK(bt_trip_level(&core) > one, "more units, a stronger effect (%.2f > %.2f)", bt_trip_level(&core), one);
        for (int i = 0; i < 12 && core.st[BT_ST_COLLAPSES] == 0; ++i) {
            core.props[16].stock[BT_METH] += 1;
            bt_consume(&core, BT_METH);
        }
        CHECK(core.st[BT_ST_COLLAPSES] == 1 && core.t < core.cooldown_until, "too much: the emergency room");
        events_ok("consumption");
        core.phone_open = 1, core.tab = BT_TAB_PROFILE, core.prof_view = 9;
        check_hud("body");
    }

    /* ---- 3.0: things, gangs, kits, logbook, telemetry, saving */
    {
        fresh(20, 1300);
        core.now = 1764450000; /* a local clock: 2025-11-29 */
        wait(&core, 1.0);
        CHECK(core.daily_day > 0 && core.daily_goal[0] > 0, "daily goals made");
        bt_buy(&core, BT_BUY_ITEM + 0);
        pay();
        CHECK(core.items[0] && bt_fx(&core, BT_FX_RESPECT) == 1, "gold chain: +1 respect");
        int t = bt_place_terr(5);
        CHECK(t == 0, "place 5 is in Nice (%d)", t);
        float before = core.infl[0][BT_GANGS];
        for (int i = 0; i < 40; ++i) bt_gangs_sale(&core, 5, 30000);
        CHECK(core.infl[0][BT_GANGS] > before + 30.0f && core.owner[0] == BT_GANGS, "selling takes Nice (%.0f %%)", core.infl[0][BT_GANGS]);
        float sum = 0;
        for (int g = 0; g <= BT_GANGS; ++g) sum += core.infl[0][g];
        CHECK(fabsf(sum - 100.0f) < 0.1f, "influence sums to 100");
        bt_buy(&core, BT_BUY_WAR + 6);
        pay();
        CHECK(core.war_terr == 6, "a turf war runs");
        wait(&core, 65.0);
        CHECK(core.war_terr < 0 && core.st[BT_ST_WARS_WON] + core.st[BT_ST_WARS_LOST] == 1, "the war is decided");
        core.phone_open = 1, core.tab = BT_TAB_EMPIRE, core.emp_prop = -1, core.sel = BT_PROPS;
        bt_phone_accept(&core);
        CHECK(core.emp_prop == -2, "territories open");
        check_hud("territories");
        bt_phone_accept(&core);
        check_hud("a territory");
        bt_phone_back(&core), bt_phone_back(&core);
        CHECK(core.emp_prop == -1, "back to the list");
        /* a kit: every element of a recipe at once, at a chemical shop, to the lab */
        int lab = 12;
        core.props[lab].owned = 1;
        int r = bt_recipe_of(BT_MDMA);
        CHECK(emp_action(3, BT_A_ORDER_KIT), "kit action");
        int ids[128], n = bt_emp_pick_list(&core, ids), at_r = -1;
        for (int i = 0; i < n; ++i) if (ids[i] == r) at_r = i;
        CHECK(at_r >= 0, "MDMA kit offered");
        pick(at_r);
        pick(1); /* 3 steps */
        n = bt_emp_pick_list(&core, ids);
        int dest = -1;
        for (int i = 0; i < n; ++i) if (ids[i] == lab) dest = i;
        CHECK(dest >= 0, "the lab is a destination");
        pick(dest);
        pay();
        CHECK(core.active && core.job.cargo == BT_CARGO_KIT, "the kit is a transport");
        run_job(12.0f);
        CHECK(core.props[lab].chem[BT_EL_C] == 33 && core.props[lab].chem[BT_EL_H] == 45 && core.props[lab].chem[BT_EL_N] == 3 && core.props[lab].chem[BT_EL_O] == 6,
              "kit delivered: C11H15NO2 x3 (%d C, %d H)", core.props[lab].chem[BT_EL_C], core.props[lab].chem[BT_EL_H]);
        CHECK((core.el_bought & (1u << BT_EL_C)) && core.st[BT_ST_ATOMS] == 29 * 3, "atoms counted (%lld)", core.st[BT_ST_ATOMS]);
        CHECK(core.log_n >= 1 && core.log_csv[0], "logbook entry and CSV line");
        CHECK(strstr(core.log_csv, "2025-11-29") != NULL, "the date in the logbook (%s)", core.log_csv);
        /* telemetry */
        int slot = core.odo_i;
        CHECK(slot >= 0 && core.tele[slot].drive_s > 10.0 && core.tele[slot].top > 30.0f, "telemetry counts (%.0f s, %.0f km/h)", slot >= 0 ? core.tele[slot].drive_s : 0.0,
              slot >= 0 ? core.tele[slot].top : 0.0f);
        float hs = 0;
        for (int k = 0; k < BT_HIST; ++k) hs += core.tele[slot].hist[k];
        CHECK(fabsf(hs - (float)core.tele[slot].drive_s) < 1.0f, "histogram sums to the driving time");
        char row[160];
        bt_tele_csv_row(&core, 12.5, row, sizeof(row));
        CHECK(!strncmp(row, "12.50,", 6) && strchr(row, '\n'), "CSV row (%s)", row);
        int known = 0;
        for (unsigned i = 0; i < ts_car_count; ++i) known += ts_car_ids[i] > 0;
        CHECK(known > 200, "car IDs known (%d)", known);
        /* every new page draws */
        core.phone_open = 1;
        for (int tab = 0; tab < BT_TABS; ++tab) {
            core.tab = tab, core.v_view = 0, core.v_sel = 0, core.prof_view = 0, core.prof_sel = 0, core.emp_prop = -1;
            for (int k = 0; k < 4; ++k) {
                check_hud("3.0 tab");
                bt_phone_accept(&core);
                check_hud("3.0 page");
                for (int j = 0; j < 3; ++j) bt_phone_next(&core), check_hud("3.0 page next");
                bt_phone_back(&core);
                core.phone_open = 1;
                bt_phone_next(&core);
            }
        }
        for (int v = 4; v <= 9; ++v) {
            core.tab = BT_TAB_PROFILE, core.prof_view = v, core.prof_sel = 0;
            for (int j = 0; j < 12; ++j) check_hud("profile 3.0"), bt_phone_next(&core);
        }
        core.tab = BT_TAB_GOODS, core.v_view = 4, core.v_item = BT_EL_BR;
        check_hud("bromine");
        events_ok("3.0");
        /* saving: everything comes back */
        static char text[256 * 1024];
        size_t len = bt_empire_save(&core, text, sizeof(text));
        CHECK(len > 0, "saved");
        static BtCore again;
        bt_init(&again, 9, 1);
        bt_empire_load(&again, text);
        CHECK(again.items[0] && again.stats[BT_S_STRENGTH] == core.stats[BT_S_STRENGTH] && again.owner[0] == core.owner[0], "things, attributes, turf loaded");
        CHECK(again.log_n == core.log_n && again.st[BT_ST_ATOMS] == core.st[BT_ST_ATOMS] && again.el_bought == core.el_bought, "logbook, statistics loaded");
        CHECK(fabs(again.tele[slot].drive_s - core.tele[slot].drive_s) < 0.2 && again.daily_day == core.daily_day, "telemetry, dailies loaded");
        CHECK(again.props[lab].chem[BT_EL_H] == 45, "elements loaded");
        /* a 2.0 save: the strains move behind the new drugs */
        const char *old = "BLOWTAXI 2\nP 16 0 -1 0 0 3 1 100 0\nS 16 19 500\nS 16 10 77\nC 16 1 5\nH 21\n";
        bt_init(&again, 9, 1);
        bt_empire_load(&again, old);
        CHECK(again.props[16].stock[BT_DRUGS + 3] == 500 && again.props[16].stock[BT_MDMA] == 77, "2.0 stock moved (%d)", again.props[16].stock[BT_DRUGS + 3]);
        CHECK(again.props[16].chem[1] == 0 && again.market_hot == BT_DRUGS + 5, "2.0 chemicals dropped, hype moved");
        CHECK(again.props[16].lab_recipe == bt_recipe_of(BT_MDMA), "2.0 batch kept (%d)", again.props[16].lab_recipe);
    }

    /* ---- 3.0: full-throttle jobs */
    {
        fresh(20, 1400);
        core.cp_next = 1e9;
        int found = 0;
        for (int tries = 0; tries < 200 && !found; ++tries) {
            bt_refresh_offers(&core);
            for (int i = 0; i < core.offer_count; ++i) found |= core.offers[i].kind == BT_JOB_HUNTED;
        }
        CHECK(found, "hunted jobs come at level 20");
    }

    /* ---- 3.1: legal transports, limits, difficulty, upgrades, crew, story, buyers, raids, routes */
    {
        fresh(20, 1500);
        core.cp_next = 1e9;
        /* a seed transport at full speed: no heat, no limit */
        core.props[16].owned = 1, core.props[6].owned = 1, core.props[16].seeds[2] = 40;
        CHECK(bt_start_transfer(&core, 16, 6, BT_CARGO_SEEDS, 2, 40), "seed transport");
        CHECK(bt_job_legal(&core), "seeds are legal");
        drive(&core, ts_places[core.job.pickup].pos, 14.0f, -1);
        wait(&core, BT_LOAD_S + 1.0);
        drive(&core, ts_places[core.job.dest[0]].pos, 45.0f, -1); /* 160 km/h */
        wait(&core, BT_HANDOFF_S + 0.5);
        CHECK(core.heat_max < 1.0f && core.busts == 0, "160 km/h with seeds: no heat (%.1f)", core.heat_max);
        CHECK(!core.active && core.props[6].seeds[2] == 40, "seeds arrived");
        CHECK(core.log_n >= 1 && core.log[(core.log_head + BT_LOG - 1) % BT_LOG].rn >= 2, "the route is in the logbook");
        /* limits */
        core.road = BT_ROAD_TOWN, core.limit_mode = 1;
        core.road_check_t = 0;
        CHECK(bt_limit_for(BT_ROAD_TOWN) == 50, "town 50");
        /* difficulty */
        core.difficulty = 0;
        float easy = bt_diff(&core, 0);
        core.difficulty = 3;
        CHECK(easy < 1.0f && bt_diff(&core, 0) > 1.5f && bt_diff(&core, 1) > 1.0f, "difficulty scales heat and pay");
        core.difficulty = 1;
        /* building a property up */
        int st0 = bt_prop_free(&core, 16);
        bt_buy(&core, BT_BUY_PROPUP + 16);
        pay();
        CHECK(bt_prop_lvl(&core, 16) == 2 && bt_prop_free(&core, 16) > st0, "warehouse level 2: more room");
        /* things with levels */
        int home = -1;
        for (int i = 0; i < BT_ITEMS; ++i) if (bt_items[i].cat == BT_IC_HOME && bt_items[i].level <= 20) { home = i; break; }
        CHECK(home >= 0, "a home to buy");
        bt_buy(&core, BT_BUY_ITEM + home), pay();
        int fx1 = bt_fx(&core, bt_items[home].fx);
        long long c2 = bt_item_cost(&core, home);
        bt_buy(&core, BT_BUY_ITEM + home), pay();
        CHECK(core.items[home] == 2 && bt_fx(&core, bt_items[home].fx) == 2 * fx1 && c2 > bt_items[home].cost, "a home upgraded: double effect");
        /* the crew */
        for (int i = 0; i < 4; ++i) bt_buy(&core, BT_BUY_CREW), pay();
        bt_buy(&core, BT_BUY_CREWGEAR), pay();
        CHECK(core.crew_n == 4 && core.crew_gear == 1 && bt_crew_power(&core) > 4.0f, "a crew of four, equipped");
        /* the story told */
        int lines = 0;
        for (int k = 0; k < 400; ++k) {
            wait(&core, 1.0);
            TsEvent e[TS_MAX_EVENTS];
            int n = bt_take_events(&core, e, TS_MAX_EVENTS);
            for (int i = 0; i < n; ++i) {
                lines += e[i].kind == TS_EV_FEED;
                CHECK(valid_utf8(e[i].title) && valid_utf8(e[i].text), "story text UTF-8");
            }
        }
        CHECK(core.story_done & 1u && lines >= 5, "chapters told (%x, %d lines)", core.story_done, lines);
        /* buyers and cars */
        bt_set_car(&core, ts_cars[car_of_group(TS_GROUP_SUPER)].media);
        CHECK(!bt_client_ok(&core, 1) && bt_client_ok(&core, 3), "students refuse a supercar, rappers want one");
        char tr[96];
        bt_car_traits_text(&core, tr, sizeof(tr));
        CHECK(valid_utf8(tr) && tr[0], "car traits (%s)", tr);
        /* a raid is announced, the goods moved away in time */
        core.props[17].owned = 1, core.props[17].stock[BT_KOKAIN] = 3000;
        core.raid_prop = 17, core.raid_at = core.t + 60.0;
        core.props[17].stock[BT_KOKAIN] = 0, core.props[16].stock[BT_KOKAIN] += 3000; /* moved */
        wait(&core, 70.0);
        CHECK(core.raid_prop < 0 && core.props[16].stock[BT_KOKAIN] == 3000, "the raid found empty shelves");
        /* pages: stock, crew, books */
        core.phone_open = 1, core.tab = BT_TAB_EMPIRE, core.emp_prop = -1, core.sel = BT_PROPS + 1;
        bt_phone_accept(&core);
        CHECK(core.emp_prop == -3, "stock page");
        check_hud("stock");
        bt_phone_accept(&core);
        CHECK(core.emp_prop >= 0, "stock: to a place");
        core.emp_prop = -2, core.v_view = 0, core.v_sel = 0;
        bt_phone_accept(&core);
        CHECK(core.v_view == 2, "crew page");
        check_hud("crew");
        int book = -1;
        for (int i = 0; i < BT_ITEMS; ++i) if (bt_items[i].cat == BT_IC_BOOK) { book = i; break; }
        bt_buy(&core, BT_BUY_ITEM + book), pay();
        core.tab = BT_TAB_SHOP, core.v_view = 1, core.v_item = 1 + BT_IC_BOOK, core.v_sel = 0;
        bt_phone_accept(&core);
        CHECK(core.v_view == 2 && core.v_item == book, "reading a book");
        check_hud("book");
        for (int cat = 0; cat < BT_ITEM_CATS; ++cat) {
            core.v_view = 1, core.v_item = 1 + cat;
            for (int k = 0; k < 20; ++k) check_hud("shop category"), bt_phone_next(&core);
        }
        core.tab = BT_TAB_PROFILE, core.prof_view = 7, core.prof_sel = 0;
        bt_phone_accept(&core);
        CHECK(core.log_map, "logbook route map");
        check_hud("route map");
        events_ok("3.1");
        static char text[256 * 1024];
        bt_empire_save(&core, text, sizeof(text));
        static BtCore again;
        bt_init(&again, 9, 1);
        bt_empire_load(&again, text);
        CHECK(again.items[home] == 2 && again.crew_n == 4 && again.crew_gear == 1 && again.props[16].lvl == 2 && again.story_done == core.story_done,
              "3.1 saved and loaded");
        CHECK(again.log_n == core.log_n && again.log[(again.log_head + BT_LOG - 1) % BT_LOG].rn == core.log[(core.log_head + BT_LOG - 1) % BT_LOG].rn, "routes loaded");
        for (int i = 0; i < BT_ITEMS; ++i) CHECK(bt_item_flavor_de[i] && bt_item_flavor_en[i] && valid_utf8(bt_item_flavor_de[i]), "item %d described", i);
        for (int i = 0; i < BT_ITEMS; ++i)
            if (bt_items[i].place) {
                int found = 0;
                for (unsigned k = 0; k < ts_place_count; ++k) found |= !strcmp(ts_places[k].name, bt_items[i].place);
                CHECK(found, "home %d at a real place (%s)", i, bt_items[i].place);
            }
        int named = 0;
        for (unsigned i = 0; i < ts_car_count; ++i) named += ts_car_name_of[i] >= 0;
        CHECK(named > 250 && ts_car_name_by_id(1108) && !strcmp(ts_car_name_by_id(1108), "1985 Ford RS200 Evolution"), "the game's car names (%d)", named);
    }
    /* ================================================================== 4.0 */
    {   /* the tables: every drug, every strain, an icon each */
        for (int d = 0; d < BT_DRUGS; ++d) {
            int counts[BT_CHEMS];
            CHECK(bt_drugs[d].de && bt_drugs[d].en && bt_drugs[d].desc_de && bt_drugs[d].desc_en && bt_drugs[d].formula, "drug %d complete", d);
            CHECK(bt_drugs[d].de && bt_formula_count(bt_drugs[d].formula, counts) > 0, "drug %d formula", d);
            CHECK(bt_drugs[d].level >= 1 && bt_drugs[d].level <= BT_MAX_LEVEL && bt_drugs[d].value > 0, "drug %d level and value", d);
            CHECK(valid_utf8(bt_drugs[d].desc_de) && valid_utf8(bt_drugs[d].desc_en), "drug %d text", d);
        }
        for (int s = 0; s < BT_STRAINS; ++s) {
            CHECK(bt_strains[s].name && bt_strains[s].name[0] && bt_strain_de[s] && bt_strain_en[s] && bt_strain_genes[s], "strain %d complete", s);
            CHECK(bt_strains[s].value > 0 && bt_strains[s].grow_s > 0 && bt_strains[s].yield > 0 && bt_strains[s].level <= 800, "strain %d numbers", s);
            for (int k = 0; k < s; ++k) CHECK(strcmp(bt_strains[s].name, bt_strains[k].name), "strain %d and %d same name %s", s, k, bt_strains[s].name);
        }
        for (int p = 0; p < BT_PRODUCTS; ++p) CHECK(bt_product_icon(p) >> 24, "product %d icon", p);
        for (int b = 0; b < BT_BIZ; ++b) CHECK(bt_biz_place(b) > 0 && !strcmp(ts_places[bt_biz_place(b)].name, bt_biz[b].place), "business %d at %s", b, bt_biz[b].place);
        for (int s = 0; s < BT_SITES; ++s) CHECK(!strcmp(ts_places[bt_site_place(s)].name, bt_sites[s].place), "site %d at %s", s, bt_sites[s].place);
        int named = 0;
        for (unsigned i = 0; i < ts_car_count; ++i) {
            char lab[96];
            bt_car_label(ts_cars[i].media, lab, sizeof(lab));
            named += strcmp(lab, ts_cars[i].media) != 0 && lab[0] >= '1' && lab[0] <= '2';
        }
        CHECK(named == (int)ts_car_count, "every car has its year and real name (%d of %u)", named, ts_car_count);
    }
    {   /* level 1000, the cars' levels */
        CHECK(bt_level_for_xp(bt_xp_for_level(1000)) == 1000 && bt_level_for_xp(bt_xp_for_level(1000) - 1) == 999, "level 1000");
        CHECK(bt_level_for_xp(bt_xp_for_level(1000) * 2) == 1000, "no level over 1000");
        printf("4.0: XP to level 100: %lld, 500: %lld, 1000: %lld; level bonus 1000: %lld\n", bt_xp_for_level(100), bt_xp_for_level(500), bt_xp_for_level(1000), bt_level_bonus(1000));
        CHECK(bt_car_level_of(bt_car_xp_at(1000)) == 1000 && bt_car_level_of(0) == 1, "car level 1000");
        fresh(400, 4001);
        char un[300] = "";
        bt_v4_unlock_text(&core, 401, un, sizeof(un));
        CHECK(un[0] && valid_utf8(un), "level 401 unlocks something: %s", un);
        CHECK(bt_v4_route_max(&core) > 7000, "longer drives at level 400");
    }
    {   /* a job that needs a certain car; switching to a car that doesn't fit fails it */
        fresh(20, 4002);
        bt_set_car(&core, ts_cars[car_of_group(TS_GROUP_OFFROAD)].media);
        put_car(&core, 5);
        bt_refresh_offers(&core);
        int pi = -1;
        for (int i = 0; i < core.offer_count; ++i)
            if (core.offers[i].mode == BT_MODE_CONTRACT && bt_car_fits(&core, &core.offers[i]) && core.offers[i].kind != BT_JOB_HUNTED) pi = i;
        CHECK(pi >= 0, "a contract to take");
        if (pi >= 0) {
            core.offers[pi].req = BT_RQ_GROUP, core.offers[pi].req_val = TS_GROUP_OFFROAD, core.offers[pi].req_lvl = core.offers[pi].req_skill_lvl = 0;
            core.offers[pi].sting = -1;
            CHECK(bt_take_offer(&core, pi), "take the off-roader job");
            bt_set_car(&core, ts_cars[car_of_group(TS_GROUP_OFFROAD) + 0].media);
            CHECK(core.active, "the same car: still running");
            bt_set_car(&core, ts_cars[car_of_group(TS_GROUP_SMALL)].media);
            CHECK(!core.active && core.v4.car_fails == 1, "a small car: the job failed (%d)", core.active);
        }
        BtOffer o;
        memset(&o, 0, sizeof(o));
        o.req = BT_RQ_ORIGIN, o.req_val = BT_OR_JP;
        int jp = -1, de = -1;
        for (unsigned i = 0; i < ts_car_count; ++i) {
            if (jp < 0 && bt_car_origin((int)i) == BT_OR_JP) jp = (int)i;
            if (de < 0 && bt_car_origin((int)i) == BT_OR_DE) de = (int)i;
        }
        bt_set_car(&core, ts_cars[jp].media);
        CHECK(bt_v4_car_ok(&core, &o, NULL, 0), "JDM: a Japanese car fits");
        bt_set_car(&core, ts_cars[de].media);
        char why[160];
        CHECK(!bt_v4_car_ok(&core, &o, why, sizeof(why)) && why[0], "JDM: a German car doesn't (%s)", why);
        o.req = BT_RQ_MODEL, o.req_val = de;
        CHECK(bt_v4_car_ok(&core, &o, NULL, 0), "the exact model fits");
        o.req = BT_RQ_NONE, o.req_skill = BT_CS_DEALER, o.req_skill_lvl = 50;
        CHECK(!bt_v4_car_ok(&core, &o, why, sizeof(why)), "dealer 50 needed: %s", why);
        bt_prof(&core)->sxp[BT_CS_DEALER] = bt_car_xp_at(50);
        CHECK(bt_v4_car_ok(&core, &o, NULL, 0), "dealer 50 reached");
        for (unsigned i = 0; i < ts_car_count; ++i) CHECK(bt_car_class((int)i) >= BT_PC_D && bt_car_class((int)i) <= BT_PC_X, "car %u class", i);
    }
    {   /* a legal job: no heat, the car's business skill */
        fresh(15, 4003);
        bt_set_car(&core, ts_cars[car_of_group(TS_GROUP_SALOON)].media);
        put_car(&core, 5);
        BtOffer lg;
        int got = 0;
        for (int k = 0; k < 30 && !got; ++k) got = bt_v4_legal_offer(&core, &lg, 1) && lg.kind != BT_JOB_PARCEL && lg.kind != BT_JOB_JDM;
        CHECK(got, "a legal offer");
        if (got) {
            core.offers[0] = lg, core.offer_count = 1;
            long long w = core.wallet;
            int paid = calm_job(0, 30.0f);
            CHECK(paid && core.wallet > w, "the legal job pays");
            CHECK(core.heat_max < 1.0f, "no heat on a legal job at 108 km/h (%.0f)", core.heat_max);
            CHECK(core.v4.legal_done == 1 && bt_prof(&core)->sxp[BT_CS_BUSINESS] > 0, "counted for the car");
            CHECK(core.v4.tmode_m[BT_TM_LEGAL] > 100.0, "the kilometres counted as legal");
        }
    }
    {   /* businesses, training, plantations, kitchens */
        fresh(60, 4004);
        int gym = -1;
        for (int b = 0; b < BT_BIZ; ++b)
            if (bt_biz[b].type == BT_BZ_GYM && gym < 0) gym = b;
        bt_buy(&core, BT_BUY_BIZ + gym);
        pay();
        CHECK(core.v4.biz[gym] == 1, "bought the gym");
        long long w = core.wallet;
        wait(&core, 65.0);
        CHECK(core.wallet > w, "the gym pays");
        put_car(&core, bt_biz_place(gym));
        int st = bt_stat(&core, BT_S_STRENGTH);
        bt_buy(&core, BT_BUY_TRAIN + gym);
        pay();
        CHECK(bt_stat(&core, BT_S_STRENGTH) == st + 1, "trained strength");
        bt_buy(&core, BT_BUY_TRAIN + gym);
        CHECK(core.credit_buy_item < 0, "sore muscles: not again at once");
        int field = 0, kitchen = 9; /* the poppy field, the heroin kitchen */
        core.game_credits = 50000000;
        bt_buy(&core, BT_BUY_PROP + 6);
        pay(); /* a place to store it */
        bt_buy(&core, BT_BUY_SITE + field);
        pay();
        bt_buy(&core, BT_BUY_SITE + kitchen);
        pay();
        CHECK(core.v4.site[field] && core.v4.site[kitchen], "bought field and kitchen");
        wait(&core, bt_sites[field].grow_s + 5.0);
        CHECK(core.v4.site_raw[field] > 0 || core.v4.site_made > 0, "harvested raw opium");
        wait(&core, bt_sites[field].grow_s + 5.0);
        CHECK(core.v4.site_made > 0, "the kitchen made heroin (%lld)", core.v4.site_made);
    }
    {   /* the market: dealer prices, wholesale */
        fresh(30, 4005);
        bt_buy(&core, BT_BUY_PROP + 6);
        pay();
        bt_dealer_price_next(&core, 6, BT_KOKAIN);
        CHECK(bt_dealer_price(&core, 6, BT_KOKAIN) == 120, "price 120 %%");
        float pf, vol_dear, vol_cheap;
        core.v4.dprice[6][BT_KOKAIN] = 200;
        vol_dear = bt_market_dealer(&core, 6, BT_KOKAIN, &pf);
        core.v4.dprice[6][BT_KOKAIN] = 60;
        vol_cheap = bt_market_dealer(&core, 6, BT_KOKAIN, &pf);
        CHECK(vol_cheap > vol_dear, "cheaper sells more (%.2f > %.2f)", vol_cheap, vol_dear);
        int t = 0;
        while (t < BT_TERRS && !bt_market_has(&core, t, BT_KOKAIN)) ++t;
        CHECK(bt_market_wholesale(&core, t, BT_KOKAIN) < bt_market_street(&core, t, BT_KOKAIN), "wholesale is cheaper");
        long long before = bt_stock_total(&core, BT_KOKAIN);
        CHECK(bt_market_buy(&core, t, BT_KOKAIN, 100), "wholesale buy");
        pay();
        CHECK(bt_stock_total(&core, BT_KOKAIN) == before + 100, "100 g in store");
        int diff = 0;
        for (int a = 1; a < BT_TERRS; ++a) diff |= fabsf(bt_market_demand(&core, a, BT_MDMA) - bt_market_demand(&core, 0, BT_MDMA)) > 0.05f;
        CHECK(diff, "areas want different things");
    }
    {   /* the casino: every game, and the slots' return */
        fresh(40, 4006);
        for (int g = 1; g < BT_CAS_GAMES; ++g) {
            core.tab = BT_TAB_CASINO, core.phone_open = 1;
            core.v4.cas.game = 0, core.v4.city_sel = g - 1;
            bt_v4_accept(&core);
            CHECK(core.v4.cas.game == g, "game %d chosen", g);
            check_hud("casino choose");
            core.v4.city_sel = g == BT_CAS_LOTTO || g == BT_CAS_ROULETTE ? 2 : 1; /* play */
            bt_v4_accept(&core);
            pay();
            CHECK(core.v4.cas.state >= 1, "game %d running", g);
            for (int k = 0; k < 12 && core.v4.cas.state == 1; ++k) {
                if (g == BT_CAS_BLACKJACK || g == BT_CAS_SCRATCH) core.v4.city_sel = 1, bt_v4_accept(&core);
                wait(&core, 0.5);
                check_hud("casino play");
            }
            CHECK(core.v4.cas.state == 2, "game %d over (%s)", g, core.v4.cas.msg);
            check_hud("casino result");
        }
        long long in = 0, out = 0;
        core.v4.cas.game = BT_CAS_SLOTS, core.v4.cas.stake = 100;
        for (int k = 0; k < 20000; ++k) {
            bt_cas_paid(&core, 1);
            core.v4.cas.spin_t = core.t - 1.0;
            long long w = core.wallet;
            bt_cas_step(&core);
            in += 100, out += core.wallet - w;
        }
        printf("4.0: slots return %.1f %%\n", 100.0 * (double)out / (double)in);
        CHECK(out > in * 70 / 100 && out < in * 105 / 100, "slots return 70..105 %% (%lld / %lld)", out, in);
    }
    {   /* six stars: the helicopter, spike strips, roadblocks; a safe house */
        fresh(30, 4007);
        bt_set_car(&core, ts_cars[car_of_group(TS_GROUP_SPORTS)].media);
        bt_refresh_offers(&core);
        int pi = 0;
        while (pi < core.offer_count - 1 && !bt_car_fits(&core, &core.offers[pi])) ++pi;
        core.offers[pi].kind = BT_JOB_HUNTED, core.offers[pi].mode = BT_MODE_CONTRACT;
        CHECK(bt_take_offer(&core, pi), "take a hunted job");
        core.wanted = 5.0f;
        drive(&core, ts_places[core.job.pickup].pos, 11.0f, -1);
        wait(&core, BT_LOAD_S + 0.5);
        CHECK(core.stage == BT_STAGE_CHASE, "hunted: the chase");
        CHECK(core.v4.heli_until > core.t && core.v4.heli_n == 1, "a helicopter at 5 stars");
        int hz = 0;
        for (int i = 0; i < BT_HAZARDS; ++i) hz += core.v4.hz[i].until > core.t;
        CHECK(hz >= 2, "spike strip and roadblock (%d)", hz);
        check_hud("chase with a helicopter");
        flee(&core, 60.0f, 20.0, 1.0f, 0.3f);
        CHECK(core.active && core.stage == BT_STAGE_CHASE, "the helicopter: no escape by speed alone");
        bt_cancel(&core);
        core.active = 0, core.wanted = 3.0f;
        bt_buy(&core, BT_BUY_PROP + 6);
        pay();
        put_car(&core, bt_prop_place(6));
        wait(&core, 16.0);
        CHECK(core.wanted < 2.5f, "a safe house: one star less (%.1f)", core.wanted);
        char s6[32];
        bt_stars(6.0f, s6, sizeof(s6));
        CHECK(strlen(s6) == 18, "six stars");
    }
    {   /* every new page, with a car that drove */
        fresh(120, 4008);
        bt_set_car(&core, ts_cars[car_of_group(TS_GROUP_SUPER)].media);
        float v[3] = {40.0f, 0, 0};
        for (int i = 0; i < 300; ++i) at[0] += v[0] / 30.0f, sample(&core, at, v);
        core.phone_open = 1;
        int tabs[3] = {BT_TAB_CITY, BT_TAB_GARAGE, BT_TAB_CASINO};
        for (int ti = 0; ti < 3; ++ti) {
            core.tab = tabs[ti];
            core.v4.city_view = core.v4.gar_view = 0, core.v4.city_sel = core.v4.gar_sel = 0, core.v4.cas.game = 0;
            for (int step = 0; step < 60; ++step) {
                check_hud("v4 page");
                int r = step % 7;
                if (r < 3) bt_phone_next(&core);
                else if (r < 5) bt_phone_accept(&core), core.credit_buy_item = -1;
                else bt_phone_back(&core), core.phone_open = 1;
            }
        }
        TsHud h;
        core.tab = BT_TAB_GARAGE, core.v4.gar_view = 1, core.v4.gar_item = core.odo_i, core.v4.gar_sel = 0;
        bt_hud(&core, &h);
        CHECK(h.row_count >= 6, "the car card");
        for (int view = 2; view <= 7; ++view) {
            core.v4.gar_view = view;
            check_hud("garage view");
        }
        for (int view = 0; view <= 23; ++view) {
            core.tab = BT_TAB_CITY, core.v4.city_view = view, core.v4.city_item = view == 23 ? 3 * 1000 + BT_KOKAIN : 0, core.v4.city_sel = 0;
            check_hud("city view");
        }
    }
    {   /* saving and loading 4.0, and a 3.x file's strains */
        fresh(70, 4009);
        bt_set_car(&core, ts_cars[car_of_group(TS_GROUP_SUPER)].media);
        bt_prof(&core)->xp = 123456, bt_prof(&core)->tal[3] = 4, bt_prof(&core)->rec[BT_REC_0_100] = 3.25f;
        core.v4.biz[5] = 3, core.v4.site[2] = 2, core.v4.dprice[6][BT_MDMA] = 140, core.v4.train[BT_S_LUCK] = 7;
        core.props[6].owned = 1, core.props[6].stock[BT_DRUGS + 250] = 77;
        static char buf[1 << 20];
        size_t n = bt_empire_save(&core, buf, sizeof(buf));
        CHECK(n > 0 && !strncmp(buf, "BLOWTAXI 4", 10), "saved 4.0");
        const char *media = core.car_media;
        char keep[48];
        snprintf(keep, sizeof(keep), "%s", media);
        fresh(70, 4010);
        bt_empire_load(&core, buf);
        bt_set_car(&core, keep);
        CHECK(bt_prof(&core) && bt_prof(&core)->xp == 123456 && bt_prof(&core)->tal[3] == 4 && fabsf(bt_prof(&core)->rec[BT_REC_0_100] - 3.25f) < 0.01f, "car career loaded");
        CHECK(core.v4.biz[5] == 3 && core.v4.site[2] == 2 && core.v4.dprice[6][BT_MDMA] == 140 && core.v4.train[BT_S_LUCK] == 7, "businesses, sites, prices, training");
        CHECK(core.props[6].stock[BT_DRUGS + 250] == 77, "a bred strain in stock");
        fresh(10, 4011);
        bt_empire_load(&core, "BLOWTAXI 3\nP 6 0 -1 0 0 -1 1 0 0\nS 6 55 40\nS 6 9 5\n");
        CHECK(core.props[6].stock[BT_DRUGS + 4] == 40 && core.props[6].stock[9] == 5, "3.x: strain 4 moved behind the new goods");
    }
    {   /* the telemetry CSV: the mode column */
        fresh(5, 4012);
        char row[256];
        bt_tele_csv_row(&core, 1.0, row, sizeof(row));
        int commas = 0;
        for (const char *q = row; *q; ++q) commas += *q == ',';
        CHECK(commas == 8 && strstr(row, ",free"), "telemetry row with the mode: %s", row);
        CHECK(strstr(bt_tele_csv_head, ",mode") != NULL, "telemetry head");
    }
    printf("%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
