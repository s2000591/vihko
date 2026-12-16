#pragma once

#include <QMainWindow>

class Asiakirja;
class Hehkukehys;
class Sivupalkki;
class QActionGroup;
class QSplitter;
class QTabWidget;

class Paaikkuna : public QMainWindow {
    Q_OBJECT
public:
    explicit Paaikkuna(QWidget *parent = nullptr);
    bool avaa(const QString &polku);   // uuteen välilehteen (tai jo auki olevaan)
    void palautaIstunto();             // edellisellä kerralla auki olleet tiedostot
    void asetaTeemaTunnuksella(const QString &tunnus);

protected:
    void closeEvent(QCloseEvent *e) override;
    bool eventFilter(QObject *o, QEvent *e) override;

private:
    Asiakirja *nykyinen() const;
    Asiakirja *uusiValilehti();
    QList<Asiakirja *> asiakirjat() const;
    void avaaDialogi();
    bool tallenna(Asiakirja *a);
    bool tallennaNimella(Asiakirja *a);
    bool kirjoita(Asiakirja *a, const QString &polku);
    bool saakoHylata(Asiakirja *a);   // kysyy tallentamattomista muutoksista
    bool suljeValilehti(int i);
    void paivitaNimet();
    void asetaFontti(const QFont &f);
    void valitseFontti();
    void muokkaaVareja();
    void sovellaTeema();

    QTabWidget *valilehdet_;
    Sivupalkki *sivupalkki_;
    Hehkukehys *editorinKehys_;
    Hehkukehys *palkinKehys_;
    QSplitter *jako_;
    QActionGroup *teemaValinnat_;
    QFont fontti_;
    int tabinLeveys_ = 4;
};
