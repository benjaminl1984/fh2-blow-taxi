#ifndef BT_BLOW_INTERNAL_H
#define BT_BLOW_INTERNAL_H
/* Helpers shared by blow.c (the game) and blow_hud.c (what the phone and the HUD show). Not for the glue. */
#include "blow.h"
#include "stops.h"
#include "cars.h"

#define T(c, de, en) ((c)->german ? (de) : (en))

/* from jobs.c / shop.c (Horizon Transit's core, reused) */
void row(TsHud *h, const char *label, const char *value, int heading);
void row_meter(TsHud *h, float full, int quality);
float clampf(float v, float lo, float hi);
int ts_scroll_first(int n, int sel, int visible);

/* blow.c */
float bt_dist(const float a[3], const float b[3]);
const char *bt_place(const BtCore *c, int place); /* the place's name in the player's language */
int bt_nearest_town(const BtCore *c, const float at[3], float *dist);
void bt_km(const BtCore *c, char *out, size_t size, float metres);
void bt_time(char *out, size_t size, double seconds);
int bt_speed_shown(const BtCore *c, int kmh);
const char *bt_speed_unit(const BtCore *c);
const char *bt_cr(const BtCore *c, long long v);
void bt_stars(float wanted, char *out, size_t size);  /* "★★☆☆☆" */
int bt_carrying(const BtCore *c);
float bt_cop_xz(const BtCore *c, float out[2]);       /* the chasing car's position; returns the gap in metres */
int bt_checkpoint_known(const BtCore *c, int i);      /* the player knows where it is (scanner, or near) */
float bt_heat_rate_hint(const BtCore *c);              /* 0..1: how fast the heat rises now (the HUD's colour) */

void bt_utf8_trim(char *s);

/* 2.0 */
#define SUPPLIERS_FIRST_BUYER 8                         /* bt_contacts: 0..7 suppliers, then buyers */
int bt_begin_job(BtCore *c, const BtOffer *o);          /* starts a job (the car fits) */
void bt_bribe_result(BtCore *c, int success);           /* a bribe in a chase */
float bt_escape_need(const BtCore *c);
const char *bt_pickup_name(const BtCore *c, const BtOffer *o);
const char *bt_buyer_name(const BtCore *c, const BtOffer *o, int drop);                  /* metres to get away */
int bt_emp_actions(const BtCore *c, int prop, int *out);
int bt_emp_pick_list(const BtCore *c, int *ids);
long long bt_order_cost(const BtCore *c, int action, int item, int amount); /* action 0 seeds, 1 chemicals, 2 a kit */
int bt_count_owned(const BtCore *c, int kind);
enum { BT_A_BUY = 1, BT_A_ORDER_SEEDS, BT_A_ORDER_CHEM, BT_A_SOW, BT_A_LAB, BT_A_MOVE, BT_A_SELL, BT_A_HIRE, BT_A_FIRE, BT_A_COOK, BT_A_ORDER_KIT, BT_A_UPGRADE };
enum { BT_PK_NONE = 0, BT_PK_STRAIN_SHOP, BT_PK_STRAIN_SOW, BT_PK_CHEM, BT_PK_RECIPE, BT_PK_PRODUCT, BT_PK_AMOUNT, BT_PK_DEST, BT_PK_KIT };

/* 4.0: blow.c's helpers for the v4 modules */
void bt_toast(BtCore *c, int icon, int sound, const char *title, const char *text);
void bt_chat(BtCore *c, int style, const char *who, const char *text);
void bt_sound(BtCore *c, int which);
void bt_save_now(BtCore *c);
uint32_t bt_rnd(BtCore *c);
float bt_rnd_unit(BtCore *c);
int bt_rnd_below(BtCore *c, int n);
void bt_fail_job(BtCore *c, const char *title, const char *text); /* the job ends as failed (logged as cancelled) */
void bt_gain_xp(BtCore *c, int xp);
extern int bt_load_from_v3, bt_load_odo_base;
int bt_pick_place(BtCore *c, const float from[3], float min_m, float max_m, const int *avoid, int n_avoid);
int bt_place_index(const char *name); /* v4_biz.c: a ts_places name, -1 none */
void bt_market_init(BtCore *c);
void bt_market_step(BtCore *c);
float bt_market_demand(const BtCore *c, int terr, int product);
long long bt_market_street(const BtCore *c, int terr, int product);
long long bt_market_wholesale(const BtCore *c, int terr, int product);
int bt_market_has(const BtCore *c, int terr, int drug);
int bt_dealer_price(const BtCore *c, int prop, int product);
void bt_dealer_price_next(BtCore *c, int prop, int product);
float bt_market_dealer(BtCore *c, int prop, int product, float *price_f);
void bt_market_sold(BtCore *c, int terr, int product, int units);
int bt_market_best_terr(const BtCore *c, int product);
int bt_market_buy(BtCore *c, int terr, int drug, int amount);
void bt_market_bought(BtCore *c, int ok);
void bt_v4_cars_step(BtCore *c, double dt);
long long bt_car_xp_at(int level);
int bt_tree_nodes(int branch);
const char *bt_tree_name(const BtCore *c, int b, int k);
float bt_tree_value(const BtCore *c, int odo, int b);
float bt_tree_need(int b, int k);
void bt_biz_step(BtCore *c);
void bt_sites_step(BtCore *c);
int bt_biz_place(int b);
int bt_site_place(int s);

/* the cards in the ride panel */
void bt_card_push(BtCore *c, const TsCard *k);

#endif
