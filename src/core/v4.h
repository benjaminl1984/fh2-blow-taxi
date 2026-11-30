#ifndef BT_V4_H
#define BT_V4_H
/* Blow Taxi 4.0: level 1000, every car its own levels, skills and talent tree, jobs that need a certain car,
   legal businesses (kiosks, restaurants, gyms ...), plantations and kitchens, a wanted level of 6 stars with
   helicopters, roadblocks and spike strips, safe houses, on foot with Gripline, a casino app, icons.
   Included at the end of blow.h. */

/* what a job needs the car to be (BtOffer.req) */
enum {
    BT_RQ_NONE = 0,
    BT_RQ_MAKE,      /* one maker (req_val: index in bt_makes) */
    BT_RQ_MODEL,     /* exactly this car (req_val: ts_cars index) */
    BT_RQ_GROUP,     /* a kind of car (req_val: TS_GROUP_) */
    BT_RQ_CLASS,     /* at least this performance class (req_val: BT_PC_) */
    BT_RQ_CLASS_MAX, /* at most this class: a sleeper, nothing flashy */
    BT_RQ_ORIGIN,    /* cars from one country (req_val: BT_OR_) */
    BT_RQ_GROUP_CLASS, /* a kind of car and at least a class (req_val group, req_val2 class) */
    BT_RQ_ORIGIN_CLASS,/* a country and at least a class */
    BT_RQ_OPEN,      /* an open car (roadster, convertible) */
    BT_RQ_VAN,       /* a van (Transit, box truck) */
    BT_RQS
};
/* performance classes, as the game names them (estimated from price and kind, exact with tools/gen_cars.py) */
enum { BT_PC_D = 0, BT_PC_C, BT_PC_B, BT_PC_A, BT_PC_S1, BT_PC_S2, BT_PC_X, BT_PCS };
/* where the makers come from */
enum { BT_OR_JP = 0, BT_OR_DE, BT_OR_IT, BT_OR_US, BT_OR_GB, BT_OR_FR, BT_OR_SE, BT_OR_AU, BT_OR_OTHER, BT_ORS };

/* legal goods (BT_CARGO_LEGAL's item) */
enum { BT_LG_NEWS = 0, BT_LG_PIZZA, BT_LG_FOOD, BT_LG_PARCEL, BT_LG_GUEST, BT_LG_PARTS, BT_LG_VIP, BT_LG_FLOWERS, BT_LG_BREAD, BT_LG_MEDS, BT_LEGAL_GOODS };

/* business types */
enum {
    BT_BZ_KIOSK = 0, BT_BZ_PIZZA, BT_BZ_RESTAURANT, BT_BZ_IMBISS, BT_BZ_SUSHI, BT_BZ_BAKERY, BT_BZ_PARCEL, BT_BZ_TAXI, BT_BZ_LIMO,
    BT_BZ_GYM, BT_BZ_BOXING, BT_BZ_DOJO, BT_BZ_DRIVING, BT_BZ_LIBRARY, BT_BZ_GARDEN, BT_BZ_PHARMACY, BT_BZ_WORKSHOP, BT_BZ_CARWASH,
    BT_BZ_BAR, BT_BZ_CLUB, BT_BZ_FLOWERS, BT_BZ_JDM, BT_BZ_CASINO, BT_BZ_SALON, BT_BZ_TYPES
};
typedef struct {
    const char *name;        /* the shop's name ("Edicola Rossi") */
    const char *place;       /* ts_places name */
    int type;                /* BT_BZ_ */
    int level;
    long long cost;
    int income;              /* CR per game hour at level 1 (clean money) */
} BtBizDef;
extern const BtBizDef bt_biz[BT_BIZ];
typedef struct {
    const char *de, *en, *what_de, *what_en;
    int job;                 /* the legal job it gives (BT_JOB_, -1 none) */
    int train;               /* the attribute it trains (BT_S_, -1 none; -2 the car's talent points, -3 the boss's talents) */
    int train_cost;          /* CR per session at level 1 */
} BtBizType;
extern const BtBizType bt_biz_types[BT_BZ_TYPES];

/* plantations and processing */
enum { BT_SITE_FIELD = 0, BT_SITE_KITCHEN };
typedef struct {
    const char *de, *en;
    const char *place;
    int kind;                /* BT_SITE_FIELD grows raw, BT_SITE_KITCHEN turns raw into a product */
    int raw, product;        /* the raw good it grows / takes, the product it makes (-1 none) */
    int level;
    long long cost;
    int grow_s;              /* game seconds per harvest (fields) or batch (kitchens) at level 1 */
    int amount;              /* units per harvest / batch at level 1 */
    int ratio;               /* a kitchen: raw units per product unit (raw -1: chemical sets bought per 5 batches) */
    const char *what_de, *what_en;
} BtSiteDef;
extern const BtSiteDef bt_sites[BT_SITES];

/* 4.0: one bred strain's growing facts */
typedef struct {
    int flower_days;         /* flowering time (days in real life) */
    int env;                 /* 0 indoor, 1 outdoor, 2 both */
    int autoflower;
    float thc, cbd;          /* percent */
    int sativa;              /* percent sativa */
} BtStrainX;
extern BtStrainX bt_strainx[BT_STRAINS];
void bt_strains_setup(void);
float bt_strain_time_mult(int strain, int prop);   /* the farm's environment against the strain's */
float bt_strain_yield_mult(int strain, int prop);
int bt_farm_env(int prop);                         /* 0 indoor, 1 outdoor, 2 greenhouse */

/* the casino */
#define BT_CAS_STAKES 6
extern const long long bt_cas_stakes[BT_CAS_STAKES];

/* purchases (bt_buy codes, 4.0) */
#define BT_BUY_V4 1000
#define BT_BUY_BIZ 1000      /* + business: buy it or build it up */
#define BT_BUY_TRAIN 1100    /* + business: a training session there */
#define BT_BUY_SITE 1200     /* + site: buy or build up */
#define BT_BUY_CASINO 1300   /* the casino's stake */
#define BT_BUY_SAFE 1301     /* lie low in a safe house: the wanted level gone */
#define BT_BUY_BLISTER 1302  /* the pharmacy: a box of blister strips */

/* ---- functions (v4_*.c) ---- */
void bt_v4_init(BtCore *c);
void bt_v4_step(BtCore *c, double dt);
/* cars */
int bt_car_class(int car_index);                   /* BT_PC_, -1 unknown */
const char *bt_pc_name(int pc);                    /* "A", "S1" ... */
int bt_car_origin(int car_index);                  /* BT_OR_ */
const char *bt_origin_name(const BtCore *c, int o);
int bt_make_count(void);
const char *bt_make_name(int i);
int bt_make_of(int car_index);                     /* index in the makers, -1 none */
BtCarProf *bt_prof(BtCore *c);                     /* the driven car's profile (NULL none) */
const BtCarProf *bt_prof_c(const BtCore *c);
long long bt_car_xp_need(int level);
int bt_car_level_of(long long xp);
int bt_car_level(const BtCarProf *p);
int bt_car_skill(const BtCarProf *p, int s);
const char *bt_car_skill_name(const BtCore *c, int s);
int bt_car_tal_points(const BtCarProf *p);         /* free points */
const char *bt_car_tal_name(const BtCore *c, int t);
const char *bt_car_tal_what(const BtCore *c, int t);
int bt_car_tal_req(int t);                         /* the car level a talent needs */
int bt_car_tal(const BtCore *c, int t);            /* the driven car's rank */
void bt_car_gain(BtCore *c, int skill, long long xp);
/* jobs */
void bt_v4_offer(BtCore *c, BtOffer *o, int must_fit);  /* the car a job needs */
int bt_v4_car_ok(const BtCore *c, const BtOffer *o, char *why, size_t size); /* 1 = fits; else the reason */
void bt_v4_req_text(const BtCore *c, const BtOffer *o, char *out, size_t size); /* "nur JDM · Klasse A+" ("" none) */
int bt_v4_legal_offer(BtCore *c, BtOffer *o, int must_fit); /* a business job; 0 none possible */
void bt_v4_job_begin(BtCore *c);
void bt_v4_car_changed(BtCore *c);                 /* bt_set_car: another car during a job */
void bt_v4_job_end(BtCore *c, int result);         /* bt_log_job: car XP, statistics */
float bt_v4_pay_mult(const BtCore *c, const BtOffer *o);
float bt_v4_heat_mult(const BtCore *c);
float bt_v4_escape_mult(const BtCore *c);
float bt_v4_capacity_mult(const BtCore *c);
float bt_v4_time_mult(const BtCore *c);
int bt_kind_is_legal(int kind);
const char *bt_legal_goods_name(const BtCore *c, int item, int many);
/* the wanted level (6 stars), police tools, safe houses */
void bt_v4_chase_start(BtCore *c);
int bt_v4_chase_step(BtCore *c);                   /* 1 = got away (helicopter shaken off at a safe house) */
float bt_v4_cop_speed_mult(const BtCore *c);
int bt_v4_safe_near(const BtCore *c, float within); /* a safe place's ts_places index, -1 none */
/* on foot */
void bt_v4_foot_key(BtCore *c);                    /* the walk key (Gripline's F / LS+Y) */
int bt_v4_on_foot(const BtCore *c);
/* levels */
void bt_v4_unlock_text(const BtCore *c, int level, char *out, size_t size);
long long bt_v4_level_bonus(int level);
int bt_v4_route_max(const BtCore *c);              /* metres: longer drives with the level */
/* purchases */
int bt_v4_buy(BtCore *c, int code);                /* 1 = handled */
long long bt_v4_cost(const BtCore *c, int code);
void bt_v4_purchase_done(BtCore *c, int code, int ok);
/* businesses, sites */
int bt_biz_lvl(const BtCore *c, int b);
long long bt_biz_cost(const BtCore *c, int b);     /* buy, or the next level */
long long bt_train_cost(const BtCore *c, int b);
int bt_biz_near(const BtCore *c, int b);           /* standing at it */
int bt_biz_of_type(const BtCore *c, int type, int owned_only, const float from[3]); /* the nearest, -1 none */
long long bt_site_cost(const BtCore *c, int s);
int bt_train_bonus(const BtCore *c, int stat);
/* the phone: city, garage, casino */
int bt_v4_tab(int tab);
void bt_v4_hud(const BtCore *c, TsHud *h);
void bt_v4_next(BtCore *c, int dir);
void bt_v4_accept(BtCore *c);
int bt_v4_back(BtCore *c);
void bt_garage_tele(const BtCore *c, TsHud *h, int odo); /* world_hud.c: the old telemetry page */
/* the casino */
void bt_cas_hud(const BtCore *c, TsHud *h);
void bt_cas_next(BtCore *c, int dir);
void bt_cas_accept(BtCore *c);
int bt_cas_back(BtCore *c);
void bt_cas_paid(BtCore *c, int ok);
void bt_cas_step(BtCore *c);
/* icons: (shape << 24) | 0xRRGGBB, for TsHud.row_icon */
uint32_t bt_product_icon(int product);
uint32_t bt_biz_icon(int type);
/* saving */
void bt_v4_save(const BtCore *c, char *out, size_t cap, size_t *n);
int bt_v4_load_line(BtCore *c, const char *line);
/* the telemetry CSV's mode column */
const char *bt_tm_name(const BtCore *c, int m);
int bt_tm_now(const BtCore *c);

#endif
