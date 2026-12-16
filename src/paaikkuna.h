#pragma once

#include "tiedosto.h"

#include <QMainWindow>

class Editori;

class Paaikkuna : public QMainWindow {
    Q_OBJECT
public:
    explicit Paaikkuna(QWidget *parent = nullptr);
    bool avaa(const QString &polku);

protected:
    void closeEvent(QCloseEvent *e) override;

private:
    void uusi();
    void avaaDialogi();
    bool tallenna();
    bool tallennaNimella();
    bool kirjoita(const QString &polku);
    bool saakoHylata();   // kysyy tallentamattomista muutoksista
    void paivitaOtsikko();

    Editori *editori_;
    QString polku_;
    TiedostonMuoto muoto_;
};
