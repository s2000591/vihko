#include "editori.h"
#include "sisennys.h"

#include <QContextMenuEvent>
#include <QEvent>
#include <QKeyEvent>
#include <QMenu>
#include <QMimeData>
#include <QTextBlock>
#include <QTextCursor>
#include <QTextDocument>

// Riippuva sisennys tehdään lohkon muotoilulla: vasen marginaali = sisennyksen leveys ja
// ensimmäisen rivin sisennys sama negatiivisena. Ensimmäinen rivi alkaa siis vasemmasta
// reunasta (siinä ovat itse tabit ja listamerkki), jatkorivit sisennyksen kohdalta.
// Muotoilu on vain näytössä: teksti() palauttaa pelkän tekstin.
//
// Kumoaminen: muotoilu on Qt:n kumoamishistoriassa omana askeleenaan (joinPreviousEditBlock ei
// yhdistä sitä tavalliseen kirjoitukseen). Siksi Editori pitää kirjaa näistä askelista
// (muotoiluAskeleet_), ja kumoa()/teeUudelleen() ohittavat ne: Ctrl+Z palauttaa tekstin ja
// sisennyksen yhdellä painalluksella. Kumoaminen palauttaa myös vanhan muotoilun, joten sen
// jälkeen mitään ei muotoilla uudelleen.

Editori::Editori(QWidget *parent) : QTextEdit(parent)
{
    setAcceptRichText(false);
    setLineWrapMode(QTextEdit::WidgetWidth);
    setWordWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    document()->setDocumentMargin(8);
    asetaTabinLeveys(4);

    connect(document(), &QTextDocument::contentsChange, this, &Editori::sisaltoMuuttui);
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

void Editori::sisennaKaikki()
{
    // Koko tiedoston muotoilu (avaus, tabin leveyden muutos) ilman kumoamishistoriaa:
    // historia tyhjenee, mikä on näissä tilanteissa hyväksyttävää.
    const bool muokattu = document()->isModified();
    document()->setUndoRedoEnabled(false);
    kaynnissa_ = true;
    for (QTextBlock b = document()->begin(); b.isValid(); b = b.next())
        sisenna(b);
    kaynnissa_ = false;
    document()->setUndoRedoEnabled(true);
    muotoiluAskeleet_.clear();
    document()->setModified(muokattu);
}

bool Editori::sisenna(const QTextBlock &lohko)
{
    const Sisennys s = laskeSisennys(lohko.text());
    const qreal px = s.tabit * tabinLeveysPx() + fontMetrics().horizontalAdvance(s.merkki);

    QTextBlockFormat f = lohko.blockFormat();
    if (qFuzzyCompare(f.leftMargin() + 1, px + 1) && qFuzzyCompare(f.textIndent() + 1, -px + 1))
        return false;
    f.setLeftMargin(px);
    f.setTextIndent(-px);
    QTextCursor(lohko).setBlockFormat(f);
    return true;
}

void Editori::sisaltoMuuttui(int kohta, int /*poistettu*/, int lisatty)
{
    if (kaynnissa_)
        return;
    // Muotoilu vasta muutoksen jälkeen (dokumenttia ei muuteta kesken sen omaa signaalia).
    // Kumoaminen ja uudelleen tekeminen palauttavat myös muotoilun, joten silloin tässä ei
    // tarvitse muuttaa mitään ja silmukka jää tyhjäksi.
    const int loppu = kohta + lisatty;
    QMetaObject::invokeMethod(this, [this, kohta, loppu] {
        QTextDocument *d = document();
        QTextBlock b = d->findBlock(kohta);
        const QTextBlock viimeinen = d->findBlock(qMin(loppu, d->characterCount() - 1));
        // Uusi muutos katkaisi uudelleen tehtävät askeleet: niiden merkinnät pois.
        const int askeleita = d->availableUndoSteps();
        muotoiluAskeleet_.removeIf([askeleita](int n) { return n > askeleita; });

        kaynnissa_ = true;
        QTextCursor c(d);
        bool muuttui = false;
        c.beginEditBlock();   // kaikki rivit yhtenä askeleena
        while (b.isValid()) {
            muuttui |= sisenna(b);
            if (b == viimeinen)
                break;
            b = b.next();
        }
        c.endEditBlock();
        kaynnissa_ = false;
        if (muuttui && d->availableUndoSteps() > askeleita)
            muotoiluAskeleet_.insert(d->availableUndoSteps());
    }, Qt::QueuedConnection);
}

void Editori::kumoa()
{
    QTextDocument *d = document();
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
            break;   // seuraava askel ei ole tämän tekstimuutoksen sisennys
    }
    kaynnissa_ = false;
    ensureCursorVisible();
}

void Editori::keyPressEvent(QKeyEvent *e)
{
    if (e->matches(QKeySequence::Undo)) {
        kumoa();
        return;
    }
    if (e->matches(QKeySequence::Redo)) {
        teeUudelleen();
        return;
    }
    QTextEdit::keyPressEvent(e);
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

bool Editori::canInsertFromMimeData(const QMimeData *source) const
{
    return source->hasText();
}

void Editori::insertFromMimeData(const QMimeData *source)
{
    if (source->hasText())
        textCursor().insertText(source->text());
}

void Editori::changeEvent(QEvent *e)
{
    QTextEdit::changeEvent(e);
    if (e->type() == QEvent::FontChange) {
        setTabStopDistance(tabinLeveysPx());
        sisennaKaikki();
    }
}
