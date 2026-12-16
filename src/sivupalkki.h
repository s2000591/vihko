#pragma once
// Sivupalkki: tiedoston otsikot (klikkaus siirtyy kohtaan) ja merkintäopas.

#include <QTabWidget>
#include <QTimer>

class Editori;
class QTreeWidget;

class Sivupalkki : public QTabWidget {
    Q_OBJECT
public:
    Sivupalkki(Editori *editori, QWidget *parent = nullptr);
    void asetaFontti(const QFont &f);
    void paivitaOtsikot();

private:
    Editori *editori_;
    QTreeWidget *otsikot_;
    Editori *opas_;
    QTimer ajastin_;
};
