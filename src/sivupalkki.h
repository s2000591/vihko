#pragma once
// Sivupalkki: tiedoston otsikot (klikkaus siirtyy kohtaan) ja merkintäopas.

#include <QPointer>
#include <QTabWidget>
#include <QTimer>

class Editori;
class QTreeWidget;

class Sivupalkki : public QTabWidget {
    Q_OBJECT
public:
    explicit Sivupalkki(QWidget *parent = nullptr);
    void asetaEditori(Editori *editori);   // otsikot seuraavat valittua välilehteä
    void asetaFontti(const QFont &f);
    void paivitaOtsikot();
    Editori *opas() const { return opas_; }

private:
    QPointer<Editori> editori_;
    QMetaObject::Connection kytkenta_;
    QTreeWidget *otsikot_;
    Editori *opas_;
    QTimer ajastin_;
};
