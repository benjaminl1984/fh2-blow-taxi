/* Blow Taxi 3.0: the chemistry. Every drug carries the real molecular formula of its active substance, and a lab
   batch needs exactly those atoms: MDMA, C11H15NO2, takes 11 carbon, 15 hydrogen, 1 nitrogen and 2 oxygen per step.
   The shops sell the elements as they occur (hydrogen as H2 in bottles, sulphur as S8 ...). The element data is
   real (atomic number, weight, melting and boiling points, discovery). The drug texts are short lexicon entries:
   what it is, where it comes from, what makes it dangerous. No doses, no ways of making anything: the "recipe" is
   only the sum formula, as in any encyclopedia, and the game turns atoms into goods by magic.
   Pure C, tested in tests/test_blow.c. */
#include "blow_internal.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>

/* ------------------------------------------------------------------ the elements */

const BtChem bt_chems[BT_CHEMS] = {
    {"C", "Kohlenstoff", "Carbon", "C", 4, "Säcke Graphit", "sacks of graphite", 360, 48, 2 | 4, 6, 12.011f, 14, 2, "fest (Graphit, Diamant)",
     "solid (graphite, diamond)", 3642.0f, 3642.0f, "2,26 g/cm\xC2\xB3 (Graphit)", "seit der Antike bekannt; 1789 von Lavoisier als Element geführt",
     "known since antiquity; listed as an element by Lavoisier in 1789",
     "Das Rückgrat aller organischen Moleküle. Graphit sublimiert bei rund 3642 \xC2\xB0""C, statt zu schmelzen. Diamant und Graphit sind nur zwei Anordnungen derselben Atome.",
     "The backbone of every organic molecule. Graphite sublimes at about 3642 \xC2\xB0""C instead of melting. Diamond and graphite are the same atoms, arranged differently."},
    {"H", "Wasserstoff", "Hydrogen", "H\xE2\x82\x82", 2, "Gasflaschen H\xE2\x82\x82", "bottles of H\xE2\x82\x82", 180, 4, 1, 1, 1.008f, 1, 1, "gasförmig", "gas",
     -259.16f, -252.88f, "0,0899 g/L", "1766 von Henry Cavendish als eigenes Gas erkannt", "recognised as a gas of its own by Henry Cavendish in 1766",
     "Das leichteste und häufigste Element im Universum: rund drei Viertel der normalen Materie. Verbrennt mit Sauerstoff zu Wasser, daher der Name.",
     "The lightest and most common element in the universe: about three quarters of ordinary matter. Burns with oxygen to water, hence its name."},
    {"N", "Stickstoff", "Nitrogen", "N\xE2\x82\x82", 2, "Gasflaschen N\xE2\x82\x82", "bottles of N\xE2\x82\x82", 450, 56, 1 | 4, 7, 14.007f, 15, 2, "gasförmig", "gas",
     -210.0f, -195.8f, "1,251 g/L", "1772 von Daniel Rutherford entdeckt", "discovered by Daniel Rutherford in 1772",
     "Macht 78 % der Luft aus. Fast jede psychoaktive Substanz enthält Stickstoff: die Alkaloide sind nach ihrem basischen Stickstoff benannt.",
     "Makes up 78 % of the air. Nearly every psychoactive substance contains nitrogen: alkaloids are named for their basic nitrogen."},
    {"O", "Sauerstoff", "Oxygen", "O\xE2\x82\x82", 2, "Gasflaschen O\xE2\x82\x82", "bottles of O\xE2\x82\x82", 270, 64, 1 | 2, 8, 15.999f, 16, 2, "gasförmig", "gas",
     -218.79f, -182.96f, "1,429 g/L", "1771 von Carl Wilhelm Scheele, 1774 unabhängig von Joseph Priestley", "Carl Wilhelm Scheele in 1771, independently Joseph Priestley in 1774",
     "21 % der Luft und fast die Hälfte der Masse der Erdkruste. Flüssiger Sauerstoff ist hellblau und wird von Magneten angezogen.",
     "21 % of the air and almost half the mass of the Earth's crust. Liquid oxygen is pale blue and is attracted by magnets."},
    {"F", "Fluor", "Fluorine", "F\xE2\x82\x82", 2, "Spezialflaschen F\xE2\x82\x82", "special bottles of F\xE2\x82\x82", 2700, 76, 1, 9, 18.998f, 17, 2, "gasförmig, blassgelb",
     "gas, pale yellow", -219.67f, -188.11f, "1,696 g/L", "1886 von Henri Moissan isoliert (Nobelpreis 1906)", "isolated by Henri Moissan in 1886 (Nobel Prize 1906)",
     "Das reaktivste aller Elemente und das elektronegativste (3,98 nach Pauling). Mehrere Chemiker wurden beim Versuch, es zu isolieren, schwer verletzt.",
     "The most reactive of all elements and the most electronegative (3.98 on Pauling's scale). Several chemists were badly hurt trying to isolate it."},
    {"P", "Phosphor", "Phosphorus", "P\xE2\x82\x84", 4, "Dosen roter Phosphor", "tins of red phosphorus", 1800, 124, 2, 15, 30.974f, 15, 3, "fest (weiß, rot, schwarz)",
     "solid (white, red, black)", 44.15f, 280.5f, "1,82 g/cm\xC2\xB3 (weiß)", "1669 von Hennig Brand in Hamburg aus Urin gewonnen",
     "obtained from urine by Hennig Brand in Hamburg in 1669",
     "Das erste Element, dessen Entdecker namentlich bekannt ist. Weißer Phosphor leuchtet im Dunkeln: der Name heißt \"Lichtträger\". Steckt in DNA und ATP.",
     "The first element whose discoverer is known by name. White phosphorus glows in the dark: the name means \"light-bearer\". Part of DNA and ATP."},
    {"S", "Schwefel", "Sulphur", "S\xE2\x82\x88", 8, "Säcke Schwefel", "sacks of sulphur", 450, 128, 2 | 4, 16, 32.06f, 16, 3, "fest, gelb", "solid, yellow",
     115.21f, 444.6f, "2,07 g/cm\xC2\xB3", "seit der Antike bekannt (der \"Brimstone\" der Bibel)", "known since antiquity (the Bible's \"brimstone\")",
     "Bildet Ringe aus acht Atomen. Brennt mit blauer Flamme. Der Geruch fauler Eier kommt nicht vom Schwefel selbst, sondern vom Schwefelwasserstoff.",
     "Forms rings of eight atoms. Burns with a blue flame. The rotten-egg smell is not sulphur itself but hydrogen sulphide."},
    {"Cl", "Chlor", "Chlorine", "Cl\xE2\x82\x82", 2, "Druckflaschen Cl\xE2\x82\x82", "cylinders of Cl\xE2\x82\x82", 900, 142, 1 | 4, 17, 35.45f, 17, 3, "gasförmig, gelbgrün",
     "gas, yellow-green", -101.5f, -34.04f, "3,2 g/L", "1774 von Scheele hergestellt, 1810 von Humphry Davy als Element erkannt",
     "made by Scheele in 1774, recognised as an element by Humphry Davy in 1810",
     "Der Name kommt von griechisch chloros, gelbgrün. Viele Straßendrogen werden als Hydrochlorid-Salz verkauft: Kokain-HCl enthält ein Chloratom mehr als die Base.",
     "The name comes from Greek chloros, yellow-green. Many street drugs are sold as hydrochloride salts: cocaine HCl has one chlorine atom more than the base."},
    {"Br", "Brom", "Bromine", "Br\xE2\x82\x82", 2, "Ampullen Br\xE2\x82\x82", "ampoules of Br\xE2\x82\x82", 2100, 320, 4, 35, 79.904f, 17, 4, "flüssig, rotbraun",
     "liquid, red-brown", -7.2f, 58.8f, "3,10 g/cm\xC2\xB3", "1826 von Antoine-Jérôme Balard (kurz zuvor von Carl Löwig)", "Antoine-Jérôme Balard in 1826 (Carl Löwig shortly before)",
     "Eines von nur zwei Elementen, die bei Raumtemperatur flüssig sind (das andere ist Quecksilber). Der Name heißt \"Gestank\" auf Griechisch.",
     "One of only two elements that are liquid at room temperature (the other is mercury). Its name means \"stench\" in Greek."},
    {"I", "Iod", "Iodine", "I\xE2\x82\x82", 2, "Gläser I\xE2\x82\x82-Kristalle", "jars of I\xE2\x82\x82 crystals", 3300, 508, 4, 53, 126.90f, 17, 5, "fest, schwarzviolett",
     "solid, black-violet", 113.7f, 184.3f, "4,93 g/cm\xC2\xB3", "1811 von Bernard Courtois in Seetang-Asche entdeckt", "discovered in seaweed ash by Bernard Courtois in 1811",
     "Sublimiert zu violettem Dampf (griechisch iodes, veilchenfarben). Der Körper braucht es für die Schilddrüsenhormone.",
     "Sublimes into a violet vapour (Greek iodes, violet). The body needs it for the thyroid hormones."},
};

/* ------------------------------------------------------------------ the goods */

#define D(de, en, st, lv, val, rk, xp, gmin, gmax, unit, pay, f, cls, str, add, dde, den) \
    {de, en, st, lv, val, rk, xp, gmin, gmax, unit, pay, f, cls, str, add, dde, den}
const BtDrug bt_drugs[BT_DRUGS] = {
    D("Cannabis Sativa", "Cannabis Sativa", "Sativa", 1, 18, 0.70f, 1.00f, 50, 150, BT_U_G, 1.00f, "C21H30O2", BT_CL_CANNA, 1.0f, 0.10f,
      "Blüten der Hanfpflanze mit Sativa-Charakter: hoch, schlank, aus Äquatorregionen. Wirkstoff THC (Formel oben). Eher anregend. Risiken: Psychosen bei Veranlagung, Abhängigkeit, Gedächtnis.",
      "Flowers of sativa-type cannabis: tall, slim, from equatorial regions. Active substance THC (formula above). More uplifting. Risks: psychosis in the predisposed, dependence, memory."),
    D("Cannabis Indica", "Cannabis Indica", "Indica", 2, 20, 0.72f, 1.05f, 50, 150, BT_U_G, 1.05f, "C21H30O2", BT_CL_CANNA, 1.05f, 0.10f,
      "Gedrungene Hanfsorten aus dem Hindukusch. Der Begriff stammt von Lamarck (1785). Eher körperlich, sedierend. Risiken wie bei allem Cannabis, dazu Müdigkeit am Steuer.",
      "Stocky cannabis from the Hindu Kush; Lamarck coined the name in 1785. More bodily, sedating. Risks as with all cannabis, plus drowsiness at the wheel."),
    D("Cannabis Hybrid", "Cannabis Hybrid", "Hybrid", 3, 22, 0.75f, 1.10f, 60, 180, BT_U_G, 1.10f, "C21H30O2", BT_CL_CANNA, 1.1f, 0.10f,
      "Kreuzungen aus Sativa und Indica, heute die meisten Sorten. Moderne Züchtungen haben oft über 20 % THC, deutlich mehr als vor 30 Jahren.",
      "Crosses of sativa and indica, most strains today. Modern breeds often exceed 20 % THC, far more than 30 years ago."),
    D("Amphetamin", "Amphetamine", "Speed", 5, 25, 0.95f, 1.25f, 40, 120, BT_U_G, 1.30f, "C9H13N", BT_CL_STIM, 1.0f, 0.45f,
      "1887 von Lazăr Edeleanu in Berlin synthetisiert. Setzt Dopamin und Noradrenalin frei: wach, getrieben, kein Hunger. Risiken: Herz-Kreislauf, Schlaflosigkeit, Psychosen, Abhängigkeit; Straßenware oft gestreckt.",
      "First made by Lazăr Edeleanu in Berlin in 1887. Releases dopamine and noradrenaline: awake, driven, no hunger. Risks: heart, sleeplessness, psychosis, dependence; street speed is often cut."),
    D("Ketamin", "Ketamine", "Keta", 7, 35, 1.00f, 1.35f, 30, 100, BT_U_G, 1.45f, "C13H16ClNO", BT_CL_DISSO, 1.0f, 0.30f,
      "1962 entwickelt, bis heute ein wichtiges Narkosemittel (WHO-Liste unentbehrlicher Arzneimittel). Dissoziativ: der Körper fühlt sich fern an. Risiken: Unfälle, Blasenschäden bei Dauerkonsum, Abhängigkeit.",
      "Developed in 1962, still an important anaesthetic (on the WHO essential medicines list). Dissociative: the body feels far away. Risks: accidents, bladder damage with regular use, dependence."),
    D("Kokain", "Cocaine", "Schnee", 9, 90, 1.15f, 1.60f, 25, 90, BT_U_G, 1.80f, "C17H22ClNO4", BT_CL_STIM, 1.1f, 0.60f,
      "Alkaloid aus den Blättern des Kokastrauchs (Anden), 1860 von Albert Niemann isoliert. Als Pulver das Hydrochlorid (daher das Cl). Kurz und stark euphorisierend. Risiken: Herzinfarkt, Schlaganfall, starke Abhängigkeit.",
      "Alkaloid from the leaves of the coca shrub (Andes), isolated by Albert Niemann in 1860. As a powder it is the hydrochloride (hence the Cl). Short, strong euphoria. Risks: heart attack, stroke, strong dependence."),
    D("Opium", "Opium", "Mohn", 12, 40, 1.10f, 1.60f, 40, 140, BT_U_G, 1.70f, "C17H19NO3", BT_CL_OPIOID, 0.9f, 0.70f,
      "Getrockneter Milchsaft des Schlafmohns, seit über 5000 Jahren bekannt. Hauptalkaloid Morphin (Formel oben), dazu Codein und andere. Risiken: Atemlähmung, Abhängigkeit, Verstopfung.",
      "Dried latex of the opium poppy, known for over 5000 years. Main alkaloid morphine (formula above), plus codeine and others. Risks: stopped breathing, dependence, constipation."),
    D("Crack", "Crack", "Steine", 14, 70, 1.25f, 1.75f, 20, 70, BT_U_G, 1.90f, "C17H21NO4", BT_CL_STIM, 1.35f, 0.85f,
      "Rauchbare Kokain-Base (ohne das HCl des Pulvers), knistert beim Erhitzen, daher der Name. Wirkt in Sekunden und nur Minuten. Risiken: extrem schnelle Abhängigkeit, Lunge, Herz, Verelendung.",
      "Smokable cocaine base (without the powder's HCl), crackles when heated, hence the name. Hits in seconds and lasts minutes. Risks: very fast addiction, lungs, heart, ruin."),
    D("Crystal Meth", "Crystal meth", "Glas", 17, 80, 1.30f, 1.90f, 20, 70, BT_U_G, 2.05f, "C10H15N", BT_CL_STIM, 1.4f, 0.85f,
      "Methamphetamin, 1893 von Nagai Nagayoshi hergestellt; im Zweiten Weltkrieg als Pervitin an Soldaten verteilt. Wirkt viele Stunden. Risiken: Nervenschäden, Zähne, Psychosen, schwere Abhängigkeit.",
      "Methamphetamine, first made by Nagai Nagayoshi in 1893; handed to soldiers as Pervitin in the Second World War. Lasts many hours. Risks: nerve damage, teeth, psychosis, severe addiction."),
    D("Heroin", "Heroin", "H", 20, 100, 1.40f, 2.10f, 20, 80, BT_U_G, 2.25f, "C21H23NO5", BT_CL_OPIOID, 1.3f, 0.95f,
      "Diacetylmorphin, 1898 von Bayer als Hustenmittel verkauft. Stärker als Morphin, weil es schneller ins Gehirn gelangt. Risiken: Überdosis durch Atemstillstand, Infektionen, stärkste Abhängigkeit.",
      "Diacetylmorphine, sold by Bayer as a cough remedy in 1898. Stronger than morphine because it reaches the brain faster. Risks: overdose by stopped breathing, infections, the strongest addiction."),
    D("MDMA", "MDMA", "Molly", 11, 45, 1.00f, 1.50f, 30, 110, BT_U_G, 1.60f, "C11H15NO2", BT_CL_EMPATH, 1.0f, 0.35f,
      "1912 von Merck patentiert, in den 1980ern die Droge der Rave-Kultur. Setzt viel Serotonin frei: Nähe, Wärme, Energie. Risiken: Überhitzung, Natriummangel durch zu viel Wasser, Tief danach, hoch dosierte Pillen.",
      "Patented by Merck in 1912, the drug of 1980s rave culture. Releases lots of serotonin: closeness, warmth, energy. Risks: overheating, low sodium from too much water, the low after, strong pills."),
    D("LSD", "LSD", "Pappen", 15, 12, 0.85f, 1.60f, 100, 400, BT_U_TRIP, 1.75f, "C20H25N3O", BT_CL_PSY, 1.1f, 0.02f,
      "1938 von Albert Hofmann bei Sandoz synthetisiert, die Wirkung 1943 zufällig entdeckt (\"Fahrradtag\"). Schon winzige Mengen wirken bis zu zwölf Stunden. Risiken: Horrortrips, Unfälle, Psychosen bei Veranlagung.",
      "Made by Albert Hofmann at Sandoz in 1938, its effect found by accident in 1943 (\"Bicycle Day\"). Tiny amounts act for up to twelve hours. Risks: bad trips, accidents, psychosis in the predisposed."),
    D("DMT", "DMT", "Spirit", 18, 120, 1.05f, 1.85f, 10, 40, BT_U_G, 2.10f, "C12H16N2", BT_CL_PSY, 1.5f, 0.02f,
      "N,N-Dimethyltryptamin kommt in vielen Pflanzen vor, auch in Ayahuasca. Geraucht wirkt es nur Minuten, dafür überwältigend. Risiken: Panik, Herzrasen, Unfälle.",
      "N,N-dimethyltryptamine occurs in many plants, also in ayahuasca. Smoked it lasts only minutes, but overwhelmingly. Risks: panic, racing heart, accidents."),
    D("3-MMC", "3-MMC", "Drei", 13, 30, 0.90f, 1.45f, 30, 120, BT_U_G, 1.50f, "C11H15NO", BT_CL_STIM, 0.9f, 0.50f,
      "3-Methylmethcathinon, ein \"Research Chemical\" aus der Gruppe der Cathinone, seit den 2010ern in Europa verbreitet. Stimulierend und kontaktfreudig. Risiken: Nachlegen, Herz, wenig erforscht.",
      "3-methylmethcathinone, a \"research chemical\" of the cathinones, widespread in Europe since the 2010s. Stimulating and sociable. Risks: redosing, heart, little research."),
    D("2C-B", "2C-B", "Tusi", 16, 55, 0.95f, 1.70f, 15, 60, BT_U_G, 1.70f, "C10H14BrNO2", BT_CL_PSY, 1.0f, 0.03f,
      "1974 von Alexander Shulgin synthetisiert (das Br ist ein Bromatom). Zwischen Psychedelikum und Empathogen, Farben und Körpergefühl. \"Tusi\" in Kolumbien ist oft etwas ganz anderes. Risiken: Dosis schwer abzuschätzen.",
      "Made by Alexander Shulgin in 1974 (the Br is a bromine atom). Between psychedelic and empathogen, colours and body feeling. Colombian \"tusi\" is often something else entirely. Risks: hard to judge the strength."),
    D("1P-LSD", "1P-LSD", "Legal-Pappen", 19, 8, 0.80f, 1.55f, 150, 500, BT_U_TRIP, 1.80f, "C23H29N3O2", BT_CL_PSY, 1.0f, 0.02f,
      "Ein LSD-Abkömmling, ab 2015 als \"legale\" Alternative verkauft, bis die Gesetze nachzogen. Der Körper wandelt es wohl in LSD um. Risiken wie bei LSD.",
      "An LSD relative, sold from 2015 as a \"legal\" alternative until the laws caught up. The body probably turns it into LSD. Risks as with LSD."),
    /* 3.0 */
    D("Lachgas", "Nitrous oxide", "Ballons", 2, 3, 0.60f, 0.90f, 60, 200, BT_U_PIECE, 0.90f, "N2O", BT_CL_DISSO, 0.4f, 0.10f,
      "Distickstoffmonoxid, 1772 von Joseph Priestley entdeckt, seit dem 19. Jahrhundert Narkosegas und Sahnekapsel. Ein paar Sekunden Rausch. Risiken: Sauerstoffmangel, Vitamin-B12-Mangel mit Nervenschäden, Kälteverletzungen.",
      "Dinitrogen monoxide, found by Joseph Priestley in 1772, an anaesthetic since the 19th century and in whipped-cream chargers. A few seconds' high. Risks: lack of oxygen, B12 deficiency with nerve damage, frostbite."),
    D("Schwarzbrand", "Moonshine", "Fusel", 4, 1, 0.55f, 0.85f, 500, 2000, BT_U_ML, 0.85f, "C2H6O", BT_CL_DEPR, 0.4f, 0.55f,
      "Ethanol, die älteste Droge der Menschheit, hier aus der illegalen Brennerei. Schwarzbrand kann Methanol enthalten, das blind machen kann. Risiken: Leber, Unfälle, Abhängigkeit; am Steuer fatal.",
      "Ethanol, mankind's oldest drug, here from an illegal still. Moonshine can contain methanol, which can blind. Risks: liver, accidents, dependence; deadly at the wheel."),
    D("Schmuggeltabak", "Contraband tobacco", "Kippen", 3, 2, 0.50f, 0.80f, 200, 800, BT_U_G, 0.85f, "C10H14N2", BT_CL_MILD, 0.3f, 0.80f,
      "Unversteuerter Tabak. Wirkstoff Nikotin (Formel), benannt nach Jean Nicot, der die Pflanze 1560 nach Frankreich brachte. Macht stark abhängig. Risiken: Krebs, Herz, Lunge.",
      "Untaxed tobacco. Active substance nicotine (formula), named after Jean Nicot, who brought the plant to France in 1560. Highly addictive. Risks: cancer, heart, lungs."),
    D("Koffeinpulver", "Caffeine powder", "Turbo", 2, 2, 0.45f, 0.75f, 100, 400, BT_U_G, 0.80f, "C8H10N4O2", BT_CL_MILD, 0.3f, 0.20f,
      "Reines Koffein, 1819 von Friedlieb Ferdinand Runge isoliert, auf Anregung Goethes. Aus Kaffee harmlos, als Pulver gefährlich: schon ein Teelöffel kann zu viel sein. Risiken: Herzrhythmus, Krämpfe.",
      "Pure caffeine, isolated by Friedlieb Ferdinand Runge in 1819 at Goethe's suggestion. Harmless in coffee, dangerous as a powder: a teaspoon can be too much. Risks: heart rhythm, seizures."),
    D("Poppers", "Poppers", "Popper", 4, 4, 0.55f, 0.90f, 50, 200, BT_U_ML, 0.95f, "C5H11NO2", BT_CL_MILD, 0.5f, 0.05f,
      "Amylnitrit, seit 1867 gegen Angina pectoris eingesetzt; der Name kommt vom Knacken der Glasampullen. Eine Minute Blutrausch im Kopf. Risiken: Blutdruckabfall, Augenschäden, giftig beim Trinken.",
      "Amyl nitrite, used against angina since 1867; the name comes from the popping glass ampoules. A minute of rushing blood. Risks: falling blood pressure, eye damage, poisonous if swallowed."),
    D("Kava", "Kava", "Kava", 5, 6, 0.50f, 0.95f, 100, 300, BT_U_G, 0.95f, "C14H12O3", BT_CL_MILD, 0.5f, 0.05f,
      "Wurzel des Rauschpfeffers aus dem Südpazifik, auf Fidschi und Vanuatu ein Zeremonialgetränk. Wirkstoffe Kavalactone wie Kavain (Formel). Entspannend. Risiken: Leberschäden möglich.",
      "Root of the kava pepper from the South Pacific, a ceremonial drink in Fiji and Vanuatu. Active kavalactones such as kavain (formula). Relaxing. Risks: possible liver damage."),
    D("Absinth", "Absinthe", "Grüne Fee", 5, 3, 0.60f, 1.00f, 300, 1000, BT_U_ML, 1.00f, "C10H16O", BT_CL_DEPR, 0.5f, 0.50f,
      "Wermutschnaps, die \"grüne Fee\" der Pariser Bohème, 1915 in Frankreich verboten. Thujon (Formel) galt als Ursache der Wirkung, heute weiß man: es ist der Alkohol. Risiken wie bei Alkohol.",
      "Wormwood spirit, the \"green fairy\" of Parisian bohemia, banned in France in 1915. Thujone (formula) was blamed for its effect; today we know it is the alcohol. Risks as with alcohol."),
    D("Zauberpilze", "Magic mushrooms", "Shrooms", 6, 15, 0.80f, 1.20f, 40, 150, BT_U_G, 1.20f, "C12H17N2O4P", BT_CL_PSY, 0.8f, 0.02f,
      "Pilze der Gattung Psilocybe, von den Azteken \"Fleisch der Götter\" genannt. Wirkstoff Psilocybin (mit Phosphor!), 1958 von Albert Hofmann isoliert. Risiken: Horrortrips, Verwechslung mit Giftpilzen.",
      "Psilocybe mushrooms, \"flesh of the gods\" to the Aztecs. Active psilocybin (with phosphorus!), isolated by Albert Hofmann in 1958. Risks: bad trips, mistaking them for poisonous mushrooms."),
    D("Haschisch", "Hashish", "Piece", 6, 28, 0.80f, 1.20f, 30, 120, BT_U_G, 1.25f, "C21H30O2", BT_CL_CANNA, 1.2f, 0.12f,
      "Gepresstes Harz der Cannabispflanze, traditionell aus Marokko, Afghanistan und dem Libanon. Mehr THC pro Gramm als Blüten. Risiken wie bei Cannabis, dazu Streckmittel.",
      "Pressed resin of the cannabis plant, traditionally from Morocco, Afghanistan and Lebanon. More THC per gram than flowers. Risks as with cannabis, plus adulterants."),
    D("Ephedrin", "Ephedrine", "Ephi", 7, 20, 0.85f, 1.20f, 30, 120, BT_U_G, 1.30f, "C10H15NO", BT_CL_STIM, 0.7f, 0.30f,
      "Alkaloid des Meerträubchens (Ephedra), in China seit Jahrtausenden als Ma Huang bekannt, 1885 von Nagai Nagayoshi isoliert. Anregend, gegen Asthma. Risiken: Blutdruck, Herz, Schlaganfall.",
      "Alkaloid of ephedra, known in China for millennia as ma huang, isolated by Nagai Nagayoshi in 1885. Stimulating, used for asthma. Risks: blood pressure, heart, stroke."),
    D("Kratom", "Kratom", "Kratom", 8, 8, 0.75f, 1.15f, 100, 400, BT_U_G, 1.20f, "C23H30N2O4", BT_CL_OPIOID, 0.5f, 0.50f,
      "Blätter eines Baums aus Südostasien. Mitragynin (Formel) wirkt in kleinen Mengen anregend, in großen opioidähnlich. Risiken: Abhängigkeit, Leber, Mischkonsum.",
      "Leaves of a Southeast Asian tree. Mitragynine (formula) is stimulating in small amounts, opioid-like in large ones. Risks: dependence, liver, mixing."),
    D("Khat", "Khat", "Qat", 9, 6, 0.75f, 1.15f, 200, 800, BT_U_G, 1.25f, "C9H11NO", BT_CL_STIM, 0.5f, 0.35f,
      "Frische Blätter des Kathstrauchs, im Jemen und am Horn von Afrika gekaut. Cathinon (Formel) zerfällt binnen Tagen, daher muss Khat schnell geliefert werden. Risiken: Zähne, Herz, Schlaf.",
      "Fresh leaves of the khat shrub, chewed in Yemen and the Horn of Africa. Cathinone (formula) breaks down within days, so khat must travel fast. Risks: teeth, heart, sleep."),
    D("Spice", "Spice", "Spice", 9, 30, 1.00f, 1.30f, 20, 80, BT_U_G, 1.35f, "C24H23NO", BT_CL_CANNA, 1.8f, 0.40f,
      "Kräuter mit aufgesprühten synthetischen Cannabinoiden wie JWH-018 (Formel), 2008 in Deutschland enttarnt. Viel stärker als THC und unberechenbar. Risiken: Krampfanfälle, Herzinfarkt, Psychosen, Todesfälle.",
      "Herbs sprayed with synthetic cannabinoids such as JWH-018 (formula), exposed in Germany in 2008. Far stronger than THC and unpredictable. Risks: seizures, heart attacks, psychosis, deaths."),
    D("GHB", "GHB", "Liquid Ecstasy", 10, 6, 0.95f, 1.35f, 100, 400, BT_U_ML, 1.45f, "C4H8O3", BT_CL_DEPR, 1.0f, 0.55f,
      "Gamma-Hydroxybuttersäure, kommt im Körper selbst vor; als Narkose- und Schlafmittel erforscht. Euphorisch bis bewusstlos, die Grenze ist schmal. Risiken: Bewusstlosigkeit, mit Alkohol lebensgefährlich, Abhängigkeit.",
      "Gamma-hydroxybutyric acid, found in the body itself; studied as an anaesthetic and sleeping drug. From euphoric to unconscious, the line is thin. Risks: blackouts, deadly with alcohol, dependence."),
    D("Codein-Saft", "Codeine syrup", "Lean", 10, 5, 0.90f, 1.30f, 200, 600, BT_U_ML, 1.40f, "C18H21NO3", BT_CL_OPIOID, 0.6f, 0.60f,
      "Hustensaft mit Codein, einem Opium-Alkaloid, 1832 von Pierre-Jean Robiquet isoliert. Als \"Lean\" mit Limonade durch die Hip-Hop-Szene bekannt. Risiken: Atemdepression, Abhängigkeit, mit Alkohol und Benzos tödlich.",
      "Cough syrup with codeine, an opium alkaloid isolated by Pierre-Jean Robiquet in 1832. Known from hip-hop as \"lean\" mixed with soda. Risks: depressed breathing, dependence, deadly with alcohol and benzos."),
    D("Fliegenpilz", "Fly agaric", "Fliegenpilz", 11, 10, 0.80f, 1.30f, 50, 200, BT_U_G, 1.35f, "C4H6N2O2", BT_CL_OTHER, 0.8f, 0.02f,
      "Der rote Pilz mit weißen Punkten. Wirkstoff Muscimol (Formel), ganz anders als Zauberpilze: traumartig, verwirrt. Sibirische Schamanen nutzten ihn. Risiken: Vergiftung, Krämpfe, Verwirrung.",
      "The red mushroom with white spots. Active muscimol (formula), quite unlike magic mushrooms: dreamlike, confused. Siberian shamans used it. Risks: poisoning, seizures, confusion."),
    D("Ethylphenidat", "Ethylphenidate", "Ethyl", 12, 35, 0.95f, 1.45f, 20, 80, BT_U_G, 1.50f, "C15H21NO2", BT_CL_STIM, 0.9f, 0.55f,
      "Ein Verwandter von Methylphenidat (Ritalin), um 2010 als Research Chemical aufgetaucht. Verleitet zum ständigen Nachlegen. Risiken: Herz, Schlaflosigkeit, Abhängigkeit, Venenschäden.",
      "A relative of methylphenidate (Ritalin), surfaced around 2010 as a research chemical. Makes people redose constantly. Risks: heart, sleeplessness, dependence, vein damage."),
    D("DXM", "DXM", "Robo", 12, 20, 0.90f, 1.40f, 30, 100, BT_U_G, 1.45f, "C18H25NO", BT_CL_DISSO, 0.9f, 0.20f,
      "Dextromethorphan, ein Hustenstiller aus der Apotheke. In großen Mengen dissoziativ wie Ketamin. Risiken: Serotonin-Syndrom mit Antidepressiva, Überhitzung, Unfälle; Kombipräparate enthalten oft Paracetamol.",
      "Dextromethorphan, a cough suppressant from the pharmacy. In large amounts dissociative like ketamine. Risks: serotonin syndrome with antidepressants, overheating, accidents; combined products often contain paracetamol."),
    D("4-FA", "4-FA", "Flux", 13, 32, 0.95f, 1.45f, 20, 90, BT_U_G, 1.50f, "C9H12FN", BT_CL_STIM, 0.9f, 0.40f,
      "4-Fluoramphetamin: ein Fluoratom am Amphetamin. In den Niederlanden um 2015 beliebt, bis Fälle von Hirnblutungen bekannt wurden. Risiken: Blutdruck, Hirnblutung, Kopfschmerz.",
      "4-fluoroamphetamine: a fluorine atom on amphetamine. Popular in the Netherlands around 2015 until cases of brain bleeds became known. Risks: blood pressure, brain bleeds, headache."),
    D("Mephedron", "Mephedrone", "Meow Meow", 14, 35, 1.00f, 1.55f, 25, 100, BT_U_G, 1.60f, "C11H15NO", BT_CL_STIM, 1.0f, 0.60f,
      "4-MMC, 1929 erstmals beschrieben, um 2009 in Großbritannien als \"Badesalz\" verkauft. Gleiche Summenformel wie 3-MMC, aber anders gebaut. Risiken: Herz, starkes Verlangen, Abhängigkeit.",
      "4-MMC, first described in 1929, sold as \"bath salts\" in Britain around 2009. Same sum formula as 3-MMC but built differently. Risks: heart, strong craving, dependence."),
    D("GBL", "GBL", "Felgenreiniger", 14, 7, 1.00f, 1.50f, 100, 400, BT_U_ML, 1.55f, "C4H6O2", BT_CL_DEPR, 1.2f, 0.60f,
      "Gamma-Butyrolacton, ein Industrie-Lösungsmittel, das der Körper zu GHB umbaut. Wirkt stärker und schneller als GHB. Risiken: Bewusstlosigkeit, Verätzungen, Abhängigkeit mit gefährlichem Entzug.",
      "Gamma-butyrolactone, an industrial solvent the body turns into GHB. Acts stronger and faster than GHB. Risks: blackouts, chemical burns, dependence with a dangerous withdrawal."),
    D("Modafinil", "Modafinil", "Moda", 15, 6, 0.80f, 1.40f, 100, 400, BT_U_PIECE, 1.55f, "C15H15NO2S", BT_CL_STIM, 0.6f, 0.15f,
      "Ein Mittel gegen Narkolepsie aus Frankreich (1970er), als \"Smart Drug\" bei Studenten beliebt. Das S ist ein Schwefelatom. Wach statt euphorisch. Risiken: Schlafstörungen, seltene schwere Hautreaktionen.",
      "A French narcolepsy drug (1970s), a popular \"smart drug\" among students. The S is a sulphur atom. Awake rather than euphoric. Risks: sleep problems, rare severe skin reactions."),
    D("Methylon", "Methylone", "bk-MDMA", 16, 40, 1.00f, 1.60f, 20, 90, BT_U_G, 1.65f, "C11H13NO3", BT_CL_EMPATH, 0.9f, 0.40f,
      "Ein Cathinon, das MDMA ähnelt, 1996 von Peyton Jacob und Alexander Shulgin beschrieben. Oft als falsches Ecstasy verkauft. Risiken: Überhitzung, Herz, Nachlegen.",
      "A cathinone resembling MDMA, described by Peyton Jacob and Alexander Shulgin in 1996. Often sold as fake ecstasy. Risks: overheating, heart, redosing."),
    D("MDA", "MDA", "Sass", 18, 50, 1.05f, 1.75f, 20, 80, BT_U_G, 1.85f, "C10H13NO2", BT_CL_EMPATH, 1.1f, 0.35f,
      "Die \"Mutter\" des MDMA, 1910 synthetisiert, in den 1960ern als \"Love Drug\" bekannt. Länger und psychedelischer als MDMA. Risiken: Nervengift für Serotonin-Zellen, Überhitzung.",
      "The \"mother\" of MDMA, first made in 1910, known as the \"love drug\" in the 1960s. Longer and more psychedelic than MDMA. Risks: toxic to serotonin cells, overheating."),
    D("THC-Wax", "THC wax", "Dabs", 19, 60, 0.95f, 1.70f, 15, 60, BT_U_G, 1.85f, "C21H30O2", BT_CL_CANNA, 1.9f, 0.20f,
      "Cannabis-Konzentrat mit oft 70 bis 90 % THC, wachs- oder glasartig (Shatter, Budder). Wird verdampft (\"dabben\"). Risiken: sehr starke Wirkung, Panik, Psychosen, Lösungsmittelreste.",
      "Cannabis concentrate, often 70 to 90 % THC, waxy or glassy (shatter, budder). Vaporised (\"dabbing\"). Risks: very strong effect, panic, psychosis, solvent residues."),
    D("Alprazolam", "Alprazolam", "Xans", 20, 4, 1.10f, 1.80f, 200, 800, BT_U_PIECE, 1.90f, "C17H13ClN4", BT_CL_DEPR, 0.9f, 0.75f,
      "Ein Benzodiazepin gegen Angst, seit 1981 auf dem Markt. Gefälschte Tabletten vom Schwarzmarkt enthalten oft andere, stärkere Stoffe. Risiken: Abhängigkeit, gefährlicher Entzug, mit Opioiden oder Alkohol tödlich.",
      "A benzodiazepine for anxiety, on the market since 1981. Fake black-market pills often contain other, stronger substances. Risks: dependence, dangerous withdrawal, deadly with opioids or alcohol."),
    D("Meskalin", "Mescaline", "Peyote", 21, 80, 1.00f, 1.85f, 10, 40, BT_U_G, 2.00f, "C11H17NO3", BT_CL_PSY, 1.0f, 0.02f,
      "Aus dem Peyote- und San-Pedro-Kaktus, seit Jahrtausenden in Amerika genutzt. 1897 von Arthur Heffter isoliert, Aldous Huxley schrieb darüber \"Die Pforten der Wahrnehmung\". Risiken: Übelkeit, Horrortrips.",
      "From the peyote and San Pedro cacti, used in the Americas for millennia. Isolated by Arthur Heffter in 1897; Aldous Huxley wrote \"The Doors of Perception\" about it. Risks: nausea, bad trips."),
    D("2C-I", "2C-I", "Smiles", 22, 65, 1.00f, 1.85f, 10, 50, BT_U_G, 2.00f, "C10H14INO2", BT_CL_PSY, 1.1f, 0.03f,
      "Shulgins Verwandter des 2C-B, nur mit Iod statt Brom (das I in der Formel). Stark visuell, lange Wirkung. Risiken: Verwechslung mit dem gefährlichen 25I-NBOMe, Herz, Unruhe.",
      "Shulgin's relative of 2C-B, with iodine instead of bromine (the I in the formula). Strongly visual, long-lasting. Risks: being confused with the dangerous 25I-NBOMe, heart, agitation."),
    D("Morphin", "Morphine", "Morph", 22, 95, 1.35f, 2.00f, 15, 60, BT_U_G, 2.15f, "C17H19NO3", BT_CL_OPIOID, 1.1f, 0.90f,
      "1804 von Friedrich Sertürner aus Opium isoliert, nach Morpheus benannt, dem Gott der Träume. Bis heute das Standard-Schmerzmittel bei schwersten Schmerzen. Risiken: Atemstillstand, Abhängigkeit.",
      "Isolated from opium by Friedrich Sertürner in 1804, named after Morpheus, god of dreams. Still the standard drug for the worst pain. Risks: stopped breathing, dependence."),
    D("PCP", "PCP", "Angel Dust", 23, 70, 1.25f, 1.95f, 15, 60, BT_U_G, 2.10f, "C17H25N", BT_CL_DISSO, 1.4f, 0.45f,
      "Phencyclidin, in den 1950ern als Narkosemittel entwickelt und wegen Delirien zurückgezogen. Berüchtigt für Unberechenbarkeit. Risiken: Psychosen, Gewalt, Unfälle, Krampfanfälle.",
      "Phencyclidine, developed as an anaesthetic in the 1950s and withdrawn because of delirium. Notorious for unpredictability. Risks: psychosis, violence, accidents, seizures."),
    D("Tilidin", "Tilidine", "Tilli", 24, 8, 1.20f, 1.95f, 100, 400, BT_U_PIECE, 2.10f, "C17H23NO2", BT_CL_OPIOID, 0.9f, 0.85f,
      "Ein Opioid-Schmerzmittel aus Deutschland (1970er), durch Deutschrap zur Straßendroge geworden. Risiken: Abhängigkeit, Atemdepression, mit Alkohol und Benzos lebensgefährlich.",
      "A German opioid painkiller (1970s) that became a street drug through German rap. Risks: dependence, depressed breathing, deadly with alcohol and benzos."),
    D("Salvia", "Salvia", "Salvia", 24, 40, 0.90f, 1.80f, 20, 80, BT_U_G, 2.00f, "C23H28O8", BT_CL_OTHER, 1.4f, 0.02f,
      "Der Wahrsagesalbei der Mazateken aus Mexiko. Salvinorin A (Formel) enthält keinen Stickstoff, ganz anders als fast alle anderen Drogen. Minuten völliger Realitätsverlust. Risiken: Stürze, Panik.",
      "Diviner's sage of the Mazatec people of Mexico. Salvinorin A (formula) has no nitrogen, unlike almost every other drug. Minutes of complete loss of reality. Risks: falls, panic."),
    D("Ayahuasca", "Ayahuasca", "Aya", 26, 15, 1.00f, 1.90f, 100, 400, BT_U_ML, 2.15f, "C13H12N2O", BT_CL_PSY, 1.2f, 0.02f,
      "Ein Sud aus dem Amazonas: die Liane liefert Harmin (Formel), das DMT erst oral wirksam macht. Schamanische Zeremonien. Risiken: Erbrechen, gefährliche Wechselwirkungen mit Medikamenten, Psychosen.",
      "A brew from the Amazon: the vine gives harmine (formula), which lets DMT act when swallowed. Shamanic ceremonies. Risks: vomiting, dangerous interactions with medicines, psychosis."),
    D("5-MeO-DMT", "5-MeO-DMT", "Kröte", 27, 160, 1.10f, 2.10f, 5, 25, BT_U_G, 2.30f, "C13H18N2O", BT_CL_PSY, 1.8f, 0.02f,
      "Ein sehr starkes Tryptamin, unter anderem im Sekret der Coloradokröte. Wirkt kurz und überwältigend. Die Kröten sind durch die Nachfrage bedroht. Risiken: Atemprobleme, Panik, Stürze.",
      "A very strong tryptamine, found among others in the venom of the Colorado River toad. Short and overwhelming. Demand threatens the toads. Risks: breathing problems, panic, falls."),
    D("Ibogain", "Ibogaine", "Iboga", 32, 180, 1.15f, 2.20f, 5, 20, BT_U_G, 2.40f, "C20H26N2O", BT_CL_OTHER, 1.6f, 0.02f,
      "Aus der Wurzel des Iboga-Strauchs (Gabun), Ritualdroge des Bwiti-Kults. Wird gegen Opioid-Abhängigkeit erforscht. Risiken: gefährliche Herzrhythmusstörungen, ein bis zwei Tage Wirkung.",
      "From the root of the iboga shrub (Gabon), ritual drug of the Bwiti religion. Researched against opioid addiction. Risks: dangerous heart rhythm problems, effects for one to two days."),
#include "drugs_v4.inc"
};
#undef D

const char *bt_strain_genes[BT_STRAINS] = {
    "Afghani \xC3\x97 Acapulco Gold \xC3\x97 Colombian Gold", "Afghani-Landrasse", "Brasil-Sativa \xC3\x97 Südindien-Indica",
    "Südostasien \xC3\x97 Jamaika \xC3\x97 Afghani", "Haze \xC3\x97 Northern Lights #5 \xC3\x97 Shiva Skunk", "Kolumbien \xC3\x97 Mexiko \xC3\x97 Thai \xC3\x97 Afghani",
    "Afghani \xC3\x97 Skunk #1", "Skunk \xC3\x97 Northern Lights \xC3\x97 Haze", "Purple Thai \xC3\x97 Haze", "Chemdawg \xC3\x97 Hindu Kush (vermutet)",
    "Chemdawg \xC3\x97 Super Skunk", "Blueberry \xC3\x97 Haze", "OG Kush \xC3\x97 unbekannte Indica", "Purple Urkle \xC3\x97 Big Bud",
    "Lemon Skunk \xC3\x97 Silver Haze", "Südafrika-Landrasse", "OG Kush \xC3\x97 Durban Poison", "Chem's Sister \xC3\x97 Sour Dubb \xC3\x97 Chocolate Diesel",
    "Triangle Kush \xC3\x97 Animal Mints", "Sunset Sherbet \xC3\x97 Thin Mint GSC",
};

const char *bt_strain_de[BT_STRAINS] = {
    "Einer der ersten stabilen Hybriden, in den 1970ern in Kalifornien von Sacred Seed gezüchtet. Stammvater unzähliger Sorten, sein Geruch gab dem \"Skunk\" den Namen.",
    "Die Legende der Indoor-Zucht aus den 1980ern, über Sensi Seeds nach Holland gekommen. Kompakt, harzig, schwer und entspannend.",
    "Holländischer Klassiker der 1990er (Green House Seeds), 1995 Cannabis-Cup-Sieger. Die weißen Harzdrüsen gaben ihr den Namen.",
    "Mehrfacher Cannabis-Cup-Sieger aus Amsterdam. Lange Blüte, hohe Pflanzen, zitronig-erdiges Aroma und ein klarer Kopf-Effekt.",
    "Benannt nach Jack Herer, dem Autor von \"The Emperor Wears No Clothes\". Holländische Sativa-dominante Sorte, in Apotheken als Medizin abgegeben.",
    "1992 von Serious Seeds gezüchtet, trotz des Namens ein entspannter Charakter. Vier Kontinente stecken in den Genen.",
    "Bekannt für riesige Erträge: die Blüten werden so schwer, dass Äste brechen. Wenig Geruch, ideal für unauffällige Zucht.",
    "Gewann 1997 bis 1999 dreimal in Folge den Cannabis Cup. Hohe Sativa mit langer Blütezeit und energiegeladenem Effekt.",
    "Durch Jimi Hendrix' Song berühmt geworden. Violette Blätter durch Anthocyane, süßlich-erdiges Aroma, kreativ.",
    "Die Westküsten-Legende der 1990er aus Florida und Los Angeles. Kiefer, Zitrone, Diesel: Ahnin vieler moderner Sorten.",
    "Entstand in New York Anfang der 1990er. Unverwechselbarer Diesel-Geruch, schnell und anregend.",
    "Aus Kalifornien, dort lange die meistverkaufte Sorte. Beerenaroma vom Blueberry-Elternteil, ausgeglichener Effekt.",
    "Aus Houston, Texas, in den 1990ern. Dichte Indica mit Kaffee- und Schokoladennoten, stark beruhigend.",
    "2003 von Ken Estes in Kalifornien. Tiefviolette Blüten, Traubenaroma, sehr entspannend.",
    "Sativa mit kräftigem Zitronenduft, Abkömmling der Haze-Familie. Aufmunternd und klar.",
    "Eine reine Landrasse aus der Hafenstadt Durban in Südafrika. Süßes Anisaroma, sehr anregend, früh reif für eine Sativa.",
    "Aus der San Francisco Bay Area, später nur noch GSC genannt. Süß, erdig, stark; ihre Nachfahren prägen die heutige Szene.",
    "Benannt nach ihrem extrem klebrigen Harz, nach einem Rechtsstreit mit dem Kleberhersteller in GG4 umbenannt. Mehrfacher Cup-Sieger.",
    "Auch Pink Cookies genannt. Süß wie Vanille, sehr dicht und harzig, kräftige Wirkung.",
    "Von der Cookie Fam aus der Bay Area. Cremig-süßes Dessert-Aroma, bunte Blüten, ausgewogen.",
};

const char *bt_strain_en[BT_STRAINS] = {
    "One of the first stable hybrids, bred in 1970s California by Sacred Seed. Ancestor of countless strains; its smell named \"skunk\".",
    "The legend of 1980s indoor growing, brought to Holland by Sensi Seeds. Compact, resinous, heavy and relaxing.",
    "Dutch classic of the 1990s (Green House Seeds), 1995 Cannabis Cup winner. Named for its white resin glands.",
    "Several times Cannabis Cup winner from Amsterdam. Long flowering, tall plants, lemony-earthy aroma and a clear head effect.",
    "Named after Jack Herer, author of \"The Emperor Wears No Clothes\". Dutch sativa-leaning strain, dispensed by pharmacies as medicine.",
    "Bred by Serious Seeds in 1992, relaxed despite the name. Four continents in its genes.",
    "Known for huge yields: the buds grow so heavy that branches break. Little smell, good for growing unnoticed.",
    "Won the Cannabis Cup three years running, 1997 to 1999. Tall sativa with a long flowering time and an energetic effect.",
    "Made famous by Jimi Hendrix's song. Purple leaves from anthocyanins, sweet-earthy aroma, creative.",
    "The West Coast legend of the 1990s from Florida and Los Angeles. Pine, lemon, diesel: ancestor of many modern strains.",
    "Born in New York in the early 1990s. Unmistakable diesel smell, fast and uplifting.",
    "From California, long the best-selling strain there. Berry aroma from its Blueberry parent, a balanced effect.",
    "From Houston, Texas, in the 1990s. Dense indica with coffee and chocolate notes, strongly calming.",
    "Bred by Ken Estes in California in 2003. Deep purple buds, grape aroma, very relaxing.",
    "Sativa with a strong lemon scent, from the Haze family. Cheerful and clear.",
    "A pure landrace from the port city of Durban in South Africa. Sweet anise aroma, very uplifting, early for a sativa.",
    "From the San Francisco Bay Area, later just called GSC. Sweet, earthy, strong; its offspring shape today's scene.",
    "Named for its extremely sticky resin, renamed GG4 after a lawsuit by the glue maker. Several times Cup winner.",
    "Also called Pink Cookies. Sweet like vanilla, very dense and resinous, a strong effect.",
    "By the Cookie Fam from the Bay Area. Creamy-sweet dessert aroma, colourful buds, balanced.",
};

/* ------------------------------------------------------------------ formulas */

static int element_of(const char *s, int *len) {
    for (int k = 0; k < BT_CHEMS; ++k) {
        size_t n = strlen(bt_chems[k].sym);
        if (!strncmp(s, bt_chems[k].sym, n) && !(n == 1 && s[1] >= 'a' && s[1] <= 'z')) {
            *len = (int)n;
            return k;
        }
    }
    *len = 1;
    return -1;
}

int bt_formula_count(const char *f, int counts[BT_CHEMS]) {
    for (int k = 0; k < BT_CHEMS; ++k) counts[k] = 0;
    int all = 0;
    while (f && *f) {
        int len, k = element_of(f, &len);
        f += len;
        int n = 0;
        while (*f >= '0' && *f <= '9') n = n * 10 + (*f++ - '0');
        if (!n) n = 1;
        if (k >= 0) counts[k] += n, all += n;
    }
    return all;
}

void bt_formula_pretty(const char *f, char *out, size_t size) {
    size_t n = 0;
    if (!size) return;
    for (; f && *f && n + 4 < size; ++f) {
        if (*f >= '0' && *f <= '9') { /* U+2080.. */
            out[n++] = (char)0xE2, out[n++] = (char)0x82, out[n++] = (char)(0x80 + (*f - '0'));
        } else out[n++] = *f;
    }
    out[n] = 0;
}

/* ------------------------------------------------------------------ recipes from the formulas */

BtRecipe bt_recipes[BT_RECIPES];
static int recipe_of[BT_DRUGS];
static int setup_done;

void bt_chem_setup(void) {
    if (setup_done) return;
    setup_done = 1;
    bt_strains_setup(); /* 4.0: the bred strains */
    int r = 0;
    for (int d = 0; d < BT_DRUGS; ++d) {
        recipe_of[d] = -1;
        if (d <= BT_HYBRID) continue; /* the plain cannabis comes from the farms */
        int counts[BT_CHEMS];
        bt_formula_count(bt_drugs[d].formula, counts);
        BtRecipe *rc = &bt_recipes[r];
        rc->product = d;
        int lv = bt_drugs[d].level;
        rc->tier = lv < 8 ? 1 : lv < 15 ? 2 : lv < 24 ? 3 : 4;
        long long cost = 0;
        for (int k = 0; k < BT_CHEMS; ++k) {
            rc->need[k] = (unsigned char)(counts[k] > 255 ? 255 : counts[k]);
            cost += (long long)counts[k] * bt_chems[k].cost;
        }
        /* what a step makes: the atoms' price times a margin that grows with the lab, in the drug's units */
        float margin = 3.0f + 0.5f * (float)rc->tier;
        int out = (int)((float)cost * margin / (float)(bt_drugs[d].value > 0 ? bt_drugs[d].value : 1));
        if (out < 5) out = 5;
        rc->out = out >= 1000 ? out / 50 * 50 : out >= 100 ? out / 10 * 10 : out;
        rc->secs = 240 + 12 * (lv < 60 ? lv : 60) + (lv > 60 ? (lv - 60) / 4 : 0); /* 4.0: levels up to 1000 */
        recipe_of[d] = r++;
    }
}

int bt_recipe_of(int product) {
    bt_chem_setup();
    return product >= 0 && product < BT_DRUGS ? recipe_of[product] : -1;
}

int bt_product_unit(int product) { return product >= 0 && product < BT_DRUGS ? bt_drugs[product].unit : BT_U_G; }

const char *bt_unit_name(const BtCore *c, int unit, int many) {
    switch (unit) {
    case BT_U_TRIP: return many ? "Trips" : "Trip";
    case BT_U_PIECE: return many ? T(c, "Stück", "pcs") : T(c, "Stück", "pc");
    case BT_U_ML: return "ml";
    default: return "g";
    }
}

const char *bt_class_name(const BtCore *c, int cls) {
    static const char *const de[BT_CLASSES] = {"Cannabinoid", "Stimulans", "Empathogen", "Psychedelikum", "Dissoziativum", "Opioid", "Dämpfend",
                                               "Genussmittel", "Sonderfall"};
    static const char *const en[BT_CLASSES] = {"Cannabinoid", "Stimulant", "Empathogen", "Psychedelic", "Dissociative", "Opioid", "Depressant",
                                               "Mild", "Odd one"};
    return cls >= 0 && cls < BT_CLASSES ? (c->german ? de[cls] : en[cls]) : "?";
}
