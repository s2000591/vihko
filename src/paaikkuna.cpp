#include "paaikkuna.h"
#include "asiakirja.h"
#include "hakupalkki.h"
#include "hehkukehys.h"
#include "sivupalkki.h"
#include "teema.h"
#include "varmuus.h"
#include "versio.h"

#include <QActionGroup>
#include <QApplication>
#include <QCloseEvent>
#include <QColorDialog>
#include <QDialog>
#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QDir>
#include <QListWidget>
#include <QLocale>
#include <QUrl>
#include <QFile>
#include <QFileDialog>
#include <QFileInfo>
#include <QFontDatabase>
#include <QFontDialog>
#include <QFormLayout>
#include <QInputDialog>
#include <QLabel>
#include <QMenuBar>
#include <QMessageBox>
#include <QMouseEvent>
#include <QPushButton>
#include <QSaveFile>
#include <QScrollArea>
#include <QSettings>
#include <QSplitter>
#include <QStatusBar>
#include <QTabBar>
#include <QTabWidget>
#include <QVBoxLayout>

Paaikkuna::Paaikkuna(QWidget *parent) : QMainWindow(parent)
{
    valilehdet_ = new QTabWidget;
    valilehdet_->setDocumentMode(true);
    valilehdet_->setTabsClosable(true);
    valilehdet_->setMovable(true);
    valilehdet_->tabBar()->installEventFilter(this);   // keskinapin klikkaus sulkee
    sivupalkki_ = new Sivupalkki;
    hakupalkki_ = new Hakupalkki;

    // Editorin alue: välilehdet ja niiden alla hakupalkki (piilossa, kunnes Ctrl+F).
    auto *editorinAlue = new QWidget;
    auto *alueenAsettelu = new QVBoxLayout(editorinAlue);
    alueenAsettelu->setContentsMargins(0, 0, 0, 0);
    alueenAsettelu->setSpacing(0);
    alueenAsettelu->addWidget(valilehdet_, 1);
    alueenAsettelu->addWidget(hakupalkki_);
    editorinKehys_ = new Hehkukehys(editorinAlue);
    palkinKehys_ = new Hehkukehys(sivupalkki_);
    jako_ = new QSplitter(this);
    jako_->addWidget(editorinKehys_);
    jako_->addWidget(palkinKehys_);
    jako_->setStretchFactor(0, 1);
    jako_->setStretchFactor(1, 0);
    jako_->setChildrenCollapsible(false);
    setCentralWidget(jako_);

    QSettings asetukset;
    fontti_ = QFont(QStringLiteral("Consolas"), 11);
    if (!QFontInfo(fontti_).fixedPitch())
        fontti_ = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    fontti_.setStyleHint(QFont::Monospace);
    if (asetukset.contains(QStringLiteral("fontti")))
        fontti_.fromString(asetukset.value(QStringLiteral("fontti")).toString());
    tabinLeveys_ = asetukset.value(QStringLiteral("tabinLeveys"), 4).toInt();
    zoom_ = qBound(50, asetukset.value(QStringLiteral("zoomaus"), 100).toInt(), 300);
    automaattinen_ = asetukset.value(QStringLiteral("automaattitallennus"), true).toBool();

    // Tilarivi (v0.3.0).
    sijainti_ = new QLabel;
    sanat_ = new QLabel;
    muoto_ = new QLabel;
    zoomTila_ = new QLabel;
    for (QLabel *l : {sanat_, muoto_, zoomTila_})
        statusBar()->addPermanentWidget(l);
    statusBar()->addWidget(sijainti_);
    statusBar()->setSizeGripEnabled(false);
    sanaAjastin_ = new QTimer(this);
    sanaAjastin_->setSingleShot(true);
    sanaAjastin_->setInterval(300);
    connect(sanaAjastin_, &QTimer::timeout, this, &Paaikkuna::paivitaSanat);

    connect(valilehdet_, &QTabWidget::tabCloseRequested, this, &Paaikkuna::suljeValilehti);
    connect(valilehdet_, &QTabWidget::currentChanged, this, [this] {
        // Välilehteä vaihtaessa edellinen tallennetaan (automaattitallennus).
        if (edellinen_ && edellinen_ != nykyinen())
            tallennaAutomaattisesti(edellinen_);
        edellinen_ = nykyinen();
        sivupalkki_->asetaEditori(nykyinen());
        hakupalkki_->asetaEditori(nykyinen());
        paivitaNimet();
        paivitaTila();
        paivitaSanat();
        if (nykyinen())
            nykyinen()->setFocus();
    });

    // --- Tiedosto ---
    QMenu *tiedosto = menuBar()->addMenu(QStringLiteral("&Tiedosto"));
    QAction *uusi = tiedosto->addAction(QStringLiteral("&Uusi välilehti"), this, [this] {
        valilehdet_->setCurrentWidget(uusiValilehti());
    });
    uusi->setShortcuts({QKeySequence::New, QKeySequence(QStringLiteral("Ctrl+T"))});
    tiedosto->addAction(QStringLiteral("&Avaa…"), QKeySequence::Open, this, &Paaikkuna::avaaDialogi);
    viimeisimmat_ = tiedosto->addMenu(QStringLiteral("&Viimeisimmät"));
    connect(viimeisimmat_, &QMenu::aboutToShow, this, &Paaikkuna::rakennaViimeisimmat);
    tiedosto->addAction(QStringLiteral("&Tallenna"), QKeySequence::Save, this, [this] { tallenna(nykyinen()); });
    tiedosto->addAction(QStringLiteral("Tallenna &nimellä…"), QKeySequence(QStringLiteral("Ctrl+Shift+S")), this,
                        [this] { tallennaNimella(nykyinen()); });
    tiedosto->addAction(QStringLiteral("Tallenna &kaikki"), QKeySequence(QStringLiteral("Ctrl+Alt+S")), this, [this] {
        for (Asiakirja *a : asiakirjat())
            if (a->document()->isModified() && !tallenna(a))
                return;
    });
    automaattinenValinta_ = tiedosto->addAction(QStringLiteral("Automaattinen &tallennus"));
    automaattinenValinta_->setCheckable(true);
    automaattinenValinta_->setChecked(automaattinen_);
    automaattinenValinta_->setToolTip(QStringLiteral("Tallentaa 2 s kirjoitustauon jälkeen, välilehteä vaihtaessa ja ikkunasta poistuttaessa"));
    connect(automaattinenValinta_, &QAction::toggled, this, &Paaikkuna::asetaAutomaattitallennus);
    tiedosto->addAction(QStringLiteral("Aiemmat &versiot…"), this, &Paaikkuna::aiemmatVersiot);
    tiedosto->addSeparator();
    tiedosto->addAction(QStringLiteral("&Sulje välilehti"), QKeySequence(QStringLiteral("Ctrl+W")), this,
                        [this] { suljeValilehti(valilehdet_->currentIndex()); });
    tiedosto->addAction(QStringLiteral("&Lopeta"), QKeySequence::Quit, this, &QWidget::close);

    // --- Muokkaa ---
    // Muokkauskomentojen näppäimet käsittelee Editori itse (toimivat aina tekstikentässä);
    // valikossa ne näkyvät tekstinä \t:n jälkeen.
    auto komento = [this](void (Editori::*f)()) {
        return [this, f] {
            if (nykyinen())
                (nykyinen()->*f)();
        };
    };
    QMenu *muokkaa = menuBar()->addMenu(QStringLiteral("&Muokkaa"));
    muokkaa->addAction(QStringLiteral("&Kumoa\tCtrl+Z"), this, komento(&Editori::kumoa));
    muokkaa->addAction(QStringLiteral("&Tee uudelleen\tCtrl+Y"), this, komento(&Editori::teeUudelleen));
    muokkaa->addSeparator();
    muokkaa->addAction(QStringLiteral("&Etsi…"), QKeySequence::Find, this, [this] { hakupalkki_->avaa(nykyinen(), false); });
    muokkaa->addAction(QStringLiteral("&Korvaa…"), QKeySequence(QStringLiteral("Ctrl+H")), this,
                       [this] { hakupalkki_->avaa(nykyinen(), true); });
    muokkaa->addAction(QStringLiteral("Etsi &seuraava"), QKeySequence(Qt::Key_F3), this, [this] { hakupalkki_->seuraava(false); });
    muokkaa->addAction(QStringLiteral("Etsi e&dellinen"), QKeySequence(Qt::SHIFT | Qt::Key_F3), this,
                       [this] { hakupalkki_->seuraava(true); });
    muokkaa->addAction(QStringLiteral("Siirry &riville…"), QKeySequence(QStringLiteral("Ctrl+G")), this, &Paaikkuna::siirryRiville);
    muokkaa->addSeparator();
    for (int t = 1; t <= 3; ++t)
        muokkaa->addAction(QStringLiteral("Otsikko &%1\tCtrl+%1").arg(t), this, [this, t] {
            if (nykyinen())
                nykyinen()->asetaOtsikko(t);
        });
    muokkaa->addAction(QStringLiteral("&Poista otsikko\tCtrl+0"), this, [this] {
        if (nykyinen())
            nykyinen()->asetaOtsikko(0);
    });
    muokkaa->addAction(QStringLiteral("Isot kirjaimet ta&vallisiksi\tCtrl+Shift+L"), this,
                       komento(&Editori::isotTavallisiksi));
    muokkaa->addSeparator();
    muokkaa->addAction(QStringLiteral("T&ehtävä tehty / tekemättä\tCtrl+Enter"), this, komento(&Editori::vaihdaTehtava));
    muokkaa->addAction(QStringLiteral("&Sisennä\tTab"), this, [this] {
        if (nykyinen())
            nykyinen()->sisennaRivit(true);
    });
    muokkaa->addAction(QStringLiteral("&Vähennä sisennystä\tShift+Tab"), this, [this] {
        if (nykyinen())
            nykyinen()->sisennaRivit(false);
    });

    // --- Näytä ---
    QMenu *nakyma = menuBar()->addMenu(QStringLiteral("&Näytä"));
    QAction *palkki = nakyma->addAction(QStringLiteral("&Sivupalkki"));
    palkki->setShortcut(QKeySequence(Qt::Key_F9));
    palkki->setCheckable(true);
    nakyma->addSeparator();
    nakyma->addAction(QStringLiteral("Taita / avaa &osio"), QKeySequence(QStringLiteral("Ctrl+M")), this, [this] {
        if (nykyinen())
            nykyinen()->vaihdaTaitto();
    });
    nakyma->addAction(QStringLiteral("Taita kaikki / avaa kaikki"), QKeySequence(QStringLiteral("Ctrl+Shift+M")), this, [this] {
        if (nykyinen())
            nykyinen()->taitaKaikki(!nykyinen()->onkoTaitettuja());
    });
    nakyma->addSeparator();
    QAction *suurenna = nakyma->addAction(QStringLiteral("&Suurenna"), this, [this] { zoomaa(1); });
    suurenna->setShortcuts({QKeySequence(Qt::CTRL | Qt::Key_Plus), QKeySequence(Qt::CTRL | Qt::Key_Equal)});
    QAction *pienenna = nakyma->addAction(QStringLiteral("&Pienennä"), this, [this] { zoomaa(-1); });
    pienenna->setShortcut(QKeySequence(Qt::CTRL | Qt::Key_Minus));
    // Ei Ctrl+Alt+0: suomalaisella näppäimistöllä se on AltGr+0 eli "}". Ctrl+0 on otsikon poisto.
    nakyma->addAction(QStringLiteral("Alkuperäinen &koko"), QKeySequence(QKeyCombination(Qt::ControlModifier | Qt::KeypadModifier, Qt::Key_0)),
                      this, [this] { zoomaa(0); });
    nakyma->addSeparator();
    QMenu *teemat = nakyma->addMenu(QStringLiteral("&Teema"));
    teemaValinnat_ = new QActionGroup(this);
    for (const Teema &t : valmiitTeemat()) {
        QAction *a = teemat->addAction(t.nimi);
        a->setCheckable(true);
        a->setData(t.tunnus);
        teemaValinnat_->addAction(a);
        connect(a, &QAction::triggered, this, [this, tunnus = t.tunnus] { asetaTeemaTunnuksella(tunnus); });
    }
    nakyma->addAction(QStringLiteral("&Värit…"), this, &Paaikkuna::muokkaaVareja);
    nakyma->addAction(QStringLiteral("&Fontti…"), this, &Paaikkuna::valitseFontti);
    QMenu *tabi = nakyma->addMenu(QStringLiteral("Tabin &leveys"));
    auto *ryhma = new QActionGroup(this);
    for (int n : {2, 3, 4, 6, 8}) {
        QAction *a = tabi->addAction(QStringLiteral("%1 merkkiä").arg(n));
        a->setCheckable(true);
        a->setChecked(n == tabinLeveys_);
        ryhma->addAction(a);
        connect(a, &QAction::triggered, this, [this, n] {
            tabinLeveys_ = n;
            for (Asiakirja *d : asiakirjat())
                d->asetaTabinLeveys(n);
            QSettings().setValue(QStringLiteral("tabinLeveys"), n);
        });
    }

    // --- Ohje (v0.4.0) ---
    auto lueResurssi = [](const QString &polku) {
        QFile f(polku);
        return f.open(QIODevice::ReadOnly) ? QString::fromUtf8(f.readAll()) : QString();
    };
    QMenu *ohje = menuBar()->addMenu(QStringLiteral("&Ohje"));
    ohje->addAction(QStringLiteral("&Muutosloki"), this, [this, lueResurssi] {
        naytaTeksti(QStringLiteral("Muutosloki"), lueResurssi(QStringLiteral(":/docs/historia.md")));
    });
    ohje->addAction(QStringLiteral("&Pikanäppäimet"), this, [this, lueResurssi] {
        naytaTeksti(QStringLiteral("Pikanäppäimet"), lueResurssi(QStringLiteral(":/docs/pikanappaimet.md")));
    });
    ohje->addSeparator();
    ohje->addAction(QStringLiteral("&Tietoja Vihkosta"), this, [this] {
        QMessageBox::about(this, QStringLiteral("Tietoja Vihkosta"),
                           QStringLiteral("<b>Vihko %1</b><br>Muistiinpanoeditori .txt-tiedostoille.<br><br>"
                                          "Qt %2<br>github.com/s2000591/vihko")
                               .arg(QStringLiteral(VIHKO_VERSIO), QLatin1String(qVersion())));
    });

    // Välilehtien vaihto: Ctrl+Tab / Ctrl+Shift+Tab ja Ctrl+PgDown / Ctrl+PgUp.
    auto *seuraava = new QAction(this);
    seuraava->setShortcuts({QKeySequence(QStringLiteral("Ctrl+Tab")), QKeySequence(QStringLiteral("Ctrl+PgDown"))});
    connect(seuraava, &QAction::triggered, this, [this] {
        valilehdet_->setCurrentIndex((valilehdet_->currentIndex() + 1) % valilehdet_->count());
    });
    auto *edellinen = new QAction(this);
    edellinen->setShortcuts({QKeySequence(QStringLiteral("Ctrl+Shift+Tab")), QKeySequence(QStringLiteral("Ctrl+PgUp"))});
    connect(edellinen, &QAction::triggered, this, [this] {
        const int n = valilehdet_->count();
        valilehdet_->setCurrentIndex((valilehdet_->currentIndex() + n - 1) % n);
    });
    addActions({seuraava, edellinen});

    restoreGeometry(asetukset.value(QStringLiteral("ikkuna")).toByteArray());
    if (!asetukset.contains(QStringLiteral("ikkuna")))
        resize(1100, 700);
    if (!jako_->restoreState(asetukset.value(QStringLiteral("jako")).toByteArray()))
        jako_->setSizes({780, 320});
    const bool palkkiNakyy = asetukset.value(QStringLiteral("sivupalkki"), true).toBool();
    palkinKehys_->setVisible(palkkiNakyy);
    palkki->setChecked(palkkiNakyy);
    connect(palkki, &QAction::toggled, palkinKehys_, &QWidget::setVisible);

    asetaTeemaTunnuksella(asetukset.value(QStringLiteral("teema"), QStringLiteral("vaalea")).toString());
    asetaFontti(fontti_);
    uusiValilehti();
    paivitaTila();

    // Päivityksen jälkeen ensimmäisellä käynnistyksellä vihje muutoslokiin.
    const QString nahty = asetukset.value(QStringLiteral("nahtyVersio")).toString();
    if (nahty != QStringLiteral(VIHKO_VERSIO)) {
        if (!nahty.isEmpty())
            statusBar()->showMessage(QStringLiteral("Päivitetty: Vihko %1. Uutta: Ohje → Muutosloki").arg(QStringLiteral(VIHKO_VERSIO)), 20000);
        asetukset.setValue(QStringLiteral("nahtyVersio"), QStringLiteral(VIHKO_VERSIO));
    }
}

void Paaikkuna::naytaTeksti(const QString &otsikko, const QString &teksti)
{
    // Vihko-formaatilla (otsikot, listat, lihavointi) korostettuna, vain luku.
    QDialog d(this);
    d.setWindowTitle(QStringLiteral("%1 — Vihko %2").arg(otsikko, QStringLiteral(VIHKO_VERSIO)));
    auto *e = new Editori;
    e->setReadOnly(true);
    e->setFont(zoomattuFontti());
    e->asetaTabinLeveys(tabinLeveys_);
    e->asetaTeksti(teksti.isEmpty() ? QStringLiteral("(ei löytynyt)") : teksti);
    auto *napit = new QDialogButtonBox(QDialogButtonBox::Close);
    connect(napit, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    auto *l = new QVBoxLayout(&d);
    l->addWidget(e, 1);
    l->addWidget(napit);
    d.resize(860, 680);
    d.exec();
}

// --- Välilehdet ------------------------------------------------------------------------------

Asiakirja *Paaikkuna::nykyinen() const
{
    return qobject_cast<Asiakirja *>(valilehdet_->currentWidget());
}

QList<Asiakirja *> Paaikkuna::asiakirjat() const
{
    QList<Asiakirja *> l;
    for (int i = 0; i < valilehdet_->count(); ++i)
        l.append(qobject_cast<Asiakirja *>(valilehdet_->widget(i)));
    return l;
}

Asiakirja *Paaikkuna::uusiValilehti()
{
    auto *a = new Asiakirja;
    a->setFont(zoomattuFontti());
    a->asetaTabinLeveys(tabinLeveys_);
    connect(a->document(), &QTextDocument::modificationChanged, this, &Paaikkuna::paivitaNimet);
    connect(a, &Editori::zoomausPyynto, this, &Paaikkuna::zoomaa);
    connect(a, &QTextEdit::cursorPositionChanged, this, [this, a] {
        if (a == nykyinen())
            paivitaTila();
    });
    connect(a, &QTextEdit::textChanged, this, [this, a] {
        if (a == nykyinen())
            sanaAjastin_->start();
    });
    a->tallennusAjastin.setSingleShot(true);
    a->tallennusAjastin.setInterval(tallennusViive);
    connect(&a->tallennusAjastin, &QTimer::timeout, this, [this, a] { tallennaAutomaattisesti(a); });
    connect(a->document(), &QTextDocument::contentsChanged, this, [this, a] {
        if (automaattinen_ && !a->polku.isEmpty() && a->document()->isModified())
            a->tallennusAjastin.start();
    });
    connect(a, &Editori::tiedostotPudotettu, this, [this](const QStringList &polut) {
        for (const QString &p : polut)
            avaa(p);
    });
    valilehdet_->addTab(a, QString());
    paivitaNimet();
    return a;
}

void Paaikkuna::paivitaNimet()
{
    const QString merkki = teema().tallentamaton;
    for (int i = 0; i < valilehdet_->count(); ++i) {
        auto *a = qobject_cast<Asiakirja *>(valilehdet_->widget(i));
        const QString nimi = a->polku.isEmpty() ? QStringLiteral("Nimetön") : QFileInfo(a->polku).fileName();
        valilehdet_->setTabText(i, a->document()->isModified() ? nimi + u' ' + merkki : nimi);
        valilehdet_->setTabToolTip(i, a->polku);
    }
    const Asiakirja *a = nykyinen();
    const QString nimi = !a ? QString() : a->polku.isEmpty() ? QStringLiteral("Nimetön") : QFileInfo(a->polku).fileName();
    const bool muokattu = a && a->document()->isModified();
    setWindowTitle(QStringLiteral("%1%2 — Vihko %3")
                       .arg(nimi, muokattu ? u' ' + merkki : QString(), QStringLiteral(VIHKO_VERSIO)));
}

bool Paaikkuna::suljeValilehti(int i)
{
    auto *a = qobject_cast<Asiakirja *>(valilehdet_->widget(i));
    if (!a)
        return true;
    tallennaAutomaattisesti(a);
    if (a->document()->isModified()) {
        valilehdet_->setCurrentIndex(i);
        if (!saakoHylata(a))
            return false;
    }
    if (a == edellinen_)
        edellinen_ = nullptr;
    valilehdet_->removeTab(i);
    a->deleteLater();
    if (valilehdet_->count() == 0)
        uusiValilehti();
    paivitaNimet();
    return true;
}

bool Paaikkuna::eventFilter(QObject *o, QEvent *e)
{
    if (o == valilehdet_->tabBar() && e->type() == QEvent::MouseButtonRelease) {
        auto *m = static_cast<QMouseEvent *>(e);
        if (m->button() == Qt::MiddleButton) {
            const int i = valilehdet_->tabBar()->tabAt(m->position().toPoint());
            if (i >= 0)
                suljeValilehti(i);
            return true;
        }
    }
    return QMainWindow::eventFilter(o, e);
}

// --- Tiedostot -------------------------------------------------------------------------------

bool Paaikkuna::saakoHylata(Asiakirja *a)
{
    if (!a || !a->document()->isModified())
        return true;
    const QString nimi = a->polku.isEmpty() ? QStringLiteral("Nimetön") : QFileInfo(a->polku).fileName();
    const auto v = QMessageBox::question(
        this, QStringLiteral("Vihko"), QStringLiteral("Tallennetaanko muutokset tiedostoon %1?").arg(nimi),
        QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel, QMessageBox::Save);
    if (v == QMessageBox::Save)
        return tallenna(a);
    return v == QMessageBox::Discard;
}

void Paaikkuna::avaaDialogi()
{
    const QString kansio = nykyinen() ? QFileInfo(nykyinen()->polku).path() : QString();
    const QStringList polut = QFileDialog::getOpenFileNames(this, QStringLiteral("Avaa"), kansio,
                                                            QStringLiteral("Tekstitiedostot (*.txt);;Kaikki (*)"));
    for (const QString &p : polut)
        avaa(p);
}

bool Paaikkuna::avaa(const QString &polku)
{
    const QString kanoninen = QFileInfo(polku).absoluteFilePath();
    for (Asiakirja *a : asiakirjat()) {
        if (!a->polku.isEmpty() && QFileInfo(a->polku).absoluteFilePath() == kanoninen) {
            valilehdet_->setCurrentWidget(a);   // jo auki
            lisaaViimeisimpiin(kanoninen);
            return true;
        }
    }
    QFile f(polku);
    if (!f.open(QIODevice::ReadOnly)) {
        QMessageBox::warning(this, QStringLiteral("Vihko"), QStringLiteral("Tiedostoa ei voitu avata:\n%1").arg(polku));
        return false;
    }
    // Tyhjä nimetön välilehti käytetään uudelleen (kuten käynnistyksen jälkeen).
    Asiakirja *a = nykyinen() && nykyinen()->tyhjaNimeton() ? nykyinen() : uusiValilehti();
    a->muoto = TiedostonMuoto();
    const QByteArray data = f.readAll();
    Varmuus().tallenna(kanoninen, data);   // avaushetken sisältö talteen
    a->asetaTeksti(puraTiedosto(data, a->muoto));
    a->polku = kanoninen;
    valilehdet_->setCurrentWidget(a);
    paivitaNimet();
    paivitaTila();
    paivitaSanat();
    lisaaViimeisimpiin(kanoninen);
    return true;
}

void Paaikkuna::palautaIstunto()
{
    QSettings s;
    const QStringList polut = s.value(QStringLiteral("avoimet")).toStringList();
    const int valittu = s.value(QStringLiteral("valittu"), 0).toInt();
    for (const QString &p : polut)
        if (QFileInfo::exists(p))
            avaa(p);
    if (valittu >= 0 && valittu < valilehdet_->count())
        valilehdet_->setCurrentIndex(valittu);
}

bool Paaikkuna::tallenna(Asiakirja *a)
{
    if (!a)
        return false;
    return a->polku.isEmpty() ? tallennaNimella(a) : kirjoita(a, a->polku);
}

bool Paaikkuna::tallennaNimella(Asiakirja *a)
{
    if (!a)
        return false;
    valilehdet_->setCurrentWidget(a);
    QString p = QFileDialog::getSaveFileName(this, QStringLiteral("Tallenna nimellä"), a->polku,
                                             QStringLiteral("Tekstitiedostot (*.txt);;Kaikki (*)"));
    if (p.isEmpty())
        return false;
    if (QFileInfo(p).suffix().isEmpty())
        p += QStringLiteral(".txt");
    return kirjoita(a, p);
}

bool Paaikkuna::kirjoita(Asiakirja *a, const QString &polku, bool hiljaa)
{
    // QSaveFile kirjoittaa väliaikaiseen tiedostoon ja vaihtaa sen paikalleen vasta lopuksi:
    // keskeytynyt tallennus ei koskaan jätä puolikasta tiedostoa.
    const QByteArray data = koodaaTiedosto(a->teksti(), a->muoto);
    QSaveFile f(polku);
    if (!f.open(QIODevice::WriteOnly) || f.write(data) < 0 || !f.commit()) {
        if (hiljaa)
            statusBar()->showMessage(QStringLiteral("Automaattinen tallennus epäonnistui: %1").arg(polku), 15000);
        else
            QMessageBox::warning(this, QStringLiteral("Vihko"), QStringLiteral("Tallennus epäonnistui:\n%1").arg(polku));
        return false;
    }
    a->tallennusAjastin.stop();
    Varmuus().tallenna(polku, data);
    a->document()->setModified(false);
    paivitaNimet();
    lisaaViimeisimpiin(a->polku);
    return true;
}

void Paaikkuna::closeEvent(QCloseEvent *e)
{
    tallennaKaikkiAutomaattisesti();   // nimetyt ilman kyselyä; nimettömät kysytään alla
    for (Asiakirja *a : asiakirjat()) {
        if (a->document()->isModified()) {
            valilehdet_->setCurrentWidget(a);
            if (!saakoHylata(a)) {
                e->ignore();
                return;
            }
        }
    }
    QStringList avoimet;
    int valittu = 0;
    for (Asiakirja *a : asiakirjat()) {
        if (a == nykyinen())
            valittu = avoimet.size();
        if (!a->polku.isEmpty())
            avoimet.append(a->polku);
    }
    QSettings s;
    s.setValue(QStringLiteral("avoimet"), avoimet);
    s.setValue(QStringLiteral("valittu"), valittu);
    s.setValue(QStringLiteral("ikkuna"), saveGeometry());
    s.setValue(QStringLiteral("jako"), jako_->saveState());
    s.setValue(QStringLiteral("sivupalkki"), palkinKehys_->isVisible());
    e->accept();
}

// --- Automaattitallennus ja aiemmat versiot ---------------------------------------------------

void Paaikkuna::asetaAutomaattitallennus(bool paalla)
{
    automaattinen_ = paalla;
    QSettings().setValue(QStringLiteral("automaattitallennus"), paalla);
    if (automaattinenValinta_ && automaattinenValinta_->isChecked() != paalla)
        automaattinenValinta_->setChecked(paalla);
    if (paalla)
        tallennaKaikkiAutomaattisesti();
    else
        for (Asiakirja *a : asiakirjat())
            a->tallennusAjastin.stop();
}

void Paaikkuna::tallennaAutomaattisesti(Asiakirja *a)
{
    if (automaattinen_ && a && !a->polku.isEmpty() && a->document()->isModified())
        kirjoita(a, a->polku, true);
}

void Paaikkuna::tallennaKaikkiAutomaattisesti()
{
    for (Asiakirja *a : asiakirjat())
        tallennaAutomaattisesti(a);
}

void Paaikkuna::changeEvent(QEvent *e)
{
    QMainWindow::changeEvent(e);
    // Ikkunasta poistuttaessa (toinen ohjelma eteen) kaikki tallennetaan.
    if (e->type() == QEvent::ActivationChange && !isActiveWindow())
        tallennaKaikkiAutomaattisesti();
}

void Paaikkuna::aiemmatVersiot()
{
    Asiakirja *a = nykyinen();
    if (!a || a->polku.isEmpty()) {
        QMessageBox::information(this, QStringLiteral("Aiemmat versiot"),
                                 QStringLiteral("Tiedostoa ei ole vielä tallennettu, joten aiempia versioita ei ole."));
        return;
    }
    tallennaAutomaattisesti(a);
    const Varmuus varmuus;
    const QList<Versio> versiot = varmuus.versiot(a->polku);

    QDialog d(this);
    d.setWindowTitle(QStringLiteral("Aiemmat versiot: %1").arg(QFileInfo(a->polku).fileName()));
    auto *lista = new QListWidget;
    auto *esikatselu = new Editori;
    esikatselu->setReadOnly(true);
    esikatselu->setFont(zoomattuFontti());
    esikatselu->asetaTabinLeveys(tabinLeveys_);
    const QLocale fi(QLocale::Finnish);
    for (const Versio &v : versiot) {
        const qint64 ika = v.aika.secsTo(QDateTime::currentDateTime());
        const QString milloin = ika < 60     ? QStringLiteral("juuri nyt")
                                : ika < 3600 ? QStringLiteral("%1 min sitten").arg(ika / 60)
                                : ika < 86400 ? QStringLiteral("%1 h sitten").arg(ika / 3600)
                                              : QStringLiteral("%1 pv sitten").arg(ika / 86400);
        auto *i = new QListWidgetItem(QStringLiteral("%1   (%2, %3)")
                                          .arg(v.aika.toString(QStringLiteral("d.M.yyyy H.mm.ss")), milloin,
                                               fi.formattedDataSize(v.koko, 1, QLocale::DataSizeTraditionalFormat)));
        i->setData(Qt::UserRole, v.polku);
        lista->addItem(i);
    }
    auto lue = [&a](const QString &polku) {
        QFile f(polku);
        TiedostonMuoto m;
        return f.open(QIODevice::ReadOnly) ? puraTiedosto(f.readAll(), m) : QString();
    };
    connect(lista, &QListWidget::currentItemChanged, &d, [&](QListWidgetItem *i) {
        if (i)
            esikatselu->asetaTeksti(lue(i->data(Qt::UserRole).toString()));
    });
    auto *jako = new QSplitter;
    jako->addWidget(lista);
    jako->addWidget(esikatselu);
    jako->setSizes({300, 600});

    auto *napit = new QDialogButtonBox(QDialogButtonBox::Close);
    QPushButton *palauta = napit->addButton(QStringLiteral("&Palauta tämä versio"), QDialogButtonBox::AcceptRole);
    QPushButton *kansio = napit->addButton(QStringLiteral("Avaa &kansio"), QDialogButtonBox::ActionRole);
    palauta->setToolTip(QStringLiteral("Korvaa tiedoston sisällön. Ctrl+Z tuo nykyisen takaisin, ja nykyinen jää myös varmuuskopioihin."));
    palauta->setEnabled(!versiot.isEmpty());
    connect(napit, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    connect(palauta, &QPushButton::clicked, &d, &QDialog::accept);
    connect(kansio, &QPushButton::clicked, &d, [&] {
        QDir().mkpath(varmuus.kansio(a->polku));
        QDesktopServices::openUrl(QUrl::fromLocalFile(varmuus.kansio(a->polku)));
    });
    auto *l = new QVBoxLayout(&d);
    if (versiot.isEmpty())
        l->addWidget(new QLabel(QStringLiteral("Tästä tiedostosta ei ole vielä varmuuskopioita.")));
    l->addWidget(jako, 1);
    l->addWidget(napit);
    d.resize(1000, 620);
    if (!versiot.isEmpty())
        lista->setCurrentRow(0);
    if (d.exec() != QDialog::Accepted || !lista->currentItem())
        return;
    a->korvaaKaikkiTeksti(lue(lista->currentItem()->data(Qt::UserRole).toString()));
    statusBar()->showMessage(QStringLiteral("Versio palautettu. Ctrl+Z kumoaa."), 8000);
}

// --- Ulkoasu ---------------------------------------------------------------------------------

void Paaikkuna::asetaFontti(const QFont &f)
{
    fontti_ = f;
    for (Asiakirja *a : asiakirjat())
        a->setFont(zoomattuFontti());
    sivupalkki_->asetaFontti(f);
}

QFont Paaikkuna::zoomattuFontti() const
{
    QFont f = fontti_;
    if (zoom_ != 100 && f.pointSizeF() > 0)
        f.setPointSizeF(f.pointSizeF() * zoom_ / 100.0);
    return f;
}

void Paaikkuna::zoomaa(int askelia)
{
    // Ctrl++ / Ctrl+- / Ctrl+rulla: fonttikoko kaikissa välilehdissä, muistetaan.
    static const QList<int> tasot{50, 60, 70, 80, 90, 100, 110, 120, 135, 150, 175, 200, 250, 300};
    int i = 0;
    while (i < tasot.size() - 1 && tasot[i] < zoom_)
        ++i;
    const int uusi = askelia == 0 ? 100 : tasot[qBound(0, i + askelia, int(tasot.size()) - 1)];
    if (uusi == zoom_)
        return;
    zoom_ = uusi;
    QSettings().setValue(QStringLiteral("zoomaus"), zoom_);
    for (Asiakirja *a : asiakirjat())
        a->asetaZoomFontti(zoomattuFontti());
    paivitaTila();
}

// --- Tilarivi, siirtyminen ja viimeisimmät ---------------------------------------------------

void Paaikkuna::paivitaTila()
{
    const Asiakirja *a = nykyinen();
    if (!a)
        return;
    const QTextCursor c = a->textCursor();
    sijainti_->setText(QStringLiteral("Rivi %1 / %2   Sarake %3")
                           .arg(c.blockNumber() + 1)
                           .arg(a->document()->blockCount())
                           .arg(c.positionInBlock() + 1));
    const char *merkisto = a->muoto.merkisto == TiedostonMuoto::Utf8      ? "UTF-8"
                           : a->muoto.merkisto == TiedostonMuoto::Utf8Bom ? "UTF-8 (BOM)"
                                                                          : "ANSI";
    muoto_->setText(QStringLiteral("  %1 · %2  ").arg(QLatin1String(merkisto), a->muoto.crlf ? QStringLiteral("CRLF") : QStringLiteral("LF")));
    zoomTila_->setText(QStringLiteral("%1 %").arg(zoom_));
    zoomTila_->setToolTip(QStringLiteral("Suurenna Ctrl++, pienennä Ctrl+-, alkuperäinen Ctrl+Numpad 0"));
}

void Paaikkuna::paivitaSanat()
{
    const Asiakirja *a = nykyinen();
    if (!a)
        return;
    const QString t = a->document()->toRawText();
    int sanoja = 0;
    bool sanassa = false;
    for (const QChar ch : t) {
        const bool kirjain = ch.isLetterOrNumber();
        if (kirjain && !sanassa)
            ++sanoja;
        sanassa = kirjain || (sanassa && (ch == u'-' || ch == u'\''));
    }
    sanat_->setText(QStringLiteral("%1 %2").arg(QLocale(QLocale::Finnish).toString(sanoja), sanoja == 1 ? QStringLiteral("sana") : QStringLiteral("sanaa")));
}

void Paaikkuna::siirryRiville()
{
    Asiakirja *a = nykyinen();
    if (!a)
        return;
    bool ok = false;
    const int rivi = QInputDialog::getInt(this, QStringLiteral("Siirry riville"),
                                          QStringLiteral("Rivi (1–%1):").arg(a->document()->blockCount()),
                                          a->textCursor().blockNumber() + 1, 1, a->document()->blockCount(), 1, &ok);
    if (ok)
        a->siirryRiville(rivi);
}

void Paaikkuna::lisaaViimeisimpiin(const QString &polku)
{
    QSettings s;
    QStringList l = s.value(QStringLiteral("viimeisimmat")).toStringList();
    l.removeAll(polku);
    l.prepend(polku);
    while (l.size() > 12)
        l.removeLast();
    s.setValue(QStringLiteral("viimeisimmat"), l);
}

void Paaikkuna::rakennaViimeisimmat()
{
    viimeisimmat_->clear();
    const QStringList l = QSettings().value(QStringLiteral("viimeisimmat")).toStringList();
    int n = 0;
    for (const QString &p : l) {
        const bool olemassa = QFileInfo::exists(p);
        const QString numero = n < 9 ? QStringLiteral("&%1  ").arg(n + 1) : QStringLiteral("    ");
        QAction *a = viimeisimmat_->addAction(numero + QFileInfo(p).fileName() + QStringLiteral("   —   ") + QFileInfo(p).path(),
                                              this, [this, p] { avaa(p); });
        a->setEnabled(olemassa);
        ++n;
    }
    if (l.isEmpty())
        viimeisimmat_->addAction(QStringLiteral("(tyhjä)"))->setEnabled(false);
    viimeisimmat_->addSeparator();
    viimeisimmat_->addAction(QStringLiteral("Tyhjennä lista"), this, [] { QSettings().remove(QStringLiteral("viimeisimmat")); })
        ->setEnabled(!l.isEmpty());
}

void Paaikkuna::valitseFontti()
{
    bool ok = false;
    const QFont f = QFontDialog::getFont(&ok, fontti_, this, QStringLiteral("Fontti"), QFontDialog::MonospacedFonts);
    if (!ok)
        return;
    asetaFontti(f);
    QSettings().setValue(QStringLiteral("fontti"), f.toString());
}

void Paaikkuna::asetaTeemaTunnuksella(const QString &tunnus)
{
    asetaTeema(lataaTeema(tunnus));
    QSettings().setValue(QStringLiteral("teema"), teema().tunnus);
    for (QAction *a : teemaValinnat_->actions())
        a->setChecked(a->data().toString() == teema().tunnus);
    sovellaTeema();
}

void Paaikkuna::sovellaTeema()
{
    qApp->setPalette(sovelluksenPaletti(teema()));
    for (Asiakirja *a : asiakirjat())
        a->paivitaTeema();
    sivupalkki_->opas()->paivitaTeema();
    editorinKehys_->paivitaTeema();
    palkinKehys_->paivitaTeema();
    paivitaNimet();
}

void Paaikkuna::muokkaaVareja()
{
    // Jokaisen roolin väri vaihdettavissa; muutokset tallentuvat nykyiselle teemalle.
    QDialog d(this);
    d.setWindowTitle(QStringLiteral("Värit: %1").arg(teema().nimi));
    auto *ulko = new QVBoxLayout(&d);
    auto *alue = new QScrollArea;
    alue->setWidgetResizable(true);
    auto *sisus = new QWidget;
    auto *lomake = new QFormLayout(sisus);
    alue->setWidget(sisus);
    ulko->addWidget(alue);

    QList<std::pair<QPushButton *, const Rooli *>> napit;
    auto naytaVari = [](QPushButton *b, const QColor &v) {
        b->setText(v.name());
        b->setStyleSheet(QStringLiteral("QPushButton { background: %1; color: %2; padding: 3px 12px; }")
                             .arg(v.name(), v.lightness() > 128 ? QStringLiteral("#000") : QStringLiteral("#fff")));
    };
    auto paivitaNapit = [&] {
        for (auto &[b, r] : napit)
            naytaVari(b, teema().*r->kentta);
    };
    for (const Rooli &r : roolit()) {
        auto *b = new QPushButton;
        napit.append({b, &r});
        lomake->addRow(QString::fromUtf8(r.nimi), b);
        connect(b, &QPushButton::clicked, &d, [&, b, rp = &r] {
            const QColor v = QColorDialog::getColor(teema().*rp->kentta, &d, QString::fromUtf8(rp->nimi));
            if (!v.isValid())
                return;
            QSettings().setValue(QStringLiteral("varit/%1/%2").arg(teema().tunnus, QLatin1String(rp->tunnus)), v.name());
            asetaTeemaTunnuksella(teema().tunnus);
            naytaVari(b, v);
        });
    }
    paivitaNapit();

    auto *napisto = new QDialogButtonBox(QDialogButtonBox::Close);
    QPushButton *palauta = napisto->addButton(QStringLiteral("Palauta teeman värit"), QDialogButtonBox::ResetRole);
    connect(palauta, &QPushButton::clicked, &d, [&] {
        QSettings().remove(QStringLiteral("varit/") + teema().tunnus);
        asetaTeemaTunnuksella(teema().tunnus);
        paivitaNapit();
    });
    connect(napisto, &QDialogButtonBox::rejected, &d, &QDialog::reject);
    ulko->addWidget(napisto);
    d.resize(380, 620);
    d.exec();
}
