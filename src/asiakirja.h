#pragma once
// Välilehden asiakirja: editori + tiedoston polku ja muoto.

#include "editori.h"
#include "tiedosto.h"

class Asiakirja : public Editori {
    Q_OBJECT
public:
    using Editori::Editori;
    QString polku;           // tyhjä = nimetön
    TiedostonMuoto muoto;

    bool tyhjaNimeton() const { return polku.isEmpty() && !document()->isModified() && document()->isEmpty(); }
};
