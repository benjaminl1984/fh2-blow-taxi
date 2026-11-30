/* Blow Taxi 4.0: legal businesses at real places (kiosks, pizzerias, restaurants, gyms, a casino ...), what they pay,
   the training you buy there, the legal jobs they give; plantations (poppies, coca, mushrooms) and the kitchens
   that turn the raw goods into products. The kitchens are names and timers: nothing here tells how anything is made. */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "blow_internal.h"

const BtBizType bt_biz_types[BT_BZ_TYPES] = {
    {"Kiosk", "Kiosk", "Zeitungsrunden mit vielen Stopps", "Newspaper rounds with many stops", BT_JOB_NEWS, -1, 0},
    {"Pizzeria", "Pizzeria", "Pizza ausliefern, solange sie heiß ist", "Deliver pizza while it's hot", BT_JOB_FOOD, -1, 0},
    {"Restaurant", "Restaurant", "Essen ausliefern, gute Trinkgelder", "Deliver food, good tips", BT_JOB_FOOD, -1, 0},
    {"Imbiss", "Snack bar", "Schnelle Lieferungen in der Nähe", "Quick deliveries nearby", BT_JOB_FOOD, -1, 0},
    {"Sushi-Bar", "Sushi bar", "Essen, frisch und eilig", "Food, fresh and urgent", BT_JOB_FOOD, -1, 0},
    {"Bäckerei", "Bakery", "Brötchenrunde am Morgen", "The morning bread round", BT_JOB_NEWS, -1, 0},
    {"Paketdienst", "Parcel service", "Pakete, nur mit dem Transporter", "Parcels, vans only", BT_JOB_PARCEL, -1, 0},
    {"Taxiunternehmen", "Taxi company", "Fahrgäste, ruhig und pünktlich", "Passengers, smooth and on time", BT_JOB_TAXI, -1, 0},
    {"Limousinenservice", "Limousine service", "Chauffeur für VIPs, nur feine Limousinen", "Chauffeur for VIPs, fine saloons only", BT_JOB_LIMO, -1, 0},
    {"Fitnessstudio", "Gym", "Trainiert Kraft (mehr Platz im Auto)", "Trains Strength (more room in the car)", -1, BT_S_STRENGTH, 6000},
    {"Boxclub", "Boxing club", "Trainiert Ausdauer (der Körper hält mehr aus)", "Trains Stamina (the body takes more)", -1, BT_S_STAMINA, 6000},
    {"Kampfsport-Dojo", "Martial arts dojo", "Trainiert Nerven (Heat sinkt schneller)", "Trains Nerves (heat falls faster)", -1, BT_S_NERVES, 8000},
    {"Fahrschule & Rennstrecke", "Driving school & track", "Trainiert Fahren (Flucht, Polizei)", "Trains Driving (getaways, police)", -1, BT_S_DRIVE, 9000},
    {"Bibliothek", "Library", "Trainiert Chemie (schnellere Labore)", "Trains Chemistry (faster labs)", -1, BT_S_CHEM, 5000},
    {"Gärtnerei", "Garden centre", "Trainiert Botanik (Farmen, Plantagen)", "Trains Botany (farms, plantations)", -1, BT_S_BOTANY, 5000},
    {"Apotheke", "Pharmacy", "Botenrunden; legal Medikamente einkaufen", "Delivery rounds; buy medicines legally", BT_JOB_NEWS, BT_S_TRADE, 7000},
    {"Tuning-Werkstatt", "Tuning workshop", "Ein Talentpunkt fürs aktuelle Auto", "A talent point for the car you drive", BT_JOB_JDM, -2, 40000},
    {"Waschanlage", "Car wash", "Viel sauberes Geld, keine Fragen", "Lots of clean money, no questions", -1, BT_S_STEALTH, 7000},
    {"Bar", "Bar", "Betrunkene Gäste heimfahren; trainiert Charisma", "Drive drunk guests home; trains Charisma", BT_JOB_TAXI, BT_S_CHARISMA, 5000},
    {"Nachtclub", "Night club", "VIPs chauffieren; trainiert Respekt", "Chauffeur VIPs; trains Respect", BT_JOB_LIMO, BT_S_RESPECT, 9000},
    {"Blumenladen", "Florist", "Blumen ausliefern", "Deliver flowers", BT_JOB_NEWS, -1, 0},
    {"JDM-Treff", "JDM meet", "Teile und Gäste zum JDM-Treffen, nur japanische Autos", "Parts and guests to the JDM meet, Japanese cars only", BT_JOB_JDM, BT_S_DRIVE, 8000},
    {"Spielbank", "Casino", "Besseres Glück im Casino; trainiert Glück", "Better luck at the casino; trains Luck", -1, BT_S_LUCK, 15000},
    {"Barbier & Salon", "Barber & salon", "Trainiert Charisma", "Trains Charisma", -1, BT_S_CHARISMA, 4000},
};

const BtBizDef bt_biz[BT_BIZ] = {
    {"Kiosque Masséna", "Nizza · Place Masséna", BT_BZ_KIOSK, 2, 60000, 1200},
    {"Pizzeria Garibaldi", "Nizza · Place Garibaldi", BT_BZ_PIZZA, 3, 180000, 3000},
    {"Chez Nino", "Nizza · Cours Saleya", BT_BZ_RESTAURANT, 8, 600000, 7000},
    {"Socca Express", "Nizza · Vieux Nice", BT_BZ_IMBISS, 2, 90000, 1600},
    {"Sushi Port Lympia", "Nizza · Port Lympia", BT_BZ_SUSHI, 12, 450000, 5500},
    {"Colis Riviera", "Nizza · Gare Riquier", BT_BZ_PARCEL, 6, 350000, 4000},
    {"Taxi Azur", "Nizza · Aéroport", BT_BZ_TAXI, 4, 300000, 3500},
    {"Negresco Limousines", "Nizza · Hôtel Negresco", BT_BZ_LIMO, 20, 1500000, 14000},
    {"Iron Riviera Gym", "Nizza · Magnan", BT_BZ_GYM, 3, 250000, 2500},
    {"Boxe Club Arénas", "Nizza · Arénas", BT_BZ_BOXING, 5, 220000, 2200},
    {"Bibliothèque Carnot", "Nizza · Boulevard Carnot", BT_BZ_LIBRARY, 7, 400000, 1500},
    {"Pharmacie Bonaparte", "Nizza · Rue Bonaparte", BT_BZ_PHARMACY, 15, 900000, 6000},
    {"Le Club Opéra", "Nizza · Opéra", BT_BZ_CLUB, 18, 2000000, 16000},
    {"Bar de la Plage", "Nizza · Plage Beau Rivage", BT_BZ_BAR, 4, 200000, 2600},
    {"Lavage Express Fabron", "Nizza · Fabron", BT_BZ_CARWASH, 10, 700000, 9000},
    {"Riviera Tuning", "Nizza · Quai des Docks", BT_BZ_WORKSHOP, 9, 650000, 4500},
    {"Fleurs du Jardin", "Nizza · Jardin Albert Ier", BT_BZ_FLOWERS, 3, 120000, 1400},
    {"Salon Mont Alban", "Nizza · Mont Alban", BT_BZ_SALON, 6, 160000, 1800},
    {"Casino de la Promenade", "Nizza · Promenade des Anglais", BT_BZ_CASINO, 30, 5000000, 40000},
    {"Kiosque du Camping", "Bei Nizza · Camping Les Pins", BT_BZ_KIOSK, 1, 40000, 800},
    {"Kart & Drift du Var", "Bei Nizza · Port du Var", BT_BZ_DRIVING, 6, 500000, 3000},
    {"JDM Garage Pointe Rouge", "Bei Nizza · Pointe Rouge", BT_BZ_JDM, 10, 800000, 5000},
    {"Grill des Pêcheurs", "Bei Nizza · Plage des Pêcheurs", BT_BZ_IMBISS, 3, 110000, 1800},
    {"Boulangerie du Village", "Saint Martin · Boulangerie", BT_BZ_BAKERY, 1, 70000, 1200},
    {"Auberge du Col", "Saint Martin · Auberge du Col", BT_BZ_RESTAURANT, 5, 300000, 3600},
    {"Jardinerie Viala", "Saint Martin · Domaine Viala", BT_BZ_GARDEN, 4, 260000, 2000},
    {"Tabac de la Mairie", "Saint Martin · Mairie", BT_BZ_KIOSK, 2, 60000, 1100},
    {"Dojo des Gorges", "Saint Martin · Gorges du Loup", BT_BZ_DOJO, 8, 300000, 1800},
    {"Maison de la Presse", "Sisteron · Place de la République", BT_BZ_KIOSK, 2, 70000, 1200},
    {"Pizzeria de la Citadelle", "Sisteron · Citadelle", BT_BZ_PIZZA, 4, 200000, 2800},
    {"Taxi Durance", "Sisteron · Gare", BT_BZ_TAXI, 5, 260000, 3200},
    {"Transports Durance", "Sisteron · Zone Artisanale", BT_BZ_PARCEL, 7, 380000, 4200},
    {"Fitness du Stade", "Sisteron · Stade", BT_BZ_GYM, 4, 220000, 2200},
    {"Bar du Marché", "Sisteron · Marché", BT_BZ_BAR, 5, 180000, 2400},
    {"Pharmacie de la Cathédrale", "Sisteron · Cathédrale", BT_BZ_PHARMACY, 16, 850000, 5600},
    {"Cours du soir du Lycée", "Sisteron · Lycée", BT_BZ_LIBRARY, 9, 350000, 1400},
    {"Fromagerie des Alpes", "Alpes de Haute · Fromagerie", BT_BZ_BAKERY, 6, 240000, 2600},
    {"Bar du Refuge", "Alpes de Haute · Refuge", BT_BZ_BAR, 8, 220000, 2400},
    {"Bergsport Lac Bleu", "Alpes de Haute · Lac Bleu", BT_BZ_BOXING, 12, 300000, 1600},
    {"Edicola del Molo", "Castelletto · Molo", BT_BZ_KIOSK, 2, 60000, 1200},
    {"Pizzeria Il Gabbiano", "Castelletto · Il Gabbiano", BT_BZ_PIZZA, 3, 190000, 3000},
    {"Ristorante Bellavista", "Castelletto · Hotel Bellavista", BT_BZ_RESTAURANT, 10, 800000, 8000},
    {"Beach Club Baia", "Castelletto · Baia", BT_BZ_CLUB, 14, 1600000, 13000},
    {"Fiori del Limoneto", "Castelletto · Limoneto", BT_BZ_FLOWERS, 5, 150000, 1600},
    {"Limousine Marina", "Castelletto · Marina", BT_BZ_LIMO, 22, 1700000, 15000},
    {"Trattoria da Gino", "Montellino · Trattoria da Gino", BT_BZ_RESTAURANT, 4, 280000, 3400},
    {"Edicola della Stazione", "Montellino · Stazione", BT_BZ_KIOSK, 1, 50000, 1000},
    {"Corriere Montellino", "Montellino · Mercato", BT_BZ_PARCEL, 8, 400000, 4400},
    {"Palestra del Campo", "Montellino · Campo Sportivo", BT_BZ_GYM, 5, 240000, 2300},
    {"Farmacia del Mulino", "Montellino · Mulino", BT_BZ_PHARMACY, 18, 900000, 6200},
    {"Gelateria della Piazza", "San Giovanni · Gelateria", BT_BZ_IMBISS, 3, 140000, 2200},
    {"Taxi San Giovanni", "San Giovanni · Porta San Giovanni", BT_BZ_TAXI, 6, 280000, 3400},
    {"Biblioteca della Rocca", "San Giovanni · Rocca", BT_BZ_LIBRARY, 11, 380000, 1500},
    {"Sushi del Popolo", "San Giovanni · Piazza del Popolo", BT_BZ_SUSHI, 14, 500000, 5600},
    {"Officina Rossi", "Horizon Festival · Officina Rossi", BT_BZ_WORKSHOP, 12, 750000, 5200},
    {"Fahrschule am Autodromo", "Horizon Festival · Autodromo", BT_BZ_DRIVING, 8, 600000, 3200},
};

const BtSiteDef bt_sites[BT_SITES] = {
    {"Mohnfeld am Col des Lauzes", "Poppy field at Col des Lauzes", "Alpes de Haute · Col des Lauzes", BT_SITE_FIELD, BT_ROHOPIUM, -1, 34, 900000, 1200, 400, 0,
     "Schlafmohn auf einem abgelegenen Hochplateau. Liefert Rohopium für die Heroinküche.", "Opium poppies on a remote high plateau. Gives raw opium for the heroin kitchen."},
    {"Mohnacker Podere Rosso", "Poppy acre Podere Rosso", "Montellino · Podere Rosso", BT_SITE_FIELD, BT_MOHNSTROH, -1, 35, 700000, 900, 2000, 0,
     "Ein Mohnacker zwischen Weinbergen. Viel Mohnstroh, billig, aber sperrig.", "A poppy acre between vineyards. Lots of poppy straw, cheap but bulky."},
    {"Koka-Plantage Tenuta Sole", "Coca plantation Tenuta Sole", "Montellino · Tenuta Sole", BT_SITE_FIELD, BT_KOKABLATT, -1, 36, 1200000, 1500, 6000, 0,
     "Kokasträucher in beheizten Folientunneln, getarnt als Tomatenzucht.", "Coca shrubs in heated poly tunnels, disguised as a tomato farm."},
    {"Koka-Gewächshaus in der Cava", "Coca greenhouse in the quarry", "Bei Horizon Festival · Cava", BT_SITE_FIELD, BT_KOKABLATT, -1, 50, 2500000, 1300, 9000, 0,
     "Ein riesiges Gewächshaus in einem stillgelegten Steinbruch. Von der Straße unsichtbar.", "A huge greenhouse in a disused quarry. Invisible from the road."},
    {"Pilzkeller Grotta Azzurra", "Mushroom cellar Grotta Azzurra", "Castelletto · Grotta Azzurra", BT_SITE_FIELD, BT_P_CUBENSIS, -1, 38, 400000, 900, 300, 0,
     "Feucht, dunkel, konstant 24 Grad: ideal für Psilocybe cubensis.", "Damp, dark, a constant 24 degrees: ideal for Psilocybe cubensis."},
    {"Pilzzucht Cantina Vecchia", "Mushroom farm Cantina Vecchia", "Montellino · Cantina Vecchia", BT_SITE_FIELD, BT_P_AZURESCENS, -1, 58, 900000, 1200, 120, 0,
     "Holzspäne-Beete im alten Weinkeller, für die starken Azurescens.", "Wood-chip beds in the old wine cellar, for the strong azurescens."},
    {"Trüffelzucht Casale", "Truffle farm Casale", "Montellino · Casale", BT_SITE_FIELD, BT_P_TAMPANENSIS, -1, 50, 600000, 1000, 250, 0,
     "Gläser voller Sklerotien im Keller eines Bauernhauses.", "Jars full of sclerotia in a farmhouse cellar."},
    {"Pilzwiese Ferme des Oliviers", "Mushroom meadow Ferme des Oliviers", "Saint Martin · Ferme des Oliviers", BT_SITE_FIELD, BT_P_SEMILANCEATA, -1, 42, 300000, 1100,
     150, 0, "Eine Schafweide, auf der im Herbst Spitzkegelige Kahlköpfe wachsen.", "A sheep pasture where liberty caps grow in autumn."},
    {"Zuchtraum Rifugio", "Grow room Rifugio", "Bei Horizon Festival · Rifugio", BT_SITE_FIELD, BT_P_PANAEOLUS, -1, 64, 1100000, 1100, 140, 0,
     "Ein Zuchtraum in einer Berghütte, tropisch warm für Panaeolus cyanescens.", "A grow room in a mountain hut, tropically warm for Panaeolus cyanescens."},
    {"Heroinküche Moulin à Huile", "Heroin kitchen Moulin à Huile", "Saint Martin · Moulin à Huile", BT_SITE_KITCHEN, BT_ROHOPIUM, BT_HEROIN, 36, 1500000, 900, 40, 10,
     "In der alten Ölmühle. Nimmt Rohopium aus deinen Feldern und Lagern.", "In the old oil mill. Takes raw opium from your fields and stores."},
    {"Morphinküche im Frantoio", "Morphine kitchen in the Frantoio", "Montellino · Frantoio", BT_SITE_KITCHEN, BT_MOHNSTROH, BT_MORPHIN, 40, 1100000, 1000, 40, 50,
     "Eine Olivenpresse mit Hinterzimmer. Macht aus Mohnstroh Morphin.", "An olive press with a back room. Turns poppy straw into morphine."},
    {"Pastenküche Casa Colonica", "Paste kitchen Casa Colonica", "Bei Horizon Festival · Casa Colonica", BT_SITE_KITCHEN, BT_KOKABLATT, BT_KOKAPASTE, 38, 900000, 900, 60,
     100, "Ein Bauernhaus voller Fässer. Aus Kokablättern wird Kokapaste.", "A farmhouse full of barrels. Coca leaves become coca paste."},
    {"Kokainlabor Castello Nero", "Cocaine lab Castello Nero", "Horizon Festival · Castello Nero", BT_SITE_KITCHEN, BT_KOKAPASTE, BT_KOKAIN, 44, 2200000, 1100, 50, 2,
     "Im Keller der schwarzen Burg. Aus Paste wird reines Pulver.", "In the black castle's cellar. Paste becomes pure powder."},
    {"Crackküche an der Scalinata", "Crack kitchen at the Scalinata", "Castelletto · Scalinata", BT_SITE_KITCHEN, BT_KOKAIN, BT_CRACK, 40, 600000, 600, 50, 1,
     "Eine Wohnung über den Treppen zum Hafen. Macht aus Kokain Crack.", "A flat above the steps to the harbour. Turns cocaine into crack."},
    {"Crystal-Wohnwagen am Guado", "Crystal RV at the ford", "Bei Horizon Festival · Guado", BT_SITE_KITCHEN, -1, BT_METH, 40, 800000, 900, 120, 0,
     "Ein alter Wohnmobil-Anhänger am Flussufer. Braucht Chemie-Sets (je 5 Ansätze).", "An old RV by the river. Needs chemical sets (5 batches each)."},
    {"MDMA-Labor in der Pineta", "MDMA lab in the pine wood", "Horizon Festival · Pineta", BT_SITE_KITCHEN, -1, BT_MDMA, 38, 900000, 900, 150, 0,
     "Ein Gartenhaus im Pinienwald, gut versteckt zwischen den Bäumen. Braucht Chemie-Sets.", "A shed in the pine wood, well hidden among the trees. Needs chemical sets."},
    {"Ketaminlabor am Rocher", "Ketamine lab at the Rocher", "Sisteron · Rocher de la Baume", BT_SITE_KITCHEN, -1, BT_KETAMIN, 45, 1000000, 1000, 120, 0,
     "Unter dem Felsen von Sisteron, in einer alten Werkstatt. Braucht Chemie-Sets.", "Under the rock of Sisteron, in an old workshop. Needs chemical sets."},
    {"Rosin-Presse Abbazia", "Rosin press Abbazia", "Montellino · Abbazia", BT_SITE_KITCHEN, BT_HYBRID, BT_ROSIN, 55, 700000, 700, 40, 5,
     "Eine Heißpresse in der alten Abtei. Presst deine Blüten zu Rosin.", "A heat press in the old abbey. Presses your flowers into rosin."},
};

/* ------------------------------------------------------------------ places */

int bt_place_index(const char *name) {
    if (!name) return -1;
    for (unsigned i = 0; i < ts_place_count; ++i)
        if (!strcmp(ts_places[i].name, name)) return (int)i;
    return -1;
}
static short biz_place[BT_BIZ], site_place[BT_SITES];
static int places_done;
static void places_setup(void) {
    if (places_done) return;
    places_done = 1;
    for (int b = 0; b < BT_BIZ; ++b) {
        biz_place[b] = (short)bt_place_index(bt_biz[b].place);
        if (biz_place[b] < 0) biz_place[b] = 0;
    }
    for (int s = 0; s < BT_SITES; ++s) {
        site_place[s] = (short)bt_place_index(bt_sites[s].place);
        if (site_place[s] < 0) site_place[s] = 0;
    }
}
int bt_biz_place(int b) { return places_setup(), b >= 0 && b < BT_BIZ ? biz_place[b] : 0; }
int bt_site_place(int s) { return places_setup(), s >= 0 && s < BT_SITES ? site_place[s] : 0; }

/* ------------------------------------------------------------------ businesses */

int bt_biz_lvl(const BtCore *c, int b) { return b >= 0 && b < BT_BIZ ? c->v4.biz[b] : 0; }
long long bt_biz_cost(const BtCore *c, int b) {
    int l = bt_biz_lvl(c, b);
    return l == 0 ? bt_biz[b].cost : (long long)((double)bt_biz[b].cost * 0.5 * (double)l);
}
int bt_biz_near(const BtCore *c, int b) {
    return c->car_ok && bt_dist(c->car.pos, ts_places[bt_biz_place(b)].pos) < 60.0f && c->speed < 3.0f;
}
int bt_biz_of_type(const BtCore *c, int type, int owned_only, const float from[3]) {
    int best = -1;
    float bd = 1e30f;
    for (int b = 0; b < BT_BIZ; ++b) {
        if (bt_biz[b].type != type || (owned_only && !c->v4.biz[b])) continue;
        float d = from ? bt_dist(from, ts_places[bt_biz_place(b)].pos) : 0.0f;
        if (c->v4.biz[b]) d *= 0.4f; /* your own first */
        if (d < bd) bd = d, best = b;
    }
    return best;
}
int bt_train_bonus(const BtCore *c, int s) { return s >= 0 && s < BT_STATS ? c->v4.train[s] : 0; }
long long bt_train_cost(const BtCore *c, int b) {
    const BtBizType *t = &bt_biz_types[bt_biz[b].type];
    if (t->train == -1) return 0;
    int have = t->train >= 0 ? c->v4.train[t->train] : 0;
    double v = (double)t->train_cost * pow(1.0 + have, 1.35);
    if (t->train == -2) { /* the car's talent points get dearer with each */
        const BtCarProf *p = bt_prof_c(c);
        v = (double)t->train_cost * (1.0 + (p ? p->bonus_pts : 0));
    }
    if (c->v4.biz[b]) v *= 0.5;
    return (long long)(v / 100.0 + 0.5) * 100;
}

void bt_biz_step(BtCore *c) {
    if (c->t < c->v4.biz_t) return;
    c->v4.biz_t = c->t + 60.0;
    long long sum = 0;
    for (int b = 0; b < BT_BIZ; ++b) {
        int l = c->v4.biz[b];
        if (!l) continue;
        sum += (long long)((double)bt_biz[b].income * (1.0 + 0.5 * (l - 1)) / 60.0);
    }
    if (sum <= 0) return;
    c->wallet += sum;
    c->earned += sum;
    c->v4.biz_earned += sum;
    c->v4.biz_paid += sum;
    if (c->v4.biz_paid >= 25000) {
        char text[TS_TEXT];
        snprintf(text, sizeof(text), T(c, "+%s Einnahmen deiner Geschäfte", "+%s from your businesses"), bt_cr(c, c->v4.biz_paid));
        bt_toast(c, TS_ICON_PAYOUT, TS_SOUND_PAYOUT, T(c, "Gewerbe", "Businesses"), text);
        c->v4.biz_paid = 0;
    }
}

/* ------------------------------------------------------------------ legal goods and jobs */

int bt_kind_is_legal(int k) { return k >= BT_JOB_TAXI && k <= BT_JOB_LIMO; }

const char *bt_legal_goods_name(const BtCore *c, int item, int many) {
    static const char *const de1[BT_LEGAL_GOODS] = {"Zeitungsstapel", "Pizza", "Essen", "Paket", "Fahrgast", "Tuning-Teil", "VIP", "Blumenstrauß", "Brotkorb", "Medikamente"};
    static const char *const den[BT_LEGAL_GOODS] = {"Zeitungen", "Pizzen", "Essen", "Pakete", "Fahrgäste", "Tuning-Teile", "VIPs", "Blumensträuße", "Brotkörbe", "Medikamente"};
    static const char *const en1[BT_LEGAL_GOODS] = {"stack of papers", "pizza", "meal", "parcel", "passenger", "tuning part", "VIP", "bouquet", "bread basket", "medicine"};
    static const char *const enn[BT_LEGAL_GOODS] = {"newspapers", "pizzas", "meals", "parcels", "passengers", "tuning parts", "VIPs", "bouquets", "bread baskets", "medicines"};
    if (item < 0 || item >= BT_LEGAL_GOODS) return "?";
    return c->german ? (many ? den[item] : de1[item]) : (many ? enn[item] : en1[item]);
}

static int goods_of(int type) {
    switch (type) {
    case BT_BZ_KIOSK: return BT_LG_NEWS;
    case BT_BZ_PIZZA: return BT_LG_PIZZA;
    case BT_BZ_RESTAURANT: case BT_BZ_IMBISS: case BT_BZ_SUSHI: return BT_LG_FOOD;
    case BT_BZ_BAKERY: return BT_LG_BREAD;
    case BT_BZ_PARCEL: return BT_LG_PARCEL;
    case BT_BZ_TAXI: case BT_BZ_BAR: return BT_LG_GUEST;
    case BT_BZ_LIMO: case BT_BZ_CLUB: return BT_LG_VIP;
    case BT_BZ_PHARMACY: return BT_LG_MEDS;
    case BT_BZ_WORKSHOP: case BT_BZ_JDM: return BT_LG_PARTS;
    case BT_BZ_FLOWERS: return BT_LG_FLOWERS;
    default: return BT_LG_PARCEL;
    }
}

int bt_v4_legal_offer(BtCore *c, BtOffer *o, int must_fit) {
    /* a legal kind that is unlocked, then a business giving it */
    int kinds[8], n = 0;
    for (int k = BT_JOB_TAXI; k <= BT_JOB_LIMO; ++k)
        if (bt_kind_unlocked(c, k)) kinds[n++] = k;
    if (!n) return 0;
    for (int tries = 0; tries < 6; ++tries) {
        int kind = kinds[bt_rnd_below(c, n)];
        int types[BT_BZ_TYPES], tn = 0;
        for (int t = 0; t < BT_BZ_TYPES; ++t)
            if (bt_biz_types[t].job == kind) types[tn++] = t;
        if (!tn) continue;
        int b = bt_biz_of_type(c, types[bt_rnd_below(c, tn)], 0, c->car_ok ? c->car.pos : NULL);
        if (b < 0 || c->level < bt_biz[b].level - 2) continue;
        memset(o, 0, sizeof(*o));
        o->kind = kind;
        o->mode = BT_MODE_LEGAL;
        o->cargo = BT_CARGO_LEGAL;
        o->item = goods_of(bt_biz[b].type);
        o->biz = b;
        o->drug = BT_KOFFEIN;
        o->sting = -1, o->from_prop = o->to_prop = -1, o->heat_mult = 0.0f;
        o->supplier = 0;
        o->pickup = bt_biz_place(b);
        if (kind == BT_JOB_TAXI) o->pickup = bt_pick_place(c, c->car.pos, 200.0f, 1800.0f, NULL, 0); /* the passenger waits somewhere */
        o->pickup_m = bt_dist(c->car.pos, ts_places[o->pickup].pos);
        float lo = 900.0f, hi = 3500.0f;
        int drops = 1;
        switch (kind) {
        case BT_JOB_NEWS: drops = 3 + bt_rnd_below(c, 2), lo = 250.0f, hi = 1400.0f; break;
        case BT_JOB_FOOD: drops = 1 + bt_rnd_below(c, 2), lo = 700.0f, hi = 3200.0f; break;
        case BT_JOB_PARCEL: drops = 2 + bt_rnd_below(c, 3), lo = 600.0f, hi = 3000.0f; break;
        case BT_JOB_TAXI: lo = 1200.0f, hi = 7000.0f; break;
        case BT_JOB_JDM: lo = 2500.0f, hi = 9000.0f; break;
        case BT_JOB_LIMO: lo = 2000.0f, hi = 8000.0f; break;
        default: break;
        }
        float mx = (float)bt_v4_route_max(c);
        if (hi > mx) hi = mx;
        if (drops > BT_MAX_DROPS) drops = BT_MAX_DROPS;
        o->drops = drops;
        int avoid[BT_MAX_DROPS + 1];
        avoid[0] = o->pickup;
        const float *from = ts_places[o->pickup].pos;
        float straight = 0.0f;
        for (int i = 0; i < drops; ++i) {
            o->dest[i] = bt_pick_place(c, from, lo, hi, avoid, i + 1);
            avoid[i + 1] = o->dest[i];
            straight += bt_dist(from, ts_places[o->dest[i]].pos);
            from = ts_places[o->dest[i]].pos;
            o->client[i] = SUPPLIERS_FIRST_BUYER + bt_rnd_below(c, BT_CONTACTS - SUPPLIERS_FIRST_BUYER);
        }
        o->amount = o->item == BT_LG_NEWS ? 40 * drops : o->item == BT_LG_PARCEL ? 6 * drops : o->item == BT_LG_GUEST || o->item == BT_LG_VIP ? 1 + bt_rnd_below(c, 3) : drops;
        o->grams = o->item == BT_LG_PARCEL ? 900 * o->amount : o->item == BT_LG_NEWS ? 250 * o->amount / 10 : 500;
        if (o->grams > 20000) o->grams = 20000;
        const BtJobKind *k = &bt_kinds[kind];
        o->trip_m = straight * BT_ROAD_FACTOR;
        o->limit_s = (o->trip_m / k->avg_speed) * c->time_factor + 20.0f * (float)drops;
        if (o->limit_s < 90.0f) o->limit_s = 90.0f;
        float km = o->trip_m / 1000.0f;
        int lv = c->v4.biz[b];
        float pay = (900.0f + 140.0f * powf((float)c->level, 1.15f)) * k->pay * (0.7f + 0.18f * km) * sqrtf((float)drops) *
                    (lv ? 1.0f + 0.15f * (float)lv : 0.8f) * (float)c->pay_percent / 100.0f;
        o->pay = (int)(pay / 50.0f + 0.5f) * 50;
        o->xp = (int)((30.0f + 10.0f * km) * k->xp * (1.0f + 0.04f * (float)(c->level < 1000 ? c->level : 1000)) + 0.5f);
        o->risk = 0.0f;
        bt_v4_offer(c, o, must_fit);
        if (must_fit && !bt_v4_car_ok(c, o, NULL, 0)) continue;
        return 1;
    }
    return 0;
}

/* ------------------------------------------------------------------ plantations and kitchens */

long long bt_site_cost(const BtCore *c, int s) {
    int l = c->v4.site[s];
    return l == 0 ? bt_sites[s].cost : (long long)((double)bt_sites[s].cost * 0.45 * (double)l);
}

static int site_secs(const BtCore *c, int s) {
    int l = c->v4.site[s] ? c->v4.site[s] : 1;
    float f = 1.0f - 0.05f * (float)(l - 1);
    f *= bt_sites[s].kind == BT_SITE_FIELD ? bt_sf(c, BT_S_BOTANY, -0.015f) : bt_sf(c, BT_S_CHEM, -0.015f);
    if (f < 0.3f) f = 0.3f;
    return (int)((float)bt_sites[s].grow_s * f);
}
static int site_amount(const BtCore *c, int s) {
    int l = c->v4.site[s] ? c->v4.site[s] : 1;
    return (int)((float)bt_sites[s].amount * (1.0f + 0.25f * (float)(l - 1)));
}

/* raw goods: from your fields first, then from your places' stock */
/* a kitchen's raw good; raw <= BT_HYBRID means any cannabis flower (the strains) */
static int is_raw(int raw, int product) { return product == raw || (raw <= BT_HYBRID && product >= BT_DRUGS && product < BT_PRODUCTS); }
static int take_raw(BtCore *c, int raw, int need) {
    int got = 0;
    for (int s = 0; s < BT_SITES && got < need; ++s)
        if (c->v4.site[s] && bt_sites[s].kind == BT_SITE_FIELD && bt_sites[s].raw == raw) {
            int t = c->v4.site_raw[s] < need - got ? c->v4.site_raw[s] : need - got;
            c->v4.site_raw[s] -= t, got += t;
        }
    for (int p = 0; p < BT_PROPS && got < need; ++p)
        if (c->props[p].owned)
            for (int k = 0; k < BT_PRODUCTS && got < need; ++k)
                if (is_raw(raw, k) && c->props[p].stock[k] > 0) {
                    int t = c->props[p].stock[k] < need - got ? c->props[p].stock[k] : need - got;
                    c->props[p].stock[k] -= t, got += t;
                }
    return got;
}
static int raw_have(const BtCore *c, int raw) {
    long long n = 0;
    for (int s = 0; s < BT_SITES; ++s)
        if (c->v4.site[s] && bt_sites[s].kind == BT_SITE_FIELD && bt_sites[s].raw == raw) n += c->v4.site_raw[s];
    for (int p = 0; p < BT_PROPS; ++p)
        if (c->props[p].owned)
            for (int k = 0; k < BT_PRODUCTS; ++k)
                if (is_raw(raw, k)) n += c->props[p].stock[k];
    return n > 2000000000 ? 2000000000 : (int)n;
}
int bt_site_raw_have(const BtCore *c, int s) { return bt_sites[s].raw >= 0 ? raw_have(c, bt_sites[s].raw) : c->v4.site_raw[s]; }

/* the products go to your nearest place with room */
static int store(BtCore *c, int s, int product, int amount) {
    int best = -1;
    float bd = 1e30f;
    int g = bt_weight(BT_CARGO_PRODUCT, product, amount);
    for (int p = 0; p < BT_PROPS; ++p) {
        if (!c->props[p].owned || bt_prop_defs[p].cost == 0 || bt_prop_free(c, p) < g) continue;
        float d = bt_dist(ts_places[bt_site_place(s)].pos, ts_places[bt_prop_place(p)].pos);
        if (d < bd) bd = d, best = p;
    }
    if (best < 0) return -1;
    c->props[best].stock[product] += amount;
    c->empire_dirty = 1;
    return best;
}

void bt_sites_step(BtCore *c) {
    char text[TS_TEXT], a[32];
    for (int s = 0; s < BT_SITES; ++s) {
        if (!c->v4.site[s]) continue;
        const BtSiteDef *d = &bt_sites[s];
        if (c->v4.site_end[s] <= 0.0) c->v4.site_end[s] = c->t + site_secs(c, s);
        /* waiting products: into a place as soon as there is room */
        if (c->v4.site_out[s] > 0 && d->product >= 0 && store(c, s, d->product, c->v4.site_out[s]) >= 0) c->v4.site_out[s] = 0;
        if (c->t < c->v4.site_end[s]) continue;
        if (d->kind == BT_SITE_FIELD) {
            int n = site_amount(c, s);
            c->v4.site_raw[s] += n;
            c->v4.site_end[s] = c->t + site_secs(c, s);
            c->st[BT_ST_HARVESTS]++;
            bt_amount_text(d->raw, n, c->german, a, sizeof(a));
            snprintf(text, sizeof(text), "%s %s · %s", a, bt_product_name(c, d->raw), c->german ? d->de : d->en);
            bt_toast(c, TS_ICON_TROPHY, TS_SOUND_NOTIFY, T(c, "Ernte", "Harvest"), text);
            bt_daily_add(c, BT_D_HARVEST, -1, 1);
        } else {
            int out = site_amount(c, s);
            if (d->raw >= 0) {
                int need = out * d->ratio;
                int got = take_raw(c, d->raw, need);
                out = d->ratio > 0 ? got / d->ratio : got;
            } else if (c->v4.site_raw[s] > 0) c->v4.site_raw[s]--; /* one batch of a chemical set */
            else out = 0;
            c->v4.site_end[s] = c->t + site_secs(c, s);
            if (out <= 0) continue; /* nothing to work with: it waits */
            c->v4.site_made += out;
            c->st[BT_ST_BATCHES]++;
            int where = store(c, s, d->product, out);
            if (where < 0) c->v4.site_out[s] += out;
            bt_amount_text(d->product, out, c->german, a, sizeof(a));
            snprintf(text, sizeof(text), "%s %s · %s", a, bt_product_name(c, d->product),
                     where >= 0 ? bt_prop_defs[where].name : T(c, "wartet auf Lagerplatz", "waiting for storage room"));
            bt_toast(c, TS_ICON_TROPHY, TS_SOUND_NOTIFY, c->german ? d->de : d->en, text);
        }
    }
}
