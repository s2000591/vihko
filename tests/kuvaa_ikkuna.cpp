// Kehitystyökalu: pääikkuna kuvaksi.  kuvaa_ikkuna <kohde.png> <tiedosto.txt> [opas]
#include "paaikkuna.h"

#include <QApplication>
#include <QTabWidget>
#include <QTimer>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("Vihko-kuvaus"));   // ei sotke oikeita asetuksia
    Paaikkuna w;
    w.avaa(QString::fromLocal8Bit(argv[2]));
    w.resize(1100, 760);
    w.show();
    if (argc > 3)
        w.findChild<QTabWidget *>()->setCurrentIndex(1);
    QTimer::singleShot(500, [&] { app.exit(w.grab().save(QString::fromLocal8Bit(argv[1])) ? 0 : 1); });
    return app.exec();
}
