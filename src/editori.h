#pragma once
// Vihkon tekstikenttä: tavallinen teksti, korostus, rivitys sisennyksen kohdalta, elastiset tabit.

#include <QElapsedTimer>
#include <QSet>
#include <QTimer>
#include <QTextEdit>
#include <QTextOption>

class Korostin;
class QTextBlock;

class Editori : public QTextEdit {
    Q_OBJECT
public:
    explicit Editori(QWidget *parent = nullptr);

    void asetaTabinLeveys(int merkkeja);   // yhden tabin leveys merkkeinä (oletus 4)
    int tabinLeveys() const { return tabinLeveys_; }

    void asetaTeksti(const QString &teksti);   // tyhjentää kumoamishistorian
    QString teksti() const;                    // tarkalleen tiedoston sisältö (\n-rivinvaihdot)

    void kumoa();          // Ctrl+Z: ohittaa pelkät muotoiluaskeleet
    void teeUudelleen();   // Ctrl+Y / Ctrl+Shift+Z

    // Muokkauskomennot valituille riveille (tai kursorin riville), kukin yksi kumoamisaskel.
    void asetaOtsikko(int taso);       // Ctrl+1/2/3, 0 = poista otsikko
    void vaihdaTehtava();              // Ctrl+Enter: [ ] <-> [x], lisää laatikon jos ei ole
    void isotTavallisiksi();           // ISOT KIRJAIMET -> Isot kirjaimet
    void sisennaRivit(bool lisaa);     // Tab / Shift+Tab

    void siirryLohkoon(int lohko);     // sivupalkin otsikosta

    void paivitaTeema();               // värit ja kursori nykyisestä teemasta
    // Kuvakaappauksia varten: kursori näkyy ilman fokusta, ja nakin paistoaste (0–1) kiinteä.
    void asetaKuvausTila(bool paalla, qreal paistoaste = 0);

signals:
    void tiedostotPudotettu(const QStringList &polut);

protected:
    void insertFromMimeData(const QMimeData *source) override;   // liitetään aina tekstinä
    bool canInsertFromMimeData(const QMimeData *source) const override;
    void changeEvent(QEvent *e) override;
    void keyPressEvent(QKeyEvent *e) override;
    void contextMenuEvent(QContextMenuEvent *e) override;
    void paintEvent(QPaintEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void focusInEvent(QFocusEvent *e) override;
    void focusOutEvent(QFocusEvent *e) override;

private:
    void sisennaKaikki();
    bool muotoile(const QTextBlock &lohko, const QList<QTextOption::Tab> &tabit);
    bool muotoileAlue(QTextBlock alku, QTextBlock loppu);
    void sisaltoMuuttui(int kohta, int poistettu, int lisatty);
    void kasitteleLiat();
    void enter();
    qreal tabinLeveysPx() const;
    QList<QTextBlock> valitutLohkot() const;
    template <typename F> void muokkaaRiveja(F muutos);
    void piirraKursori(QPainter &p);
    void kursoriLiikkui();
    void kursoriTikitys();

    Korostin *korostin_;
    int tabinLeveys_ = 4;
    bool kaynnissa_ = false;       // estää omien muotoilumuutosten kierteen
    QSet<int> muotoiluAskeleet_;   // kumoamishistorian askeleet, joissa on vain muotoilua
    int likaAlku_ = -1;            // muotoiltava alue (merkkipaikat), -1 = ei mitään
    int likaLoppu_ = -1;

    // Oma kursori (viiva, lohko tai nakki): Qt:n oma kursori on piilotettu (leveys 0).
    QTimer kursoriAjastin_;
    QElapsedTimer paikallaan_;     // nakki kärähtää, kun kursori seisoo
    QElapsedTimer kello_;          // tirinän vaihe
    QRect kursorinAlue_;           // viimeksi piirretty alue (päivitystä varten)
    bool kursoriNakyy_ = true;     // vilkkuminen
    bool kuvaus_ = false;
    qreal kuvausPaisto_ = 0;
};
