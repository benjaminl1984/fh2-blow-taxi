/* Blow Taxi 4.0: the casino app on the phone. Slots, blackjack, scratch cards, lotto 6 out of 49, roulette and a
   dice duel. Stakes are paid with the game's credits (like every purchase), wins go to the wallet the glue pays out.
   The odds are fixed and fair-ish (the house keeps a few percent, the lotto half, as in real life). */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "blow_internal.h"

const long long bt_cas_stakes[BT_CAS_STAKES] = {100, 500, 1000, 5000, 25000, 100000};
static const int stake_level[BT_CAS_STAKES] = {1, 1, 3, 8, 15, 30};

static const char *game_name(const BtCore *c, int g) {
    static const char *const de[BT_CAS_GAMES] = {"", "Slots: Riviera Gold", "Blackjack", "Rubbellos: Goldrausch", "Lotto 6 aus 49", "Roulette", "Würfelduell"};
    static const char *const en[BT_CAS_GAMES] = {"", "Slots: Riviera Gold", "Blackjack", "Scratch card: Gold Rush", "Lotto 6 out of 49", "Roulette", "Dice duel"};
    return g > 0 && g < BT_CAS_GAMES ? (c->german ? de[g] : en[g]) : "";
}
static const char *game_what(const BtCore *c, int g) {
    static const char *const de[BT_CAS_GAMES] = {"", "Drei gleiche gewinnen. Drei Diamanten = 750-fach!", "Komm näher an 21 als die Bank. Blackjack zahlt 3:2.",
                                                 "Drei gleiche Symbole rubbeln. Bis 500-fach.", "6 Zahlen tippen, 6 werden gezogen. 6 Richtige: 1 Million-fach!",
                                                 "Rot, Schwarz, Dutzend oder eine Zahl. Zahl zahlt 36-fach.", "Zwei Würfel gegen die Bank. Höher gewinnt doppelt."};
    static const char *const en[BT_CAS_GAMES] = {"", "Three alike win. Three diamonds = 750 times!", "Get closer to 21 than the bank. Blackjack pays 3:2.",
                                                 "Scratch three alike. Up to 500 times.", "Pick 6 numbers, 6 are drawn. 6 right: a million times!",
                                                 "Red, black, a dozen or a number. A number pays 36 times.", "Two dice against the bank. Higher wins double."};
    return g > 0 && g < BT_CAS_GAMES ? (c->german ? de[g] : en[g]) : "";
}

/* the house edge gets a little smaller with luck and your own casino */
static float luck(const BtCore *c) {
    float f = 1.0f + 0.004f * (float)bt_stat(c, BT_S_LUCK);
    for (int b = 0; b < BT_BIZ; ++b)
        if (bt_biz[b].type == BT_BZ_CASINO && c->v4.biz[b]) f += 0.01f * (float)c->v4.biz[b];
    return f > 1.12f ? 1.12f : f;
}

static void pay_out(BtCore *c, long long win, const char *what) {
    BtCasino *k = &c->v4.cas;
    k->win = win;
    k->state = 2;
    k->games++;
    if (win > 0) {
        c->wallet += win;
        k->total_out += win;
        if (win > k->best) k->best = win;
        if (win >= k->stake * 100) k->jackpots++;
        snprintf(k->msg, sizeof(k->msg), "%s +%s", what, bt_cr(c, win));
        bt_sound(c, win >= k->stake * 20 ? BT_SOUND_LEVELUP : TS_SOUND_PAYOUT);
        if (win >= k->stake * 20) {
            char t[64];
            snprintf(t, sizeof(t), "%s!", T(c, "JACKPOT", "JACKPOT"));
            bt_toast(c, TS_ICON_PAYOUT, TS_SOUND_PAYOUT, t, k->msg);
        }
    } else {
        snprintf(k->msg, sizeof(k->msg), "%s", what);
        bt_sound(c, TS_SOUND_TICK_END);
    }
    c->empire_dirty = 1;
}

/* ------------------------------------------------------------------ the games */

static const int slot_w[7] = {30, 25, 18, 12, 7, 5, 3};
static const int slot_pay[7] = {8, 12, 20, 40, 80, 200, 750};
static int slot_symbol(BtCore *c) {
    int r = bt_rnd_below(c, 100);
    for (int s = 0; s < 7; ++s) {
        if (r < slot_w[s]) return s;
        r -= slot_w[s];
    }
    return 0;
}

static int card_value(int card) { /* 1..52 */
    int r = (card - 1) % 13 + 1;
    return r == 1 ? 11 : r > 10 ? 10 : r;
}
static int hand(const signed char *h, int n) {
    int v = 0, aces = 0;
    for (int i = 0; i < n; ++i) v += card_value(h[i]), aces += (h[i] - 1) % 13 == 0;
    while (v > 21 && aces--) v -= 10;
    return v;
}
static void shuffle(BtCore *c) {
    BtCasino *k = &c->v4.cas;
    for (int i = 0; i < 52; ++i) k->deck[i] = (unsigned char)(i + 1);
    for (int i = 51; i > 0; --i) {
        int j = bt_rnd_below(c, i + 1);
        unsigned char t = k->deck[i];
        k->deck[i] = k->deck[j], k->deck[j] = t;
    }
    k->deck_i = 0;
}
static int draw(BtCore *c) {
    BtCasino *k = &c->v4.cas;
    if (k->deck_i >= 52) shuffle(c);
    return k->deck[k->deck_i++];
}
static void bj_end(BtCore *c) {
    BtCasino *k = &c->v4.cas;
    int p = hand(k->pc, k->pn);
    while (p <= 21 && hand(k->dc, k->dn) < 17 && k->dn < 10) k->dc[k->dn++] = (signed char)draw(c);
    int d = hand(k->dc, k->dn);
    char m[64];
    if (p > 21) return snprintf(m, sizeof(m), "%s (%d)", T(c, "Überkauft", "Bust"), p), pay_out(c, 0, m);
    if (p == 21 && k->pn == 2 && !(d == 21 && k->dn == 2))
        return pay_out(c, (long long)((double)k->stake * 2.5 * luck(c)), T(c, "BLACKJACK!", "BLACKJACK!"));
    if (d > 21 || p > d) {
        snprintf(m, sizeof(m), "%s %d : %d", T(c, "Gewonnen", "You win"), p, d);
        return pay_out(c, (long long)((double)k->stake * 2.0 * (luck(c) > 1.0f ? 1.0f + (luck(c) - 1.0f) * 0.5f : 1.0f)), m);
    }
    if (p == d) return snprintf(m, sizeof(m), "%s %d", T(c, "Unentschieden", "Push"), p), pay_out(c, k->stake, m);
    snprintf(m, sizeof(m), "%s %d : %d", T(c, "Die Bank gewinnt", "The bank wins"), p, d);
    pay_out(c, 0, m);
}

static void scratch_make(BtCore *c) {
    BtCasino *k = &c->v4.cas;
    static const int mult[6] = {1, 2, 5, 10, 50, 500};
    static const float prob[6] = {0.12f, 0.06f, 0.03f, 0.015f, 0.004f, 0.0004f};
    float r = bt_rnd_unit(c) / luck(c);
    int win = -1;
    for (int i = 5; i >= 0; --i) { /* the rare ones first */
        if (r < prob[i]) {
            win = i;
            break;
        }
        r -= prob[i];
    }
    /* fields: symbols 0..5 (each a prize); the winning one three times, the others at most twice */
    int count[6] = {0};
    for (int f = 0; f < 9; ++f) k->field[f] = 255;
    if (win >= 0)
        for (int n = 0; n < 3;) {
            int f = bt_rnd_below(c, 9);
            if (k->field[f] == 255) k->field[f] = (unsigned char)win, count[win]++, ++n;
        }
    for (int f = 0; f < 9; ++f) {
        if (k->field[f] != 255) continue;
        int s, tries = 50;
        do s = bt_rnd_below(c, 6);
        while (tries-- && (count[s] >= 2 || s == win));
        k->field[f] = (unsigned char)s, count[s]++;
    }
    k->revealed = 0;
    k->number = win >= 0 ? mult[win] : 0;
}

static void lotto_quick(BtCore *c) {
    BtCasino *k = &c->v4.cas;
    for (int i = 0; i < 6; ++i) {
        int n, dup;
        do {
            n = 1 + bt_rnd_below(c, 49), dup = 0;
            for (int j = 0; j < i; ++j) dup |= k->pick[j] == n;
        } while (dup);
        k->pick[i] = (unsigned char)n;
    }
    for (int i = 1; i < 6; ++i)
        for (int j = i; j > 0 && k->pick[j] < k->pick[j - 1]; --j) {
            unsigned char t = k->pick[j];
            k->pick[j] = k->pick[j - 1], k->pick[j - 1] = t;
        }
    k->pick_n = 6;
}

static const char *const rl_de[10] = {"Rot", "Schwarz", "Gerade", "Ungerade", "1-18", "19-36", "1. Dutzend", "2. Dutzend", "3. Dutzend", "Zahl"};
static const char *const rl_en[10] = {"Red", "Black", "Even", "Odd", "1-18", "19-36", "1st dozen", "2nd dozen", "3rd dozen", "Number"};
static int is_red(int n) {
    static const unsigned char red[18] = {1, 3, 5, 7, 9, 12, 14, 16, 18, 19, 21, 23, 25, 27, 30, 32, 34, 36};
    for (int i = 0; i < 18; ++i)
        if (red[i] == n) return 1;
    return 0;
}

/* the stake is paid: play */
void bt_cas_paid(BtCore *c, int ok) {
    BtCasino *k = &c->v4.cas;
    if (!ok) {
        snprintf(k->msg, sizeof(k->msg), "%s", T(c, "Nicht bezahlt: zu wenig Credits.", "Not paid: not enough credits."));
        k->state = 0;
        return;
    }
    k->total_in += k->stake;
    k->paid = 1;
    k->state = 1;
    k->msg[0] = 0;
    switch (k->game) {
    case BT_CAS_SLOTS:
        for (int i = 0; i < 3; ++i) k->reel_to[i] = slot_symbol(c);
        k->spin_t = c->t + 1.6;
        break;
    case BT_CAS_BLACKJACK:
        if (k->deck_i > 40 || k->deck_i == 0) shuffle(c);
        k->pn = k->dn = 0;
        k->pc[k->pn++] = (signed char)draw(c), k->dc[k->dn++] = (signed char)draw(c);
        k->pc[k->pn++] = (signed char)draw(c), k->dc[k->dn++] = (signed char)draw(c);
        if (hand(k->pc, 2) == 21) bj_end(c);
        break;
    case BT_CAS_SCRATCH: scratch_make(c); break;
    case BT_CAS_LOTTO: {
        if (k->pick_n < 6) lotto_quick(c);
        for (int i = 0; i < 6; ++i) {
            int n, dup;
            do {
                n = 1 + bt_rnd_below(c, 49), dup = 0;
                for (int j = 0; j < i; ++j) dup |= k->draw[j] == n;
            } while (dup);
            k->draw[i] = (unsigned char)n;
        }
        k->spin_t = c->t + 3.0; /* the balls roll out one by one */
        break;
    }
    case BT_CAS_ROULETTE:
        k->number = bt_rnd_below(c, 37);
        k->spin_t = c->t + 2.5;
        break;
    case BT_CAS_DICE:
        for (int i = 0; i < 4; ++i) k->reel_to[i % 3] = 0;
        k->pc[0] = (signed char)(1 + bt_rnd_below(c, 6)), k->pc[1] = (signed char)(1 + bt_rnd_below(c, 6));
        k->dc[0] = (signed char)(1 + bt_rnd_below(c, 6)), k->dc[1] = (signed char)(1 + bt_rnd_below(c, 6));
        k->spin_t = c->t + 1.2;
        break;
    default: break;
    }
}

/* results that wait for an animation */
void bt_cas_step(BtCore *c) {
    BtCasino *k = &c->v4.cas;
    if (k->state != 1 || k->spin_t <= 0.0 || c->t < k->spin_t) return;
    k->spin_t = 0.0;
    char m[64];
    switch (k->game) {
    case BT_CAS_SLOTS: {
        for (int i = 0; i < 3; ++i) k->reel[i] = k->reel_to[i];
        int a = k->reel[0], b = k->reel[1], d = k->reel[2];
        int cherries = (a == 0) + (b == 0) + (d == 0);
        if (a == b && b == d) {
            snprintf(m, sizeof(m), "%s %dx", T(c, "Drei gleiche!", "Three alike!"), slot_pay[a]);
            pay_out(c, (long long)((double)k->stake * slot_pay[a] * luck(c)), m);
        } else if (cherries == 2) pay_out(c, (long long)((double)k->stake * 1.5 * luck(c)), T(c, "Zwei Kirschen", "Two cherries"));
        else pay_out(c, 0, T(c, "Leider nichts", "Nothing this time"));
        break;
    }
    case BT_CAS_LOTTO: {
        int right = 0;
        for (int i = 0; i < 6; ++i)
            for (int j = 0; j < 6; ++j) right += k->pick[i] == k->draw[j];
        static const long long mult[7] = {0, 0, 1, 10, 100, 5000, 1000000};
        snprintf(m, sizeof(m), "%d %s", right, T(c, "Richtige", "right"));
        pay_out(c, (long long)((double)k->stake * mult[right] * (right >= 3 ? luck(c) : 1.0f)), m);
        break;
    }
    case BT_CAS_ROULETTE: {
        int n = k->number, bet = k->choose, win = 0, x = 0;
        switch (bet) {
        case 0: win = n && is_red(n), x = 2; break;
        case 1: win = n && !is_red(n), x = 2; break;
        case 2: win = n && n % 2 == 0, x = 2; break;
        case 3: win = n % 2 == 1, x = 2; break;
        case 4: win = n >= 1 && n <= 18, x = 2; break;
        case 5: win = n >= 19, x = 2; break;
        case 6: case 7: case 8: win = n >= 1 + 12 * (bet - 6) && n <= 12 * (bet - 5), x = 3; break;
        default: win = n == k->pick[0], x = 36; break;
        }
        snprintf(m, sizeof(m), "%d %s", n, n == 0 ? T(c, "Null", "zero") : is_red(n) ? T(c, "Rot", "red") : T(c, "Schwarz", "black"));
        pay_out(c, win ? (long long)((double)k->stake * x * (x == 36 ? luck(c) : 1.0f)) : 0, m);
        break;
    }
    case BT_CAS_DICE: {
        int p = k->pc[0] + k->pc[1], d = k->dc[0] + k->dc[1];
        snprintf(m, sizeof(m), "%d : %d", p, d);
        pay_out(c, p > d ? (long long)((double)k->stake * 2.0 * luck(c)) : p == d ? k->stake / 2 : 0, m);
        break;
    }
    default: break;
    }
}

/* ------------------------------------------------------------------ the phone */

static int stake_max(const BtCore *c) {
    int m = 0;
    for (int i = 0; i < BT_CAS_STAKES; ++i)
        if (c->level >= stake_level[i]) m = i;
    return m;
}

/* the rows of the page now: ids of actions */
enum { R_GAME0 = 0, R_STAKE = 20, R_PLAY, R_HIT, R_STAND, R_SCRATCH, R_ALL, R_QUICK, R_BET, R_AGAIN, R_BACK };
static int rows(const BtCore *c, int *ids) {
    const BtCasino *k = &c->v4.cas;
    int n = 0;
    if (!k->game) {
        for (int g = 1; g < BT_CAS_GAMES; ++g) ids[n++] = R_GAME0 + g;
        return n;
    }
    if (k->state == 0) {
        if (k->game == BT_CAS_LOTTO) ids[n++] = R_QUICK;
        if (k->game == BT_CAS_ROULETTE) ids[n++] = R_BET;
        ids[n++] = R_STAKE;
        ids[n++] = R_PLAY;
    } else if (k->state == 1) {
        if (k->game == BT_CAS_BLACKJACK) ids[n++] = R_HIT, ids[n++] = R_STAND;
        if (k->game == BT_CAS_SCRATCH) ids[n++] = R_SCRATCH, ids[n++] = R_ALL;
    } else {
        ids[n++] = R_AGAIN;
        ids[n++] = R_BACK;
    }
    return n;
}

void bt_cas_next(BtCore *c, int dir) {
    int ids[16], n = rows(c, ids);
    if (n) c->v4.city_sel = (c->v4.city_sel % n + n + dir) % n;
}

void bt_cas_accept(BtCore *c) {
    BtCasino *k = &c->v4.cas;
    int ids[16], n = rows(c, ids);
    if (!n) return;
    int r = ids[c->v4.city_sel % n];
    if (r > R_GAME0 && r < R_GAME0 + BT_CAS_GAMES) {
        k->game = r - R_GAME0, k->state = 0, k->msg[0] = 0;
        if (k->stake <= 0) k->stake = bt_cas_stakes[0];
        if (k->game == BT_CAS_ROULETTE && !k->pick[0]) k->pick[0] = 17;
        c->v4.city_sel = 0;
        return;
    }
    switch (r) {
    case R_STAKE: {
        int i = 0;
        while (i < BT_CAS_STAKES && bt_cas_stakes[i] != k->stake) ++i;
        i = i >= stake_max(c) ? 0 : i + 1;
        k->stake = bt_cas_stakes[i];
        break;
    }
    case R_QUICK: lotto_quick(c); break;
    case R_BET:
        k->choose = (k->choose + 1) % 10;
        if (k->choose == 9) k->pick[0] = (unsigned char)bt_rnd_below(c, 37);
        break;
    case R_PLAY:
        if (k->stake <= 0) k->stake = bt_cas_stakes[0];
        k->paid = 0;
        bt_buy(c, BT_BUY_CASINO);
        break;
    case R_HIT:
        if (k->pn < 10) k->pc[k->pn++] = (signed char)draw(c);
        if (hand(k->pc, k->pn) >= 21) bj_end(c);
        break;
    case R_STAND: bj_end(c); break;
    case R_SCRATCH:
    case R_ALL:
        for (int f = 0; f < 9; ++f)
            if (!(k->revealed >> f & 1u)) {
                k->revealed |= 1u << f;
                if (r == R_SCRATCH) break;
            }
        if (k->revealed == 0x1FFu) {
            char m[48];
            if (k->number) snprintf(m, sizeof(m), "%s %dx", T(c, "Drei gleiche:", "Three alike:"), k->number);
            else snprintf(m, sizeof(m), "%s", T(c, "Leider nichts", "Nothing this time"));
            pay_out(c, (long long)((double)k->stake * k->number), m);
        }
        break;
    case R_AGAIN:
        k->state = 0, k->msg[0] = 0;
        c->v4.city_sel = k->game == BT_CAS_LOTTO || k->game == BT_CAS_ROULETTE ? 2 : 1;
        break;
    case R_BACK:
        k->game = 0, k->state = 0;
        c->v4.city_sel = 0;
        break;
    default: break;
    }
}

int bt_cas_back(BtCore *c) {
    BtCasino *k = &c->v4.cas;
    if (!k->game) return 0;
    if (k->state == 1 && k->game == BT_CAS_BLACKJACK) bj_end(c); /* leaving a hand: you stand */
    if (k->state == 1 && k->game == BT_CAS_SCRATCH) {
        k->revealed = 0x1FFu;
        pay_out(c, (long long)((double)k->stake * k->number), k->number ? T(c, "Aufgedeckt: Gewinn!", "Revealed: a win!") : T(c, "Aufgedeckt", "Revealed"));
    }
    if (k->state == 1 && k->spin_t > 0.0) return 1; /* the wheel is turning: wait */
    k->game = 0, k->state = 0;
    c->v4.city_sel = 0;
    return 1;
}

void bt_cas_hud(const BtCore *c, TsHud *h) {
    const BtCasino *k = &c->v4.cas;
    char a[96], b[64];
    h->page = TS_PAGE_SETTINGS;
    int ids[16], n = rows(c, ids);
    if (!k->game) {
        snprintf(b, sizeof(b), "%s", T(c, "Lucky Riviera Online", "Lucky Riviera Online"));
        row(h, "", b, 2);
        for (int i = 0; i < n; ++i) {
            int g = ids[i] - R_GAME0;
            static const int ico[BT_CAS_GAMES] = {0, TS_ICO_STAR, TS_ICO_CHIP, TS_ICO_NEWS, TS_ICO_BOOK, TS_ICO_CHIP, TS_ICO_BOX};
            static const uint32_t col[BT_CAS_GAMES] = {0, 0xF5C518, 0x2FD27A, 0xE8B43A, 0x3FA9E0, 0xE0523F, 0xF2EEE6};
            row(h, game_name(c, g), "\xE2\x80\xBA", 0);
            h->row_icon[h->row_count - 1] = ((uint32_t)ico[g] << 24) | col[g];
        }
        h->row_selected = 1 + c->v4.city_sel % n;
        snprintf(h->info, sizeof(h->info), "%s\n%s: %s · %s: %s · %d %s%s%s",
                 game_what(c, ids[c->v4.city_sel % n] - R_GAME0), T(c, "Eingesetzt", "Staked"), bt_cr(c, k->total_in), T(c, "Gewonnen", "Won"),
                 bt_cr(c, k->total_out), k->games, T(c, "Spiele", "games"), k->best ? T(c, " · Bester Gewinn ", " · Best win ") : "", k->best ? bt_cr(c, k->best) : "");
        snprintf(h->footer, sizeof(h->footer), "%s", T(c, "Gespielt wird mit Spiel-Credits. Gewinne kommen aufs Spielkonto. Nur Spaß, kein echtes Geld.",
                                                      "Played with the game's credits. Wins go to the game account. Just fun, no real money."));
        return;
    }
    row(h, "", game_name(c, k->game), 2);
    for (int i = 0; i < n; ++i) {
        switch (ids[i]) {
        case R_STAKE: row(h, T(c, "Einsatz", "Stake"), bt_cr(c, k->stake), 0); break;
        case R_PLAY:
            row(h, k->game == BT_CAS_SLOTS ? T(c, "Drehen!", "Spin!") : k->game == BT_CAS_BLACKJACK ? T(c, "Austeilen", "Deal")
                   : k->game == BT_CAS_SCRATCH ? T(c, "Los kaufen", "Buy a card") : k->game == BT_CAS_LOTTO ? T(c, "Tippschein abgeben", "Hand in the ticket")
                   : k->game == BT_CAS_ROULETTE ? T(c, "Rien ne va plus!", "Rien ne va plus!") : T(c, "Würfeln", "Roll"), "", 0);
            break;
        case R_HIT: row(h, T(c, "Karte ziehen", "Hit"), "", 0); break;
        case R_STAND: row(h, T(c, "Halten", "Stand"), "", 0); break;
        case R_SCRATCH: row(h, T(c, "Feld freirubbeln", "Scratch a field"), "", 0); break;
        case R_ALL: row(h, T(c, "Alles aufdecken", "Reveal all"), "", 0); break;
        case R_QUICK: {
            size_t m = 0;
            a[0] = 0;
            for (int j = 0; j < 6 && k->pick_n == 6; ++j) m += (size_t)snprintf(a + m, sizeof(a) - m, "%s%d", j ? " " : "", k->pick[j]);
            row(h, T(c, "Neuer Quicktipp", "New quick pick"), k->pick_n == 6 ? a : "-", 0);
            break;
        }
        case R_BET:
            if (k->choose == 9) snprintf(b, sizeof(b), "%s %d", c->german ? rl_de[9] : rl_en[9], k->pick[0]);
            else snprintf(b, sizeof(b), "%s", c->german ? rl_de[k->choose] : rl_en[k->choose]);
            row(h, T(c, "Setzen auf", "Bet on"), b, 0);
            break;
        case R_AGAIN: row(h, T(c, "Nochmal", "Again"), bt_cr(c, k->stake), 0); break;
        case R_BACK: row(h, T(c, "Anderes Spiel", "Another game"), "", 0); break;
        default: break;
        }
    }
    if (n) h->row_selected = 1 + c->v4.city_sel % n;
    /* the picture */
    memset(h->art_d, 0, sizeof(h->art_d));
    double t = c->t;
    switch (k->game) {
    case BT_CAS_SLOTS:
        h->art = TS_ART_SLOTS;
        for (int i = 0; i < 3; ++i) h->art_d[i] = k->state == 1 && k->spin_t > 0.0 && t < k->spin_t - 0.4 * (2 - i) ? (int)(t * 13.0 + i * 3) % 7 : k->reel[i];
        h->art_d[3] = k->state == 1 && k->spin_t > 0.0;
        h->art_d[4] = k->state == 2 && k->win > 0;
        break;
    case BT_CAS_BLACKJACK:
        h->art = TS_ART_CARDS;
        h->art_d[0] = k->pn, h->art_d[11] = k->dn;
        for (int i = 0; i < 10; ++i) h->art_d[1 + i] = k->pc[i], h->art_d[12 + i] = k->dc[i];
        h->art_d[22] = k->state == 1; /* the hole card stays hidden */
        h->art_d[23] = hand(k->pc, k->pn), h->art_d[24] = k->state == 1 ? card_value(k->dc[0]) : hand(k->dc, k->dn);
        break;
    case BT_CAS_SCRATCH:
        h->art = TS_ART_SCRATCH;
        for (int i = 0; i < 9; ++i) h->art_d[i] = k->state ? k->field[i] : 0;
        h->art_d[9] = k->state ? (int)k->revealed : 0;
        break;
    case BT_CAS_LOTTO:
        h->art = TS_ART_LOTTO;
        for (int i = 0; i < 6; ++i) h->art_d[i] = k->pick_n == 6 ? k->pick[i] : 0, h->art_d[6 + i] = k->draw[i];
        h->art_d[12] = k->state == 2 ? 6 : k->state == 1 && k->spin_t > 0.0 ? (int)((3.0 - (k->spin_t - t)) / 0.5) : 0;
        if (h->art_d[12] > 6) h->art_d[12] = 6;
        if (h->art_d[12] < 0) h->art_d[12] = 0;
        break;
    case BT_CAS_ROULETTE:
        h->art = TS_ART_ROULETTE;
        h->art_d[0] = k->state == 2 ? k->number : -1;
        h->art_d[1] = k->state == 1 && k->spin_t > 0.0 ? (int)(t * 1000.0) : 0;
        h->art_d[2] = k->number;
        break;
    case BT_CAS_DICE:
        h->art = TS_ART_DICE;
        for (int i = 0; i < 2; ++i) {
            int roll = k->state == 1 && k->spin_t > 0.0;
            h->art_d[i] = roll ? 1 + (int)(t * 17.0 + i) % 6 : k->pc[i];
            h->art_d[2 + i] = roll ? 1 + (int)(t * 19.0 + i * 2) % 6 : k->dc[i];
        }
        break;
    default: break;
    }
    snprintf(h->art_s[0], sizeof(h->art_s[0]), "%.47s", k->msg);
    bt_utf8_trim(h->art_s[0]);
    snprintf(h->footer, sizeof(h->footer), "%s · %s %s", game_what(c, k->game), T(c, "Kontostand:", "Balance:"), c->game_credits >= 0 ? bt_cr(c, c->game_credits) : "...");
}
