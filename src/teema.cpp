#include "teema.h"

#include <QSettings>

namespace {
QColor c(const char *hex) { return QColor(QLatin1String(hex)); }

Teema vaalea()
{
    Teema t;
    t.tunnus = QStringLiteral("vaalea");
    t.nimi = QStringLiteral("Vaalea");
    t.tausta = c("#fdfdfb"); t.teksti = c("#22262b"); t.valinta = c("#cfe3ff"); t.valinnanTeksti = c("#22262b");
    t.kursorinVari = c("#22262b"); t.paneeli = c("#f1f1ed"); t.paneelinTeksti = c("#22262b"); t.hehkunVari = c("#2b6cb0");
    t.otsikko1 = c("#1c4fa0"); t.otsikko2 = c("#2b6cb0"); t.otsikko3 = c("#3d7fbf"); t.otsikonMerkki = c("#9db4d6");
    t.listamerkki = c("#c05621"); t.tehtava = c("#2f855a"); t.tehty = c("#9aa0a6"); t.tagi = c("#a86b0c");
    t.paivays = c("#6b46c1"); t.linkki = c("#2b6cb0"); t.lainaus = c("#5f6b7a"); t.kommentti = c("#9aa0a6");
    t.huomio = c("#c53030"); t.koodi = c("#4a5568"); t.koodinTausta = c("#f0f1f3"); t.merkinta = c("#b8bec6");
    t.erotin = c("#cbd5e0");
    t.hakuosuma = c("#ffe98a");
    return t;
}

// Pumin musta 80-luvun pääte.
Teema amber()
{
    Teema t;
    t.tunnus = QStringLiteral("amber");
    t.nimi = QStringLiteral("Amber-pääte");
    t.kursori = Teema::Lohko;
    t.hehku = true;
    t.tausta = c("#0b0906"); t.teksti = c("#e8a33a"); t.valinta = c("#5a3d08"); t.valinnanTeksti = c("#ffd890");
    t.kursorinVari = c("#ffb000"); t.paneeli = c("#120e08"); t.paneelinTeksti = c("#e0a040"); t.hehkunVari = c("#ffb000");
    t.otsikko1 = c("#ffd060"); t.otsikko2 = c("#ffc040"); t.otsikko3 = c("#f5ae30"); t.otsikonMerkki = c("#7a5510");
    t.listamerkki = c("#ffd27a"); t.tehtava = c("#ffc94a"); t.tehty = c("#6e5426"); t.tagi = c("#ffe08a");
    t.paivays = c("#f0b860"); t.linkki = c("#ffd27a"); t.lainaus = c("#b88a3a"); t.kommentti = c("#7d6030");
    t.huomio = c("#fff0b0"); t.koodi = c("#d99a30"); t.koodinTausta = c("#1a1409"); t.merkinta = c("#5e4515");
    t.erotin = c("#6b4c12");
    t.hakuosuma = c("#4d3300");
    return t;
}

Teema neon()
{
    Teema t;
    t.tunnus = QStringLiteral("neon");
    t.nimi = QStringLiteral("80-luvun neon");
    t.hehku = true;
    t.tausta = c("#140a24"); t.teksti = c("#e6dcff"); t.valinta = c("#4a1f6e"); t.valinnanTeksti = c("#ffffff");
    t.kursorinVari = c("#2de2e6"); t.paneeli = c("#0f0720"); t.paneelinTeksti = c("#d9c8ff"); t.hehkunVari = c("#ff3fa4");
    t.otsikko1 = c("#ff3fa4"); t.otsikko2 = c("#2de2e6"); t.otsikko3 = c("#f6e05e"); t.otsikonMerkki = c("#6d3a7e");
    t.listamerkki = c("#ff8bd1"); t.tehtava = c("#2de2e6"); t.tehty = c("#6a5a8a"); t.tagi = c("#f9c80e");
    t.paivays = c("#9d7bff"); t.linkki = c("#2de2e6"); t.lainaus = c("#a99bd0"); t.kommentti = c("#6f5f95");
    t.huomio = c("#ff2a6d"); t.koodi = c("#b8f5ff"); t.koodinTausta = c("#1e1236"); t.merkinta = c("#5d4a85");
    t.erotin = c("#ff3fa4");
    t.hakuosuma = c("#6b1f73");
    return t;
}

// CGA:n 16 väriä: musta tausta, sininen sivupalkki ja koodilohko kuin DOS-ohjelmissa.
Teema cga()
{
    Teema t;
    t.tunnus = QStringLiteral("cga");
    t.nimi = QStringLiteral("CGA");
    t.kursori = Teema::Lohko;
    t.tausta = c("#000000"); t.teksti = c("#ffffff"); t.valinta = c("#aa00aa"); t.valinnanTeksti = c("#ffffff");
    t.kursorinVari = c("#55ffff"); t.paneeli = c("#0000aa"); t.paneelinTeksti = c("#ffffff"); t.hehkunVari = c("#55ffff");
    t.otsikko1 = c("#ff55ff"); t.otsikko2 = c("#55ffff"); t.otsikko3 = c("#ffff55"); t.otsikonMerkki = c("#aa00aa");
    t.listamerkki = c("#ff55ff"); t.tehtava = c("#55ff55"); t.tehty = c("#555555"); t.tagi = c("#ffff55");
    t.paivays = c("#55ffff"); t.linkki = c("#55ffff"); t.lainaus = c("#aaaaaa"); t.kommentti = c("#00aaaa");
    t.huomio = c("#ff5555"); t.koodi = c("#ffffff"); t.koodinTausta = c("#0000aa"); t.merkinta = c("#aa00aa");
    t.erotin = c("#55ffff");
    t.hakuosuma = c("#aa5500");
    return t;
}

// Grillikioski yöllä: asfaltti, loisteputki, neonkyltti ja lisukkeet. Leipäteksti rauhallisena,
// neon vain otsikoissa, reunoissa ja kursorissa.
Teema nakkikioski()
{
    Teema t;
    t.tunnus = QStringLiteral("nakkikioski");
    t.nimi = QStringLiteral("Nakkikioski");
    t.kursori = Teema::Nakki;
    t.hehku = true;
    t.tallentamaton = QStringLiteral("♨");
    t.tausta = c("#10131c"); t.teksti = c("#dfe4e8"); t.valinta = c("#7a6000"); t.valinnanTeksti = c("#fff6d0");
    t.kursorinVari = c("#d9604a"); t.paneeli = c("#0b0e15"); t.paneelinTeksti = c("#d0d6dc"); t.hehkunVari = c("#ff4a3d");
    t.otsikko1 = c("#ff4a3d"); t.otsikko2 = c("#ffd23f"); t.otsikko3 = c("#ff8a3d"); t.otsikonMerkki = c("#6a3a3a");
    t.listamerkki = c("#ffd23f"); t.tehtava = c("#7cc35b"); t.tehty = c("#5a6470"); t.tagi = c("#e3b505");
    t.paivays = c("#9fb3c8"); t.linkki = c("#ffd23f"); t.lainaus = c("#a8b0b8"); t.kommentti = c("#9a7450");
    t.huomio = c("#e8321f"); t.koodi = c("#c8d0d8"); t.koodinTausta = c("#1a1f2b"); t.merkinta = c("#4a5263");
    t.erotin = c("#c9a227");
    t.hakuosuma = c("#9c1d12");
    return t;
}

Teema &nykyinen()
{
    static Teema t = vaalea();
    return t;
}
} // namespace

const QList<Rooli> &roolit()
{
    static const QList<Rooli> r{
        {"tausta", "Tausta", &Teema::tausta},
        {"teksti", "Teksti", &Teema::teksti},
        {"valinta", "Valinta", &Teema::valinta},
        {"valinnanTeksti", "Valittu teksti", &Teema::valinnanTeksti},
        {"kursori", "Kursori", &Teema::kursorinVari},
        {"paneeli", "Sivupalkki ja valikot", &Teema::paneeli},
        {"paneelinTeksti", "Sivupalkin teksti", &Teema::paneelinTeksti},
        {"hehku", "Hehkuvat reunat", &Teema::hehkunVari},
        {"otsikko1", "Otsikko 1", &Teema::otsikko1},
        {"otsikko2", "Otsikko 2", &Teema::otsikko2},
        {"otsikko3", "Otsikko 3", &Teema::otsikko3},
        {"otsikonMerkki", "Otsikon risuaidat", &Teema::otsikonMerkki},
        {"listamerkki", "Listamerkki", &Teema::listamerkki},
        {"tehtava", "Tehtävä", &Teema::tehtava},
        {"tehty", "Tehty tehtävä", &Teema::tehty},
        {"tagi", "Tagi", &Teema::tagi},
        {"paivays", "Päivämäärä", &Teema::paivays},
        {"linkki", "Linkki", &Teema::linkki},
        {"lainaus", "Sivuhuomio", &Teema::lainaus},
        {"kommentti", "Kommentti", &Teema::kommentti},
        {"huomio", "TODO ja !!", &Teema::huomio},
        {"koodi", "Koodi", &Teema::koodi},
        {"koodinTausta", "Koodin tausta", &Teema::koodinTausta},
        {"merkinta", "Merkit (** _ ```)", &Teema::merkinta},
        {"erotin", "Erotinviiva", &Teema::erotin},
        {"hakuosuma", "Hakuosumat", &Teema::hakuosuma},
    };
    return r;
}

const QList<Teema> &valmiitTeemat()
{
    static const QList<Teema> t{vaalea(), amber(), neon(), cga(), nakkikioski()};
    return t;
}

const Teema &teema() { return nykyinen(); }

void asetaTeema(const Teema &t) { nykyinen() = t; }

Teema lataaTeema(const QString &tunnus)
{
    Teema t = valmiitTeemat().first();
    for (const Teema &v : valmiitTeemat())
        if (v.tunnus == tunnus)
            t = v;
    QSettings s;
    s.beginGroup(QStringLiteral("varit/") + t.tunnus);
    for (const Rooli &r : roolit()) {
        const QColor v(s.value(QLatin1String(r.tunnus)).toString());
        if (v.isValid())
            t.*r.kentta = v;
    }
    return t;
}

QPalette sovelluksenPaletti(const Teema &t)
{
    const bool tumma = t.paneeli.lightness() < 128;
    QPalette p;
    p.setColor(QPalette::Window, t.paneeli);
    p.setColor(QPalette::WindowText, t.paneelinTeksti);
    p.setColor(QPalette::Base, t.tausta);
    p.setColor(QPalette::AlternateBase, tumma ? t.paneeli.lighter(130) : t.paneeli.darker(104));
    p.setColor(QPalette::Text, t.teksti);
    p.setColor(QPalette::Button, tumma ? t.paneeli.lighter(140) : t.paneeli);
    p.setColor(QPalette::ButtonText, t.paneelinTeksti);
    p.setColor(QPalette::Highlight, t.valinta);
    p.setColor(QPalette::HighlightedText, t.valinnanTeksti);
    p.setColor(QPalette::ToolTipBase, t.paneeli);
    p.setColor(QPalette::ToolTipText, t.paneelinTeksti);
    p.setColor(QPalette::PlaceholderText, t.kommentti);
    p.setColor(QPalette::Link, t.linkki);
    p.setColor(QPalette::BrightText, t.huomio);
    p.setColor(QPalette::Light, tumma ? t.paneeli.lighter(200) : QColor(Qt::white));
    p.setColor(QPalette::Midlight, tumma ? t.paneeli.lighter(160) : t.paneeli.darker(110));
    p.setColor(QPalette::Mid, tumma ? t.paneeli.lighter(220) : t.paneeli.darker(140));
    p.setColor(QPalette::Dark, tumma ? t.paneeli.darker(150) : t.paneeli.darker(170));
    p.setColor(QPalette::Shadow, Qt::black);
    p.setColor(QPalette::Disabled, QPalette::Text, t.kommentti);
    p.setColor(QPalette::Disabled, QPalette::WindowText, t.kommentti);
    p.setColor(QPalette::Disabled, QPalette::ButtonText, t.kommentti);
    return p;
}
