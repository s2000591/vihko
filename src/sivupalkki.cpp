#include "sivupalkki.h"
#include "editori.h"
#include "korostin.h"
#include "opas.h"

#include <QHeaderView>
#include <QRegularExpression>
#include <QTextBlock>
#include <QTreeWidget>

Sivupalkki::Sivupalkki(QWidget *parent)
    : QTabWidget(parent), otsikot_(new QTreeWidget(this)), opas_(new Editori(this))
{
    setDocumentMode(true);
    otsikot_->setFrameShape(QFrame::NoFrame);
    otsikot_->setHeaderHidden(true);
    otsikot_->setRootIsDecorated(true);
    otsikot_->setIndentation(14);
    otsikot_->setExpandsOnDoubleClick(false);
    addTab(otsikot_, QStringLiteral("Otsikot"));

    opas_->setReadOnly(true);
    opas_->setLineWrapMode(QTextEdit::WidgetWidth);
    opas_->asetaTeksti(QString::fromUtf8(merkintaopas()));
    addTab(opas_, QStringLiteral("Merkintäopas"));

    connect(otsikot_, &QTreeWidget::itemClicked, this, [this](QTreeWidgetItem *i) {
        if (editori_)
            editori_->siirryLohkoon(i->data(0, Qt::UserRole).toInt());
    });
    // Tuplaklikkaus taittaa tai avaa osion (v0.3.0).
    connect(otsikot_, &QTreeWidget::itemDoubleClicked, this, [this](QTreeWidgetItem *i) {
        if (editori_)
            editori_->vaihdaTaitto(i->data(0, Qt::UserRole).toInt());
    });

    // Päivitys pienellä viiveellä, ettei puuta rakenneta joka näppäilyllä.
    ajastin_.setSingleShot(true);
    ajastin_.setInterval(300);
    connect(&ajastin_, &QTimer::timeout, this, &Sivupalkki::paivitaOtsikot);
}

void Sivupalkki::asetaEditori(Editori *editori)
{
    disconnect(kytkenta_);
    editori_ = editori;
    if (editori_)
        kytkenta_ = connect(editori_->document(), &QTextDocument::contentsChanged, &ajastin_,
                            qOverload<>(&QTimer::start));
    paivitaOtsikot();
}

void Sivupalkki::asetaFontti(const QFont &f)
{
    QFont pieni = f;
    pieni.setPointSizeF(qMax(7.0, f.pointSizeF() - 1));
    opas_->setFont(pieni);
}

void Sivupalkki::paivitaOtsikot()
{
    static const QRegularExpression otsikko(QStringLiteral(R"(^(#{1,3}) (.*\S))"));
    otsikot_->clear();
    if (!editori_)
        return;
    QTreeWidgetItem *vanhemmat[3] = {nullptr, nullptr, nullptr};
    for (QTextBlock b = editori_->document()->begin(); b.isValid(); b = b.next()) {
        if (Korostin::koodissa(b))
            continue;
        const auto m = otsikko.match(b.text());
        if (!m.hasMatch())
            continue;
        const int taso = m.capturedLength(1) - 1;
        // Vanhempi = lähin ylempi taso; puuttuva taso hypätään yli.
        QTreeWidgetItem *vanhempi = nullptr;
        for (int t = taso - 1; t >= 0 && !vanhempi; --t)
            vanhempi = vanhemmat[t];
        auto *i = vanhempi ? new QTreeWidgetItem(vanhempi) : new QTreeWidgetItem(otsikot_);
        i->setText(0, m.captured(2));
        i->setData(0, Qt::UserRole, b.blockNumber());
        if (taso == 0) {
            QFont f = i->font(0);
            f.setBold(true);
            i->setFont(0, f);
        }
        vanhemmat[taso] = i;
        for (int t = taso + 1; t < 3; ++t)
            vanhemmat[t] = nullptr;
    }
    otsikot_->expandAll();
}
