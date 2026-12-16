#pragma once
// Vihkon tekstikenttä: tavallinen teksti, korostus, rivitys sisennyksen kohdalta, elastiset tabit.

#include <QElapsedTimer>
#include <QHash>
#include <QSet>
#include <QTimer>
#include <QTextEdit>
#include <QTextOption>

class Korostin;
class QTextBlock;

// Haun ehdot (v0.3.0).
struct Haku {
    QString teksti;
    bool isot = false;       // isot ja pienet kirjaimet erotellaan
    bool kokoSana = false;   // vain kokonaiset sanat
};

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
    // Rivikomennot (v0.4.0), kukin yksi kumoamisaskel.
    void siirraRiveja(bool ylos);      // Alt+↑ / Alt+↓
    void monistaRivit();               // Ctrl+D
    void poistaRivit();                // Ctrl+Shift+K
    void lisaaPaivays(bool kello);     // F5: 16.12.2026, Shift+F5: 16.12.2026 21.55
    void korvaaKaikkiTeksti(const QString &uusi);   // aiemman version palautus (kumottavissa)

    void siirryLohkoon(int lohko);     // sivupalkin otsikosta
    void siirryRiville(int rivi);      // Ctrl+G, rivit alkavat 1:stä (tiedoston rivit, ei rivitys)

    // --- Haku (v0.3.0) ---
    // Etsii seuraavan (tai edellisen) osuman valinnasta eteenpäin ja valitsee sen; kiertää
    // tiedoston loppuun tultaessa alkuun. nykyisesta: osuma saa alkaa valinnan alusta
    // (kirjoittaessa haettavaa). Taitetun osion osuma avaa osion.
    bool etsi(const Haku &h, bool taakse = false, bool nykyisesta = false);
    bool korvaa(const Haku &h, const QString &uusi);        // valittu osuma, sitten seuraava
    int korvaaKaikki(const Haku &h, const QString &uusi);   // yksi kumoamisaskel
    QList<QTextCursor> osumat(const Haku &h) const;
    int valitunOsumanNumero(const Haku &h) const;          // 1…, 0 = valinta ei ole osuma
    void korostaOsumat(const Haku &h);                      // tyhjä haku poistaa korostuksen

    // --- Osion taittaminen (v0.3.0, vain näytössä) ---
    void vaihdaTaitto(int lohko = -1);   // otsikko lohkossa tai sen yläpuolella (-1 = kursori)
    void taitaKaikki(bool kiinni);
    bool onkoTaitettuja() const;
    bool onTaitettu(int lohko) const;

    // Zoomaus (Ctrl++ / Ctrl+-): fontin vaihto niin, että kumoamishistoria säilyy.
    void asetaZoomFontti(const QFont &f);

    void paivitaTeema();               // värit ja kursori nykyisestä teemasta
    // Kuvakaappauksia varten: kursori näkyy ilman fokusta, ja nakin paistoaste (0–1) kiinteä.
    void asetaKuvausTila(bool paalla, qreal paistoaste = 0);

signals:
    void tiedostotPudotettu(const QStringList &polut);
    void zoomausPyynto(int askelia);   // Ctrl+rulla

protected:
    void insertFromMimeData(const QMimeData *source) override;   // liitetään aina tekstinä
    bool canInsertFromMimeData(const QMimeData *source) const override;
    void changeEvent(QEvent *e) override;
    void keyPressEvent(QKeyEvent *e) override;
    void contextMenuEvent(QContextMenuEvent *e) override;
    void paintEvent(QPaintEvent *e) override;
    void mouseReleaseEvent(QMouseEvent *e) override;
    void mouseMoveEvent(QMouseEvent *e) override;
    void mousePressEvent(QMouseEvent *e) override;
    void wheelEvent(QWheelEvent *e) override;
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
    void kursoriSiirtyi();                     // ohittaa taitetut rivit
    void avaaPiilotetut(const QTextBlock &b);  // avaa taitot, jotka piilottavat rivin
    void paivitaNakyvyys();
    void naytaKursori(const QTextCursor &c);   // asettaa kursorin ja avaa tarvittaessa taiton

    Korostin *korostin_;
    int tabinLeveys_ = 4;
    bool kaynnissa_ = false;       // estää omien muotoilumuutosten kierteen
    QSet<int> muotoiluAskeleet_;   // kumoamishistorian askeleet, joissa on vain muotoilua
    int likaAlku_ = -1;            // muotoiltava alue (merkkipaikat), -1 = ei mitään
    int likaLoppu_ = -1;
    QSet<int> zoomAskeleet_;       // muotoiluaskeleet, jotka tulivat zoomauksesta
    bool zoomaus_ = false;
    bool taittoja_ = false;        // onko taitettuja otsikoita tai piilotettuja rivejä
    bool siirtamassa_ = false;
    int edellinenKohta_ = 0;
    int rullaKertyma_ = 0;
    QHash<int, QRectF> taittoMerkit_;   // taitetun otsikon "⋯ n riviä" -merkki (klikkaus avaa)

    // Oma kursori (viiva, lohko tai nakki): Qt:n oma kursori on piilotettu (leveys 0).
    QTimer kursoriAjastin_;
    QElapsedTimer paikallaan_;     // nakki kärähtää, kun kursori seisoo
    QElapsedTimer kello_;          // tirinän vaihe
    QRect kursorinAlue_;           // viimeksi piirretty alue (päivitystä varten)
    bool kursoriNakyy_ = true;     // vilkkuminen
    bool kuvaus_ = false;
    qreal kuvausPaisto_ = 0;
};
