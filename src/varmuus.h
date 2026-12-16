#pragma once
// Varmuuskopiot (v0.4.0, docs/varmuuskopiot.md). Jokaisesta tallennuksesta ja tiedoston
// avaamisesta jää kopio Vihkon datakansioon, ei muistiinpanojen viereen:
//   <datakansio>/varmuus/<tiiviste polusta>/20261216-215503-120.txt   (tiedoston tavut sellaisenaan)
//   <datakansio>/varmuus/<tiiviste polusta>/tiedosto.txt              (alkuperäinen polku)
// Karsinta: viimeiset 2 tuntia 5 minuutin, päivä tunnin ja 30 päivää päivän välein. Kustakin
// jaksosta säilyy VANHIN kopio: jos tiedoston sotkee heti avaamisen jälkeen, automaattitallennus
// ei korvaa avaushetken versiota.

#include <QByteArray>
#include <QDateTime>
#include <QList>
#include <QString>

struct Versio {
    QString polku;   // kopion polku
    QDateTime aika;
    qint64 koko = 0;
};

class Varmuus {
public:
    explicit Varmuus(const QString &juuri = oletusKansio());
    static QString oletusKansio();

    QString kansio(const QString &tiedosto) const;
    // Tallentaa kopion (ei, jos sisältö on sama kuin uusimmassa) ja karsii vanhat.
    bool tallenna(const QString &tiedosto, const QByteArray &sisalto,
                  const QDateTime &nyt = QDateTime::currentDateTime());
    QList<Versio> versiot(const QString &tiedosto) const;   // uusin ensin
    void karsi(const QString &tiedosto, const QDateTime &nyt = QDateTime::currentDateTime());

private:
    QString juuri_;
};
