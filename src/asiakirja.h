#pragma once
// Välilehden asiakirja: editori + tiedoston polku ja muoto.

#include "editori.h"
#include "tiedosto.h"

#include <QTimer>

class Asiakirja : public Editori {
    Q_OBJECT
public:
    using Editori::Editori;
    QString polku;           // tyhjä = nimetön
    TiedostonMuoto muoto;
    QTimer tallennusAjastin;   // automaattitallennus kirjoitustauon jälkeen (v0.4.0)

    bool tyhjaNimeton() const { return polku.isEmpty() && !document()->isModified() && document()->isEmpty(); }
};
