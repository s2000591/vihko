#pragma once
// Etsi ja korvaa -palkki editorin alareunassa (Ctrl+F, Ctrl+H, v0.3.0).

#include "editori.h"

#include <QPointer>
#include <QTimer>
#include <QWidget>

class QCheckBox;
class QLabel;
class QLineEdit;
class QPushButton;

class Hakupalkki : public QWidget {
    Q_OBJECT
public:
    explicit Hakupalkki(QWidget *parent = nullptr);
    void avaa(Editori *e, bool korvaus);   // valinta (yksi rivi) haettavaksi
    void sulje();
    void asetaEditori(Editori *e);         // välilehti vaihtui
    void seuraava(bool taakse = false);    // F3 / Shift+F3
    Haku haku() const;

protected:
    bool eventFilter(QObject *o, QEvent *e) override;

private:
    void paivita();          // korostus ja laskuri
    void kirjoitettu();      // haettava muuttui: osuma heti
    void korvaa();
    void korvaaKaikki();

    QPointer<Editori> editori_;
    QMetaObject::Connection kytkenta_;
    QLineEdit *etsi_;
    QLineEdit *korvaus_;
    QCheckBox *isot_;
    QCheckBox *sana_;
    QLabel *laskuri_;
    QWidget *korvausRivi_;
    QTimer ajastin_;
};
