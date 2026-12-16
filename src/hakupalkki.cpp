#include "hakupalkki.h"

#include <QCheckBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QToolButton>

Hakupalkki::Hakupalkki(QWidget *parent) : QWidget(parent)
{
    etsi_ = new QLineEdit;
    etsi_->setPlaceholderText(QStringLiteral("Etsi"));
    etsi_->setClearButtonEnabled(true);
    korvaus_ = new QLineEdit;
    korvaus_->setPlaceholderText(QStringLiteral("Korvaa tällä"));
    isot_ = new QCheckBox(QStringLiteral("&Aa"));
    isot_->setToolTip(QStringLiteral("Isot ja pienet kirjaimet erikseen (Alt+A)"));
    sana_ = new QCheckBox(QStringLiteral("&Koko sana"));
    sana_->setToolTip(QStringLiteral("Vain kokonaiset sanat (Alt+K)"));
    laskuri_ = new QLabel;
    laskuri_->setMinimumWidth(110);

    auto nappi = [this](const QString &teksti, const QString &vihje) {
        auto *b = new QToolButton;
        b->setText(teksti);
        b->setToolTip(vihje);
        b->setAutoRaise(true);
        b->setFocusPolicy(Qt::NoFocus);
        return b;
    };
    QToolButton *edellinenNappi = nappi(QStringLiteral("↑"), QStringLiteral("Edellinen (Shift+Enter, Shift+F3)"));
    QToolButton *seuraavaNappi = nappi(QStringLiteral("↓"), QStringLiteral("Seuraava (Enter, F3)"));
    QToolButton *kiinni = nappi(QStringLiteral("✕"), QStringLiteral("Sulje (Esc)"));
    auto *korvaa = new QPushButton(QStringLiteral("Ko&rvaa"));
    auto *kaikki = new QPushButton(QStringLiteral("Korvaa ka&ikki"));
    korvaa->setToolTip(QStringLiteral("Korvaa valittu osuma ja siirry seuraavaan (Enter korvauskentässä)"));
    kaikki->setToolTip(QStringLiteral("Korvaa kaikki osumat (Ctrl+Alt+Enter), yhdellä Ctrl+Z:lla takaisin"));
    for (QPushButton *b : {korvaa, kaikki})
        b->setFocusPolicy(Qt::TabFocus);

    auto *ylarivi = new QHBoxLayout;
    ylarivi->setContentsMargins(0, 0, 0, 0);
    ylarivi->addWidget(etsi_, 1);
    ylarivi->addWidget(edellinenNappi);
    ylarivi->addWidget(seuraavaNappi);
    ylarivi->addWidget(laskuri_);
    ylarivi->addWidget(isot_);
    ylarivi->addWidget(sana_);
    ylarivi->addWidget(kiinni);

    korvausRivi_ = new QWidget;
    auto *alarivi = new QHBoxLayout(korvausRivi_);
    alarivi->setContentsMargins(0, 0, 0, 0);
    alarivi->addWidget(korvaus_, 1);
    alarivi->addWidget(korvaa);
    alarivi->addWidget(kaikki);
    alarivi->addStretch(0);

    auto *l = new QVBoxLayout(this);
    l->setContentsMargins(6, 4, 6, 4);
    l->setSpacing(3);
    l->addLayout(ylarivi);
    l->addWidget(korvausRivi_);

    connect(etsi_, &QLineEdit::textEdited, this, &Hakupalkki::kirjoitettu);
    connect(isot_, &QCheckBox::toggled, this, &Hakupalkki::kirjoitettu);
    connect(sana_, &QCheckBox::toggled, this, &Hakupalkki::kirjoitettu);
    connect(edellinenNappi, &QToolButton::clicked, this, [this] { seuraava(true); });
    connect(seuraavaNappi, &QToolButton::clicked, this, [this] { seuraava(false); });
    connect(kiinni, &QToolButton::clicked, this, &Hakupalkki::sulje);
    connect(korvaa, &QPushButton::clicked, this, &Hakupalkki::korvaa);
    connect(kaikki, &QPushButton::clicked, this, &Hakupalkki::korvaaKaikki);
    etsi_->installEventFilter(this);
    korvaus_->installEventFilter(this);

    // Tekstin muuttuessa korostus päivitetään pienellä viiveellä.
    ajastin_.setSingleShot(true);
    ajastin_.setInterval(150);
    connect(&ajastin_, &QTimer::timeout, this, &Hakupalkki::paivita);
    hide();
}

Haku Hakupalkki::haku() const
{
    return Haku{etsi_->text(), isot_->isChecked(), sana_->isChecked()};
}

void Hakupalkki::asetaEditori(Editori *e)
{
    if (editori_ && editori_ != e)
        editori_->korostaOsumat(Haku{});
    disconnect(kytkenta_);
    editori_ = e;
    if (editori_ && !isHidden())
        kytkenta_ = connect(editori_, &QTextEdit::textChanged, &ajastin_, qOverload<>(&QTimer::start));
    paivita();
}

void Hakupalkki::avaa(Editori *e, bool korvaus)
{
    korvausRivi_->setVisible(korvaus);
    show();
    asetaEditori(e);
    if (editori_) {
        const QString valittu = editori_->textCursor().selectedText();
        if (!valittu.isEmpty() && !valittu.contains(QChar::ParagraphSeparator) && valittu.size() < 200)
            etsi_->setText(valittu);
    }
    etsi_->setFocus();
    etsi_->selectAll();
    paivita();
}

void Hakupalkki::sulje()
{
    disconnect(kytkenta_);
    if (editori_) {
        editori_->korostaOsumat(Haku{});
        editori_->setFocus();
    }
    hide();
}

void Hakupalkki::kirjoitettu()
{
    if (editori_)
        editori_->etsi(haku(), false, true);
    paivita();
}

void Hakupalkki::seuraava(bool taakse)
{
    if (!editori_ || etsi_->text().isEmpty()) {
        if (editori_)
            avaa(editori_, korvausRivi_->isVisible());
        return;
    }
    editori_->etsi(haku(), taakse);
    paivita();
}

void Hakupalkki::korvaa()
{
    if (editori_)
        editori_->korvaa(haku(), korvaus_->text());
    paivita();
}

void Hakupalkki::korvaaKaikki()
{
    if (!editori_)
        return;
    const int n = editori_->korvaaKaikki(haku(), korvaus_->text());
    paivita();
    laskuri_->setText(n == 0 ? QStringLiteral("Ei osumia") : QStringLiteral("Korvattu %1").arg(n));
}

void Hakupalkki::paivita()
{
    if (!editori_ || isHidden())
        return;
    const Haku h = haku();
    editori_->korostaOsumat(h);
    if (h.teksti.isEmpty()) {
        laskuri_->clear();
        return;
    }
    const int kaikki = editori_->osumat(h).size();
    const int nyt = editori_->valitunOsumanNumero(h);
    laskuri_->setText(kaikki == 0 ? QStringLiteral("Ei osumia")
                      : nyt > 0   ? QStringLiteral("%1 / %2").arg(nyt).arg(kaikki)
                                  : QStringLiteral("%1 osumaa").arg(kaikki));
}

bool Hakupalkki::eventFilter(QObject *o, QEvent *e)
{
    if (e->type() == QEvent::KeyPress) {
        auto *k = static_cast<QKeyEvent *>(e);
        const auto mod = k->modifiers() & ~Qt::KeypadModifier;
        if (k->key() == Qt::Key_Escape) {
            sulje();
            return true;
        }
        if (k->key() == Qt::Key_Return || k->key() == Qt::Key_Enter) {
            if (mod == (Qt::ControlModifier | Qt::AltModifier))
                korvaaKaikki();
            else if (o == korvaus_ && mod == Qt::NoModifier)
                korvaa();
            else
                seuraava(mod & Qt::ShiftModifier);
            return true;
        }
    }
    return QWidget::eventFilter(o, e);
}
