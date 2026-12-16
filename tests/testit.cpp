#include "editori.h"
#include "sisennys.h"
#include "taulukko.h"
#include "teema.h"
#include "tiedosto.h"

#include <QMimeData>
#include <QSignalSpy>
#include <QTemporaryFile>
#include <QUrl>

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

    // --- Näppäimet ---

    void enter_data()
    {
        QTest::addColumn<QString>("alku");
        QTest::addColumn<QString>("odotettu");
        QTest::newRow("lista jatkuu") << "- a" << "- a\n- ";
        QTest::newRow("tähti") << "* a" << "* a\n* ";
        QTest::newRow("numero kasvaa") << "9. a" << "9. a\n10. ";
        QTest::newRow("tehtävä tyhjänä") << "- [x] a" << "- [x] a\n- [ ] ";
        QTest::newRow("sisennys säilyy") << "\t\t- a" << "\t\t- a\n\t\t- ";
        QTest::newRow("tabisisennys") << "\tteksti" << "\tteksti\n\t";
        QTest::newRow("lainaus") << "> a" << "> a\n> ";
        QTest::newRow("tyhjä lista loppuu") << "- a\n- " << "- a\n";
        QTest::newRow("tavallinen") << "teksti" << "teksti\n";
        QTest::newRow("koodissa vain tabit") << "```\n\t- a" << "```\n\t- a\n\t";
    }
    void enter()
    {
        QFETCH(QString, alku);
        QFETCH(QString, odotettu);
        Editori e;
        e.asetaTeksti(alku);
        e.show();
        e.moveCursor(QTextCursor::End);
        QTest::keyClick(&e, Qt::Key_Return);
        QCOMPARE(e.teksti(), odotettu);
    }

    void enterOnYksiKumoaminen()
    {
        Editori e;
        e.asetaTeksti(QStringLiteral("- a"));
        e.show();
        e.moveCursor(QTextCursor::End);
        QTest::keyClick(&e, Qt::Key_Return);
        QCoreApplication::processEvents();
        QTest::keyClick(&e, Qt::Key_Z, Qt::ControlModifier);
        QCOMPARE(e.teksti(), QStringLiteral("- a"));
        QVERIFY(!e.document()->isUndoAvailable());
    }

    void vaihtoEnter()
    {
        // Shift+Enter: tavallinen rivinvaihto ilman listan jatkoa eikä Qt:n U+2028-merkkiä.
        Editori e;
        e.asetaTeksti(QStringLiteral("- a"));
        e.show();
        e.moveCursor(QTextCursor::End);
        QTest::keyClick(&e, Qt::Key_Return, Qt::ShiftModifier);
        QCOMPARE(e.teksti(), QStringLiteral("- a\n"));
    }

    void tab()
    {
        Editori e;
        e.show();
        // Listarivin alussa Tab sisentää rivin.
        e.asetaTeksti(QStringLiteral("- a"));
        e.moveCursor(QTextCursor::End);
        e.moveCursor(QTextCursor::StartOfBlock);
        QTest::keyClick(&e, Qt::Key_Tab);
        QCOMPARE(e.teksti(), QStringLiteral("\t- a"));
        QTest::keyClick(&e, Qt::Key_Backtab);
        QCOMPARE(e.teksti(), QStringLiteral("- a"));
        // Tekstin keskellä Tab on tavallinen tabi (taulukon solu).
        e.moveCursor(QTextCursor::End);
        QTest::keyClick(&e, Qt::Key_Tab);
        QCOMPARE(e.teksti(), QStringLiteral("- a\t"));
        // Usean rivin valinta: kaikki sisennetään.
        e.asetaTeksti(QStringLiteral("a\nb\nc"));
        e.selectAll();
        QTest::keyClick(&e, Qt::Key_Tab);
        QCOMPARE(e.teksti(), QStringLiteral("\ta\n\tb\n\tc"));
        QTest::keyClick(&e, Qt::Key_Backtab);
        QCOMPARE(e.teksti(), QStringLiteral("a\nb\nc"));
    }

    void otsikot()
    {
        Editori e;
        e.show();
        e.asetaTeksti(QStringLiteral("Otsikko"));
        QTest::keyClick(&e, Qt::Key_2, Qt::ControlModifier);
        QCOMPARE(e.teksti(), QStringLiteral("## Otsikko"));
        QTest::keyClick(&e, Qt::Key_1, Qt::ControlModifier);
        QCOMPARE(e.teksti(), QStringLiteral("# Otsikko"));
        QTest::keyClick(&e, Qt::Key_0, Qt::ControlModifier);
        QCOMPARE(e.teksti(), QStringLiteral("Otsikko"));

        e.asetaTeksti(QStringLiteral("PÄÄOTSIKKO ISOLLA"));
        QTest::keyClick(&e, Qt::Key_L, Qt::ControlModifier | Qt::ShiftModifier);
        QCOMPARE(e.teksti(), QStringLiteral("Pääotsikko isolla"));
    }

    void tehtava()
    {
        Editori e;
        e.show();
        e.asetaTeksti(QStringLiteral("- osta maitoa"));
        QTest::keyClick(&e, Qt::Key_Return, Qt::ControlModifier);
        QCOMPARE(e.teksti(), QStringLiteral("- [ ] osta maitoa"));
        QTest::keyClick(&e, Qt::Key_Return, Qt::ControlModifier);
        QCOMPARE(e.teksti(), QStringLiteral("- [x] osta maitoa"));
        QTest::keyClick(&e, Qt::Key_Return, Qt::ControlModifier);
        QCOMPARE(e.teksti(), QStringLiteral("- [ ] osta maitoa"));
    }

    void liittaminenCrlf()
    {
        struct Avoin : Editori {
            using Editori::insertFromMimeData;
        } e;
        QMimeData m;
        m.setText(QStringLiteral("a\r\nb\r\n"));
        e.insertFromMimeData(&m);
        QCOMPARE(e.teksti(), QStringLiteral("a\nb\n"));
    }

    // --- Teemat ---

    void uusiEiMuokattu()
    {
        Editori e;
        QVERIFY(!e.document()->isModified());
    }

    void teemanVaihtoEiMuokkaa()
    {
        // Teeman vaihto ei merkitse tiedostoa muokatuksi eikä lisää kumoamisaskelia.
        Editori e;
        e.asetaTeksti(QStringLiteral("# a\n- b"));
        for (const Teema &t : valmiitTeemat()) {
            asetaTeema(t);
            e.paivitaTeema();
            QVERIFY(!e.document()->isModified());
            QVERIFY(!e.document()->isUndoAvailable());
        }
        asetaTeema(valmiitTeemat().first());
    }

    void teemojenRoolitKaytossa()
    {
        // Jokaisella valmiilla teemalla on jokainen roolin väri asetettu.
        for (const Teema &t : valmiitTeemat())
            for (const Rooli &r : roolit())
                QVERIFY2((t.*r.kentta).isValid(), qPrintable(t.tunnus + u' ' + QLatin1String(r.tunnus)));
    }

    void tiedostonRaahaus()
    {
        // Tiedoston pudotus avaa sen (signaali), ei liitä polkua tekstiksi.
        struct Avoin : Editori {
            using Editori::insertFromMimeData;
        } e;
        QTemporaryFile f;
        QVERIFY(f.open());
        QSignalSpy spy(&e, &Editori::tiedostotPudotettu);
        QMimeData m;
        m.setUrls({QUrl::fromLocalFile(f.fileName())});
        m.setText(f.fileName());
        e.insertFromMimeData(&m);
        QCOMPARE(spy.count(), 1);
        QCOMPARE(e.teksti(), QString());
    }

    // --- Taulukot ---

    void sarakkeet()
    {
        // Leveys = merkkien määrä, rako 1.
        const auto l = [](const QString &s) { return qreal(s.size()); };
        QCOMPARE(sarakkeidenAlut({"ab\tc\td", "abcd\te"}, l, 1), (QList<qreal>{5, 7}));
        QCOMPARE(sarakkeidenAlut({"a\tb"}, l, 2), (QList<qreal>{3}));
        QVERIFY(onTaulukkoRivi(QStringLiteral("a\tb")));
        QVERIFY(onTaulukkoRivi(QStringLiteral("\t- a\tb")));
        QVERIFY(!onTaulukkoRivi(QStringLiteral("\t\tteksti")));
    }

    void taulukonRivitSamatTabit()
    {
        Editori e;
        e.asetaTeksti(QStringLiteral("a\tbb\nccc\td\n\npidempi muu\tx"));
        const QTextBlock r1 = e.document()->findBlockByNumber(0);
        const QTextBlock r2 = e.document()->findBlockByNumber(1);
        const QTextBlock r4 = e.document()->findBlockByNumber(3);
        QCOMPARE(r1.blockFormat().tabPositions().size(), 1);
        QCOMPARE(r1.blockFormat().tabPositions(), r2.blockFormat().tabPositions());
        QVERIFY(r4.blockFormat().tabPositions() != r1.blockFormat().tabPositions());   // eri taulukko

        // Pidempi solu siirtää koko taulukon saraketta.
        const qreal ennen = r1.blockFormat().tabPositions().first().position;
        QTextCursor c(e.document()->findBlockByNumber(1));
        c.insertText(QStringLiteral("pidempi"));
        QCoreApplication::processEvents();
        QVERIFY(e.document()->firstBlock().blockFormat().tabPositions().first().position > ennen);
    }

    void koodilohkoEiSisenna()
    {
        Editori e;
        e.asetaTeksti(QStringLiteral("```\n- a\n```\n- b"));
        QCOMPARE(e.document()->findBlockByNumber(1).blockFormat().leftMargin(), 0.0);
        QVERIFY(e.document()->findBlockByNumber(3).blockFormat().leftMargin() > 0);

        // Aidan poisto: rivi ei ole enää koodia ja saa listan sisennyksen.
        QTextCursor c(e.document()->firstBlock());
        c.movePosition(QTextCursor::EndOfBlock, QTextCursor::KeepAnchor);
        c.removeSelectedText();
        QCoreApplication::processEvents();
        QVERIFY(e.document()->findBlockByNumber(1).blockFormat().leftMargin() > 0);
    }
};

QTEST_MAIN(Testit)
#include "testit.moc"
