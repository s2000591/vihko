#include "paaikkuna.h"
#include "editori.h"
#include "sivupalkki.h"
#include "versio.h"

#include <QActionGroup>
#include <QApplication>
#include <QCloseEvent>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDatabase>
#include <QFontDialog>
#include <QMenuBar>
#include <QMessageBox>
#include <QSaveFile>
#include <QSettings>
#include <QSplitter>

Paaikkuna::Paaikkuna(QWidget *parent) : QMainWindow(parent), editori_(new Editori)
{
    sivupalkki_ = new Sivupalkki(editori_);
    jako_ = new QSplitter(this);
    jako_->addWidget(editori_);
    jako_->addWidget(sivupalkki_);
    jako_->setStretchFactor(0, 1);
    jako_->setStretchFactor(1, 0);
    jako_->setChildrenCollapsible(false);
    setCentralWidget(jako_);

    QSettings asetukset;
    QFont fontti(QStringLiteral("Consolas"), 11);
    if (!QFontInfo(fontti).fixedPitch())
        fontti = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    fontti.setStyleHint(QFont::Monospace);
    if (asetukset.contains(QStringLiteral("fontti")))
        fontti.fromString(asetukset.value(QStringLiteral("fontti")).toString());
    asetaFontti(fontti);

    editori_->asetaTabinLeveys(asetukset.value(QStringLiteral("tabinLeveys"), 4).toInt());
    restoreGeometry(asetukset.value(QStringLiteral("ikkuna")).toByteArray());
    if (!asetukset.contains(QStringLiteral("ikkuna")))
        resize(1100, 700);
    if (!jako_->restoreState(asetukset.value(QStringLiteral("jako")).toByteArray()))
        jako_->setSizes({780, 320});
    sivupalkki_->setVisible(asetukset.value(QStringLiteral("sivupalkki"), true).toBool());

    QMenu *tiedosto = menuBar()->addMenu(QStringLiteral("&Tiedosto"));
    tiedosto->addAction(QStringLiteral("&Uusi"), QKeySequence::New, this, &Paaikkuna::uusi);
    tiedosto->addAction(QStringLiteral("&Avaa…"), QKeySequence::Open, this, &Paaikkuna::avaaDialogi);
    tiedosto->addAction(QStringLiteral("&Tallenna"), QKeySequence::Save, this, &Paaikkuna::tallenna);
    tiedosto->addAction(QStringLiteral("Tallenna &nimellä…"), QKeySequence(QStringLiteral("Ctrl+Shift+S")),
                        this, &Paaikkuna::tallennaNimella);
    tiedosto->addSeparator();
    tiedosto->addAction(QStringLiteral("&Lopeta"), QKeySequence::Quit, this, &QWidget::close);

    // Muokkauskomentojen näppäimet käsittelee Editori itse (toimivat aina tekstikentässä);
    // valikossa ne näkyvät tekstinä \t:n jälkeen.
    QMenu *muokkaa = menuBar()->addMenu(QStringLiteral("&Muokkaa"));
    muokkaa->addAction(QStringLiteral("&Kumoa\tCtrl+Z"), editori_, &Editori::kumoa);
    muokkaa->addAction(QStringLiteral("&Tee uudelleen\tCtrl+Y"), editori_, &Editori::teeUudelleen);
    muokkaa->addSeparator();
    for (int t = 1; t <= 3; ++t)
        muokkaa->addAction(QStringLiteral("Otsikko &%1\tCtrl+%1").arg(t), editori_, [this, t] { editori_->asetaOtsikko(t); });
    muokkaa->addAction(QStringLiteral("&Poista otsikko\tCtrl+0"), editori_, [this] { editori_->asetaOtsikko(0); });
    muokkaa->addAction(QStringLiteral("Isot kirjaimet ta&vallisiksi\tCtrl+Shift+L"), editori_, &Editori::isotTavallisiksi);
    muokkaa->addSeparator();
    muokkaa->addAction(QStringLiteral("T&ehtävä tehty / tekemättä\tCtrl+Enter"), editori_, &Editori::vaihdaTehtava);
    muokkaa->addAction(QStringLiteral("&Sisennä\tTab"), editori_, [this] { editori_->sisennaRivit(true); });
    muokkaa->addAction(QStringLiteral("&Vähennä sisennystä\tShift+Tab"), editori_, [this] { editori_->sisennaRivit(false); });

    QMenu *nakyma = menuBar()->addMenu(QStringLiteral("&Näytä"));
    QAction *palkki = nakyma->addAction(QStringLiteral("&Sivupalkki"));
    palkki->setShortcut(QKeySequence(Qt::Key_F9));
    palkki->setCheckable(true);
    palkki->setChecked(sivupalkki_->isVisibleTo(this));
    connect(palkki, &QAction::toggled, sivupalkki_, &QWidget::setVisible);
    nakyma->addAction(QStringLiteral("&Fontti…"), this, &Paaikkuna::valitseFontti);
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

void Paaikkuna::asetaFontti(const QFont &f)
{
    editori_->setFont(f);
    sivupalkki_->asetaFontti(f);
}

void Paaikkuna::valitseFontti()
{
    bool ok = false;
    const QFont f = QFontDialog::getFont(&ok, editori_->font(), this, QStringLiteral("Fontti"),
                                         QFontDialog::MonospacedFonts);
    if (!ok)
        return;
    asetaFontti(f);
    QSettings().setValue(QStringLiteral("fontti"), f.toString());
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
    QSettings asetukset;
    asetukset.setValue(QStringLiteral("ikkuna"), saveGeometry());
    asetukset.setValue(QStringLiteral("jako"), jako_->saveState());
    asetukset.setValue(QStringLiteral("sivupalkki"), sivupalkki_->isVisible());
    e->accept();
}
