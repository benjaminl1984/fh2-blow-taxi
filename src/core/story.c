/* Blow Taxi 3.1: the story. 18 chapters, told as chat lines by the people of your world, when you reach them:
   Onkel Tito (your mentor), Kommissarin Claire Moreau (the police's best, your shadow), Professor Kowalski (the
   chemist who talks about elements as if they were friends), Lulu (the radio hacker), the gang bosses. Plus short
   banter when something happens: a legal transport, a police-free zone, a patrol car near you, hot goods.
   Everything is fiction and meant to be funny. Pure C, tested in tests/test_blow.c. */
#include "blow_internal.h"
#include <stdio.h>
#include <string.h>

typedef struct {
    const char *who;
    const char *de, *en;
} Line;

#define TITO "Onkel Tito"
#define MOREAU "Kommissarin Moreau"
#define PROF "Prof. Kowalski"
#define LULU "Lulu"
#define LOUP "Marius \"Le Loup\""
#define CELESTE "Donna Celeste"
#define VEX "Vex"
#define GASPARD "Le Vieux Gaspard"
#define MAMA "Mama Lucia"
#define END {NULL, NULL, NULL}

const char *const bt_story_title_de[BT_STORY] = {
    "Ein Handy, ein Auftrag", "Die erste Kohle", "Die Kommissarin", "Der Professor", "Ein eigenes Dach", "Grüne Daumen", "Heisenberg lässt grüßen",
    "Lulu hört mit", "Die Wölfe vom Hafen", "Unser Revier", "Moreau wird persönlich", "Abendessen bei Donna Celeste", "Ein Tropfen zu viel",
    "Vex", "Der Alte vom Berg", "Kartell", "Ein Angebot der Polizei", "Kingpin der Riviera",
};
const char *const bt_story_title_en[BT_STORY] = {
    "A phone, a job", "The first cash", "The inspector", "The professor", "A roof of your own", "Green thumbs", "Heisenberg says hi",
    "Lulu is listening", "The wolves of the harbour", "Our turf", "Moreau gets personal", "Dinner with Donna Celeste", "One drop too many",
    "Vex", "The old man of the mountain", "Cartel", "An offer from the police", "Kingpin of the Riviera",
};

static const Line ch0[] = {{TITO, "Na, Kleiner? Du hast also das Wegwerfhandy gefunden. Gut. Ich hab's dir in die Mittelkonsole gelegt.",
                            "Hey kid. So you found the burner. Good. I put it in your centre console."},
                           {TITO, "Regel eins: Fahr wie deine Oma zur Kirche. Regel zwei: Die Oma hat nie Ware im Kofferraum.",
                            "Rule one: drive like your granny going to church. Rule two: granny never has goods in the boot."},
                           {TITO, "F6 öffnet das Handy. Nimm einen Auftrag. Und wenn du blitzt, sag nicht, dass du mich kennst.",
                            "F6 opens the phone. Take a job. And if you get flashed, you don't know me."},
                           END};
static const Line ch1[] = {{TITO, "Erste Lieferung, kein Blaulicht. Ich bin fast stolz. Fast.", "First delivery, no blue lights. I'm almost proud. Almost."},
                           {MAMA, "Tito sagt, du bist zuverlässig. Ich sage: wir werden sehen. Iss was, du bist dünn.",
                            "Tito says you're reliable. I say: we'll see. Eat something, you're thin."},
                           END};
static const Line ch2[] = {{MOREAU, "Hier spricht Kommissarin Claire Moreau. Ich weiß nicht, wer du bist. Noch nicht.",
                            "This is Inspector Claire Moreau. I don't know who you are. Yet."},
                           {MOREAU, "Aber ich kenne deine Fahrweise. Zu brav für einen Touristen, zu nervös für einen Pfarrer.",
                            "But I know your driving. Too polite for a tourist, too nervous for a priest."},
                           {TITO, "Wie kommt die an deine Nummer?! ... Egal. Wechsel nie zweimal hintereinander die gleiche Route.",
                            "How did she get your number?! ... Never mind. Never take the same route twice."},
                           END};
static const Line ch3[] = {{PROF, "Guten Tag! Kowalski, Chemie, emeritiert. Tito sagt, Sie brauchen Atome. Ich habe Atome.",
                            "Good day! Kowalski, chemistry, retired. Tito says you need atoms. I have atoms."},
                           {PROF, "Wasserstoff kommt immer zu zweit, wie ein altes Ehepaar: H\xE2\x82\x82. Schwefel kommt zu acht, wie eine Kegelrunde.",
                            "Hydrogen always comes in pairs, like an old married couple: H\xE2\x82\x82. Sulphur comes in eights, like a bowling club."},
                           {PROF, "Und das Beste: Elemente sind legal! Mit Lieferschein interessiert sich keine Polizei für Ihren Kofferraum. Gas geben erlaubt.",
                            "And the best part: elements are legal! With a delivery note no police care about your boot. Floor it if you like."},
                           END};
static const Line ch4[] = {{TITO, "Eine eigene Immobilie. Schlüssel, Türschloss, eine Klingel mit falschem Namen. Erwachsen geworden.",
                            "A property of your own. Keys, a lock, a doorbell with a fake name. All grown up."},
                           {TITO, "Kauf dir irgendwann auch was zum Wohnen. Im Auto schlafen ist nur in Filmen cool.",
                            "Buy yourself somewhere to live some day. Sleeping in the car is only cool in films."},
                           END};
static const Line ch5[] = {{MAMA, "Deine erste Ernte! Mein Basilikum ist neidisch.", "Your first harvest! My basil is jealous."},
                           {TITO, "Pflanzen reden nicht mit der Polizei. Deshalb mag ich Pflanzen.", "Plants don't talk to the police. That's why I like plants."},
                           END};
static const Line ch6[] = {{PROF, "Ihre erste Charge! Die Summenformel ging auf, kein Atom zu viel. Ich hätte fast geweint.",
                            "Your first batch! The formula balanced, not one atom too many. I almost cried."},
                           {PROF, "Bitte tragen Sie keinen Hut und keinen Spitzbart. Das wäre geschmacklos.", "Please don't wear a hat and a goatee. That would be tasteless."},
                           END};
static const Line ch7[] = {{LULU, "Hey. Lulu. Ich höre den Polizeifunk ab, seit ich zwölf bin. Langweilig, meistens. Außer bei dir.",
                            "Hey. Lulu. I've been listening to the police radio since I was twelve. Boring, mostly. Except with you."},
                           {LULU, "Kauf den Polizeifunk im Shop. Dann siehst du jede Streife und weißt vorher, wo sie gerade nicht sind.",
                            "Buy the police radio in the shop. Then you see every patrol and know ahead where they aren't."},
                           END};
static const Line ch8[] = {{LOUP, "Du lieferst in Nizza. In MEINEM Nizza. Der Hafen gehört den Wölfen.", "You deliver in Nice. In MY Nice. The harbour belongs to the wolves."},
                           {TITO, "Marius bellt laut. Beißen tut er nur, wenn du ihm den Rücken zudrehst. Hol dir Leute.",
                            "Marius barks loud. He only bites when you turn your back. Get some people."},
                           END};
static const Line ch9[] = {{TITO, "Dein erstes Revier. Jetzt zahlen die Leute DIR Schutzgeld. Sei nett zu ihnen, sie sind deine Kunden.",
                            "Your first territory. Now people pay YOU protection money. Be nice to them, they're your customers."},
                           {LULU, "Auf dem Polizeifunk heißt du jetzt \"der Lieferant\". Mit Artikel. Glückwunsch.",
                            "On the police radio you're now called \"the supplier\". With an article. Congrats."},
                           END};
static const Line ch10[] = {{MOREAU, "Drei Sterne. Ich habe ein Foto von deinem Auto an meinem Kühlschrank.", "Three stars. I have a photo of your car on my fridge."},
                            {MOREAU, "Ich mache nie Urlaub. Mein letzter Urlaub war 2009. Ich habe ihn abgebrochen.",
                             "I never take holidays. My last one was in 2009. I cut it short."},
                            {TITO, "Akten kann man verschwinden lassen. Frag im Profil unter Schutz & Bestechung.",
                             "Files can vanish. Ask under protection & bribes in your profile."},
                            END};
static const Line ch11[] = {{CELESTE, "Du bist also der Neue. Setz dich. Iss. Bei mir lehnt niemand Pasta ab.", "So you're the new one. Sit. Eat. Nobody turns down pasta at my table."},
                            {CELESTE, "Montellino ist Familie. Wer verkauft, ohne zu fragen, isst beim nächsten Mal nicht mit. Er isst gar nicht mehr.",
                             "Montellino is family. Whoever sells without asking won't eat with us next time. He won't eat at all."},
                            {TITO, "Sie hat dich zum Essen eingeladen. Das ist entweder sehr gut oder sehr schlecht.", "She invited you to dinner. That's either very good or very bad."},
                            END};
static const Line ch12[] = {{TITO, "Hast du etwa von der Ware probiert? Kleiner. Der Bäcker isst auch nicht alle Brötchen selbst.",
                             "Did you try the goods? Kid. The baker doesn't eat all the rolls himself."},
                            {PROF, "Die Moleküle sind faszinierend, ja. Im Reagenzglas. Nicht im Fahrer.", "Molecules are fascinating, yes. In a test tube. Not in the driver."},
                            END};
static const Line ch13[] = {{VEX, "Ich bin Vex. Ich habe 400 Kameras auf dem Festival. Eine davon zeigt gerade auf dich. Winke mal.",
                             "I'm Vex. I have 400 cameras at the festival. One of them is on you right now. Wave."},
                            {LULU, "Vex hackt Ampeln aus Langeweile. Ich hacke Vex aus Langeweile. Es ist kompliziert.",
                             "Vex hacks traffic lights out of boredom. I hack Vex out of boredom. It's complicated."},
                            END};
static const Line ch14[] = {{GASPARD, "In den Bergen ist es still. Ich mag es still. Deine Reifen sind laut.", "It's quiet in the mountains. I like it quiet. Your tyres are loud."},
                            {GASPARD, "Bring mir Lavendelhonig, dann reden wir. Ohne Honig reden wir auch. Nur kürzer.",
                             "Bring me lavender honey, then we talk. Without honey we talk too. Just shorter."},
                            END};
static const Line ch15[] = {{TITO, "Ein Kartell-Deal. Ich hab die Hände gezittert, als ich meinen ersten gemacht hab. 1987. Mit einem Fiat.",
                             "A cartel deal. My hands shook when I did my first. 1987. In a Fiat."},
                            {MOREAU, "Das war groß. Zu groß, um es zu übersehen. Ich komme näher.", "That was big. Too big to overlook. I'm getting closer."},
                            END};
static const Line ch16[] = {{MOREAU, "Ich mache dir ein Angebot. Sag mir, wer über dir steht, und du fährst wieder Pizza aus.",
                             "I'll make you an offer. Tell me who's above you, and you go back to delivering pizza."},
                            {MOREAU, "... Niemand steht über dir? Natürlich nicht. Dann bist du das Problem. Gute Nacht.",
                             "... Nobody's above you? Of course not. Then you're the problem. Good night."},
                            {TITO, "Sie hat dich gesiezt. Das heißt, sie hat Respekt. Und Handschellen.", "She was formal. That means respect. And handcuffs."},
                            END};
static const Line ch17[] = {{TITO, "Schau dich an. Die ganze Riviera spricht deinen Namen. Leise. Sehr leise.", "Look at you. The whole Riviera says your name. Quietly. Very quietly."},
                            {MOREAU, "Ich gebe nicht auf. Aber ich gebe zu: Du fährst verdammt gut.", "I'm not giving up. But I admit: you drive damn well."},
                            {LULU, "Kingpin. Soll ich dir ein Logo machen? Ich hab Photoshop. Geklaut, natürlich.",
                             "Kingpin. Want me to make you a logo? I have Photoshop. Stolen, obviously."},
                            END};
static const Line *const chapters[BT_STORY] = {ch0, ch1, ch2, ch3, ch4, ch5, ch6, ch7, ch8, ch9, ch10, ch11, ch12, ch13, ch14, ch15, ch16, ch17};
static const int chapter_xp[BT_STORY] = {0, 50, 100, 150, 200, 150, 250, 200, 250, 500, 400, 500, 100, 600, 600, 1000, 1500, 5000};

static int owned_props(const BtCore *c) {
    int n = 0;
    for (int i = 0; i < BT_PROPS; ++i) n += c->props[i].owned && bt_prop_defs[i].cost > 0;
    return n;
}

static int chapter_ready(const BtCore *c, int ch) {
    switch (ch) {
    case 0: return c->car_ok;
    case 1: return c->deliveries >= 1;
    case 2: return c->st[BT_ST_CHASES] >= 1 || c->level >= 4;
    case 3: return c->level >= 7 || c->el_bought;
    case 4: return owned_props(c) >= 1;
    case 5: return c->st[BT_ST_HARVESTS] >= 1;
    case 6: return c->st[BT_ST_BATCHES] >= 1;
    case 7: return c->level >= 6;
    case 8: return c->level >= 8;
    case 9: return c->st[BT_ST_TERR_WON] >= 1;
    case 10: return c->wanted >= 3.0f || c->busts >= 3;
    case 11: return c->level >= 14;
    case 12: return c->st[BT_ST_CONSUMED] >= 1;
    case 13: return c->level >= 18;
    case 14: return c->level >= 22;
    case 15: return c->cartel_done >= 1;
    case 16: return c->level >= 30;
    case 17: return c->level >= 50 || bt_terrs_owned(c) >= BT_TERRS;
    default: return 0;
    }
}

static void say(BtCore *c, const char *who, const char *text, int style) {
    if (c->event_count >= TS_MAX_EVENTS) return;
    TsEvent *e = &c->events[c->event_count++];
    memset(e, 0, sizeof(*e));
    e->kind = TS_EV_FEED;
    e->style = style;
    e->speaker = -1;
    snprintf(e->title, sizeof(e->title), "%s", who);
    snprintf(e->text, sizeof(e->text), "%s", text);
}

void bt_story_step(BtCore *c) {
    if (c->t < c->story_next_t) return;
    if (c->story_ch >= 0 && c->story_ch < BT_STORY) { /* the next line of the chapter being told */
        const Line *l = &chapters[c->story_ch][c->story_line];
        if (l->who) {
            say(c, l->who, c->german ? l->de : l->en, !strcmp(l->who, MOREAU) ? 2 : !strcmp(l->who, TITO) || !strcmp(l->who, MAMA) ? 1 : 0);
            c->story_line++;
            c->story_next_t = c->t + 6.0;
            return;
        }
        c->story_ch = -1;
        c->story_next_t = c->t + 20.0;
        return;
    }
    if (c->active && c->stage == BT_STAGE_CHASE) return; /* not now */
    for (int ch = 0; ch < BT_STORY; ++ch) {
        if (c->story_done >> ch & 1u || !chapter_ready(c, ch)) continue;
        c->story_done |= 1u << ch;
        c->story_ch = ch, c->story_line = 0;
        c->story_next_t = c->t + 2.0;
        int xp = chapter_xp[ch];
        c->xp += xp;
        TsCard k;
        memset(&k, 0, sizeof(k));
        k.kind = TS_CARD_TIER;
        k.secs = 6.0f;
        snprintf(k.title, sizeof(k.title), "%s %d", T(c, "KAPITEL", "CHAPTER"), ch + 1);
        snprintf(k.name, sizeof(k.name), "%s", c->german ? bt_story_title_de[ch] : bt_story_title_en[ch]);
        if (xp) snprintf(k.note, sizeof(k.note), "+%d XP", xp);
        k.money = -1, k.stars = -1, k.tier = ch >= 15 ? TS_TIER_GOLD : ch >= 8 ? TS_TIER_SILVER : TS_TIER_BRONZE;
        bt_card_push(c, &k);
        c->empire_dirty = 1;
        return;
    }
}

/* short lines when something happens; what < 0: a home was bought (-1 - item) */
void bt_story_banter(BtCore *c, int what) {
    static const Line legal[] = {{PROF, "Lieferschein liegt im Handschuhfach. Laborbedarf, alles offiziell. Fahren Sie ruhig schnell, junger Mensch!",
                                  "The delivery note is in the glovebox. Lab supplies, all official. Feel free to drive fast, young person!"},
                                 {PROF, "Wussten Sie, dass Brom eines von nur zwei flüssigen Elementen ist? Jetzt wissen Sie es. Vollgas!",
                                  "Did you know bromine is one of only two liquid elements? Now you do. Full throttle!"},
                                 {TITO, "Samen und Chemie sind legal. Das ist das einzige Mal, dass du rasen darfst. Genieß es.",
                                  "Seeds and chemicals are legal. The only time you're allowed to speed. Enjoy it."},
                                 {PROF, "Kohlenstoff, Wasserstoff, Sauerstoff: die heilige Dreifaltigkeit der organischen Chemie. Bitte nicht umkippen lassen.",
                                  "Carbon, hydrogen, oxygen: the holy trinity of organic chemistry. Please don't tip them over."}};
    static const Line freez[] = {{LULU, "Sie sind alle weg! Großeinsatz woanders. Fahr, als gäbe es kein Morgen. Gibt es aber.",
                                  "They're all gone! Big operation elsewhere. Drive like there's no tomorrow. There is, though."},
                                 {LULU, "Polizeifreie Zone. Ich wiederhole: Polizeifreie Zone. Das ist kein Test. Okay, ein bisschen."
                                        , "Police-free zone. I repeat: police-free zone. This is not a drill. Okay, a little."}};
    static const Line cop[] = {{MOREAU, "Schöner Wagen. Wäre schade, wenn ich ihn mir genauer ansehen müsste.", "Nice car. Shame if I had to take a closer look."},
                               {LULU, "Streife direkt neben dir. Atmen. Blinken. Lächeln. Nicht zu sehr lächeln.", "Patrol right next to you. Breathe. Indicate. Smile. Not too much."},
                               {TITO, "Ruhig, Kleiner. Du bist ein Rentner auf dem Weg zum Bäcker.", "Easy, kid. You're a pensioner on the way to the bakery."}};
    static const Line hot[] = {{TITO, "Heiße Ware! Wenn die kalt wird, wird der Kunde heiß. Gib Gas!", "Hot goods! If they go cold, the buyer gets hot. Floor it!"}};
    static const Line hunted[] = {{MOREAU, "Da bist du ja. Diesmal hab ich Verstärkung. Und Kaffee.", "There you are. This time I have backup. And coffee."},
                                  {LULU, "Sie sind schon hinter dir! Ich hab dir die Ampeln auf Grün geschaltet. Drei davon. Vielleicht.",
                                   "They're already behind you! I switched the lights to green for you. Three of them. Maybe."}};
    static const Line high[] = {{TITO, "Du klingst komisch. Fahr rechts ran und trink Wasser. Aber nicht zu viel.", "You sound funny. Pull over and drink water. But not too much."}};
    const Line *set = NULL;
    int n = 0;
    double gap = 45.0;
    if (what < 0) { /* a home */
        int item = -1 - what;
        char text[TS_TEXT];
        snprintf(text, sizeof(text), T(c, "%s gehört dir. Ich bring einen Kuchen vorbei. Mit Feile drin, nur für alle Fälle.",
                                         "%s is yours. I'll bring a cake. With a file in it, just in case."),
                 item >= 0 && item < BT_ITEMS ? (c->german ? bt_items[item].de : bt_items[item].en) : "?");
        say(c, MAMA, text, 1);
        return;
    }
    switch (what) {
    case BT_BANTER_LEGAL: set = legal, n = 4, gap = 0.0; break;
    case BT_BANTER_FREEZONE: set = freez, n = 2, gap = 0.0; break;
    case BT_BANTER_COP: set = cop, n = 3, gap = 90.0; break;
    case BT_BANTER_HOT: set = hot, n = 1, gap = 0.0; break;
    case BT_BANTER_HUNTED: set = hunted, n = 2, gap = 0.0; break;
    case BT_BANTER_HIGH: set = high, n = 1, gap = 120.0; break;
    default: return;
    }
    if (gap > 0.0 && c->t - c->banter_t < gap) return;
    c->banter_t = c->t;
    c->rng = c->rng * 1664525u + 1013904223u;
    const Line *l = &set[(c->rng >> 16) % (unsigned)n];
    say(c, l->who, c->german ? l->de : l->en, !strcmp(l->who, MOREAU) ? 2 : 1);
}
