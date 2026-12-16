#pragma once
// Vihko-formaatin korostus (docs/vihko-formaatti.txt).
//
// Lohkon tila (userState): 1 = koodilohko jatkuu tämän rivin jälkeen, 0 = ei.

#include <QSyntaxHighlighter>

class Korostin : public QSyntaxHighlighter {
    Q_OBJECT
public:
    explicit Korostin(QTextDocument *doc);

    static bool koodissa(const QTextBlock &lohko);   // onko rivi koodilohkon sisällä
    static bool onAita(const QString &rivi);         // ```-rivi
    static bool onErotin(const QString &rivi);       // ----rivi
    // Linkki, jonka kohdalla sarake on (tyhjä, jos ei linkkiä).
    static QString linkkiKohdassa(const QString &rivi, int sarake);

signals:
    // Koodilohkon raja muuttui: rivistä eteenpäin kaikki pitää muotoilla uudelleen.
    void koodiTilaMuuttui(int lohko);

protected:
    void highlightBlock(const QString &teksti) override;

private:
    void yhdista(int alku, int pituus, const QTextCharFormat &f);   // lisää muotoilu olemassa olevaan
};
