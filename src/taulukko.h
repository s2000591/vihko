#pragma once
// Elastiset tabulaattorit (docs/vihko-formaatti.txt, "Taulukot").

#include <QList>
#include <QString>
#include <QStringList>

#include <functional>

// Onko rivi taulukon rivi: tekstin jälkeen (ei vain rivin alussa) on tabi.
bool onTaulukkoRivi(const QString &rivi);

// Sarakkeiden alkukohdat taulukon riveille. `sisalto` = rivin teksti ilman alun tabeja.
// Palauttaa tabikohdat suhteessa sisällön alkuun: tulos[k] = sarakkeen k+1 alku.
// Sarakkeen leveys = sen pisin solu niillä riveillä, joilla solun perässä on tabi, plus rako.
QList<qreal> sarakkeidenAlut(const QStringList &sisalto, const std::function<qreal(const QString &)> &leveys,
                             qreal rako);
