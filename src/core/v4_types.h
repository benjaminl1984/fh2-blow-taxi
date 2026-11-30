#ifndef BT_V4_TYPES_H
#define BT_V4_TYPES_H
/* Blow Taxi 4.0: the state that is new in 4.0 (BtCore.v4). Included by blow.h before BtCore. */
#include <stdint.h>

/* every car levels up on its own, like a role-playing character: one level and ten skills, each up to 1000 */
#define BT_CAR_MAX_LEVEL 1000
enum {
    BT_CS_COURIER = 0, /* deliveries of any kind */
    BT_CS_DEALER,      /* drug deals for buyers */
    BT_CS_SMUGGLE,     /* big loads, transports, cartel work */
    BT_CS_ESCAPE,      /* chases you got away from */
    BT_CS_SPEED,       /* driving fast (time over 150 km/h, top speed) */
    BT_CS_DRIFT,       /* drifting (time over 15 degrees) */
    BT_CS_DISTANCE,    /* kilometres */
    BT_CS_STEALTH,     /* jobs without being noticed */
    BT_CS_VIP,         /* VIPs, parties, chauffeur work */
    BT_CS_BUSINESS,    /* legal jobs: taxi, food, newspapers, parcels */
    BT_CAR_SKILLS
};
/* each car's own talent tree: 4 branches of 5 talents, each up to 10 ranks; a point every 5 car levels */
#define BT_CAR_TAL 20
#define BT_CAR_TAL_MAX 10
/* what the kilometres were driven for (the telemetry tells them apart) */
enum { BT_TM_FREE = 0, BT_TM_ILLEGAL, BT_TM_LEGAL, BT_TM_FLIGHT, BT_TM_FOOT, BT_TMODES };
/* records, as Gripline measures them: seconds 0-100 and 0-200 km/h, a quarter mile (time and speed at its end),
   braking from 100 km/h (metres), top speed */
enum { BT_REC_0_100 = 0, BT_REC_0_200, BT_REC_QM, BT_REC_QM_KMH, BT_REC_BRAKE, BT_REC_TOP, BT_RECS };

typedef struct {
    long long xp, sxp[BT_CAR_SKILLS];
    unsigned char tal[BT_CAR_TAL];
    int bonus_pts;             /* talent points from the workshop */
    int jobs_ill, jobs_leg, jobs_fail, escapes, busts, crashes;
    long long earned;
    float mode_m[BT_TMODES], mode_s[BT_TMODES];
    float rec[BT_RECS];        /* 0 = not measured yet */
    float max_heat, max_stars;
    unsigned tele_nodes;       /* the telemetry talents (like fh2_telemetrie.html) already rewarded (bits) */
} BtCarProf;

/* legal businesses: kiosks, restaurants, gyms ... at real places (v4_biz.c) */
#define BT_BIZ 56
#define BT_BIZ_LVL_MAX 10
/* plantations and processing: opium fields, coca, mushrooms, kitchens and labs (v4_biz.c) */
#define BT_SITES 18
#define BT_SITE_LVL_MAX 10
/* the police's tools from 2 stars on */
#define BT_HAZARDS 6
enum { BT_HZ_SPIKES = 0, BT_HZ_ROADBLOCK, BT_HZ_HELI };
typedef struct {
    float x, z;
    double until;
    int kind, hit;
} BtHazard;

/* the casino app */
enum { BT_CAS_NONE = 0, BT_CAS_SLOTS, BT_CAS_BLACKJACK, BT_CAS_SCRATCH, BT_CAS_LOTTO, BT_CAS_ROULETTE, BT_CAS_DICE, BT_CAS_GAMES };
typedef struct {
    int game, state;           /* state: 0 choose the stake, 1 playing, 2 result */
    int stake_i;               /* index into the stakes */
    long long stake, win;
    int paid;                  /* the stake was paid (credits) */
    int reel[3], reel_to[3];
    double spin_t;
    signed char pc[10], dc[10];/* blackjack: cards 1..52, 0 none */
    int pn, dn, deck_i;
    unsigned char deck[52];
    unsigned char field[9];    /* scratch card: symbols */
    unsigned revealed;
    unsigned char pick[6], draw[7];
    int pick_n, choose;        /* lotto: numbers picked, the number under the cursor; roulette: the bet */
    int number;                /* roulette, dice */
    long long total_in, total_out, best;
    int games, jackpots, streak;
    char msg[96];
} BtCasino;

typedef struct {
    BtCarProf carp[256];       /* by the odometer's slot (BT_ODO) */
    /* records being measured */
    int r_from0;
    double r_t0;
    float r_m0;
    int r_got100, r_got200, r_gotqm, brake_on;
    float brake_m;
    float grec[BT_RECS];
    short grec_car[BT_RECS];
    double tmode_m[BT_TMODES], tmode_s[BT_TMODES];
    int mode_now;
    double fast_s, drift_s;    /* skill time not yet turned into XP */
    float km_acc;
    /* on foot (Gripline) */
    int gripline, on_foot;
    double foot_t0, foot_s;
    float foot_m, foot_pos[3];
    int foot_drops;
    /* the wanted level's tools, safe houses */
    BtHazard hz[BT_HAZARDS];
    double hz_t, heli_until, safe_since;
    int hz_hits, safe_uses, heli_n, blocks_n, spikes_n;
    float stars_max;
    /* businesses and sites */
    unsigned char biz[BT_BIZ];
    double biz_t;
    long long biz_earned, biz_paid;
    int legal_done;
    unsigned char train[11];   /* BT_STATS: trained points on top */
    double train_until[11];
    int trained;
    unsigned char site[BT_SITES];
    int site_raw[BT_SITES], site_out[BT_SITES];
    double site_end[BT_SITES], site_proc_end[BT_SITES];
    long long site_made;
    /* the casino */
    BtCasino cas;
    /* the phone */
    int city_view, city_sel, city_item, gar_view, gar_sel, gar_item;
    /* the job's car (a change to a car that doesn't fit fails it) */
    char job_car[48];
    int car_fails;
    /* deleting the save or the telemetry (the glue does it) */
    int wipe_request, wipe_armed;
    double wipe_t;
    /* level-ups: the newest unlock message */
    int unlock_seen;
    /* the market (v4_market.c): demand per area (the 9 territories) and drug, the wholesalers' supply,
       your street dealers' prices per place and product (percent of the street price, 0 = 100) */
    float demand[9][128], supply[9][128];
    unsigned char dprice[24][408];
    int mk_ev_terr, mk_ev_drug, mk_ev_up;
    double mk_ev_until, mk_t;
    long long mk_bought, mk_sold;
    int ws_terr, ws_drug, ws_amount, ws_prop;   /* a wholesale purchase waiting for the credits */
    long long ws_cost;
    int no_demand;                               /* dealer rounds that sold nothing at your price */
} BtV4;

#endif
