/* Blow Taxi 4.0: small pictures by the rows (every drug, strain, intermediate, business) and the casino's pictures.
   Included by phone_draw.c, so it uses its static drawing helpers. Everything is drawn from shapes: no emoji,
   which GDI may not have. */

static uint32_t darker(uint32_t col, float k) { return mix(col, 0x000000, k); }
static uint32_t lighter(uint32_t col, float k) { return mix(col, 0xFFFFFF, k); }

static void sub_icon(Ctx *c, uint32_t ic, float cx, float cy, float s) {
    int shape = (int)(ic >> 24);
    uint32_t col = ic & 0xFFFFFFu, dk = darker(col, 0.45f), lt = lighter(col, 0.45f);
    float u = s / 20.0f;
#define P(x, y) cx + ((x) - 10) * u, cy + ((y) - 10) * u
    switch (shape) {
    case TS_ICO_LEAF: /* seven fingers from the stem */
        for (int i = -3; i <= 3; ++i) {
            float a = (float)i * 0.42f, len = (i == 0 ? 8.5f : i == 1 || i == -1 ? 7.5f : i == 2 || i == -2 ? 6.0f : 4.0f) * u;
            float ex = cx + sinf(a) * len, ey = cy + 2.5f * u - cosf(a) * len;
            seg(c, cx, cy + 2.5f * u, ex, ey, 2.6f * u, col, 255);
            seg(c, cx, cy + 2.5f * u, (cx + ex) / 2, (cy + 2.5f * u + ey) / 2, 1.0f * u, lt, 200);
        }
        seg(c, cx, cy + 2.5f * u, cx, cy + 8.5f * u, 1.4f * u, dk, 255);
        break;
    case TS_ICO_POWDER: /* a little heap with a line */
        {
            float px[6] = {cx - 8 * u, cx - 4 * u, cx, cx + 4 * u, cx + 8 * u, cx}, py[6] = {cy + 6 * u, cy + 1 * u, cy - 3 * u, cy + 1 * u, cy + 6 * u, cy + 6 * u};
            poly(c, px, py, 5, col, 255);
            seg(c, P(4, 18), P(17, 18), 1.6f * u, lt, 220);
            dot(c, cx - 1.5f * u, cy - 0.5f * u, 1.2f * u, lt);
        }
        break;
    case TS_ICO_CRYSTAL: /* shards */
        {
            float ax[4] = {cx - 6 * u, cx - 2 * u, cx + 1 * u, cx - 3 * u}, ay[4] = {cy + 7 * u, cy - 7 * u, cy - 5 * u, cy + 7 * u};
            float bx[4] = {cx, cx + 4 * u, cx + 7 * u, cx + 3 * u}, by[4] = {cy + 7 * u, cy - 3 * u, cy, cy + 7 * u};
            poly(c, ax, ay, 4, col, 255);
            poly(c, bx, by, 4, lt, 255);
            seg(c, ax[1], ay[1], ax[3], ay[3], 0.9f * u, 0xFFFFFF, 160);
        }
        break;
    case TS_ICO_PILL:
        seg(c, P(5, 15), P(15, 5), 7.5f * u, col, 255);
        seg(c, P(5, 15), P(10, 10), 7.5f * u, lt, 255);
        seg(c, P(7, 11), P(9, 9), 1.2f * u, 0xFFFFFF, 160);
        break;
    case TS_ICO_TABLET: /* a round pill with a mark */
        dot(c, cx, cy, 7.5f * u, col);
        dot(c, cx - 2 * u, cy - 2 * u, 3.0f * u, lt);
        seg(c, P(6, 10), P(14, 10), 1.3f * u, dk, 255);
        break;
    case TS_ICO_BLISTER: /* a strip with six bubbles */
        fill(c, cx - 8 * u, cy - 6 * u, 16 * u, 12 * u, 2.5f * u, 0xC8CED8);
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 2; ++j) dot(c, cx - 5 * u + i * 5 * u, cy - 2.5f * u + j * 5 * u, 1.9f * u, col);
        break;
    case TS_ICO_BLOTTER: /* a square of paper with a pattern */
        fill(c, cx - 7 * u, cy - 7 * u, 14 * u, 14 * u, 1 * u, 0xF4F1E8);
        dot(c, cx, cy, 4.5f * u, col);
        dot(c, cx, cy, 2.0f * u, lt);
        for (int i = 0; i < 4; ++i) dot(c, cx + (i % 2 ? 5 : -5) * u, cy + (i / 2 ? 5 : -5) * u, 1.2f * u, dk);
        break;
    case TS_ICO_MUSHROOM:
        fill(c, cx - 2 * u, cy - 1 * u, 4 * u, 9 * u, 1.6f * u, 0xEDE6D6);
        {
            float px[7] = {cx - 8 * u, cx - 6 * u, cx - 2.5f * u, cx + 2.5f * u, cx + 6 * u, cx + 8 * u, cx}, py[7] = {cy, cy - 5 * u, cy - 7.5f * u, cy - 7.5f * u, cy - 5 * u, cy, cy};
            poly(c, px, py, 6, col, 255);
        }
        dot(c, cx - 3 * u, cy - 4 * u, 1.2f * u, lt);
        dot(c, cx + 3 * u, cy - 3 * u, 1.0f * u, lt);
        break;
    case TS_ICO_VIAL:
        fill(c, cx - 3.5f * u, cy - 4 * u, 7 * u, 12 * u, 2.5f * u, col);
        fill(c, cx - 2.5f * u, cy - 8 * u, 5 * u, 4.5f * u, 1 * u, 0x2A2F38);
        seg(c, P(8.5f, 8), P(8.5f, 15), 1.2f * u, lt, 200);
        break;
    case TS_ICO_VAPE:
        seg(c, P(4, 16), P(15, 5), 5 * u, 0x2A2F38, 255);
        seg(c, P(9, 11), P(15, 5), 5 * u, col, 255);
        dot(c, cx + 6 * u, cy - 6 * u, 1.3f * u, lt);
        dot(c, cx + 7.5f * u, cy - 8.5f * u, 1.6f * u, 0xC8CED8);
        break;
    case TS_ICO_GAS: /* a cartridge and a balloon */
        fill(c, cx - 7 * u, cy - 1 * u, 6 * u, 9 * u, 3 * u, 0xC0C6CF);
        dot(c, cx + 3.5f * u, cy - 3 * u, 5 * u, col);
        seg(c, P(13.5f, 12), P(13, 17), 0.9f * u, dk, 255);
        break;
    case TS_ICO_DROP:
        dot(c, cx, cy + 2.5f * u, 5.5f * u, col);
        {
            float px[3] = {cx - 4.6f * u, cx, cx + 4.6f * u}, py[3] = {cy + 0.5f * u, cy - 8 * u, cy + 0.5f * u};
            poly(c, px, py, 3, col, 255);
        }
        dot(c, cx - 2 * u, cy + 1 * u, 1.5f * u, lt);
        break;
    case TS_ICO_FLASK:
        {
            float px[4] = {cx - 2 * u, cx + 2 * u, cx + 7 * u, cx - 7 * u}, py[4] = {cy - 3 * u, cy - 3 * u, cy + 7 * u, cy + 7 * u};
            poly(c, px, py, 4, col, 255);
        }
        fill(c, cx - 2 * u, cy - 8 * u, 4 * u, 6 * u, 0.5f * u, 0xC8CED8);
        dot(c, cx - 1 * u, cy + 3 * u, 1.2f * u, lt);
        break;
    case TS_ICO_ELEMENT:
        fill(c, cx - 7.5f * u, cy - 7.5f * u, 15 * u, 15 * u, 2 * u, col);
        outline(c, cx - 7.5f * u, cy - 7.5f * u, 15 * u, 15 * u, 2 * u, 1.2f * u, dk, 255);
        break;
    case TS_ICO_SEED:
        dot(c, cx, cy, 4.5f * u, col);
        seg(c, P(10, 5.5f), P(10, 14.5f), 1.0f * u, dk, 255);
        break;
    case TS_ICO_POPPY: /* a seed pod on a stem */
        seg(c, P(10, 19), P(10, 10), 1.6f * u, 0x58B848, 255);
        dot(c, cx, cy - 2 * u, 5 * u, col);
        for (int i = 0; i < 5; ++i) seg(c, cx, cy - 7 * u, cx + (i - 2) * 1.6f * u, cy - 9 * u, 1.0f * u, dk, 255);
        break;
    case TS_ICO_COCA: /* an oval leaf with the two lines */
        dot(c, cx, cy, 7 * u, col);
        seg(c, P(10, 3), P(10, 17), 1.0f * u, dk, 255);
        seg(c, P(6.5f, 5), P(6.5f, 15), 0.7f * u, lt, 200);
        seg(c, P(13.5f, 5), P(13.5f, 15), 0.7f * u, lt, 200);
        break;
    case TS_ICO_CUP:
        fill(c, cx - 6 * u, cy - 5 * u, 11 * u, 11 * u, 2.5f * u, col);
        outline(c, cx + 3 * u, cy - 2.5f * u, 5 * u, 6 * u, 2.5f * u, 1.5f * u, col, 255);
        seg(c, P(6, 3), P(7, 1), 1.0f * u, 0xC8CED8, 180);
        seg(c, P(10, 3), P(11, 1), 1.0f * u, 0xC8CED8, 180);
        break;
    case TS_ICO_PATCH:
        fill(c, cx - 7 * u, cy - 7 * u, 14 * u, 14 * u, 4 * u, col);
        fill(c, cx - 3.5f * u, cy - 3.5f * u, 7 * u, 7 * u, 1.5f * u, 0xE05050);
        break;
    case TS_ICO_BRICK:
        fill(c, cx - 8 * u, cy - 4.5f * u, 16 * u, 9 * u, 1.5f * u, col);
        seg(c, P(2, 8), P(18, 8), 0.9f * u, lt, 180);
        seg(c, P(10, 5.5f), P(10, 14.5f), 0.9f * u, dk, 200);
        break;
    case TS_ICO_ROCK:
        {
            float px[6] = {cx - 7 * u, cx - 4 * u, cx + 2 * u, cx + 7 * u, cx + 5 * u, cx - 3 * u}, py[6] = {cy + 2 * u, cy - 5 * u, cy - 6 * u, cy - 1 * u, cy + 5 * u, cy + 6 * u};
            poly(c, px, py, 6, col, 255);
        }
        dot(c, cx - 1.5f * u, cy - 2 * u, 1.8f * u, lt);
        break;
    case TS_ICO_GUMMY: /* a gummy bear */
        dot(c, cx, cy - 4.5f * u, 3.5f * u, col);
        fill(c, cx - 4.5f * u, cy - 2 * u, 9 * u, 10 * u, 4 * u, col);
        dot(c, cx - 3 * u, cy - 7 * u, 1.4f * u, col);
        dot(c, cx + 3 * u, cy - 7 * u, 1.4f * u, col);
        dot(c, cx - 1.5f * u, cy + 1 * u, 1.3f * u, lt);
        break;
    case TS_ICO_CACTUS:
        fill(c, cx - 2.5f * u, cy - 8 * u, 5 * u, 16 * u, 2.5f * u, col);
        fill(c, cx - 7 * u, cy - 3 * u, 3.5f * u, 7 * u, 1.7f * u, col);
        fill(c, cx + 3.5f * u, cy - 5 * u, 3.5f * u, 6 * u, 1.7f * u, col);
        break;
    case TS_ICO_ROOT:
        seg(c, P(10, 2), P(10, 12), 2.4f * u, col, 255);
        seg(c, P(10, 12), P(5, 18), 1.6f * u, col, 255);
        seg(c, P(10, 12), P(15, 18), 1.6f * u, col, 255);
        seg(c, P(10, 12), P(10, 18), 1.4f * u, dk, 255);
        break;
    case TS_ICO_SHOP:
        fill(c, cx - 7 * u, cy - 2 * u, 14 * u, 9 * u, 1 * u, col);
        for (int i = 0; i < 4; ++i) fill(c, cx - 8 * u + i * 4 * u, cy - 7 * u, 4 * u, 5 * u, 1.5f * u, i % 2 ? 0xFFFFFF : col);
        fill(c, cx - 1.5f * u, cy + 2 * u, 3 * u, 5 * u, 0.5f * u, dk);
        break;
    case TS_ICO_FORK:
        seg(c, P(7, 3), P(7, 17), 1.8f * u, col, 255);
        seg(c, P(5, 3), P(5, 8), 1.2f * u, col, 255);
        seg(c, P(9, 3), P(9, 8), 1.2f * u, col, 255);
        seg(c, P(5, 8), P(9, 8), 1.2f * u, col, 255);
        seg(c, P(14, 3), P(14, 17), 2.2f * u, lt, 255);
        break;
    case TS_ICO_DUMBBELL:
        seg(c, P(5, 10), P(15, 10), 2.0f * u, 0xC8CED8, 255);
        fill(c, cx - 8 * u, cy - 5 * u, 3.5f * u, 10 * u, 1 * u, col);
        fill(c, cx + 4.5f * u, cy - 5 * u, 3.5f * u, 10 * u, 1 * u, col);
        break;
    case TS_ICO_BOOK:
        fill(c, cx - 7 * u, cy - 7 * u, 14 * u, 14 * u, 1.5f * u, col);
        fill(c, cx - 5 * u, cy - 5 * u, 2 * u, 10 * u, 0.5f * u, dk);
        seg(c, P(9, 6), P(15, 6), 1.0f * u, lt, 220);
        break;
    case TS_ICO_WRENCH:
        seg(c, P(5, 15), P(13, 7), 2.6f * u, col, 255);
        outline(c, cx + 1.5f * u, cy - 7.5f * u, 6 * u, 6 * u, 3 * u, 1.8f * u, col, 255);
        break;
    case TS_ICO_TAXI:
        fill(c, cx - 8 * u, cy - 1 * u, 16 * u, 6 * u, 2 * u, col);
        fill(c, cx - 5 * u, cy - 5 * u, 10 * u, 5 * u, 2 * u, col);
        fill(c, cx - 2 * u, cy - 7.5f * u, 4 * u, 2.5f * u, 0.5f * u, 0x202630);
        dot(c, cx - 5 * u, cy + 5.5f * u, 2 * u, 0x202630);
        dot(c, cx + 5 * u, cy + 5.5f * u, 2 * u, 0x202630);
        break;
    case TS_ICO_CAR:
        icon(c, IC_CAR, cx, cy, s, col);
        break;
    case TS_ICO_BOX:
        fill(c, cx - 7 * u, cy - 6 * u, 14 * u, 12 * u, 1.2f * u, col);
        seg(c, P(10, 4), P(10, 16), 1.6f * u, dk, 255);
        seg(c, P(3, 8), P(17, 8), 1.2f * u, lt, 200);
        break;
    case TS_ICO_NEWS:
        fill(c, cx - 7 * u, cy - 7 * u, 14 * u, 14 * u, 1 * u, col);
        fill(c, cx - 5 * u, cy - 5 * u, 10 * u, 3 * u, 0.5f * u, 0x2A2F38);
        for (int i = 0; i < 3; ++i) seg(c, P(5, 10 + i * 2.5f), P(15, 10 + i * 2.5f), 0.9f * u, 0x6A707A, 255);
        break;
    case TS_ICO_COCKTAIL:
        {
            float px[3] = {cx - 7 * u, cx + 7 * u, cx}, py[3] = {cy - 6 * u, cy - 6 * u, cy + 1 * u};
            poly(c, px, py, 3, col, 255);
        }
        seg(c, P(10, 11), P(10, 17), 1.4f * u, 0xC8CED8, 255);
        seg(c, P(6, 17), P(14, 17), 1.4f * u, 0xC8CED8, 255);
        dot(c, cx + 4 * u, cy - 7 * u, 1.6f * u, 0x2FD27A);
        break;
    case TS_ICO_FLOWER:
        for (int i = 0; i < 5; ++i) {
            float a = (float)i * 1.2566f;
            dot(c, cx + sinf(a) * 4 * u, cy - 2 * u - cosf(a) * 4 * u, 3 * u, col);
        }
        dot(c, cx, cy - 2 * u, 2.2f * u, 0xF5C518);
        seg(c, P(10, 12), P(10, 19), 1.4f * u, 0x58B848, 255);
        break;
    case TS_ICO_CHIP: /* a casino chip */
        dot(c, cx, cy, 8 * u, col);
        dot(c, cx, cy, 5 * u, 0xFFFFFF);
        dot(c, cx, cy, 3.8f * u, col);
        for (int i = 0; i < 6; ++i) {
            float a = (float)i * 1.0472f;
            dot(c, cx + sinf(a) * 6.5f * u, cy + cosf(a) * 6.5f * u, 1.1f * u, 0xFFFFFF);
        }
        break;
    case TS_ICO_STAR: {
        float px[10], py[10];
        for (int i = 0; i < 10; ++i) {
            float a = (float)i * 0.6283f, r = (i % 2 ? 3.6f : 8.0f) * u;
            px[i] = cx + sinf(a) * r, py[i] = cy - cosf(a) * r;
        }
        poly(c, px, py, 10, col, 255);
        break;
    }
    case TS_ICO_SHIELD:
        {
            float px[5] = {cx - 7 * u, cx + 7 * u, cx + 6 * u, cx, cx - 6 * u}, py[5] = {cy - 7 * u, cy - 7 * u, cy + 1 * u, cy + 8 * u, cy + 1 * u};
            poly(c, px, py, 5, col, 255);
        }
        seg(c, P(10, 6), P(10, 13), 1.4f * u, 0xFFFFFF, 220);
        break;
    case TS_ICO_FIELD: /* rows of plants */
        for (int i = 0; i < 3; ++i) {
            seg(c, P(3 + i * 6, 17), P(5 + i * 6, 8), 1.4f * u, col, 255);
            dot(c, cx + (-5 + i * 6) * u, cy - 3 * u, 2.2f * u, col);
        }
        seg(c, P(1, 18), P(19, 18), 1.4f * u, 0x8A5A2B, 255);
        break;
    case TS_ICO_POT:
        {
            float px[4] = {cx - 6 * u, cx + 6 * u, cx + 4.5f * u, cx - 4.5f * u}, py[4] = {cy + 1 * u, cy + 1 * u, cy + 8 * u, cy + 8 * u};
            poly(c, px, py, 4, 0xC9935A, 255);
        }
        seg(c, P(10, 11), P(10, 4), 1.4f * u, col, 255);
        dot(c, cx - 3 * u, cy - 5 * u, 2.5f * u, col);
        dot(c, cx + 3 * u, cy - 6 * u, 2.5f * u, col);
        break;
    case TS_ICO_LOCK:
        fill(c, cx - 6 * u, cy - 1 * u, 12 * u, 9 * u, 1.5f * u, col);
        outline(c, cx - 4 * u, cy - 8 * u, 8 * u, 10 * u, 4 * u, 1.8f * u, col, 255);
        break;
    case TS_ICO_SCISSORS:
        outline(c, cx - 7 * u, cy + 2 * u, 5 * u, 5 * u, 2.5f * u, 1.4f * u, col, 255);
        outline(c, cx + 2 * u, cy + 2 * u, 5 * u, 5 * u, 2.5f * u, 1.4f * u, col, 255);
        seg(c, P(6, 12), P(14, 2), 1.4f * u, col, 255);
        seg(c, P(14, 12), P(6, 2), 1.4f * u, col, 255);
        break;
    default: dot(c, cx, cy, 5 * u, col); break;
    }
#undef P
}

/* ------------------------------------------------------------------ the casino's pictures */

static void slot_sym(Ctx *c, int s, float cx, float cy, float r) {
    switch (s) {
    case 0: /* cherries */
        dot(c, cx - r * 0.35f, cy + r * 0.25f, r * 0.33f, 0xE0303A);
        dot(c, cx + r * 0.3f, cy + r * 0.35f, r * 0.33f, 0xC8202A);
        seg(c, cx - r * 0.35f, cy, cx + r * 0.1f, cy - r * 0.6f, r * 0.08f, 0x2F8A3A, 255);
        seg(c, cx + r * 0.3f, cy + r * 0.1f, cx + r * 0.1f, cy - r * 0.6f, r * 0.08f, 0x2F8A3A, 255);
        break;
    case 1: /* a lemon */
        fill(c, cx - r * 0.6f, cy - r * 0.4f, r * 1.2f, r * 0.8f, r * 0.4f, 0xF2D33A);
        dot(c, cx - r * 0.2f, cy - r * 0.15f, r * 0.12f, 0xFFF4A0);
        break;
    case 2: /* a bell */
        fill(c, cx - r * 0.45f, cy - r * 0.5f, r * 0.9f, r * 0.85f, r * 0.42f, 0xF5B400);
        fill(c, cx - r * 0.62f, cy + r * 0.2f, r * 1.24f, r * 0.2f, r * 0.1f, 0xF5B400);
        dot(c, cx, cy + r * 0.5f, r * 0.13f, 0xB07800);
        break;
    case 3: /* BAR */
        fill(c, cx - r * 0.7f, cy - r * 0.3f, r * 1.4f, r * 0.6f, r * 0.12f, 0x202630);
        text(c, "BAR", cx - r * 0.7f, cy - r * 0.3f, r * 1.4f, r * 0.6f, r * 0.42f, 900, 0xFFFFFF, TS_TEXT_CENTER);
        break;
    case 4: /* 7 */
        text(c, "7", cx - r, cy - r, 2 * r, 2 * r, r * 1.5f, 900, 0xE0303A, TS_TEXT_CENTER);
        break;
    case 5: /* a star */
        {
            float px[10], py[10];
            for (int i = 0; i < 10; ++i) {
                float a = (float)i * 0.6283f, rr = (i % 2 ? 0.3f : 0.7f) * r;
                px[i] = cx + sinf(a) * rr, py[i] = cy - cosf(a) * rr;
            }
            poly(c, px, py, 10, 0xFFD23A, 255);
        }
        break;
    default: /* a diamond */
        {
            float px[5] = {cx - r * 0.65f, cx - r * 0.35f, cx + r * 0.35f, cx + r * 0.65f, cx}, py[5] = {cy - r * 0.2f, cy - r * 0.55f, cy - r * 0.55f, cy - r * 0.2f, cy + r * 0.65f};
            poly(c, px, py, 5, 0x5CD6FF, 255);
            seg(c, cx - r * 0.35f, cy - r * 0.55f, cx, cy + r * 0.65f, r * 0.05f, 0xFFFFFF, 160);
            seg(c, cx + r * 0.35f, cy - r * 0.55f, cx, cy + r * 0.65f, r * 0.05f, 0xFFFFFF, 160);
        }
        break;
    }
}

static void playing_card(Ctx *c, int card, float x, float y, float w, float h, int hidden) {
    if (hidden) {
        box(c, x, y, w, h, w * 0.12f, 0x8E1B2A, 0x4E0B16, 1, 255);
        outline(c, x + 3, y + 3, w - 6, h - 6, w * 0.1f, 1.2f, 0xF5C518, 200);
        return;
    }
    fill(c, x, y, w, h, w * 0.12f, 0xFAFAF6);
    outline(c, x, y, w, h, w * 0.12f, 1.0f, 0x9AA0AA, 255);
    int r = (card - 1) % 13 + 1, suit = (card - 1) / 13;
    static const char *const ranks[14] = {"", "A", "2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K"};
    uint32_t col = suit == 1 || suit == 2 ? 0xD02030 : 0x15181E;
    text(c, ranks[r], x + 2, y + 1, w - 4, h * 0.35f, h * 0.28f, 800, col, TS_TEXT_LEFT);
    /* the suit as a shape: spade, heart, diamond, club */
    float cx = x + w / 2, cy = y + h * 0.62f, s = w * 0.22f;
    if (suit == 1) {
        dot(c, cx - s * 0.5f, cy - s * 0.3f, s * 0.55f, col);
        dot(c, cx + s * 0.5f, cy - s * 0.3f, s * 0.55f, col);
        float px[3] = {cx - s * 1.05f, cx + s * 1.05f, cx}, py[3] = {cy - s * 0.1f, cy - s * 0.1f, cy + s * 1.1f};
        poly(c, px, py, 3, col, 255);
    } else if (suit == 2) {
        float px[4] = {cx, cx + s * 0.8f, cx, cx - s * 0.8f}, py[4] = {cy - s * 1.1f, cy, cy + s * 1.1f, cy};
        poly(c, px, py, 4, col, 255);
    } else if (suit == 0) {
        dot(c, cx - s * 0.5f, cy + s * 0.2f, s * 0.55f, col);
        dot(c, cx + s * 0.5f, cy + s * 0.2f, s * 0.55f, col);
        float px[3] = {cx - s * 1.05f, cx + s * 1.05f, cx}, py[3] = {cy + s * 0.1f, cy + s * 0.1f, cy - s * 1.1f};
        poly(c, px, py, 3, col, 255);
        seg(c, cx, cy, cx, cy + s * 1.1f, s * 0.25f, col, 255);
    } else {
        dot(c, cx, cy - s * 0.55f, s * 0.48f, col);
        dot(c, cx - s * 0.55f, cy + s * 0.2f, s * 0.48f, col);
        dot(c, cx + s * 0.55f, cy + s * 0.2f, s * 0.48f, col);
        seg(c, cx, cy, cx, cy + s * 1.1f, s * 0.25f, col, 255);
    }
}

static void die(Ctx *c, int v, float x, float y, float s, uint32_t body, uint32_t pip) {
    fill(c, x, y, s, s, s * 0.18f, body);
    static const signed char pos[7][6][2] = {{{0}}, {{1, 1}}, {{0, 0}, {2, 2}}, {{0, 0}, {1, 1}, {2, 2}}, {{0, 0}, {2, 0}, {0, 2}, {2, 2}},
                                             {{0, 0}, {2, 0}, {1, 1}, {0, 2}, {2, 2}}, {{0, 0}, {2, 0}, {0, 1}, {2, 1}, {0, 2}, {2, 2}}};
    if (v < 1 || v > 6) return;
    for (int i = 0; i < v; ++i) dot(c, x + s * (0.25f + 0.25f * pos[v][i][0]), y + s * (0.25f + 0.25f * pos[v][i][1]), s * 0.085f, pip);
}

static void art_panel(Ctx *c, const TsHud *h, float x0, float y, float w, float hh) {
    const Theme *t = c->t;
    if (hh < 70) return;
    box(c, x0, y, w, hh, 18, 0x1B0F2E, 0x0B0614, 1, 255);
    outline(c, x0, y, w, hh, 18, 1.5f, 0xF5C518, 180);
    float mid = x0 + w / 2, msg_h = h->art_s[0][0] ? 22 : 0, ah = hh - msg_h - 10;
    switch (h->art) {
    case TS_ART_SLOTS: {
        float rw = (w - 40) / 3, rh = ah - 10 > rw * 1.1f ? rw * 1.1f : ah - 10, ry = y + 8 + (ah - 10 - rh) / 2;
        for (int i = 0; i < 3; ++i) {
            float rx = x0 + 12 + i * (rw + 8);
            box(c, rx, ry, rw, rh, 10, 0xFFFFFF, 0xD8DCE4, 1, 255);
            if (h->art_d[3]) { /* spinning: blurred bars */
                for (int k = 0; k < 4; ++k) fill(c, rx + 6, ry + 8 + k * rh / 4.2f, rw - 12, rh / 9, 3, mix(0xB0B6C0, 0xFFFFFF, 0.3f * (float)k));
            }
            slot_sym(c, h->art_d[i], rx + rw / 2, ry + rh / 2, rh * 0.38f);
        }
        if (h->art_d[4]) glow(c, x0, y, w, hh, 18, mid, y + hh / 2, w * 0.6f, 0xF5C518, 70);
        break;
    }
    case TS_ART_CARDS: {
        float cw = 34, chh = 48;
        if (ah < 2 * chh + 30) chh = (ah - 30) / 2, cw = chh * 0.7f;
        text(c, "BANK", x0 + 10, y + 6, 60, 14, 9.5f, 800, 0xF5C518, TS_TEXT_LEFT);
        char v[16];
        snprintf(v, sizeof(v), "%d", h->art_d[24]);
        text(c, v, x0 + w - 50, y + 6, 40, 14, 10.5f, 800, 0xFFFFFF, TS_TEXT_RIGHT);
        for (int i = 0; i < h->art_d[11] && i < 10; ++i) playing_card(c, h->art_d[12 + i], x0 + 12 + i * (cw * 0.72f), y + 22, cw, chh, i == 1 && h->art_d[22]);
        float py = y + 22 + chh + 10;
        text(c, h->german ? "DU" : "YOU", x0 + 10, py - 2, 60, 14, 9.5f, 800, 0xF5C518, TS_TEXT_LEFT);
        snprintf(v, sizeof(v), "%d", h->art_d[23]);
        text(c, v, x0 + w - 50, py - 2, 40, 14, 10.5f, 800, 0xFFFFFF, TS_TEXT_RIGHT);
        for (int i = 0; i < h->art_d[0] && i < 10; ++i) playing_card(c, h->art_d[1 + i], x0 + 12 + i * (cw * 0.72f), py + 12, cw, chh, 0);
        break;
    }
    case TS_ART_SCRATCH: {
        float g = 6, cs = (ah - 4 * g) / 3;
        if (cs * 3 + 4 * g > w - 20) cs = (w - 20 - 4 * g) / 3;
        float gx = mid - (3 * cs + 2 * g) / 2;
        static const char *const prize[6] = {"1x", "2x", "5x", "10x", "50x", "500x"};
        static const uint32_t pc[6] = {0x9AA0AA, 0x2FD27A, 0x3FA9E0, 0xD45AE0, 0xF2A33A, 0xF5C518};
        for (int i = 0; i < 9; ++i) {
            float cx = gx + (i % 3) * (cs + g), cy = y + 8 + (i / 3) * (cs + g);
            if (h->art_d[9] >> i & 1) {
                fill(c, cx, cy, cs, cs, 8, 0xFFF6DA);
                int s = h->art_d[i];
                if (s >= 0 && s < 6) {
                    sub_icon(c, ((uint32_t)TS_ICO_STAR << 24) | pc[s], cx + cs / 2, cy + cs * 0.4f, cs * 0.5f);
                    text(c, prize[s], cx, cy + cs * 0.62f, cs, cs * 0.3f, cs * 0.22f, 900, 0x2A2F38, TS_TEXT_CENTER);
                }
            } else {
                box(c, cx, cy, cs, cs, 8, 0xD8DCE4, 0x9AA0AA, 1, 255);
                for (int k = 0; k < 3; ++k) seg(c, cx + 6, cy + cs * (0.3f + 0.2f * k), cx + cs - 6, cy + cs * (0.2f + 0.2f * k), 1.0f, 0xFFFFFF, 120);
            }
        }
        break;
    }
    case TS_ART_LOTTO: {
        float r = (w - 40) / 14;
        if (r > 15) r = 15;
        text(c, "TIPP", x0 + 10, y + 6, 60, 14, 9.5f, 800, 0xF5C518, TS_TEXT_LEFT);
        for (int i = 0; i < 6; ++i) {
            float cx = x0 + 22 + r + i * (2 * r + 8), cy = y + 26 + r;
            int hit = 0;
            for (int j = 0; j < h->art_d[12]; ++j) hit |= h->art_d[i] && h->art_d[i] == h->art_d[6 + j];
            dot(c, cx, cy, r, hit ? 0x2FD27A : 0xFFFFFF);
            char v[8];
            snprintf(v, sizeof(v), "%d", h->art_d[i]);
            if (h->art_d[i]) text(c, v, cx - r, cy - r, 2 * r, 2 * r, r * 0.95f, 800, 0x15181E, TS_TEXT_CENTER);
        }
        text(c, h->german ? "ZIEHUNG" : "DRAW", x0 + 10, y + 34 + 2 * r, 80, 14, 9.5f, 800, 0xF5C518, TS_TEXT_LEFT);
        for (int i = 0; i < h->art_d[12] && i < 6; ++i) {
            float cx = x0 + 22 + r + i * (2 * r + 8), cy = y + 54 + 3 * r;
            dot(c, cx, cy, r, 0xF5C518);
            dot(c, cx - r * 0.35f, cy - r * 0.35f, r * 0.3f, 0xFFF4A0);
            char v[8];
            snprintf(v, sizeof(v), "%d", h->art_d[6 + i]);
            text(c, v, cx - r, cy - r, 2 * r, 2 * r, r * 0.95f, 800, 0x15181E, TS_TEXT_CENTER);
        }
        break;
    }
    case TS_ART_ROULETTE: {
        float R = (ah - 10) / 2 > (w - 20) / 2 ? (w - 20) / 2 : (ah - 10) / 2, cx = mid, cy = y + 6 + R;
        static const unsigned char order[37] = {0, 32, 15, 19, 4, 21, 2, 25, 17, 34, 6, 27, 13, 36, 11, 30, 8, 23, 10, 5, 24, 16, 33, 1, 20, 14, 31, 9, 22, 18, 29, 7, 28, 12, 35, 3, 26};
        float spin = h->art_d[1] ? (float)(h->art_d[1] % 100000) / 300.0f : 0.0f;
        dot(c, cx, cy, R, 0x5A3A22);
        for (int i = 0; i < 37; ++i) {
            float a0 = (float)i * 0.16982f + spin, a1 = a0 + 0.16982f;
            int n = order[i];
            int red = 0;
            static const unsigned char reds[18] = {1, 3, 5, 7, 9, 12, 14, 16, 18, 19, 21, 23, 25, 27, 30, 32, 34, 36};
            for (int k = 0; k < 18; ++k) red |= reds[k] == n;
            uint32_t col = n == 0 ? 0x1E9A4A : red ? 0xC8202A : 0x15181E;
            float px[4] = {cx + sinf(a0) * R * 0.92f, cx + sinf(a1) * R * 0.92f, cx + sinf(a1) * R * 0.6f, cx + sinf(a0) * R * 0.6f};
            float py[4] = {cy - cosf(a0) * R * 0.92f, cy - cosf(a1) * R * 0.92f, cy - cosf(a1) * R * 0.6f, cy - cosf(a0) * R * 0.6f};
            poly(c, px, py, 4, col, 255);
        }
        dot(c, cx, cy, R * 0.55f, 0x7A5232);
        dot(c, cx, cy, R * 0.18f, 0xF5C518);
        if (h->art_d[0] >= 0) { /* the ball in its pocket */
            int k = 0;
            while (k < 37 && order[k] != h->art_d[0]) ++k;
            float a = (float)k * 0.16982f + 0.085f;
            dot(c, cx + sinf(a) * R * 0.76f, cy - cosf(a) * R * 0.76f, R * 0.07f, 0xFFFFFF);
            char v[8];
            snprintf(v, sizeof(v), "%d", h->art_d[0]);
            text(c, v, cx - R * 0.5f, cy - R * 0.25f, R, R * 0.5f, R * 0.32f, 900, 0xFFFFFF, TS_TEXT_CENTER);
        } else if (h->art_d[1]) {
            float a = -spin * 1.7f;
            dot(c, cx + sinf(a) * R * 0.95f, cy - cosf(a) * R * 0.95f, R * 0.07f, 0xFFFFFF);
        }
        break;
    }
    case TS_ART_DICE: {
        float s = ah * 0.45f > (w - 60) / 4 ? (w - 60) / 4 : ah * 0.45f, yy = y + 10 + (ah - 10 - s) / 2;
        die(c, h->art_d[0], x0 + 14, yy, s, 0xFFFFFF, 0x15181E);
        die(c, h->art_d[1], x0 + 20 + s, yy, s, 0xFFFFFF, 0x15181E);
        text(c, "VS", mid - 20, yy, 40, s, 13, 900, 0xF5C518, TS_TEXT_CENTER);
        die(c, h->art_d[2], x0 + w - 20 - 2 * s, yy, s, 0xC8202A, 0xFFFFFF);
        die(c, h->art_d[3], x0 + w - 14 - s, yy, s, 0xC8202A, 0xFFFFFF);
        break;
    }
    default: break;
    }
    if (msg_h > 0) text(c, h->art_s[0], x0 + 8, y + hh - msg_h - 4, w - 16, msg_h, 13, 800, 0xF5C518, TS_TEXT_CENTER);
    (void)t;
}
