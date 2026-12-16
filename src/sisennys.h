#pragma once
// Rivin riippuvan sisennyksen laskenta (docs/vihko-formaatti.txt, "Sisennys ja pitkät rivit").
// Puhdas logiikka ilman Qt-widgettejä, jotta sitä voi testata erikseen.

#include <QString>

struct Sisennys {
    int tabit = 0;      // rivin alun tabien määrä (vain tabit ovat sisennystä)
    QString merkki;     // listamerkki välilyönteineen, esim. "- ", "12. ", "- [ ] ", "> "
};

// Palauttaa rivin sisennyksen: alun tabit ja mahdollinen listamerkki niiden jälkeen.
Sisennys laskeSisennys(const QString &rivi);
