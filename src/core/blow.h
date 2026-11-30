#ifndef BT_BLOW_H
#define BT_BLOW_H
/* Blow Taxi: the courier game. Pure C, no Windows and no game calls, so it can be tested on any PC
   (tests/test_blow.c). The glue (src/blow_mod.c) feeds it the own car's state from the game's car update and
   asks it every 100 ms what the phone and the HUD show and where the GPS should point.

   You pick up packages from a supplier and drive them to buyers. Drive inconspicuously: speeding over the local
   limit, harsh driving, crashes, police checkpoints and patrols raise the HEAT. At 100 % the police come after
   you: get away or lose the load. XP and levels unlock more goods, bigger amounts, longer routes and new kinds
   of jobs (express in fast cars, tours, long hauls, bulk loads in vans, celebrity deliveries, cartel deals).

   Everything here is a game: the goods are names and numbers in a racing game's free roam. One BtCore,
   guarded by the glue's lock. The phone and the HUD are drawn from a TsHud (jobs.h, phone_draw.c). */

#include <stddef.h>
#include <stdint.h>
#include "jobs.h"
#include "v4_types.h"

#define BT_MAX_LEVEL 1000      /* 4.0: was 50 */
#define BT_OFFERS 3
#define BT_MAX_DROPS 4
#define BT_TRAIL 1024          /* the chase: car positions every BT_TRAIL_STEP metres */
#define BT_TRAIL_STEP 10.0f
#define BT_CHECKPOINTS 4
#define BT_CONTACTS 24
#define BT_SETTING_ROWS 20 /* 4.0: was 14 (too small for the 15 rows of 3.1) */
#define BT_STRAINS 300        /* cannabis strains you can grow (4.0: 20 hand-made, the rest bred by bt_strains_setup) */
#define BT_STRAINS_V3 20
#define BT_CHEMS 10           /* 3.0: the chemical elements the formulas are made of */
#define BT_RECIPES (BT_DRUGS - 3) /* 3.0: every drug but the three cannabis kinds, from its real molecular formula */
#define BT_PROPS 24           /* fixed places on the map: shops, farms, labs, warehouses */
#define BT_ODO 256            /* cars on the odometer */

/* the goods */
enum { BT_SATIVA = 0, BT_INDICA, BT_HYBRID, BT_AMPHETAMIN, BT_KETAMIN, BT_KOKAIN, BT_OPIUM, BT_CRACK, BT_METH, BT_HEROIN,
       /* 2.0 */
       BT_MDMA, BT_LSD, BT_DMT, BT_3MMC, BT_2CB, BT_1PLSD,
       /* 3.0 */
       BT_LACHGAS, BT_ETHANOL, BT_TABAK, BT_KOFFEIN, BT_POPPERS, BT_KAVA, BT_ABSINTH, BT_PILZE, BT_HASCH, BT_EPHEDRIN,
       BT_KRATOM, BT_KHAT, BT_SPICE, BT_GHB, BT_CODEIN, BT_FLIEGENPILZ, BT_ETHYLPHEN, BT_DXM, BT_4FA, BT_MEPHEDRON,
       BT_GBL, BT_MODAFINIL, BT_METHYLON, BT_MDA, BT_WAX, BT_ALPRAZOLAM, BT_MESKALIN, BT_2CI, BT_MORPHIN, BT_PCP,
       BT_TILIDIN, BT_SALVIA, BT_AYAHUASCA, BT_5MEO, BT_IBOGAIN,
       /* 4.0: raw goods and intermediates */
       BT_ROHOPIUM, BT_KOKABLATT, BT_KOKAPASTE, BT_MOHNSTROH,
       /* 4.0: magic mushrooms (12 species) */
       BT_P_CUBENSIS, BT_P_SEMILANCEATA, BT_P_CYANESCENS, BT_P_AZURESCENS, BT_P_PANAEOLUS, BT_P_TAMPANENSIS, BT_P_MEXICANA,
       BT_P_OVOIDEA, BT_P_SUBAERUGINOSA, BT_P_NATALENSIS, BT_P_ALBINO, BT_P_CINCTULUS,
       /* 4.0: prescription drugs (blister strips, pharmacies, doctors) */
       BT_OXYCODON, BT_TRAMADOL, BT_FENTANYL, BT_HYDROMORPHON, BT_METHADON, BT_BUPRENORPHIN, BT_TAPENTADOL, BT_PREGABALIN,
       BT_GABAPENTIN, BT_DIAZEPAM, BT_LORAZEPAM, BT_CLONAZEPAM, BT_ZOLPIDEM, BT_METHYLPHENIDAT, BT_LISDEXAMFETAMIN, BT_PROMETHAZIN,
       /* 4.0: new psychoactive substances and vapes */
       BT_3CMC, BT_APVP, BT_25I, BT_4HOMET, BT_ETIZOLAM, BT_FLUBROMAZOLAM, BT_BROMAZOLAM, BT_3MEOPCP, BT_2FDCK, BT_DCK, BT_1CPLSD,
       BT_MDPV, BT_NEP, BT_2MMC, BT_HHC, BT_THCVAPE, BT_DMTVAPE, BT_NIKOTINVAPE,
       /* 4.0: cannabis products */
       BT_ROSIN, BT_EDIBLES, BT_KIEF,
       BT_DRUGS };
#define BT_DRUGS_V3 51       /* the save files of 3.x counted this many */
#define BT_DRUGS_V2 16       /* the save files of 2.0 counted this many */
/* 3.0: the chemical elements (bt_chems) */
enum { BT_EL_C = 0, BT_EL_H, BT_EL_N, BT_EL_O, BT_EL_F, BT_EL_P, BT_EL_S, BT_EL_CL, BT_EL_BR, BT_EL_I };
/* 3.0: kinds of substances (the consumption's effect, the lexicon) */
enum { BT_CL_CANNA = 0, BT_CL_STIM, BT_CL_EMPATH, BT_CL_PSY, BT_CL_DISSO, BT_CL_OPIOID, BT_CL_DEPR, BT_CL_MILD, BT_CL_OTHER, BT_CLASSES };
/* 3.0: what a drug is counted in */
enum { BT_U_G = 0, BT_U_TRIP, BT_U_PIECE, BT_U_ML };
/* 3.0: the attributes (stat points) */
enum { BT_S_DRIVE = 0, BT_S_STEALTH, BT_S_TRADE, BT_S_CHARISMA, BT_S_CHEM, BT_S_BOTANY, BT_S_STAMINA, BT_S_STRENGTH, BT_S_RESPECT,
       BT_S_LUCK, BT_S_NERVES /* 3.1: the heat goes down faster */, BT_STATS };
#define BT_STAT_MAX 20
/* products: the goods (0 .. BT_DRUGS-1), then the strains from your own farms */
#define BT_PRODUCTS (BT_DRUGS + BT_STRAINS)

/* the kinds of jobs */
enum {
    BT_JOB_STANDARD = 0, /* one package, one buyer */
    BT_JOB_EXPRESS,      /* fast: only sports cars, supercars, rally hatches; speeding counts less, the clock counts more */
    BT_JOB_TOUR,         /* 2 to 4 buyers in a row */
    BT_JOB_LONG,         /* across the map */
    BT_JOB_BULK,         /* a big load: needs the room (off-roader, van, bus); harsh driving damages the goods */
    BT_JOB_VIP,          /* a celebrity: only a fine car (super saloon, supercar, classic); very discreet */
    BT_JOB_CARTEL,       /* the big one: lots of goods, long, a patrol is sure to come */
    /* 3.0: full throttle */
    BT_JOB_RUSH,         /* against the clock: speeding counts little, every second early pays */
    BT_JOB_HOTSHOT,      /* hot goods: keep above 70 km/h or they spoil (and the buyer is waiting) */
    BT_JOB_HUNTED,       /* the police are on you from the pickup: shake them off, then deliver */
    BT_JOB_PARTY,        /* 3.1: a VIP party: discreet, fine cars; influence, sometimes a new connection */
    /* 4.0: legal jobs (no police, no heat) from the businesses, and the dead drop */
    BT_JOB_TAXI,         /* passengers: smooth and on time (Uber) */
    BT_JOB_NEWS,         /* newspapers from a kiosk: many short stops in a row */
    BT_JOB_FOOD,         /* food from a restaurant: it cools down, hurry */
    BT_JOB_PARCEL,       /* parcels: vans only (Ford Transit bonus) */
    BT_JOB_JDM,          /* a JDM meet: Japanese cars only */
    BT_JOB_LIMO,         /* chauffeur: a fine saloon, very smooth */
    BT_JOB_DEADDROP,     /* illegal: the last metres on foot (Gripline), no buyer to meet */
    BT_JOB_KINDS
};

/* the job's stages */
enum { BT_STAGE_PICKUP = 0, BT_STAGE_LOADING, BT_STAGE_DROP, BT_STAGE_HANDOFF, BT_STAGE_CHASE };

/* the phone's tabs while no job runs */
enum { BT_TAB_JOBS = 0, BT_TAB_EMPIRE, BT_TAB_CITY, BT_TAB_GOODS, BT_TAB_MAP, BT_TAB_GARAGE, BT_TAB_PROFILE, BT_TAB_SHOP, BT_TAB_CASINO, BT_TAB_SETTINGS, BT_TABS }; /* 4.0: city, casino */

/* the shop: bits of BtCore.upgrades */
enum {
    BT_UP_SCANNER = 0, /* police scanner: checkpoints on the whole map, an early warning */
    BT_UP_TINT,        /* tinted windows: every car a bit less conspicuous */
    BT_UP_CONTACTS,    /* contact book: one more offer, 10 % more pay */
    BT_UP_BURNER,      /* burner phones: an escape raises no wanted level */
    BT_UP_STASH,       /* hidden compartment: 50 % more room, checkpoints see less */
    BT_UP_SUSPENSION,  /* air suspension: the goods take half the damage */
    BT_UP_PLATES,      /* fake plates: heat and wanted level cool down faster */
    BT_UP_INFORMANT,   /* an informant: undercover buyers are marked */
    BT_UP_LAWYER,      /* a lawyer: being caught costs less XP and less time */
    BT_UP_JAMMER,      /* radio jammer: easier to get away */
    BT_UP_RADIO,       /* 3.0: police radio: patrol cars on the phone's map, police-free areas told in advance */
    BT_UPGRADES
};

/* Blow Taxi's own sounds (TsEvent.sound, TS_EV_SOUND; the glue plays them from sounds/) */
enum { BT_SOUND_SIREN = 40, BT_SOUND_BUST, BT_SOUND_LEVELUP, BT_SOUND_HANDOFF, BT_SOUND_ESCAPE, BT_SOUND_RADIO };

/* the speed limit's kind of road (the sign) */
enum { BT_ROAD_UNKNOWN = 0, BT_ROAD_TOWN, BT_ROAD_COUNTRY, BT_ROAD_DIRT, BT_ROAD_MOTORWAY, BT_ROAD_OFFROAD };

typedef struct {
    const char *de, *en;     /* "Kokain" */
    const char *street;      /* a nickname for the chat ("Schnee") */
    int level;               /* unlocked from this level */
    int value;               /* 2.0: market value, CR per unit (gram or trip) */
    float risk;              /* heat multiplier */
    float xp;                /* XP multiplier */
    int grams_min, grams_max;/* a standard job's amount at its first level */
    int unit;                /* 3.0: BT_U_ (2.0: 1 = trips) */
    float pay;               /* 3.0: pay factor of a contract */
    const char *formula;     /* 3.0: the real molecular formula of the active substance ("C17H21NO4") */
    int cls;                 /* 3.0: BT_CL_ */
    float strength;          /* 3.0: how strong one unit hits (consumption) */
    float addictive;         /* 3.0: 0..1 */
    const char *desc_de, *desc_en; /* 3.0: the lexicon */
} BtDrug;
extern const BtDrug bt_drugs[BT_DRUGS];

typedef struct {
    const char *de, *en;
    int level;               /* unlocked from this level */
    float pay, xp, heat;     /* multipliers */
    float amount;            /* times a standard job's amount */
    float avg_speed;         /* m/s for the time limit */
    unsigned cars;           /* allowed car groups (1 << TS_GROUP_), 0 = any (if the goods fit) */
} BtJobKind;
extern const BtJobKind bt_kinds[BT_JOB_KINDS];

typedef struct {
    const char *name;        /* a fictional contact's nickname */
    int supplier;            /* 1 hands out the goods, 0 buys */
} BtContact;
extern const BtContact bt_contacts[BT_CONTACTS];

typedef struct {
    int kind, drug, grams;
    int supplier;                       /* contact */
    int pickup;                         /* place (ts_places) */
    int drops;                          /* 1..BT_MAX_DROPS */
    int dest[BT_MAX_DROPS], client[BT_MAX_DROPS];
    float pickup_m;                     /* straight metres car -> pickup when offered */
    float trip_m;                       /* estimated road metres pickup -> all drops */
    float limit_s;                      /* time limit from the pickup to the last drop */
    int pay, xp;                        /* expected pay (CR) and XP when all goes well */
    int sting;                          /* the drop (0..) whose buyer is undercover police, -1 none */
    float risk;                         /* how hot it is, 0..1, shown as a warning */
    /* 2.0: own goods and transports */
    int mode;                           /* BT_MODE_ */
    int cargo, item, amount;            /* BT_CARGO_, the product / strain / chemical, how much (g, trips, seeds, units) */
    int from_prop, to_prop;             /* -1 = none (a contract's supplier / buyer) */
    float heat_mult;                    /* 1 = as the goods say */
    int ctype;                          /* 3.1: the kind of buyer (bt_clients) */
    /* 4.0: what the car must be (BT_RQ_), the car's level and a skill level it needs */
    int req, req_val, req_val2;
    int req_lvl, req_skill, req_skill_lvl;
    int biz;                            /* 4.0: a legal job's business (-1 none) */
    int mods;                           /* 4.0: challenges (BT_MOD_ bits) */
} BtOffer;

/* 3.1: kinds of buyers and the cars they accept */
#define BT_CLIENTS 9
typedef struct {
    const char *de, *en, *what_de, *what_en;
    unsigned needs, likes;   /* car groups (1 << TS_GROUP_); needs 0 = any */
    float amount, pay, xp;
    int single;              /* single doses */
} BtClient;
extern const BtClient bt_clients[BT_CLIENTS];


typedef struct {
    int place;                          /* -1 = none */
    double until;
    float radius;
} BtCheckpoint;

/* 2.0: the empire */
enum { BT_TYPE_SATIVA = 0, BT_TYPE_INDICA, BT_TYPE_HYBRID };
typedef struct {
    const char *name;        /* a well-known strain */
    int type;                /* BT_TYPE_ */
    int level;               /* its seeds are sold from this level */
    int seed_cost;           /* CR per seed */
    int grow_s;              /* game seconds from seed to harvest (a normal farm) */
    int yield;               /* grams per plant */
    int value;               /* CR per gram */
} BtStrain;
extern BtStrain bt_strains[BT_STRAINS]; /* 4.0: filled by bt_strains_setup */

/* 3.0: a chemical element, with real data. Shops sell it as it occurs (H2 in bottles, S8 in sacks ...); the
   labs count atoms ("units"): a formula C11H15NO2 takes 11 C, 15 H, 1 N, 2 O per batch step. */
typedef struct {
    const char *sym, *de, *en;
    const char *form;        /* how it is sold: "H\xE2\x82\x82" (H2) */
    int atoms;               /* atoms in one container (H2: 2) */
    const char *unit_de, *unit_en; /* the container */
    int cost;                /* CR per atom unit */
    int weight;              /* grams per atom unit (the car's room, with the packing) */
    unsigned shops;          /* which chemical shops sell it (bits: 1 Dupont, 2 Rossi, 4 Durance) */
    int z;                   /* atomic number */
    float mass;              /* standard atomic weight, u */
    int group, period;
    const char *state_de, *state_en;
    float melt, boil;        /* degrees Celsius at normal pressure */
    const char *density;     /* with its unit */
    const char *found_de, *found_en; /* discovered: when, by whom */
    const char *fact_de, *fact_en;
} BtChem;
extern const BtChem bt_chems[BT_CHEMS];

typedef struct {
    int product;             /* the drug it makes */
    int tier;                /* the lab it needs at least */
    unsigned char need[BT_CHEMS]; /* units per batch (times the lab's batch size) */
    int out;                 /* units out per batch */
    int secs;                /* game seconds */
} BtRecipe;
extern BtRecipe bt_recipes[BT_RECIPES]; /* 3.0: made from the formulas by bt_chem_setup() */
extern const char *bt_strain_de[BT_STRAINS], *bt_strain_en[BT_STRAINS]; /* 3.0: the strains' descriptions (4.0: bred ones too) */
extern const char *bt_strain_genes[BT_STRAINS];

enum { BT_PROP_SEEDSHOP = 0, BT_PROP_CHEMSHOP, BT_PROP_FARM, BT_PROP_LAB, BT_PROP_WAREHOUSE, BT_PROP_KINDS };
typedef struct {
    const char *name;
    const char *place;       /* the ts_places name it stands at */
    int kind, tier, level;
    long long cost;          /* 0 = a shop (not for sale) */
    int storage;             /* grams it holds */
    int slots;               /* plants (a farm) */
    float grow, yield;       /* a farm's speed (time factor) and harvest factor */
} BtPropDef;
extern const BtPropDef bt_prop_defs[BT_PROPS];

typedef struct {
    int owned, dealers;
    int stock[BT_PRODUCTS];  /* grams / trips */
    int seeds[BT_STRAINS];
    int chem[BT_CHEMS];
    int grow_strain, grow_plants;
    double grow_end;
    int lab_recipe, lab_mult;
    double lab_end;
    int blocked;             /* a harvest or a batch waits for room */
    int cooks;               /* 2.0: drug cooks in a lab: faster, more, they start the next batch themselves */
    int lvl;                 /* 3.1: built up 1..5 (0 = 1): more room, plants, bigger batches */
} BtProp;
#define BT_PROP_LVL_MAX 5

/* 2.0: the talent tree: 3 branches of 4, each up to 3 ranks; one point per level */
enum {
    BT_T_CALM = 0, BT_T_SNEAK, BT_T_GETAWAY, BT_T_SHOCKS,        /* driver */
    BT_T_HAGGLE, BT_T_BULK, BT_T_REGULARS, BT_T_MARKET,         /* dealer */
    BT_T_GREEN, BT_T_CHEMIST, BT_T_LOGISTICS, BT_T_NETWORK,     /* boss */
    BT_TALENTS
};
#define BT_TALENT_MAX 3
typedef struct {
    const char *de, *en, *what_de, *what_en;
    int level;               /* from this level */
} BtTalent;
extern const BtTalent bt_talents[BT_TALENTS];

/* 2.0: connections: people you know, bought once */
enum { BT_C_COP = 0, BT_C_SEEDS, BT_C_HARBOUR, BT_C_CLUB, BT_C_PHARMA, BT_C_MAYOR, BT_C_JUDGE, BT_C_CARTEL, BT_CONNECTIONS };
typedef struct {
    const char *de, *en, *what_de, *what_en;
    int level;
    long long cost;
} BtConnection;
extern const BtConnection bt_connections[BT_CONNECTIONS];

/* 2.0: immunity: bought for a while, by level */
#define BT_IMMUNITY 4
typedef struct {
    const char *de, *en;
    int level, minutes;
    long long cost;
} BtImmunity;
extern const BtImmunity bt_immunity[BT_IMMUNITY];
#define BT_SPOTTERS_MAX 5

/* what a job carries */
enum { BT_MODE_CONTRACT = 0, BT_MODE_OWN, BT_MODE_TRANSFER, BT_MODE_LEGAL /* 4.0: a business job */ };
enum { BT_CARGO_PRODUCT = 0, BT_CARGO_SEEDS, BT_CARGO_CHEM, BT_CARGO_KIT /* 3.0: every element of a recipe at once */, BT_CARGO_LEGAL /* 4.0: bt_legal_goods */ };

typedef struct {
    char media[40];
    double metres;
} BtOdo;

/* credit purchases waiting for the glue (credit_buy_item): upgrades, then these */
#define BT_BUY_PROP 100
#define BT_BUY_DEALER 200
#define BT_BUY_ORDER 300
#define BT_BUY_CONN 400      /* + connection */
#define BT_BUY_IMMUNE 450    /* + tier */
#define BT_BUY_BRIBE 500     /* the police in a chase */
#define BT_BUY_GREASE 501    /* grease money: the heat goes down */
#define BT_BUY_WANTED 502    /* a star of the wanted level wiped */
#define BT_BUY_SPOTTER 510
#define BT_BUY_COOK 600      /* + prop */
#define BT_BUY_ITEM 700      /* 3.0: + item (luxury, furniture, equipment) */
#define BT_BUY_GUARDS 800    /* 3.0: + territory: your people there */
#define BT_BUY_WAR 820       /* 3.0: + territory: a turf war */
#define BT_BUY_TRUCE 840     /* 3.0: a truce with every gang */
#define BT_BUY_RESPEC 841    /* 3.0: a coach: hand out the stat points anew */
#define BT_BUY_CLINIC 842    /* 3.0: a private clinic: body load and cravings gone */
#define BT_BUY_PROPUP 950    /* 3.1: + prop: build a farm, lab or warehouse up */
#define BT_BUY_CREW 843      /* 3.1: one more member of your own gang */
#define BT_BUY_CREWGEAR 844  /* 3.1: your gang's next equipment tier */
#define BT_CREW_MAX 40
#define BT_CREW_GEAR 5
extern const char *const bt_crew_gear_de[BT_CREW_GEAR], *const bt_crew_gear_en[BT_CREW_GEAR];


/* 3.0: things to buy (shop.c's upgrades are BT_UP_) */
enum { BT_IC_LUX = 0, BT_IC_FURN, BT_IC_GROW, BT_IC_LAB, BT_IC_STORE, BT_IC_SPECIAL, BT_IC_HOME, BT_IC_BOOK, BT_IC_SECURITY, BT_ITEM_CATS }; /* 3.1: special gear, homes, reading */
enum { BT_FX_RESPECT = 0, BT_FX_CHARISMA, BT_FX_LUCK, BT_FX_STEALTH, BT_FX_GROW_SPEED, BT_FX_GROW_YIELD, BT_FX_LAB_SPEED,
       BT_FX_LAB_YIELD, BT_FX_STORAGE, BT_FX_RAID, BT_FX_DEALER, BT_FX_CAPACITY, BT_FX_STAMINA,
       BT_FX_PAY, BT_FX_SCOUT, BT_FX_DEFENSE, BT_FX_LIELOW, BT_FX_DRIVE, BT_FX_NERVES, BT_FX_TRADE, BT_FX_N }; /* 3.1: pay %, sees patrols, against ambushes, shorter lying low */
typedef struct {
    int cat;                 /* BT_IC_ */
    const char *de, *en, *what_de, *what_en;
    int level;
    long long cost;
    int size;                /* 0 S, 1 M, 2 L, 3 XL, 4 XXL */
    int fx, amount;          /* one effect: BT_FX_ and how much (points or percent) */
    int fx2, amount2;        /* a second one (-1 none) */
    int maxlvl;              /* 3.1: how often it can be upgraded (the effect times the level) */
    const char *place;       /* 3.1: a home's ts_places name (NULL = none) */
} BtItem;
#define BT_ITEMS 125
extern const char *const bt_item_flavor_de[BT_ITEMS], *const bt_item_flavor_en[BT_ITEMS];
extern const char *const bt_prop_flavor_de[BT_PROPS], *const bt_prop_flavor_en[BT_PROPS];
#define BT_BOOK_PAGES 3
extern const char *const bt_book_de[][BT_BOOK_PAGES], *const bt_book_en[][BT_BOOK_PAGES]; /* the books, by their place among the reading items */
int bt_book_index(int item);                    /* -1 = not a book */
extern const signed char bt_high_fx[BT_CLASSES][BT_STATS];
extern const BtItem bt_items[BT_ITEMS];

/* 3.0: achievements */
#define BT_ACHS 48
typedef struct {
    const char *de, *en, *what_de, *what_en;
    int xp, points;          /* the reward: XP and stat points */
} BtAch;
extern const BtAch bt_achs[BT_ACHS];

/* 3.0: rival gangs and their turf */
#define BT_GANGS 4
#define BT_TERRS 9
#define BT_GUARDS_MAX 5
typedef struct {
    const char *name, *boss;
    unsigned home;           /* territories (bits) */
    float power;             /* how hard they push */
} BtGang;
extern const BtGang bt_gangs[BT_GANGS];
typedef struct {
    const char *de, *en;
    const char *prefix[2];   /* ts_places names that start with this belong to it */
} BtTerr;
extern const BtTerr bt_terrs[BT_TERRS];

/* 3.0: the logbook */
#define BT_LOG 150
enum { BT_LOG_DONE = 0, BT_LOG_PART, BT_LOG_BUSTED, BT_LOG_CANCEL, BT_LOG_LATE_PICKUP };
typedef struct {
    long long when;          /* local clock (glue), seconds since 1970; the handoff */
    long long picked;        /* when the goods came on board (0 = never) */
    int kind, mode, product, amount;
    short pickup, dest;      /* ts_places */
    float metres, secs;      /* driven, the whole job */
    float top_kmh, heat_max;
    int pay, xp;
    unsigned char result, drops, quality, escapes;
    char car[40];
    short rx[40], rz[40];    /* 3.1: the route driven (metres) */
    unsigned char rn;
} BtLog;

/* 3.0: statistics (BtCore.st) */
enum { BT_ST_CARGO_M = 0, BT_ST_CARGO_S, BT_ST_TOP_CARGO, BT_ST_BEST_AVG, BT_ST_BRIBE_CR, BT_ST_BRIBES, BT_ST_SPENT_PROPS,
       BT_ST_SPENT_ITEMS, BT_ST_HARVESTS, BT_ST_PLANTS, BT_ST_BATCHES, BT_ST_ATOMS, BT_ST_CONSUMED, BT_ST_COLLAPSES,
       BT_ST_TERR_WON, BT_ST_TERR_LOST, BT_ST_WARS_WON, BT_ST_WARS_LOST, BT_ST_AMBUSH, BT_ST_COPS_DODGED, BT_ST_FREEZONE,
       BT_ST_RUSH, BT_ST_HOTSHOT, BT_ST_HUNTED, BT_ST_NIGHT, BT_ST_CRASHES, BT_ST_CHECKPOINTS, BT_ST_DEALER_CR,
       BT_ST_TRIBUTE_CR, BT_ST_DAILY, BT_ST_LEVEL_CR, BT_ST_OWN_SOLD, BT_ST_TRANSPORTS, BT_ST_SECONDS_EARLY, BT_ST_CHASES,
       BT_ST_PATROLS, BT_ST_STINGS, BT_ST_TRIPS_HIGH, BT_ST_MAX_STREAK_DAYS, BT_ST_N };

/* 3.0: daily goals (the local date) */
#define BT_DAILY 3
enum { BT_D_DELIVER = 0, BT_D_CARGO_KM, BT_D_EARN, BT_D_GHOST, BT_D_FAST, BT_D_OWN, BT_D_HARVEST, BT_D_DRUG, BT_D_KINDS };

/* 3.0: roaming patrol cars */
#define BT_COPS 6
typedef struct {
    float x, z, tx, tz, speed;
    int target;              /* ts_places */
    double seen_t;           /* the last time it saw you with goods */
} BtCop;

/* 3.0: telemetry per car (the slot of the odometer), as fh2_telemetrie.html counts it */
#define BT_HIST 20           /* 20 km/h steps */
typedef struct {
    double drive_s, total_s;
    float top, gl, gb, gt;   /* km/h; g forward, braking, sideways (held 5 samples) */
    float dm, dd;            /* drift: the most (held 4 samples), seconds at 15 degrees or more */
    float hist[BT_HIST];     /* seconds in each 20 km/h step */
    int segs;                /* drives (a gap of 120 s starts a new one) */
    double last_t;
} BtTele;

/* the HUD's tab icons for phone_draw.c (its IC_ numbers) */
enum { BT_IC_CAR = 0, BT_IC_BUS, BT_IC_MAP, BT_IC_PERSON, BT_IC_BAG, BT_IC_GEAR, BT_IC_PILL, BT_IC_HOUSE, BT_IC_GAUGE, BT_IC_CITY, BT_IC_DICE };

typedef struct {
    /* settings (the glue sets them) */
    int german, imperial;
    int pay_percent;          /* INI [Game] PayPercent: 100 = normal */
    int police;               /* 0 relaxed, 1 normal, 2 hard */
    float time_factor;        /* 1.0 = normal time limits */
    int nav;                  /* the GPS is set */
    int map_ok;               /* the glue: the map (and its roads) is loaded */

    uint32_t rng;
    double t;                 /* game seconds (sum of the car update's dt) */

    /* the car */
    int car_ok;
    TsCar car;
    float speed, acc_long, acc_lat, fwd_sign;
    float prev_vel[3], prev_pos[3];
    int have_prev;
    int car_kind, car_group, car_index;
    char car_media[48], car_name[64];

    /* the road: the speed limit where the car is */
    int road, road_pending;
    double road_pending_t, road_check_t;
    int limit_kmh;            /* 0 = none (off-road) */

    /* the phone */
    int phone_open, tab, sel, job_tab, map_zoom, cancel_armed;
    int pick_row, pick_sel;
    char setting_label[BT_SETTING_ROWS][40], setting_value[BT_SETTING_ROWS][24], setting_note[BT_SETTING_ROWS][100];
    int setting_count, setting_pressed;  /* setting_pressed: a row to step to its next value (-1 none) */
    int setting_want_row, setting_want_value; /* a value picked from a row's list (-1 none); the glue takes both */
    int setting_index[BT_SETTING_ROWS], setting_choices[BT_SETTING_ROWS];
    char setting_choice[BT_SETTING_ROWS][12][24];

    /* offers */
    BtOffer offers[BT_OFFERS + 1];
    int offer_count;
    double offers_t;          /* when they were made (they change every few minutes) */
    short recent[24];
    int recent_pos;

    /* the running job */
    int active, stage, drop_i;
    BtOffer job;
    double stage_t, leg_t, deadline, pickup_deadline, job_t0, chase_extra;
    float heat, heat_max, quality;
    int crashes, harsh_moments;
    double heat_rise_t, crash_cooldown, harsh_since;
    int was_harsh;
    int paid_drops, failed_drops;
    long long job_pay;        /* paid for drops so far (added to the wallet at the end) */
    int job_xp;
    int warned;               /* bits: 1 heat 50, 2 heat 80, 4 checkpoint near, 8 late */
    double patrol_until, patrol_next;
    float patrol_heat0;
    int patrols;
    float driven_m;

    /* the chase */
    float trail[BT_TRAIL][2];
    int trail_n;              /* points written (the newest at (trail_n - 1) % BT_TRAIL) */
    float car_s, cop_s, cop_speed;
    double chase_t0, far_since, slow_since, close_since;
    int chase_from;           /* the stage to go back to */
    int chase_sting;          /* the chase came from an undercover buyer */

    /* police checkpoints */
    BtCheckpoint cp[BT_CHECKPOINTS];
    double cp_next;

    /* career (saved) */
    long long xp;             /* total */
    int level;
    float wanted;             /* 0..5 stars */
    int deliveries, busts, escapes, stings_seen, clean_runs, streak, best_streak, express_done, cartel_done;
    long long earned;         /* CR in total */
    int best_pay;
    float longest_m;
    double km_total;
    long long grams[BT_DRUGS];
    unsigned char trust[BT_CONTACTS];
    unsigned upgrades;
    double cooldown_until;    /* after being caught: lie low */

    /* money: wallet counts up with every pay (the glue pays the game's credits); the shop */
    long long wallet;
    int credits_mode;
    long long game_credits;
    int credit_buy_item;
    long long credit_buy_cost;

    /* the GPS target */
    int nav_on;
    float nav_target[3];
    unsigned nav_serial;
    int gps_arrived;

    /* cards in the ride panel */
    int cards_on;
    TsCard card, card_queue[3];
    int card_queued;
    double card_at;
    unsigned card_serial;

    /* 2.0: the empire (saved in the empire file) */
    BtProp props[BT_PROPS];
    float market[BT_PRODUCTS];   /* price factor, 1 = normal */
    int market_hot;              /* the product in demand now (-1 none) */
    double market_t, raid_t, dealer_t, dealer_toast_t;
    long long dealer_income;     /* since the last pop-up */
    int empire_dirty;
    /* the phone's empire tab: the list, a place's page, a pick list (a little wizard) */
    int emp_prop, emp_sel, emp_pick, emp_pick_sel, ctx_action, ctx_item, ctx_amount;
    struct {
        int active, shop, to, cargo, item, amount;
        long long cost;
    } order;
    /* 2.0: the boss: talents, connections, immunity, spotters, bribes (saved in the empire file) */
    unsigned char talents[BT_TALENTS];
    unsigned connections;
    double immune_until;
    int spotters;
    double patrol_warn_t;        /* a spotter saw a patrol coming: it starts then (0 none) */
    int prof_view, prof_sel;     /* the profile tab: 0 overview, 1 talents, 2 connections, 3 protection */
    int job_sel;                 /* the job page: 0 the action (bribe, grease money), 1 cancel */
    /* 2.0: the odometer: metres per car (saved) */
    BtOdo odo[BT_ODO];
    int odo_n, odo_i, odo_dirty;
    double odo_saved_t;

    /* 3.0: attributes, consumption, things, achievements, gangs, logbook, statistics, police, telemetry */
    unsigned char stats[BT_STATS];
    int bonus_points;            /* stat points from achievements and daily goals */
    int high_drug;               /* -1 none */
    double high_t0, high_until, come_until;
    float high_units;            /* how much (each unit stacks, the effect grows) */
    float load;                  /* the body's strain, 0..100 (over 100: the emergency room) */
    float craving;               /* 0..100 */
    float tol[BT_DRUGS];         /* tolerance 0..1 */
    double halluc_t;
    unsigned char items[BT_ITEMS];
    uint64_t achs;
    double ach_check_t;
    float infl[BT_TERRS][BT_GANGS + 1]; /* influence per territory: the gangs, then you (index BT_GANGS); sums to 100 */
    int owner[BT_TERRS];         /* the gang (0..3), BT_GANGS you, -1 nobody */
    int guards[BT_TERRS];
    double gang_t, tribute_t, truce_until;
    int war_terr;                /* a turf war running (-1 none) */
    double war_until;
    int war_soldiers;
    int ambushed;                /* this job was ambushed already */
    BtLog log[BT_LOG];
    int log_n, log_head;         /* entries, the newest at (log_head - 1) */
    char log_csv[512];           /* a line for the glue's logbook file ("" none) */
    long long st[BT_ST_N];
    unsigned hours[24], days[7]; /* deliveries by the local hour and weekday */
    long long drug_cr[BT_DRUGS]; /* earned per drug */
    int daily_day;               /* local days since 1970 */
    int daily_kind[BT_DAILY], daily_item[BT_DAILY], daily_goal[BT_DAILY], daily_have[BT_DAILY], daily_done;
    int daily_streak, daily_best;
    long long now;               /* the glue: local time, seconds since 1970 (0 = unknown) */
    float job_top;               /* km/h with the goods on board */
    double picked_at;            /* the local clock when loaded */
    BtCop cops[BT_COPS];
    double cops_t;
    int free_terr;               /* police-free territory now (-1 none) */
    double free_until, free_next, free_warn;
    int free_announced, free_next_terr;
    BtTele tele[BT_ODO];
    float tele_dq[4], tele_gq[5], tele_aq[5], tele_bq[5];
    int tele_dn, tele_gn, tele_an, tele_bn;
    float drift_deg;
    int tele_row;                /* bt_step made a telemetry sample (the glue writes the CSV row) */
    /* 3.0: the phone's new views (lexicon, shop categories, garage, gangs, profile pages) */
    int v_view, v_sel, v_item, v_scroll;
    unsigned el_bought;          /* elements bought at least once (bits) */
    int high_job;                /* this job was counted as a drive while high */
    double step_last;
    /* 3.1: the glue's settings, the story */
    int difficulty;              /* 0 relaxed, 1 normal, 2 hard, 3 nightmare */
    int limit_mode;              /* speed limits: 0 off, 1 generous (+20), 2 normal, 3 strict (-10) */
    uint32_t story_done;         /* chapters told (bits) */
    int story_ch, story_line;    /* the chapter being told (-1 none), its next line */
    double story_next_t, banter_t, legal_said_t;
    int crew_n, crew_gear;       /* your own gang: members, equipment tier (0 none) */
    int vip_met;                 /* VIP parties done */
    float route[96][2];          /* the route of the running job, a point every 150 m */
    int route_n;
    int log_map;                 /* the logbook shows the selected route on the map */
    int raid_prop;               /* a raid is coming here (-1 none) */
    int cp_counted;
    int shop_back_sel, shop_back_cat;
    double raid_at;

    /* 4.0 (v4.h) */
    BtV4 v4;

    TsEvent events[TS_MAX_EVENTS];
    int event_count;
} BtCore;

void bt_init(BtCore *c, uint32_t seed, int german);
void bt_car_sample(BtCore *c, float dt, const TsCar *car);
void bt_set_car(BtCore *c, const char *media);
void bt_step(BtCore *c);                 /* every ~100 ms */
void bt_hud(const BtCore *c, TsHud *h);
int bt_take_events(BtCore *c, TsEvent *out, int max);

/* the phone's keys */
void bt_phone_toggle(BtCore *c);
void bt_phone_next(BtCore *c);
void bt_phone_prev(BtCore *c);
void bt_phone_tab(BtCore *c, int direction);
void bt_phone_back(BtCore *c);
void bt_phone_accept(BtCore *c);
int bt_take_offer(BtCore *c, int index); /* 1 = the job runs */
void bt_cancel(BtCore *c);
void bt_refresh_offers(BtCore *c);
void bt_renew_nav(BtCore *c);

/* the shop */
long long bt_shop_cost(int item);
int bt_shop_level(int item);
const char *bt_shop_name(const BtCore *c, int item);
const char *bt_shop_what(const BtCore *c, int item);
int bt_has(const BtCore *c, int item);
void bt_shop_buy(BtCore *c, int item);
void bt_shop_credit_done(BtCore *c, int item, int ok, long long balance);

/* the career */
long long bt_xp_for_level(int level);   /* total XP needed to reach this level (level 1 = 0) */
long long bt_xp_need(int level);        /* XP from this level to the next */
int bt_level_for_xp(long long xp);
const char *bt_rank_name(int level, int german);
int bt_drug_unlocked(const BtCore *c, int drug);
int bt_kind_unlocked(const BtCore *c, int kind);
int bt_car_fits(const BtCore *c, const BtOffer *o);  /* 1 = the driven car may take this job */
int bt_capacity(const BtCore *c);                     /* grams the driven car can hide */
float bt_car_stealth(const BtCore *c);                /* 1.0 = normal, higher = more conspicuous */
int bt_drops_max(int level);
int bt_limit_for(int road);                           /* km/h, 0 = none */
const char *bt_drug_name(const BtCore *c, int drug);
const char *bt_kind_name(const BtCore *c, int kind);
void bt_grams_text(long long grams, int german, char *out, size_t size); /* "250 g" / "4,5 kg" */

/* 2.0: the empire (empire.c) */
void bt_empire_init(BtCore *c);
void bt_empire_step(BtCore *c);
int bt_prop_place(int prop);                    /* ts_places index */
const char *bt_product_name(const BtCore *c, int product);
int bt_product_value(int product);              /* CR per unit */
int bt_product_trips(int product);
int bt_product_level(int product);
int bt_product_unlocked(const BtCore *c, int product);
void bt_amount_text(int product, long long amount, int german, char *out, size_t size); /* "250 g" / "1.200 Trips" */
void bt_cargo_text(const BtCore *c, const BtOffer *o, char *out, size_t size);         /* "250 g OG Kush" */
int bt_prop_used(const BtCore *c, int prop);    /* grams stored */
int bt_prop_free(const BtCore *c, int prop);
int bt_weight(int cargo, int item, int amount); /* grams in the car */
long long bt_stock_total(const BtCore *c, int product);
int bt_start_transfer(BtCore *c, int from, int to, int cargo, int item, int amount); /* 1 = the job runs */
int bt_start_sale(BtCore *c, int prop, int product);                                 /* own goods to a buyer */
void bt_empire_purchase_done(BtCore *c, int code, int ok);
int bt_own_offer(BtCore *c, BtOffer *o);        /* an offer for own goods in stock; 0 none */
void bt_job_loaded(BtCore *c);                   /* the goods leave their place (own goods, transports) */
void bt_job_delivered(BtCore *c);                /* a transport arrives: into the place */
/* the phone's empire tab */
void bt_empire_next(BtCore *c, int dir);
int bt_empire_back(BtCore *c);  /* 1 = it went back a step */
void bt_empire_accept(BtCore *c);
void bt_empire_hud(const BtCore *c, TsHud *h);
void bt_garage_hud(const BtCore *c, TsHud *h);
/* the boss */
int bt_talent(const BtCore *c, int t);
int bt_talent_points(const BtCore *c);          /* free points */
int bt_has_conn(const BtCore *c, int conn);
int bt_immune(const BtCore *c);
long long bt_bribe_cost(const BtCore *c, int what); /* BT_BUY_BRIBE / GREASE / WANTED / SPOTTER / COOK+prop */
int bt_learn(BtCore *c, int talent);
void bt_buy(BtCore *c, int code);                /* any credit purchase: checks, then the glue pays */
void bt_profile_hud(const BtCore *c, TsHud *h);
void bt_profile_next(BtCore *c, int dir);
void bt_profile_accept(BtCore *c);
int bt_profile_back(BtCore *c);                  /* 1 = it went back a page */
int bt_job_action(const BtCore *c);             /* the job page's extra action now: 0 none, BT_BUY_BRIBE, BT_BUY_GREASE */
/* the odometer */
double bt_odo_metres(const BtCore *c, const char *media);
void bt_odo_text(const BtCore *c, double metres, char *out, size_t size); /* "1.234,5 km" (100 m) */
/* the empire file: text lines */
size_t bt_empire_save(const BtCore *c, char *out, size_t cap);
void bt_empire_load(BtCore *c, const char *text);

/* 3.0: chemistry and the lexicon (chem.c) */
void bt_chem_setup(void);                        /* the recipes from the formulas (bt_init calls it) */
int bt_formula_count(const char *formula, int counts[BT_CHEMS]); /* atoms per element; returns all atoms */
void bt_formula_pretty(const char *formula, char *out, size_t size); /* with subscript digits */
const char *bt_class_name(const BtCore *c, int cls);
int bt_recipe_of(int product);                   /* -1 none */
int bt_product_unit(int product);
const char *bt_unit_name(const BtCore *c, int unit, int many);
/* 3.0: the boss's life (life.c) */
int bt_stat(const BtCore *c, int s);             /* points + things + the high (can go below 0) */
int bt_stat_points(const BtCore *c);             /* free points */
const char *bt_stat_name(const BtCore *c, int s);
const char *bt_stat_what(const BtCore *c, int s);
int bt_stat_raise(BtCore *c, int s);
float bt_sf(const BtCore *c, int s, float per_point); /* 1 + points * per_point */
int bt_fx(const BtCore *c, int fx);              /* the things' effect in total */
int bt_consume(BtCore *c, int drug);             /* one unit: 1 = taken */
float bt_trip_level(const BtCore *c);            /* 0..1: the screen effect's strength */
int bt_trip_class(const BtCore *c);
void bt_trip_render(const BtCore *c, uint32_t *px, int w, int h, double t); /* premultiplied ARGB, the overlay */
void bt_trip_draw(float level, int cls, uint32_t *px, int w, int h, double t); /* the same without a core (the overlay's thread) */
long long bt_level_bonus(int level);             /* CR on reaching this level */
void bt_life_step(BtCore *c);
void bt_ach_check(BtCore *c);
int bt_ach_have(const BtCore *c, int a);
void bt_ach_progress(const BtCore *c, int a, char *out, size_t size);
void bt_daily_step(BtCore *c);
void bt_daily_add(BtCore *c, int kind, int item, int amount);
const char *bt_daily_text(const BtCore *c, int i, char *out, size_t size);
void bt_log_job(BtCore *c, int result);
const char *bt_stat_label(const BtCore *c, int st);
void bt_stat_value(const BtCore *c, int st, char *out, size_t size);
void bt_cops_step(BtCore *c);
int bt_cop_near(const BtCore *c, float within);  /* the nearest patrol car's index, -1 none */
int bt_place_terr(int place);                    /* territory of a ts_places entry, -1 none */
int bt_terr_at(const float pos[3]);
int bt_police_free_here(const BtCore *c);
float bt_v3_heat_mult(const BtCore *c);          /* attributes, the high, police-free areas, patrol cars */
int bt_item_owned(const BtCore *c, int item);
void bt_item_done(BtCore *c, int item);
/* 3.0: gangs (gangs.c) */
void bt_gangs_init(BtCore *c);
void bt_gangs_step(BtCore *c);
void bt_gangs_sale(BtCore *c, int place, long long pay);   /* a sale there: your influence grows */
float bt_gangs_pay_mult(const BtCore *c, int place);
float bt_gangs_heat_mult(const BtCore *c, int place);
void bt_gangs_war_paid(BtCore *c, int terr);
void bt_gangs_guards_paid(BtCore *c, int terr);
void bt_gangs_truce_paid(BtCore *c);
int bt_terrs_owned(const BtCore *c);
long long bt_war_cost(const BtCore *c, int terr);
long long bt_guard_cost(const BtCore *c, int terr);
float bt_war_chance(const BtCore *c, int terr);
/* 3.0: telemetry (tele.c) */
void bt_tele_step(BtCore *c, double dt);         /* every bt_step (10 per second) */
int bt_car_id(const BtCore *c, const char *media); /* Data_Car.ID, or 90000 + the table's index, 0 unknown */
void bt_car_label(const char *media, char *out, size_t size); /* the game's own name of the car */
void bt_tele_csv_row(const BtCore *c, double secs, char *out, size_t size);
extern const char bt_tele_csv_head[];
extern const char bt_log_csv_head_de[], bt_log_csv_head_en[];
/* 3.0: the phone's new pages (world_hud.c) */
void bt_v3_hud(const BtCore *c, TsHud *h);       /* lexicon, shop, garage; 0 = not its tab */
void bt_v3_next(BtCore *c, int dir);
void bt_v3_accept(BtCore *c);
int bt_v3_back(BtCore *c);
int bt_v3_tab(int tab);                          /* 1 = the tab is world_hud's */
void bt_gangs_hud(const BtCore *c, TsHud *h);
void bt_stock_hud(const BtCore *c, TsHud *h);
void bt_prof3_hud(const BtCore *c, TsHud *h, int view);
int bt_prof3_items(const BtCore *c, int view);
void bt_prof3_accept(BtCore *c, int view, int sel);
void bt_v3_save(const BtCore *c, char *out, size_t cap, size_t *n);
int bt_v3_load_line(BtCore *c, const char *line);

/* 3.1 */
int bt_client_ok(const BtCore *c, int ctype);
int bt_client_likes(const BtCore *c, int ctype);
int bt_car_stat_bonus(const BtCore *c, int s);
float bt_car_xp_mult(const BtCore *c);
void bt_car_traits_text(const BtCore *c, char *out, size_t size);
void bt_vip_done(BtCore *c, int party);
long long bt_crew_cost(const BtCore *c, int what);  /* BT_BUY_CREW / BT_BUY_CREWGEAR */
float bt_crew_power(const BtCore *c);                /* members times their equipment */
float bt_heat_rise(const BtCore *c);                 /* 3.1: how fast the heat rises (1 = normal), for the profile */
float bt_heat_fall(const BtCore *c);                 /* ... and falls */
int bt_job_legal(const BtCore *c);              /* a transport of seeds or chemicals: no limits, no police */
long long bt_item_cost(const BtCore *c, int item); /* the next level's price */
float bt_diff(const BtCore *c, int what);       /* 0 heat, 1 pay, 2 XP, 3 escape gap, 4 raids and stings */
int bt_prop_lvl(const BtCore *c, int prop);     /* 1..5 */
long long bt_propup_cost(const BtCore *c, int prop);
void bt_story_step(BtCore *c);
void bt_story_banter(BtCore *c, int what);      /* BT_BANTER_ */
enum { BT_BANTER_LEGAL = 0, BT_BANTER_FREEZONE, BT_BANTER_COP, BT_BANTER_HOT, BT_BANTER_HUNTED, BT_BANTER_HIGH };
#define BT_STORY 18
extern const char *const bt_story_title_de[BT_STORY], *const bt_story_title_en[BT_STORY];

/* tunables (also used by the tests) */
#define BT_ARRIVE_RADIUS 30.0f
#define BT_ARRIVE_RADIUS_GPS 90.0f
#define BT_STOPPED_SPEED 2.0f
#define BT_LEAVE_SPEED 4.0f
#define BT_ROAD_FACTOR 1.35f
#define BT_LOAD_S 4.0
#define BT_HANDOFF_S 3.0
#define BT_HEAT_TOLERANCE_KMH 8.0f
#define BT_ESCAPE_M 700.0f
#define BT_ESCAPE_HOLD_S 6.0
#define BT_CHASE_MAX_S 180.0
#define BT_OFFER_REFRESH_S 150.0

enum { BT_MOD_FRAGILE = 1, BT_MOD_BOMB = 2, BT_MOD_SILENT = 4, BT_MOD_TIGHT = 8, BT_MOD_PATROL = 16, BT_MOD_NIGHTOWL = 32, BT_MODS = 6 };
#include "v4.h"

#endif
