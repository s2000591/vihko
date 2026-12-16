#include "editori.h"
#include "korostin.h"
#include "sisennys.h"
#include "taulukko.h"
#include "teema.h"

#include <QAbstractTextDocumentLayout>
#include <QContextMenuEvent>
#include <QDesktopServices>
#include <QEvent>
#include <QFileInfo>
#include <QFocusEvent>
#include <QKeyEvent>
#include <QMenu>
#include <QMimeData>
#include <QPainter>
#include <QRegularExpression>
#include <QScrollBar>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>
#include <QUrl>

#include <climits>
#include <cmath>

// Riippuva sisennys tehdään lohkon muotoilulla: vasen marginaali = sisennyksen leveys ja
// ensimmäisen rivin sisennys sama negatiivisena. Ensimmäinen rivi alkaa siis vasemmasta
// reunasta (siinä ovat itse tabit ja listamerkki), jatkorivit sisennyksen kohdalta.
// Taulukoiden elastiset tabit ovat samassa lohkon muotoilussa (tabPositions).
// Muotoilu on vain näytössä: teksti() palauttaa pelkän tekstin.
//
// Kumoaminen: muotoilu on Qt:n kumoamishistoriassa omana askeleenaan (joinPreviousEditBlock ei
// yhdistä sitä tavalliseen kirjoitukseen). Siksi Editori pitää kirjaa näistä askelista
// (muotoiluAskeleet_), ja kumoa()/teeUudelleen() ohittavat ne: Ctrl+Z palauttaa tekstin ja
// muotoilun yhdellä painalluksella. Kumoaminen palauttaa myös vanhan muotoilun, joten sen
// jälkeen mitään ei muotoilla uudelleen.

namespace {
bool taulukkoRivi(const QTextBlock &b)
{
    const QString t = b.text();
    return !Korostin::koodissa(b) && !Korostin::onAita(t) && onTaulukkoRivi(t);
}

int alunTabit(const QString &t)
{
    int i = 0;
    while (i < t.size() && t.at(i) == u'\t')
        ++i;
    return i;
}

bool samaTaulukko(const QTextBlock &a, const QTextBlock &b)
{
    return a.isValid() && b.isValid() && taulukkoRivi(a) && taulukkoRivi(b)
           && alunTabit(a.text()) == alunTabit(b.text());
}

// Rivin sisennys koodilohko huomioiden: koodissa vain tabit, ei listamerkkejä.
Sisennys sisennysLohkolle(const QTextBlock &b)
{
    Sisennys s = laskeSisennys(b.text());
    if (Korostin::koodissa(b) || Korostin::onAita(b.text()))
        s.merkki.clear();
    return s;
}

// Listamerkki seuraavalle riville: numero kasvaa, tehtävä alkaa tekemättömänä.
QString seuraavaMerkki(const QString &merkki)
{
    static const QRegularExpression numero(QStringLiteral(R"(^(\d+)\.)"));
    QString m = merkki;
    if (const auto osuma = numero.match(m); osuma.hasMatch())
        m.replace(0, osuma.capturedLength(1), QString::number(osuma.captured(1).toLongLong() + 1));
    m.replace(QStringLiteral("[x]"), QStringLiteral("[ ]"));
    m.replace(QStringLiteral("[X]"), QStringLiteral("[ ]"));
    return m;
}
} // namespace

Editori::Editori(QWidget *parent) : QTextEdit(parent)
{
    setAcceptRichText(false);
    setLineWrapMode(QTextEdit::WidgetWidth);
    setWordWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    document()->setDocumentMargin(8);
    setMouseTracking(true);
    setCursorWidth(0);   // oma kursori piirretään paintEventissä
    setFrameShape(QFrame::NoFrame);

    korostin_ = new Korostin(document());   // ennen omaa contentsChange-kytkentää: korostus ensin
    connect(korostin_, &Korostin::koodiTilaMuuttui, this, [this](int lohko) {
        if (kaynnissa_)
            return;
        const QTextBlock b = document()->findBlockByNumber(lohko);
        sisaltoMuuttui(b.position(), 0, INT_MAX / 2);   // tästä loppuun
    });
    connect(document(), &QTextDocument::contentsChange, this, &Editori::sisaltoMuuttui);

    connect(this, &QTextEdit::cursorPositionChanged, this, &Editori::kursoriLiikkui);
    connect(this, &QTextEdit::textChanged, this, &Editori::kursoriLiikkui);
    connect(&kursoriAjastin_, &QTimer::timeout, this, &Editori::kursoriTikitys);
    paikallaan_.start();
    kello_.start();

    paivitaTeema();
    asetaTabinLeveys(4);
    document()->setModified(false);   // korostimen kytkentä merkitsee tyhjän dokumentin muokatuksi
}

// --- Teema ja kursori ------------------------------------------------------------------------

void Editori::paivitaTeema()
{
    const Teema &t = teema();
    QPalette p = palette();
    p.setColor(QPalette::Base, t.tausta);
    p.setColor(QPalette::Text, t.teksti);
    p.setColor(QPalette::Highlight, t.valinta);
    p.setColor(QPalette::HighlightedText, t.valinnanTeksti);
    p.setColor(QPalette::Inactive, QPalette::Highlight, t.valinta);
    p.setColor(QPalette::Inactive, QPalette::HighlightedText, t.valinnanTeksti);
    setPalette(p);
    // Uudelleenkorostus merkitsee Qt:ssa dokumentin muokatuksi: tila talteen ja takaisin.
    const bool muokattu = document()->isModified();
    kaynnissa_ = true;
    korostin_->rehighlight();
    kaynnissa_ = false;
    document()->setModified(muokattu);
    // Nakki tarvitsee tiheän päivityksen (tirinä), muut vain vilkkumisen.
    kursoriAjastin_.setInterval(t.kursori == Teema::Nakki ? 70 : 530);
    kursoriLiikkui();
    viewport()->update();
}

void Editori::asetaKuvausTila(bool paalla, qreal paistoaste)
{
    kuvaus_ = paalla;
    kuvausPaisto_ = paistoaste;
    viewport()->update();
}

void Editori::kursoriLiikkui()
{
    // Liike: kursori näkyviin heti ja nakki tuoreeksi.
    paikallaan_.restart();
    kursoriNakyy_ = true;
    if ((hasFocus() || kuvaus_) && !isReadOnly())
        kursoriAjastin_.start();
    viewport()->update(kursorinAlue_);
    kursorinAlue_ = cursorRect().adjusted(-8, -2, 8, 2);
    viewport()->update(kursorinAlue_);
}

void Editori::kursoriTikitys()
{
    if (teema().kursori != Teema::Nakki)
        kursoriNakyy_ = !kursoriNakyy_;
    viewport()->update(kursorinAlue_);
}

void Editori::focusInEvent(QFocusEvent *e)
{
    QTextEdit::focusInEvent(e);
    kursoriLiikkui();
}

void Editori::focusOutEvent(QFocusEvent *e)
{
    QTextEdit::focusOutEvent(e);
    kursoriAjastin_.stop();
    viewport()->update(kursorinAlue_);
}

void Editori::piirraKursori(QPainter &p)
{
    if (isReadOnly() || !(hasFocus() || kuvaus_))
        return;
    const Teema &t = teema();
    const QRectF r = cursorRect();
    kursorinAlue_ = r.toAlignedRect().adjusted(-8, -2, 8, 2);
    p.save();
    p.setRenderHint(QPainter::Antialiasing);

    if (t.kursori == Teema::Viiva) {
        if (kursoriNakyy_)
            p.fillRect(QRectF(r.left(), r.top(), 2, r.height()), t.kursorinVari);
    } else if (t.kursori == Teema::Lohko) {
        if (kursoriNakyy_) {
            // Päätteen lohkokursori merkin kokoisena, läpikuultavana ettei merkki peity.
            const QString merkki = textCursor().block().text().mid(textCursor().positionInBlock(), 1);
            const qreal w = fontMetrics().horizontalAdvance(merkki.isEmpty() || merkki == u"\t" ? QStringLiteral(" ") : merkki);
            QColor v = t.kursorinVari;
            v.setAlphaF(0.55);
            p.fillRect(QRectF(r.left(), r.top(), w, r.height()), v);
        }
    } else {
        // Nakki: tirisee (kirkkaus sykkii) ja kärähtää, kun kursori seisoo paikallaan
        // (alkaa 20 s jälkeen, täysin kärähtänyt 5 minuutissa). Liike tuo tuoreen nakin.
        const qreal paisto = kuvaus_ ? kuvausPaisto_
                                     : qBound(0.0, (paikallaan_.elapsed() / 1000.0 - 20.0) / 280.0, 1.0);
        const QColor tuore = t.kursorinVari, karrella(0x5e, 0x36, 0x22);
        auto sekoita = [](const QColor &a, const QColor &b, qreal x) {
            return QColor::fromRgbF(a.redF() + (b.redF() - a.redF()) * x, a.greenF() + (b.greenF() - a.greenF()) * x,
                                    a.blueF() + (b.blueF() - a.blueF()) * x);
        };
        const QColor vari = sekoita(tuore, karrella, paisto);
        const qreal tirina = kuvaus_ ? 1.0 : 0.82 + 0.18 * std::sin(kello_.elapsed() / 1000.0 * 2 * 3.14159265358979 * 1.3);
        const qreal w = qMax<qreal>(5, fontMetrics().horizontalAdvance(QLatin1Char(' ')) * 0.6);
        const QRectF n(r.left() - w / 2 + 1, r.top() + 1, w, r.height() - 2);
        QLinearGradient g(n.topLeft(), n.topRight());
        g.setColorAt(0, vari.lighter(int(100 + 35 * tirina)));
        g.setColorAt(0.45, vari);
        g.setColorAt(1, vari.darker(160));
        p.setOpacity(0.75 + 0.25 * tirina);
        p.setPen(Qt::NoPen);
        p.setBrush(g);
        p.drawRoundedRect(n, w / 2, w / 2);
        // Grillin raidat.
        p.setPen(QPen(vari.darker(200 + int(100 * paisto)), 1.2));
        for (qreal y = n.top() + n.height() * 0.3; y < n.bottom() - 2; y += n.height() * 0.25)
            p.drawLine(QPointF(n.left() + 1, y + 1.5), QPointF(n.right() - 1, y - 1.5));
    }
    p.restore();
}

qreal Editori::tabinLeveysPx() const
{
    return tabinLeveys_ * fontMetrics().horizontalAdvance(QLatin1Char(' '));
}

void Editori::asetaTabinLeveys(int merkkeja)
{
    tabinLeveys_ = qBound(1, merkkeja, 16);
    setTabStopDistance(tabinLeveysPx());
    sisennaKaikki();
}

void Editori::asetaTeksti(const QString &teksti)
{
    kaynnissa_ = true;
    setPlainText(teksti);
    kaynnissa_ = false;
    sisennaKaikki();
    document()->setModified(false);
}

QString Editori::teksti() const
{
    // toRawText eikä toPlainText: toPlainText muuttaa sitovat välilyönnit (U+00A0)
    // tavallisiksi, ja tiedoston pitää säilyä tarkalleen sellaisenaan.
    QString t = document()->toRawText();
    t.replace(QChar::ParagraphSeparator, u'\n');
    return t;
}

// --- Muotoilu (sisennys ja taulukot) ---------------------------------------------------------

void Editori::sisennaKaikki()
{
    // Koko tiedoston muotoilu (avaus, tabin leveyden tai fontin muutos) ilman
    // kumoamishistoriaa: historia tyhjenee, mikä on näissä tilanteissa hyväksyttävää.
    const bool muokattu = document()->isModified();
    document()->setUndoRedoEnabled(false);
    kaynnissa_ = true;
    korostin_->rehighlight();   // koodilohkojen tila ajan tasalle ennen muotoilua
    muotoileAlue(document()->firstBlock(), document()->lastBlock());
    kaynnissa_ = false;
    document()->setUndoRedoEnabled(true);
    muotoiluAskeleet_.clear();
    likaAlku_ = likaLoppu_ = -1;
    document()->setModified(muokattu);
}

bool Editori::muotoile(const QTextBlock &lohko, const QList<QTextOption::Tab> &tabit)
{
    const Sisennys s = sisennysLohkolle(lohko);
    const qreal px = s.tabit * tabinLeveysPx() + fontMetrics().horizontalAdvance(s.merkki);

    QTextBlockFormat f = lohko.blockFormat();
    if (qFuzzyCompare(f.leftMargin() + 1, px + 1) && qFuzzyCompare(f.textIndent() + 1, -px + 1)
        && f.tabPositions() == tabit)
        return false;
    f.setLeftMargin(px);
    f.setTextIndent(-px);
    f.setTabPositions(tabit);
    QTextCursor(lohko).setBlockFormat(f);
    return true;
}

bool Editori::muotoileAlue(QTextBlock alku, QTextBlock loppu)
{
    // Laajennetaan naapureihin ja koko taulukoihin: yhden rivin muutos voi muuttaa
    // koko taulukon sarakkeita, ja rivin muuttuminen taulukoksi tai pois naapureiden.
    if (alku.previous().isValid())
        alku = alku.previous();
    while (samaTaulukko(alku.previous(), alku))
        alku = alku.previous();
    if (loppu.next().isValid())
        loppu = loppu.next();
    while (samaTaulukko(loppu, loppu.next()))
        loppu = loppu.next();

    const QFontMetricsF fm(font());
    const auto leveys = [&fm](const QString &s) { return fm.horizontalAdvance(s); };
    const int viimeinen = loppu.blockNumber();
    bool muuttui = false;
    for (QTextBlock b = alku; b.isValid() && b.blockNumber() <= viimeinen; b = b.next()) {
        if (!taulukkoRivi(b)) {
            muuttui |= muotoile(b, {});
            continue;
        }
        // Taulukko: kaikki peräkkäiset rivit samalla sisennyksellä.
        const int tabit = alunTabit(b.text());
        QList<QTextBlock> rivit{b};
        while (samaTaulukko(rivit.last(), rivit.last().next()))
            rivit.append(rivit.last().next());
        QStringList sisalto;
        for (const QTextBlock &r : rivit)
            sisalto.append(r.text().mid(tabit));
        const qreal sisennys = tabit * tabinLeveysPx();
        QList<QTextOption::Tab> kohdat;
        for (qreal x : sarakkeidenAlut(sisalto, leveys, tabinLeveysPx()))
            kohdat.append(QTextOption::Tab(sisennys + x, QTextOption::LeftTab));
        for (const QTextBlock &r : rivit)
            muuttui |= muotoile(r, kohdat);
        b = rivit.last();
    }
    return muuttui;
}

void Editori::sisaltoMuuttui(int kohta, int /*poistettu*/, int lisatty)
{
    if (kaynnissa_)
        return;
    // Muotoilu vasta muutoksen jälkeen (dokumenttia ei muuteta kesken sen omaa signaalia).
    const bool ajastettu = likaAlku_ >= 0;
    const int loppu = int(qMin<qint64>(qint64(kohta) + lisatty, INT_MAX / 2));
    likaAlku_ = ajastettu ? qMin(likaAlku_, kohta) : kohta;
    likaLoppu_ = ajastettu ? qMax(likaLoppu_, loppu) : loppu;
    if (!ajastettu)
        QMetaObject::invokeMethod(this, &Editori::kasitteleLiat, Qt::QueuedConnection);
}

void Editori::kasitteleLiat()
{
    if (likaAlku_ < 0)
        return;
    QTextDocument *d = document();
    const int viimeinen = d->characterCount() - 1;
    const QTextBlock alku = d->findBlock(qBound(0, likaAlku_, viimeinen));
    const QTextBlock loppu = d->findBlock(qBound(0, likaLoppu_, viimeinen));
    likaAlku_ = likaLoppu_ = -1;
    if (!alku.isValid() || !loppu.isValid())
        return;

    // Uusi muutos katkaisi uudelleen tehtävät askeleet: niiden merkinnät pois.
    const int askeleita = d->availableUndoSteps();
    muotoiluAskeleet_.removeIf([askeleita](int n) { return n > askeleita; });

    kaynnissa_ = true;
    QTextCursor c(d);
    c.beginEditBlock();   // kaikki rivit yhtenä askeleena
    const bool muuttui = muotoileAlue(alku, loppu);
    c.endEditBlock();
    kaynnissa_ = false;
    if (muuttui && d->availableUndoSteps() > askeleita)
        muotoiluAskeleet_.insert(d->availableUndoSteps());
}

// --- Kumoaminen ------------------------------------------------------------------------------

void Editori::kumoa()
{
    QTextDocument *d = document();
    kasitteleLiat();   // keskeneräinen muotoilu ensin, jotta askeleet ovat järjestyksessä
    kaynnissa_ = true;
    while (d->isUndoAvailable()) {
        const bool pelkkaMuotoilu = muotoiluAskeleet_.contains(d->availableUndoSteps());
        d->undo();
        if (!pelkkaMuotoilu)
            break;
    }
    kaynnissa_ = false;
    ensureCursorVisible();
}

void Editori::teeUudelleen()
{
    QTextDocument *d = document();
    kaynnissa_ = true;
    while (d->isRedoAvailable()) {
        d->redo();
        if (!muotoiluAskeleet_.contains(d->availableUndoSteps() + 1))
            break;   // seuraava askel ei ole tämän tekstimuutoksen muotoilu
    }
    kaynnissa_ = false;
    ensureCursorVisible();
}

// --- Muokkauskomennot ------------------------------------------------------------------------

QList<QTextBlock> Editori::valitutLohkot() const
{
    const QTextCursor c = textCursor();
    const QTextBlock alku = document()->findBlock(c.selectionStart());
    QTextBlock loppu = document()->findBlock(c.selectionEnd());
    // Valinta, joka päättyy rivin alkuun, ei koske sitä riviä.
    if (c.hasSelection() && loppu.position() == c.selectionEnd() && loppu != alku)
        loppu = loppu.previous();
    QList<QTextBlock> lohkot;
    for (QTextBlock b = alku; b.isValid(); b = b.next()) {
        lohkot.append(b);
        if (b == loppu)
            break;
    }
    return lohkot;
}

template <typename F> void Editori::muokkaaRiveja(F muutos)
{
    // Kursori ja valinnan toinen pää muistetaan rivin lopusta laskettuna, jotta ne pysyvät
    // samassa kohdassa tekstiä, kun rivin alkuun lisätään tai siitä poistetaan merkkejä.
    QTextCursor k = textCursor();
    auto paikka = [this](int pos) {
        const QTextBlock b = document()->findBlock(pos);
        return std::pair<int, int>(b.blockNumber(), b.position() + b.length() - 1 - pos);
    };
    const auto ankkuri = paikka(k.anchor());
    const auto kohta = paikka(k.position());

    QList<int> numerot;
    for (const QTextBlock &b : valitutLohkot())
        numerot.append(b.blockNumber());

    QTextCursor c(document());
    c.beginEditBlock();
    for (int n : numerot) {
        const QTextBlock b = document()->findBlockByNumber(n);
        const QString vanha = b.text();
        const QString uusi = muutos(vanha, b);
        if (uusi == vanha)
            continue;
        c.setPosition(b.position());
        c.setPosition(b.position() + b.length() - 1, QTextCursor::KeepAnchor);
        c.insertText(uusi);
    }
    c.endEditBlock();

    auto takaisin = [this](std::pair<int, int> p) {
        const QTextBlock b = document()->findBlockByNumber(p.first);
        return b.position() + qMax(0, b.length() - 1 - p.second);
    };
    k.setPosition(takaisin(ankkuri));
    k.setPosition(takaisin(kohta), QTextCursor::KeepAnchor);
    setTextCursor(k);
}

void Editori::asetaOtsikko(int taso)
{
    static const QRegularExpression vanha(QStringLiteral(R"(^#{1,3}(?: |$))"));
    muokkaaRiveja([taso](QString t, const QTextBlock &b) {
        if (Korostin::koodissa(b))
            return t;
        t.remove(vanha);
        if (taso > 0)
            t.prepend(QString(taso, u'#') + u' ');
        return t;
    });
}

void Editori::vaihdaTehtava()
{
    muokkaaRiveja([](QString t, const QTextBlock &b) {
        if (Korostin::koodissa(b) || t.trimmed().isEmpty())
            return t;
        const Sisennys s = laskeSisennys(t);
        const int laatikko = s.merkki.indexOf(u'[');
        if (laatikko >= 0) {
            const int i = s.tabit + laatikko + 1;
            t[i] = (t.at(i) == u' ') ? u'x' : u' ';
        } else if (!s.merkki.startsWith(u'>')) {
            t.insert(s.tabit + s.merkki.size(), QStringLiteral("[ ] "));
        }
        return t;
    });
}

void Editori::isotTavallisiksi()
{
    muokkaaRiveja([](QString t, const QTextBlock &) {
        int eka = 0;
        while (eka < t.size() && !t.at(eka).isLetter())
            ++eka;
        if (eka == t.size())
            return t;
        QString uusi = t.toLower();
        uusi[eka] = uusi.at(eka).toUpper();
        return uusi;
    });
}

void Editori::sisennaRivit(bool lisaa)
{
    muokkaaRiveja([lisaa](QString t, const QTextBlock &) {
        if (lisaa)
            return t.isEmpty() ? t : t.prepend(u'\t');
        if (t.startsWith(u'\t'))
            t.remove(0, 1);
        return t;
    });
}

void Editori::enter()
{
    QTextCursor c = textCursor();
    c.beginEditBlock();
    c.removeSelectedText();
    const QTextBlock b = c.block();
    const QString t = b.text();
    const Sisennys s = sisennysLohkolle(b);
    const int etuliite = s.tabit + s.merkki.size();
    const int kohta = c.positionInBlock();

    if (kohta < etuliite) {
        c.insertText(QStringLiteral("\n"));   // rivin alussa: tavallinen rivinvaihto
    } else if (!s.merkki.isEmpty() && QStringView(t).mid(etuliite).trimmed().isEmpty()) {
        // Tyhjä listarivi: lista loppuu, merkki pois.
        c.setPosition(b.position());
        c.setPosition(b.position() + b.length() - 1, QTextCursor::KeepAnchor);
        c.removeSelectedText();
    } else {
        c.insertText(u'\n' + QString(s.tabit, u'\t') + seuraavaMerkki(s.merkki));
    }
    c.endEditBlock();
    setTextCursor(c);
    ensureCursorVisible();
}

void Editori::siirryLohkoon(int lohko)
{
    const QTextBlock b = document()->findBlockByNumber(lohko);
    if (!b.isValid())
        return;
    setTextCursor(QTextCursor(b));
    // Otsikko näkyviin ikkunan yläosaan.
    verticalScrollBar()->setValue(qRound(document()->documentLayout()->blockBoundingRect(b).top()));
    setFocus();
}

// --- Näppäimet ja hiiri ----------------------------------------------------------------------

void Editori::keyPressEvent(QKeyEvent *e)
{
    if (isReadOnly()) {
        QTextEdit::keyPressEvent(e);
        return;
    }
    if (e->matches(QKeySequence::Undo)) {
        kumoa();
        return;
    }
    if (e->matches(QKeySequence::Redo)) {
        teeUudelleen();
        return;
    }
    const auto mod = e->modifiers() & ~Qt::KeypadModifier;
    switch (e->key()) {
    case Qt::Key_Return:
    case Qt::Key_Enter:
        if (mod == Qt::NoModifier) {
            enter();
            return;
        }
        if (mod == Qt::ShiftModifier) {
            textCursor().insertText(QStringLiteral("\n"));   // ei Qt:n rivinvaihtomerkkiä U+2028
            return;
        }
        if (mod == Qt::ControlModifier) {
            vaihdaTehtava();
            return;
        }
        break;
    case Qt::Key_Tab:
        if (mod == Qt::NoModifier) {
            const QTextCursor c = textCursor();
            const Sisennys s = sisennysLohkolle(c.block());
            const bool monta = valitutLohkot().size() > 1;
            const bool listanAlussa = !s.merkki.isEmpty() && !c.hasSelection()
                                      && c.positionInBlock() <= s.tabit + s.merkki.size();
            if (monta || listanAlussa) {
                sisennaRivit(true);
                return;
            }
        }
        break;
    case Qt::Key_Backtab:
        sisennaRivit(false);
        return;
    case Qt::Key_0:
    case Qt::Key_1:
    case Qt::Key_2:
    case Qt::Key_3:
        if (mod == Qt::ControlModifier) {
            asetaOtsikko(e->key() - Qt::Key_0);
            return;
        }
        break;
    case Qt::Key_L:
        if (mod == (Qt::ControlModifier | Qt::ShiftModifier)) {
            isotTavallisiksi();
            return;
        }
        break;
    default:
        break;
    }
    QTextEdit::keyPressEvent(e);
}

void Editori::mouseReleaseEvent(QMouseEvent *e)
{
    QTextEdit::mouseReleaseEvent(e);
    if (e->button() != Qt::LeftButton || !(e->modifiers() & Qt::ControlModifier))
        return;
    const QTextCursor c = cursorForPosition(e->pos());
    const QString url = Korostin::linkkiKohdassa(c.block().text(), c.positionInBlock());
    if (!url.isEmpty())
        QDesktopServices::openUrl(QUrl(url));
}

void Editori::mouseMoveEvent(QMouseEvent *e)
{
    QTextEdit::mouseMoveEvent(e);
    bool linkki = false;
    if (e->modifiers() & Qt::ControlModifier) {
        const QTextCursor c = cursorForPosition(e->pos());
        linkki = !Korostin::linkkiKohdassa(c.block().text(), c.positionInBlock()).isEmpty();
    }
    viewport()->setCursor(linkki ? Qt::PointingHandCursor : Qt::IBeamCursor);
}

void Editori::contextMenuEvent(QContextMenuEvent *e)
{
    // Vakiovalikon Kumoa ja Tee uudelleen omien funktioiden kautta.
    QMenu *m = createStandardContextMenu(e->pos());
    for (QAction *a : m->actions()) {
        if (a->objectName() == QLatin1String("edit-undo")) {
            disconnect(a, &QAction::triggered, nullptr, nullptr);
            connect(a, &QAction::triggered, this, &Editori::kumoa);
        } else if (a->objectName() == QLatin1String("edit-redo")) {
            disconnect(a, &QAction::triggered, nullptr, nullptr);
            connect(a, &QAction::triggered, this, &Editori::teeUudelleen);
        }
    }
    m->exec(e->globalPos());
    delete m;
}

void Editori::paintEvent(QPaintEvent *e)
{
    QTextEdit::paintEvent(e);
    // Erotinviivat (---) piirretään oikeina viivoina merkkien perään rivin keskelle.
    QPainter p(viewport());
    p.setPen(QPen(teema().erotin, 1.5));
    const QPointF siirto(-horizontalScrollBar()->value(), -verticalScrollBar()->value());
    const qreal reuna = document()->documentMargin();
    auto *asettelu = document()->documentLayout();
    for (QTextBlock b = cursorForPosition(QPoint(0, 0)).block(); b.isValid(); b = b.next()) {
        const QRectF r = asettelu->blockBoundingRect(b).translated(siirto);
        if (r.top() > viewport()->height())
            break;
        if (Korostin::onErotin(b.text()) && !Korostin::koodissa(b)) {
            const qreal y = qRound(r.center().y()) + 0.5;
            p.drawLine(QPointF(r.left() + reuna + fontMetrics().horizontalAdvance(b.text()) + 6, y),
                       QPointF(viewport()->width() - reuna, y));
        }
    }
    piirraKursori(p);
}

// --- Liittäminen ja fontti -------------------------------------------------------------------

namespace {
QStringList paikallisetTiedostot(const QMimeData *m)
{
    QStringList polut;
    if (m->hasUrls())
        for (const QUrl &u : m->urls())
            if (u.isLocalFile() && QFileInfo(u.toLocalFile()).isFile())
                polut.append(u.toLocalFile());
    return polut;
}
} // namespace

bool Editori::canInsertFromMimeData(const QMimeData *source) const
{
    return source->hasText() || !paikallisetTiedostot(source).isEmpty();
}

void Editori::insertFromMimeData(const QMimeData *source)
{
    // Tiedostojen raahaus avaa ne (välilehtiin), ei liitä polkuja tekstiksi.
    const QStringList tiedostot = paikallisetTiedostot(source);
    if (!tiedostot.isEmpty()) {
        emit tiedostotPudotettu(tiedostot);
        return;
    }
    if (!source->hasText())
        return;
    // Windowsin leikepöydällä rivinvaihdot ovat CRLF: ilman tätä jokaisesta tulisi kaksi riviä.
    QString t = source->text();
    t.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    t.replace(u'\r', u'\n');
    t.replace(QChar::LineSeparator, u'\n');
    textCursor().insertText(t);
}

void Editori::changeEvent(QEvent *e)
{
    QTextEdit::changeEvent(e);
    if (e->type() == QEvent::FontChange) {
        setTabStopDistance(tabinLeveysPx());
        sisennaKaikki();
    }
}
