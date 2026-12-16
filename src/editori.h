#pragma once
// Vihkon tekstikenttä: tavallinen teksti, rivitys sisennyksen kohdalta.

#include <QSet>
#include <QTextEdit>

class QTextBlock;

class Editori : public QTextEdit {
    Q_OBJECT
public:
    explicit Editori(QWidget *parent = nullptr);

    void asetaTabinLeveys(int merkkeja);   // yhden tabin leveys merkkeinä (oletus 4)
    int tabinLeveys() const { return tabinLeveys_; }

    void asetaTeksti(const QString &teksti);   // tyhjentää kumoamishistorian
    QString teksti() const;                    // tarkalleen tiedoston sisältö (\n-rivinvaihdot)

    void kumoa();          // Ctrl+Z: ohittaa pelkät sisennysaskeleet
    void teeUudelleen();   // Ctrl+Y / Ctrl+Shift+Z

protected:
    void insertFromMimeData(const QMimeData *source) override;   // liitetään aina tekstinä
    bool canInsertFromMimeData(const QMimeData *source) const override;
    void changeEvent(QEvent *e) override;
    void keyPressEvent(QKeyEvent *e) override;
    void contextMenuEvent(QContextMenuEvent *e) override;

private:
    void sisennaKaikki();
    bool sisenna(const QTextBlock &lohko);
    void sisaltoMuuttui(int kohta, int poistettu, int lisatty);
    qreal tabinLeveysPx() const;

    int tabinLeveys_ = 4;
    bool kaynnissa_ = false;   // estää omien muotoilumuutosten kierteen
    QSet<int> muotoiluAskeleet_;   // kumoamishistorian askeleet, joissa on vain sisennystä
};
