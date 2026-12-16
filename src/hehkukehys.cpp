#include "hehkukehys.h"
#include "teema.h"

#include <QPainter>
#include <QVBoxLayout>

namespace {
constexpr int Reuna = 7;
}

Hehkukehys::Hehkukehys(QWidget *sisalto, QWidget *parent) : QWidget(parent)
{
    auto *l = new QVBoxLayout(this);
    l->addWidget(sisalto);
    paivitaTeema();
}

void Hehkukehys::paivitaTeema()
{
    const int m = teema().hehku ? Reuna : 0;
    layout()->setContentsMargins(m, m, m, m);
    update();
}

void Hehkukehys::paintEvent(QPaintEvent *)
{
    const Teema &t = teema();
    QPainter p(this);
    p.fillRect(rect(), t.paneeli);
    if (!t.hehku)
        return;
    p.setRenderHint(QPainter::Antialiasing);
    const QRectF sisus = QRectF(rect()).adjusted(Reuna, Reuna, -Reuna, -Reuna);
    // Hehku: ulospäin himmenevät viivat, sisimpänä kirkas reuna.
    for (int i = Reuna - 1; i >= 1; --i) {
        QColor v = t.hehkunVari;
        v.setAlphaF(0.32 * (1.0 - qreal(i) / Reuna) * (1.0 - qreal(i) / Reuna));
        p.setPen(QPen(v, 2));
        p.drawRoundedRect(sisus.adjusted(-i, -i, i, i), 3 + i, 3 + i);
    }
    QColor v = t.hehkunVari;
    v.setAlphaF(0.85);
    p.setPen(QPen(v, 1));
    p.drawRoundedRect(sisus.adjusted(-0.5, -0.5, 0.5, 0.5), 2, 2);
}
