#include "korostin.h"
#include "sisennys.h"
#include "teema.h"

#include <QRegularExpression>
#include <QTextBlock>

const Teema &teema()
{
    static const Teema t;
    return t;
}

namespace {
using RE = QRegularExpression;
constexpr auto U = RE::UseUnicodePropertiesOption;

const RE &otsikkoRE() { static const RE r(QStringLiteral(R"(^(#{1,3}) )"), U); return r; }
const RE &erotinRE() { static const RE r(QStringLiteral(R"(^-{3,}\s*$)"), U); return r; }
const RE &tagiRE() { static const RE r(QStringLiteral(R"((?:^|(?<=\s))\+\+\p{L}[\p{L}\p{N}_\-]*)"), U); return r; }
const RE &paivaysRE()
{
    static const RE r(QStringLiteral(R"((?<![\d.])\d{1,2}\.\d{1,2}\.\d{4}(?!\d)|(?<!\d)\d{4}-\d{2}-\d{2}(?!\d))"), U);
    return r;
}
const RE &linkkiRE() { static const RE r(QStringLiteral(R"(https?://[^\s<>"]*[^\s<>".,;:!?)\]])"), U); return r; }
const RE &huomioRE() { static const RE r(QStringLiteral(R"(\bTODO\b|!!)"), U); return r; }
const RE &lihavaRE()
{
    static const RE r(QStringLiteral(R"((?<![\p{L}\p{N}*])\*\*(?=\S)(.+?)(?<=\S)\*\*(?![\p{L}\p{N}*]))"), U);
    return r;
}
const RE &alleviivausRE()
{
    static const RE r(QStringLiteral(R"((?<![\p{L}\p{N}_])_(?=\S)(.+?)(?<=\S)_(?![\p{L}\p{N}_]))"), U);
    return r;
}

QTextCharFormat vari(const QColor &c)
{
    QTextCharFormat f;
    f.setForeground(c);
    return f;
}
} // namespace

Korostin::Korostin(QTextDocument *doc) : QSyntaxHighlighter(doc) {}

bool Korostin::onAita(const QString &rivi)
{
    int i = 0;
    while (i < rivi.size() && rivi.at(i) == u'\t')
        ++i;
    return QStringView(rivi).mid(i).startsWith(u"```");
}

bool Korostin::onErotin(const QString &rivi)
{
    return erotinRE().match(rivi).hasMatch();
}

QString Korostin::linkkiKohdassa(const QString &rivi, int sarake)
{
    for (auto it = linkkiRE().globalMatch(rivi); it.hasNext();) {
        const auto m = it.next();
        if (sarake >= m.capturedStart() && sarake <= m.capturedEnd())
            return m.captured();
    }
    return {};
}

bool Korostin::koodissa(const QTextBlock &lohko)
{
    const QTextBlock ed = lohko.previous();
    return ed.isValid() && ed.userState() == 1;
}

void Korostin::yhdista(int alku, int pituus, const QTextCharFormat &f)
{
    for (int i = alku; i < alku + pituus; ++i) {
        QTextCharFormat nyt = format(i);
        nyt.merge(f);
        setFormat(i, 1, nyt);
    }
}

void Korostin::highlightBlock(const QString &teksti)
{
    const Teema &t = teema();
    const int vanhaTila = currentBlockState();
    const bool sisalla = previousBlockState() == 1;
    const bool aita = onAita(teksti);
    const int uusiTila = (sisalla != aita) ? 1 : 0;   // aita avaa tai sulkee
    setCurrentBlockState(uusiTila);
    if (vanhaTila != -1 && vanhaTila != uusiTila)
        emit koodiTilaMuuttui(currentBlock().blockNumber());

    // Koodilohko: ei mitään muuta korostusta.
    if (aita) {
        setFormat(0, teksti.size(), vari(t.merkinta));
        return;
    }
    if (sisalla) {
        QTextCharFormat f = vari(t.koodi);
        f.setBackground(t.koodinTausta);
        setFormat(0, teksti.size(), f);
        return;
    }

    // Koko rivin merkinnät.
    if (erotinRE().match(teksti).hasMatch()) {
        setFormat(0, teksti.size(), vari(t.erotin));   // viiva piirretään Editorissa
        return;
    }
    const Sisennys s = laskeSisennys(teksti);
    const QStringView loppu = QStringView(teksti).mid(s.tabit);
    if (s.merkki.isEmpty() && loppu.startsWith(u"//")) {
        QTextCharFormat f = vari(t.kommentti);
        f.setFontItalic(true);
        setFormat(0, teksti.size(), f);
        return;
    }

    if (const auto m = otsikkoRE().match(teksti); m.hasMatch()) {
        const int taso = m.capturedLength(1);
        QTextCharFormat f = vari(taso == 1 ? t.otsikko1 : taso == 2 ? t.otsikko2 : t.otsikko3);
        f.setFontWeight(QFont::Bold);
        f.setFontPointSize(document()->defaultFont().pointSizeF() * (taso == 1 ? 1.4 : taso == 2 ? 1.2 : 1.05));
        setFormat(0, teksti.size(), f);
        yhdista(0, taso, vari(t.otsikonMerkki));
    } else if (s.merkki.startsWith(u'>')) {
        QTextCharFormat f = vari(t.lainaus);
        f.setFontItalic(true);
        setFormat(0, teksti.size(), f);
    } else if (!s.merkki.isEmpty()) {
        const int tehtava = s.merkki.indexOf(u'[');
        const int listanPituus = tehtava < 0 ? s.merkki.size() : tehtava;
        if (listanPituus > 0)
            setFormat(s.tabit, listanPituus, vari(t.listamerkki));
        if (tehtava >= 0) {
            const bool tehty = s.merkki.at(tehtava + 1) != u' ';
            if (tehty) {
                QTextCharFormat f = vari(t.tehty);
                f.setFontStrikeOut(true);
                const int alku = s.tabit + tehtava + 4;
                setFormat(alku, teksti.size() - alku, f);
            }
            QTextCharFormat laatikko = vari(tehty ? t.tehty : t.tehtava);
            laatikko.setFontWeight(QFont::Bold);
            setFormat(s.tabit + tehtava, 3, laatikko);
        }
    }

    // Rivin sisäiset merkinnät.
    auto kaikki = [&](const QRegularExpression &re, const QTextCharFormat &f) {
        for (auto it = re.globalMatch(teksti); it.hasNext();) {
            const auto m = it.next();
            yhdista(m.capturedStart(), m.capturedLength(), f);
        }
    };
    {
        QTextCharFormat f = vari(t.tagi);
        f.setFontWeight(QFont::DemiBold);
        kaikki(tagiRE(), f);
    }
    kaikki(paivaysRE(), vari(t.paivays));
    {
        QTextCharFormat f = vari(t.linkki);
        f.setFontUnderline(true);
        kaikki(linkkiRE(), f);
    }
    {
        QTextCharFormat f = vari(t.huomio);
        f.setFontWeight(QFont::Bold);
        kaikki(huomioRE(), f);
    }
    auto merkitty = [&](const QRegularExpression &re, int merkkeja, const QTextCharFormat &f) {
        for (auto it = re.globalMatch(teksti); it.hasNext();) {
            const auto m = it.next();
            yhdista(m.capturedStart(1), m.capturedLength(1), f);
            yhdista(m.capturedStart(), merkkeja, vari(t.merkinta));
            yhdista(m.capturedEnd() - merkkeja, merkkeja, vari(t.merkinta));
        }
    };
    {
        QTextCharFormat f;
        f.setFontWeight(QFont::Bold);
        merkitty(lihavaRE(), 2, f);
    }
    {
        QTextCharFormat f;
        f.setFontUnderline(true);
        merkitty(alleviivausRE(), 1, f);
    }
}
