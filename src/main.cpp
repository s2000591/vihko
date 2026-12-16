#include "paaikkuna.h"
#include "versio.h"

#include <QApplication>
#include <QStyleFactory>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("Attic Workshop"));
    QApplication::setApplicationName(QStringLiteral("Vihko"));
    QApplication::setApplicationVersion(QStringLiteral(VIHKO_VERSIO));

    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));   // teemojen värit kaikkialle

    Paaikkuna ikkuna;
    const QStringList argumentit = QApplication::arguments().mid(1);
    if (argumentit.isEmpty())
        ikkuna.palautaIstunto();   // edellisellä kerralla auki olleet
    for (const QString &p : argumentit)
        ikkuna.avaa(p);            // "Avaa sovelluksella" / raahaus exen päälle
    ikkuna.show();
    return app.exec();
}
