#include "editori.h"
#include "sisennys.h"
#include "tiedosto.h"

#include <QTest>
#include <QTextBlock>

class Testit : public QObject {
    Q_OBJECT
private slots:
    void sisennys_data()
    {
        QTest::addColumn<QString>("rivi");
        QTest::addColumn<int>("tabit");
        QTest::addColumn<QString>("merkki");
        QTest::newRow("tavallinen") << "teksti" << 0 << "";
        QTest::newRow("tabi") << "\tteksti" << 1 << "";
        QTest::newRow("kaksi tabia") << "\t\tteksti" << 2 << "";
        QTest::newRow("välilyönnit eivät sisennä") << "    teksti" << 0 << "";
        QTest::newRow("viiva") << "- teksti" << 0 << "- ";
        QTest::newRow("tähti tabin jälkeen") << "\t* teksti" << 1 << "* ";
        QTest::newRow("numero") << "12. teksti" << 0 << "12. ";
        QTest::newRow("tehtävä") << "[ ] teksti" << 0 << "[ ] ";
        QTest::newRow("tehty") << "[x] teksti" << 0 << "[x] ";
        QTest::newRow("lista+tehtävä") << "- [ ] teksti" << 0 << "- [ ] ";
        QTest::newRow("lainaus") << "> teksti" << 0 << "> ";
        QTest::newRow("viiva ilman välilyöntiä") << "-teksti" << 0 << "";
        QTest::newRow("erotinviiva") << "---" << 0 << "";
        QTest::newRow("miinus keskellä") << "a - b" << 0 << "";
        QTest::newRow("otsikko ei ole listaa") << "# Otsikko" << 0 << "";
    }
    void sisennys()
    {
        QFETCH(QString, rivi);
        QFETCH(int, tabit);
        QFETCH(QString, merkki);
        const Sisennys s = laskeSisennys(rivi);
        QCOMPARE(s.tabit, tabit);
        QCOMPARE(s.merkki, merkki);
    }

    void tiedostoSailyy_data()
    {
        QTest::addColumn<QByteArray>("data");
        QTest::newRow("crlf") << QByteArray("a\r\n\tb\r\n");
        QTest::newRow("lf") << QByteArray("a\n\tb\n");
        QTest::newRow("bom") << QByteArray("\xEF\xBB\xBF\xC3\xA4\r\n");
        QTest::newRow("sitova välilyönti") << QByteArray("a\xC2\xA0" "b\r\n");
        QTest::newRow("tyhjä") << QByteArray();
        QTest::newRow("ei loppurivinvaihtoa") << QByteArray("a\r\nb");
    }
    void tiedostoSailyy()
    {
        // Avaus + tallennus ilman muutoksia tuottaa tavulleen saman tiedoston, myös editorin läpi.
        QFETCH(QByteArray, data);
        TiedostonMuoto m;
        const QString t = puraTiedosto(data, m);
        QCOMPARE(koodaaTiedosto(t, m), data);

        Editori e;
        e.asetaTeksti(t);
        QCOMPARE(koodaaTiedosto(e.teksti(), m), data);
    }

    void riippuvaSisennys()
    {
        Editori e;
        e.asetaTeksti(QStringLiteral("tavallinen\n\t- lista"));
        const QTextBlock eka = e.document()->firstBlock();
        const QTextBlock toka = eka.next();
        QCOMPARE(eka.blockFormat().leftMargin(), 0.0);
        const qreal odotettu = e.tabinLeveys() * e.fontMetrics().horizontalAdvance(QLatin1Char(' '))
                               + e.fontMetrics().horizontalAdvance(QStringLiteral("- "));
        QCOMPARE(toka.blockFormat().leftMargin(), odotettu);
        QCOMPARE(toka.blockFormat().textIndent(), -odotettu);
        QVERIFY(!e.document()->isModified());
        QVERIFY(!e.document()->isUndoAvailable());
    }

    void kirjoitusJaKumoaminen()
    {
        // Kirjoitus muuttaa sisennystä; Ctrl+Z palauttaa tekstin ja sisennyksen yhdellä
        // askeleella, ja uudelleen tekeminen toimii (muotoilu ei riko historiaa).
        Editori e;
        e.asetaTeksti(QStringLiteral("rivi"));
        e.show();
        e.moveCursor(QTextCursor::Start);
        QTest::keyClicks(&e, QStringLiteral("- "));
        QCoreApplication::processEvents();
        QCOMPARE(e.teksti(), QStringLiteral("- rivi"));
        QVERIFY(e.document()->firstBlock().blockFormat().leftMargin() > 0);

        e.kumoa();
        QCoreApplication::processEvents();
        QCOMPARE(e.teksti(), QStringLiteral("rivi"));
        QCOMPARE(e.document()->firstBlock().blockFormat().leftMargin(), 0.0);
        QVERIFY(!e.document()->isUndoAvailable());
        QVERIFY(e.document()->isRedoAvailable());

        e.teeUudelleen();
        QCoreApplication::processEvents();
        QCOMPARE(e.teksti(), QStringLiteral("- rivi"));
        QVERIFY(e.document()->firstBlock().blockFormat().leftMargin() > 0);
        QVERIFY(!e.document()->isRedoAvailable());

        // Uudestaan: kumoa, kirjoita jotain muuta, kumoa taas.
        e.kumoa();
        QTest::keyClicks(&e, QStringLiteral("\t"));
        QCoreApplication::processEvents();
        QCOMPARE(e.teksti(), QStringLiteral("\trivi"));
        QVERIFY(e.document()->firstBlock().blockFormat().leftMargin() > 0);
        QTest::keyClick(&e, Qt::Key_Z, Qt::ControlModifier);
        QCoreApplication::processEvents();
        QCOMPARE(e.teksti(), QStringLiteral("rivi"));
        QCOMPARE(e.document()->firstBlock().blockFormat().leftMargin(), 0.0);
    }

    void uusiRiviPerii()
    {
        // Enter listarivin lopussa: uusi tyhjä rivi ei saa jäädä perimään listan sisennystä.
        Editori e;
        e.asetaTeksti(QStringLiteral("- lista"));
        QTextCursor c(e.document());
        c.movePosition(QTextCursor::End);
        c.insertText(QStringLiteral("\nteksti"));
        QCoreApplication::processEvents();
        QCOMPARE(e.document()->lastBlock().blockFormat().leftMargin(), 0.0);
    }
};

QTEST_MAIN(Testit)
#include "testit.moc"
