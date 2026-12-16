#include "paaikkuna.h"
#include "versio.h"
#include "yksiinstanssi.h"

#include <QApplication>
#include <QFileInfo>
#include <QStyleFactory>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("Attic Workshop"));
    QApplication::setApplicationName(QStringLiteral("Vihko"));
    QApplication::setApplicationVersion(QStringLiteral(VIHKO_VERSIO));

    QStringList polut;   // "Avaa sovelluksella", tuplaklikkaus, raahaus exen päälle
    for (const QString &p : QApplication::arguments().mid(1))
        polut.append(QFileInfo(p).absoluteFilePath());

    // Vihko on jo auki: tiedostot sen välilehtiin (tai pelkkä ikkuna esiin) ja tämä lopettaa.
    Yksiinstanssi yksi;
    if (yksi.lahetaToiselle(polut))
        return 0;
    yksi.kuuntele();

    QApplication::setStyle(QStyleFactory::create(QStringLiteral("Fusion")));   // teemojen värit kaikkialle

    Paaikkuna ikkuna;
    if (polut.isEmpty())
        ikkuna.palautaIstunto();   // edellisellä kerralla auki olleet
    for (const QString &p : polut)
        ikkuna.avaa(p);
    QObject::connect(&yksi, &Yksiinstanssi::tiedostotSaapuivat, &ikkuna, [&ikkuna](const QStringList &l) {
        for (const QString &p : l)
            ikkuna.avaa(p);
        if (ikkuna.isMinimized())
            ikkuna.showNormal();
        ikkuna.raise();
        ikkuna.activateWindow();
    });
    ikkuna.show();
    return app.exec();
}
