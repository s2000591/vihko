#include "paaikkuna.h"
#include "editori.h"
#include "versio.h"

#include <QActionGroup>
#include <QApplication>
#include <QCloseEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDatabase>
#include <QMenuBar>
#include <QMessageBox>
#include <QSaveFile>
#include <QSettings>

Paaikkuna::Paaikkuna(QWidget *parent) : QMainWindow(parent), editori_(new Editori(this))
{
    setCentralWidget(editori_);

    QFont fontti(QStringLiteral("Consolas"), 11);
    if (!QFontInfo(fontti).fixedPitch())
        fontti = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    fontti.setStyleHint(QFont::Monospace);
    editori_->setFont(fontti);

    QSettings asetukset;
    editori_->asetaTabinLeveys(asetukset.value(QStringLiteral("tabinLeveys"), 4).toInt());
    restoreGeometry(asetukset.value(QStringLiteral("ikkuna")).toByteArray());
    if (!asetukset.contains(QStringLiteral("ikkuna")))
        resize(900, 650);

    QMenu *tiedosto = menuBar()->addMenu(QStringLiteral("&Tiedosto"));
    tiedosto->addAction(QStringLiteral("&Uusi"), QKeySequence::New, this, &Paaikkuna::uusi);
    tiedosto->addAction(QStringLiteral("&Avaa…"), QKeySequence::Open, this, &Paaikkuna::avaaDialogi);
    tiedosto->addAction(QStringLiteral("&Tallenna"), QKeySequence::Save, this, &Paaikkuna::tallenna);
    tiedosto->addAction(QStringLiteral("Tallenna &nimellä…"), QKeySequence(QStringLiteral("Ctrl+Shift+S")),
                        this, &Paaikkuna::tallennaNimella);
    tiedosto->addSeparator();
    tiedosto->addAction(QStringLiteral("&Lopeta"), QKeySequence::Quit, this, &QWidget::close);

    QMenu *nakyma = menuBar()->addMenu(QStringLiteral("&Näytä"));
    QMenu *tabi = nakyma->addMenu(QStringLiteral("&Tabin leveys"));
    auto *ryhma = new QActionGroup(this);
    for (int n : {2, 3, 4, 6, 8}) {
        QAction *a = tabi->addAction(QStringLiteral("%1 merkkiä").arg(n));
        a->setCheckable(true);
        a->setChecked(n == editori_->tabinLeveys());
        ryhma->addAction(a);
        connect(a, &QAction::triggered, this, [this, n] {
            editori_->asetaTabinLeveys(n);
            QSettings().setValue(QStringLiteral("tabinLeveys"), n);
        });
    }

    connect(editori_->document(), &QTextDocument::modificationChanged, this, &Paaikkuna::paivitaOtsikko);
    paivitaOtsikko();
}

void Paaikkuna::paivitaOtsikko()
{
    const QString nimi = polku_.isEmpty() ? QStringLiteral("Nimetön") : QFileInfo(polku_).fileName();
    setWindowTitle(QStringLiteral("%1%2 — Vihko %3")
                       .arg(nimi, editori_->document()->isModified() ? QStringLiteral("*") : QString(),
                            QStringLiteral(VIHKO_VERSIO)));
}

bool Paaikkuna::saakoHylata()
{
    if (!editori_->document()->isModified())
        return true;
    const auto v = QMessageBox::question(
        this, QStringLiteral("Vihko"), QStringLiteral("Tallennetaanko muutokset?"),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Save);
    if (v == QMessageBox::Save)
        return tallenna();
    return v == QMessageBox::Discard;
}

void Paaikkuna::uusi()
{
    if (!saakoHylata())
        return;
    polku_.clear();
    muoto_ = TiedostonMuoto();
    editori_->asetaTeksti(QString());
    paivitaOtsikko();
}

void Paaikkuna::avaaDialogi()
{
    if (!saakoHylata())
        return;
    const QString p = QFileDialog::getOpenFileName(this, QStringLiteral("Avaa"), QFileInfo(polku_).path(),
                                                   QStringLiteral("Tekstitiedostot (*.txt);;Kaikki (*)"));
    if (!p.isEmpty())
        avaa(p);
}

bool Paaikkuna::avaa(const QString &polku)
{
    QFile f(polku);
    if (!f.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, QStringLiteral("Vihko"),
                             QStringLiteral("Tiedostoa ei voitu avata:\n%1").arg(polku));
        return false;
    }
    muoto_ = TiedostonMuoto();
    editori_->asetaTeksti(puraTiedosto(f.readAll(), muoto_));
    polku_ = polku;
    paivitaOtsikko();
    return true;
}

bool Paaikkuna::tallenna()
{
    return polku_.isEmpty() ? tallennaNimella() : kirjoita(polku_);
}

bool Paaikkuna::tallennaNimella()
{
    QString p = QFileDialog::getSaveFileName(this, QStringLiteral("Tallenna nimellä"), polku_,
                                             QStringLiteral("Tekstitiedostot (*.txt);;Kaikki (*)"));
    if (p.isEmpty())
        return false;
    if (QFileInfo(p).suffix().isEmpty())
        p += QStringLiteral(".txt");
    return kirjoita(p);
}

bool Paaikkuna::kirjoita(const QString &polku)
{
    // QSaveFile kirjoittaa väliaikaiseen tiedostoon ja vaihtaa sen paikalleen vasta lopuksi:
    // keskeytynyt tallennus ei koskaan jätä puolikasta tiedostoa.
    QSaveFile f(polku);
    if (!f.open(QIODevice::WriteOnly) || f.write(koodaaTiedosto(editori_->teksti(), muoto_)) < 0 || !f.commit()) {
        QMessageBox::warning(this, QStringLiteral("Vihko"),
                             QStringLiteral("Tallennus epäonnistui:\n%1").arg(polku));
        return false;
    }
    polku_ = polku;
    editori_->document()->setModified(false);
    paivitaOtsikko();
    return true;
}

void Paaikkuna::closeEvent(QCloseEvent *e)
{
    if (!saakoHylata()) {
        e->ignore();
        return;
    }
    QSettings().setValue(QStringLiteral("ikkuna"), saveGeometry());
    e->accept();
}
