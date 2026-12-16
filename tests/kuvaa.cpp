// Piirtää näytetekstin editorissa PNG-kuvaksi:
//   kuvaa <kohde.png> [leveys] [tabin leveys] [tiedosto.txt] [korkeus]
#include "editori.h"

#include <QApplication>
#include <QFile>
#include <QFontDatabase>

int main(int argc, char *argv[])
{
    QApplication app(argc, argv);
    Editori e;
    QFont f = QFontDatabase::systemFont(QFontDatabase::FixedFont);
    f.setPointSize(11);
    e.setFont(f);
    e.asetaTabinLeveys(argc > 3 ? QString(argv[3]).toInt() : 4);
    QString teksti = QString::fromUtf8(
        "# Rivitystesti\n"
        "Tavallinen rivi ilman sisennystä, joka on niin pitkä, että se rivittyy ikkunan reunalla useammalle riville.\n"
        "\tYhdellä tabilla sisennetty rivi, joka on myös pitkä ja rivittyy, jolloin jatkorivin pitää alkaa tabin kohdalta.\n"
        "\t\tKahdella tabilla sisennetty pitkä rivi, jonka jatkorivit alkavat kahden tabin kohdalta eikä vasemmasta reunasta.\n"
        "- Listarivi, joka on pitkä ja rivittyy, ja jatkorivi alkaa viivan jälkeisen tekstin kohdalta.\n"
        "\t- Sisennetty listarivi, jonka jatkorivit alkavat tabin ja viivan jälkeen, joten lista pysyy siistinä.\n"
        "12. Numeroitu listarivi kahdella numerolla, jonka jatkorivi asettuu numeron ja pisteen jälkeen.\n"
        "- [ ] Tehtävä listarivillä, pitkä teksti joka rivittyy ja jatkuu tehtävälaatikon jälkeisestä kohdasta.\n"
        "> Sivuhuomio, joka on pitkä ja rivittyy, jolloin jatkorivi alkaa merkin jälkeen.\n"
        "Lopuksi\ttabi\tkeskellä\triviä.\n"
        "\tSisennys\tja\ttabi\tkeskellä.\n"
        "- lista\tja\ttabi.\n");
    if (argc > 4) {
        QFile f(QString::fromLocal8Bit(argv[4]));
        if (f.open(QIODevice::ReadOnly))
            teksti = QString::fromUtf8(f.readAll()).replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    }
    e.asetaTeksti(teksti);
    const int leveys = argc > 2 ? QString(argv[2]).toInt() : 560;
    e.resize(leveys, argc > 5 ? QString(argv[5]).toInt() : 520);
    e.show();
    app.processEvents();
    return e.grab().save(QString::fromLocal8Bit(argv[1])) ? 0 : 1;
}
