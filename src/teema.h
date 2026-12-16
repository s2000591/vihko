#pragma once
// Teemat Pumin tapaan: jokaisella merkintätyypillä on roolivärinsä, ja käyttäjä voi vaihtaa
// jokaisen värin itse (asetuksiin teemakohtaisesti). docs/suunnitelma.md, "Teemat".

#include <QColor>
#include <QList>
#include <QPalette>
#include <QString>

struct Teema {
    enum Kursori { Viiva, Lohko, Nakki };

    QString tunnus;   // asetuksissa
    QString nimi;     // valikossa
    Kursori kursori = Viiva;
    bool hehku = false;                 // hehkuvat reunat paneelien ympärillä
    QString tallentamaton = QStringLiteral("●");   // merkki välilehdessä ja otsikossa

    QColor tausta, teksti, valinta, valinnanTeksti, kursorinVari;
    QColor paneeli, paneelinTeksti, hehkunVari;
    QColor otsikko1, otsikko2, otsikko3, otsikonMerkki;
    QColor listamerkki, tehtava, tehty, tagi, paivays, linkki;
    QColor lainaus, kommentti, huomio, koodi, koodinTausta, merkinta, erotin;
    QColor hakuosuma;   // hakutulosten tausta (v0.3.0)
};

// Roolit värien muokkausta varten.
struct Rooli {
    const char *tunnus;
    const char *nimi;
    QColor Teema::*kentta;
};
const QList<Rooli> &roolit();

const QList<Teema> &valmiitTeemat();
const Teema &teema();                       // nykyinen (käyttäjän värimuutokset mukana)
void asetaTeema(const Teema &t);
Teema lataaTeema(const QString &tunnus);    // valmis teema + käyttäjän tallentamat värit
QPalette sovelluksenPaletti(const Teema &t);
