/* Blow Taxi 3.0: telemetry per car, counted the way fh2_telemetrie.html counts its CSV files: distance (the
   odometer), driving time (over 2 km/h), total time, top speed, a histogram in 20 km/h steps, the drift (the angle
   between where the car points and where it goes, held 4 samples), sideways, forward and braking g (held 5 samples)
   and drives (a gap of 120 s starts a new one). The glue also writes a CSV file the tool reads directly: seconds,
   car (the Data_Car ID), speed_kmh, drift_deg, g_lat, g_long, x, z. Throttle, brake and rpm are not known to the
   mod (only the car's body), so those columns are left out and the tool leaves its pedal stats empty.
   Pure C, tested in tests/test_blow.c. */
#include "blow_internal.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

const char bt_tele_csv_head[] = "seconds,car,speed_kmh,drift_deg,g_lat,g_long,x,z,mode\n"; /* 4.0: mode = free, drugs, legal, flight, foot */

int bt_car_id(const BtCore *c, const char *media) {
    (void)c;
    if (!media || !media[0]) return 0;
    const TsCarInfo *car = ts_car_find(media);
    if (!car) return 0;
    int i = (int)(car - ts_cars);
    return ts_car_ids[i] > 0 ? ts_car_ids[i] : 90000 + i;
}

static float min_of(const float *q, int n) {
    float m = q[0];
    for (int i = 1; i < n; ++i) m = q[i] < m ? q[i] : m;
    return m;
}
static void q_push(float *q, int *n, int cap, float v) {
    if (*n < cap) q[(*n)++] = v;
    else {
        memmove(q, q + 1, sizeof(float) * (size_t)(cap - 1));
        q[cap - 1] = v;
    }
}

void bt_tele_step(BtCore *c, double dt) {
    c->tele_row = 0;
    if (!c->car_ok || c->odo_i < 0 || c->odo_i >= c->odo_n || !(dt > 0.0) || dt > 1.0) return;
    BtTele *s = &c->tele[c->odo_i];
    float kmh = c->speed * 3.6f;
    /* the drift: forward vector against the velocity, flat */
    float vx = c->car.vel[0], vz = c->car.vel[2], fx = c->car.fwd[0] * (c->fwd_sign < -0.2f ? -1.0f : 1.0f), fz = c->car.fwd[2] * (c->fwd_sign < -0.2f ? -1.0f : 1.0f);
    float vl = sqrtf(vx * vx + vz * vz), fl = sqrtf(fx * fx + fz * fz), drift = 0.0f;
    if (vl > 1.0f && fl > 0.01f) {
        float cs = clampf((vx * fx + vz * fz) / (vl * fl), -1.0f, 1.0f);
        drift = acosf(cs) * 57.29578f;
        if (drift > 90.0f) drift = 180.0f - drift; /* reversing */
    }
    c->drift_deg = drift;
    if (c->t - s->last_t > 120.0 || s->last_t <= 0.0) s->segs++;
    s->last_t = c->t;
    s->total_s += dt;
    if (kmh > s->top) s->top = kmh;
    if (kmh > 2.0f) {
        s->drive_s += dt;
        int k = (int)(kmh / 20.0f);
        if (k > BT_HIST - 1) k = BT_HIST - 1;
        s->hist[k] += (float)dt;
    }
    if (kmh > 40.0f && drift <= 90.0f) {
        q_push(c->tele_dq, &c->tele_dn, 4, drift);
        if (c->tele_dn == 4) {
            float m = min_of(c->tele_dq, 4);
            if (m > s->dm) s->dm = m;
        }
        if (drift >= 15.0f) s->dd += (float)dt;
    } else c->tele_dn = 0;
    float glat = fabsf(c->acc_lat) / 9.81f, glong = c->acc_long / 9.81f;
    if (glat < 4.0f) {
        q_push(c->tele_gq, &c->tele_gn, 5, glat);
        if (c->tele_gn == 5) {
            float m = min_of(c->tele_gq, 5);
            if (m > s->gt) s->gt = m;
        }
    } else c->tele_gn = 0;
    if (glong > 0.0f && glong < 4.0f) {
        q_push(c->tele_aq, &c->tele_an, 5, glong);
        if (c->tele_an == 5) {
            float m = min_of(c->tele_aq, 5);
            if (m > s->gl) s->gl = m;
        }
    } else c->tele_an = 0;
    if (glong < 0.0f && glong > -4.0f) {
        q_push(c->tele_bq, &c->tele_bn, 5, -glong);
        if (c->tele_bn == 5) {
            float m = min_of(c->tele_bq, 5);
            if (m > s->gb) s->gb = m;
        }
    } else c->tele_bn = 0;
    /* with goods on board */
    if (c->active && bt_carrying(c)) {
        static double frac;
        frac += dt;
        if (frac >= 1.0) c->st[BT_ST_CARGO_S] += (long long)frac, frac -= (double)(long long)frac;
        if (kmh > c->job_top) c->job_top = kmh;
        if ((long long)(kmh * 10.0f) > c->st[BT_ST_TOP_CARGO]) c->st[BT_ST_TOP_CARGO] = (long long)(kmh * 10.0f);
    }
    c->tele_row = 1;
}

void bt_tele_csv_row(const BtCore *c, double secs, char *out, size_t size) {
    snprintf(out, size, "%.2f,%d,%.1f,%.1f,%.3f,%.3f,%.1f,%.1f,%s\n", secs, bt_car_id(c, c->car_media), c->speed * 3.6f, c->drift_deg,
             c->acc_lat / 9.81f, c->acc_long / 9.81f, c->car.pos[0], c->car.pos[2], bt_tm_name(NULL, bt_tm_now(c)));
}

/* 4.0: the cars the game's name list doesn't have (traffic cars, special versions): their real names */
static const struct {
    const char *media, *name;
} fixed_names[] = {
    {"ALF_BreraTi_09", "2009 Alfa Romeo Brera Ti"}, {"ALF_Giulietta_11", "2011 Alfa Romeo Giulietta"}, {"ALF_Spider_86", "1986 Alfa Romeo Spider"},
    {"AST_DBR1_58", "1958 Aston Martin DBR1"}, {"AUD_R8PlusTF_13", "2013 Audi R8 Coupé V10 plus 5.2 FSI quattro"}, {"AUD_RS6_15", "2015 Audi RS 6 Avant"},
    {"AUD_S4_13", "2013 Audi S4"}, {"AUD_TTRS_10", "2010 Audi TT RS Coupé"}, {"BMW_1M_11", "2011 BMW 1 Series M Coupe"}, {"BMW_850CSi_96", "1995 BMW 850CSi"},
    {"BUI_GSX_70", "1970 Buick GSX"}, {"CHE_7_SST_13", "2013 Robby Gordon #7 Speed Energy Stadium Super Truck"}, {"CHE_CamaroZL1_12", "2012 Chevrolet Camaro ZL1"},
    {"CHE_CorvetteGSFF_63", "1963 Chevrolet Corvette Grand Sport"}, {"CHE_CorvetteStingray_14", "2014 Chevrolet Corvette Stingray"},
    {"DOD_Challenger392_12", "2012 Dodge Challenger SRT8 392"}, {"DOD_Challenger392_H2_12", "2012 Dodge Challenger SRT8 392"},
    {"DOD_ChallengerFast7_15", "2015 Dodge Challenger SRT Hellcat"}, {"DOD_ViperGTSACR_99", "1999 Dodge Viper GTS ACR"}, {"FER_250GT_60", "1957 Ferrari 250 California"},
    {"FER_500TR_54", "1953 Ferrari 500 TR"}, {"FER_F142TF_10", "2009 Ferrari 458 Italia"}, {"FER_F142_10", "2009 Ferrari 458 Italia"},
    {"FIA_PuntoEvoSport_10", "2010 Fiat Punto Evo Sport"}, {"FOR_Ka_11", "2011 Ford Ka"}, {"FOR_MustangGT_15", "2015 Ford Mustang GT"},
    {"FOR_ShelbyRaptor_13", "2013 Shelby F-150 Raptor"}, {"HON_CRXMugen_84", "1984 Honda Ballade Sports Mugen CR-X"}, {"HYU_Veloster_12", "2013 Hyundai Veloster Turbo"},
    {"JAG_XKRS_12", "2012 Jaguar XKR-S"}, {"KIA_Ceed_11", "2011 Kia cee'd"}, {"MAZ_Miata_10", "2010 Mazda MX-5"}, {"NIS_510_70", "1970 Datsun 510"},
    {"NIS_FairladyZvSTwinTurbo_94", "1994 Nissan Fairlady Z Version S Twin Turbo"}, {"PLY_RoadRunnerFast7_70", "1970 Plymouth Road Runner"},
    {"POR_914_70", "1970 Porsche 914/6"}, {"REN_Clio_03", "2003 Renault Clio V6"}, {"RUF_Rt12S_11", "2011 RUF RT 12 S"}, {"RUF_Yellowbird_87", "1987 RUF CTR Yellowbird"},
    {"TOY_2000GT_69", "1969 Toyota 2000GT"}, {"TOY_MR2GT_95", "1995 Toyota MR2 GT"}, {"TOY_SupraFF_95", "1995 Toyota Supra"},
    {"VAU_CorsaVXR_09", "2009 Vauxhall Corsa VXR"}, {"VW_Baja_70", "1970 Volkswagen Baja Bug"}, {"VW_Beetle_66", "1963 Volkswagen Beetle"},
    {"VW_BoraVR6_03", "2003 Volkswagen Bora VR6"}, {"VW_Corrado_95", "1995 Volkswagen Corrado VR6"}, {"VW_Fox_11", "2011 Volkswagen Fox"},
    {"VW_GTIVR6_98", "1998 Volkswagen Golf GTI VR6 Mk3"}, {"VW_GolfR32_03", "2003 Volkswagen Golf R32"}, {"VW_GolfR_10", "2010 Volkswagen Golf R"},
    {"VW_Scirocco16v_88", "1988 Volkswagen Scirocco 16V"}, {"VW_SciroccoR_11", "2011 Volkswagen Scirocco R"}, {"VW_SciroccoS_81", "1981 Volkswagen Scirocco S"},
};

void bt_car_label(const char *media, char *out, size_t size) {
    const TsCarInfo *car = ts_car_find(media);
    if (!car) {
        snprintf(out, size, "%s", media ? media : "");
        return;
    }
    int i = (int)(car - ts_cars);
    for (size_t k = 0; k < sizeof(fixed_names) / sizeof(fixed_names[0]); ++k)
        if (!strcmp(fixed_names[k].media, car->media)) {
            int fast = strstr(car->media, "FF_") || strstr(car->media, "Fast7");
            snprintf(out, size, "%s%s", fixed_names[k].name, fast ? " Fast & Furious" : "");
            bt_utf8_trim(out);
            return;
        }
    if (ts_car_name_of[i] >= 0) {
        int fast = strstr(car->media, "FF_") || strstr(car->media, "Fast7");
        const char *n = ts_car_names[ts_car_name_of[i]].name;
        snprintf(out, size, "%s%s", n, fast && !strstr(n, "Furious") ? " Fast & Furious" : "");
    } else if (car->make[0]) snprintf(out, size, "%d %s %s", car->year, car->make, car->model);
    else snprintf(out, size, "%s", car->model);
    bt_utf8_trim(out);
}
