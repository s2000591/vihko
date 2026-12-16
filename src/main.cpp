#include "paaikkuna.h"
#include "versio.h"

#include <QApplication>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    QApplication::setOrganizationName(QStringLiteral("Attic Workshop"));
    QApplication::setApplicationName(QStringLiteral("Vihko"));
    QApplication::setApplicationVersion(QStringLiteral(VIHKO_VERSIO));

    Paaikkuna ikkuna;
    const QStringList argumentit = QApplication::arguments();
    if (argumentit.size() > 1)
        ikkuna.avaa(argumentit.at(1));   // "Avaa sovelluksella" / tiedostoliitos
    ikkuna.show();
    return app.exec();
}
