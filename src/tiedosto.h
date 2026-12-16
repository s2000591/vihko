#pragma once
// Tiedoston luku ja kirjoitus niin, että merkistö ja rivinvaihdot säilyvät.

#include <QByteArray>
#include <QString>

struct TiedostonMuoto {
    enum Merkisto { Utf8, Utf8Bom, Ansi };   // Ansi = Windowsin oma koodisivu (vanha Notepad)
    Merkisto merkisto = Utf8;
    bool crlf = true;                        // uusi tiedosto: Windowsin rivinvaihdot
};

// Purkaa tiedoston sisällön tekstiksi (\n-rivinvaihdot) ja kertoo muodon.
QString puraTiedosto(const QByteArray &data, TiedostonMuoto &muoto);

// Koodaa tekstin takaisin samaan muotoon.
QByteArray koodaaTiedosto(const QString &teksti, const TiedostonMuoto &muoto);
