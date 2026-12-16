// Kehitystyökalu: pääikkuna kuvaksi.  kuvaa_ikkuna <kohde.png> <tiedosto.txt> [teema] [opas] [paisto]
#include "paaikkuna.h"
#include "hakupalkki.h"

#include <QLineEdit>

#include <QApplication>
#include <QStyleFactory>
#include <QTextEdit>
#include "editori.h"
#include <QTabWidget>
#include <QTimer>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("Vihko-kuvaus"));   // ei sotke oikeita asetuksia
    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));
    Paaikkuna w;
    if (argc > 3)
        w.asetaTeemaTunnuksella(QString::fromLocal8Bit(argv[3]));
    w.avaa(QString::fromLocal8Bit(argv[2]));
    w.avaa(QStringLiteral("README.md"));   // toinen välilehti näkyviin
    w.resize(1100, 760);
    w.show();
    if (argc > 4 && QString(argv[4]) == u"opas") {
        for (auto *t : w.findChildren<QTabWidget *>())
            if (t->count() == 2 && t->tabText(1) == u"Merkintäopas")
                t->setCurrentIndex(1);
    }
    // Ensimmäinen välilehti valituksi, kursori näkyviin otsikon kohdalle.
    for (auto *t : w.findChildren<QTabWidget *>())
        if (t->tabText(0).contains(u".txt"))
            t->setCurrentIndex(0);
    for (Editori *e : w.findChildren<Editori *>()) {
        if (e->isReadOnly())
            continue;
        e->asetaKuvausTila(true, argc > 5 ? QString(argv[5]).toDouble() : 0);
        QTextCursor c = e->textCursor();
        c.movePosition(QTextCursor::NextBlock, QTextCursor::MoveAnchor, 9);
        c.movePosition(QTextCursor::EndOfBlock);
        e->setTextCursor(c);
        e->document()->setModified(e->document()->blockCount() > 20);   // tallentamaton-merkki näkyviin
    }
    // v0.3.0: VIHKO_TAITA="3,9" taittaa otsikot (rivinumerot 0:sta), VIHKO_HAKU="sana" avaa haun.
    for (Editori *e : w.findChildren<Editori *>()) {
        if (e->isReadOnly() || !e->isVisible())
            continue;
        for (const QString &n : qEnvironmentVariable("VIHKO_TAITA").split(u',', Qt::SkipEmptyParts))
            e->vaihdaTaitto(n.toInt());
        const QString haku = qEnvironmentVariable("VIHKO_HAKU");
        if (!haku.isEmpty()) {
            w.hakupalkki()->avaa(e, qEnvironmentVariableIsSet("VIHKO_KORVAA"));
            auto *kentta = w.hakupalkki()->findChildren<QLineEdit *>().first();
            kentta->setText(haku);
            w.hakupalkki()->seuraava();
            w.hakupalkki()->seuraava();
        }
    }
    QTimer::singleShot(500, [&] { app.exit(w.grab().save(QString::fromLocal8Bit(argv[1])) ? 0 : 1); });
    return app.exec();
}
