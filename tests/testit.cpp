#include "teema.h"
#include "teemat.h"
#include <QSet>
#include "editori.h"
#include "sisennys.h"
#include "taulukko.h"
#include "teema.h"
#include "tiedosto.h"
#include "varmuus.h"

#include <QTemporaryDir>

#include <QMimeData>
#include <QSignalSpy>
#include <QTemporaryFile>
#include <QUrl>

#include <QTest>
#include <QTextBlock>

class Testit : public QObject {
    Q_OBJECT
private slots:
    void teematLuettavia()
    {
        // Yhteinen teemaluettelo (v0.5.0): jokainen teema luettava (WCAG: teksti 4.5:1, merkinnät 3:1).
        QSet<QString> tunnukset;
        for (const Teema &t : valmiitTeemat()) {
            QVERIFY2(!tunnukset.contains(t.tunnus), qPrintable(t.tunnus));
            tunnukset.insert(t.tunnus);
            const auto tarkista = [&](const QColor &a, const QColor &b, double min, const char *mika) {
                const double k = teemat::kontrasti(a, b);
                QVERIFY2(k >= min, qPrintable(QStringLiteral("%1 %2: %3").arg(t.tunnus, QLatin1String(mika)).arg(k, 0, 'f', 2)));
            };
            tarkista(t.teksti, t.tausta, 4.5, "teksti");
            tarkista(t.valinnanTeksti, t.valinta, 4.5, "valinta");
            tarkista(t.paneelinTeksti, t.paneeli, 4.5, "paneeli");
            tarkista(t.teksti, t.hakuosuma, 3.0, "hakuosuma");
            for (const QColor &c : {t.otsikko1, t.otsikko2, t.otsikko3, t.tagi, t.tehtava, t.linkki, t.huomio, t.paivays, t.listamerkki})
                tarkista(c, t.tausta, 3.0, "merkintä");
        }
        QCOMPARE(tunnukset.size(), teemat::kaikki().size());
        QVERIFY(tunnukset.contains(QStringLiteral("vaalea")) && tunnukset.contains(QStringLiteral("nord")));
    }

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

    // --- Haku (v0.3.0) ---

    void haku()
    {
        Editori e;
        e.asetaTeksti(QStringLiteral("Kissa ja kissa\nkissanpentu KISSA"));
        Haku h{QStringLiteral("kissa")};
        QCOMPARE(e.osumat(h).size(), 4);
        h.kokoSana = true;
        QCOMPARE(e.osumat(h).size(), 3);   // ei kissanpentua
        h.isot = true;
        QCOMPARE(e.osumat(h).size(), 1);
        h = Haku{QStringLiteral("kissa")};
        QVERIFY(e.etsi(h));
        QCOMPARE(e.textCursor().selectionStart(), 0);
        QCOMPARE(e.valitunOsumanNumero(h), 1);
        QVERIFY(e.etsi(h));
        QCOMPARE(e.valitunOsumanNumero(h), 2);
        QVERIFY(e.etsi(h, true));   // taakse
        QCOMPARE(e.valitunOsumanNumero(h), 1);
        QVERIFY(e.etsi(h, true));   // kierto loppuun
        QCOMPARE(e.valitunOsumanNumero(h), 4);
        QVERIFY(e.etsi(h));         // kierto alkuun
        QCOMPARE(e.valitunOsumanNumero(h), 1);
        QVERIFY(!e.etsi(Haku{QStringLiteral("koira")}));
        QVERIFY(!e.document()->isModified());
    }

    void korvaaKaikkiYksiKumoaminen()
    {
        Editori e;
        e.asetaTeksti(QStringLiteral("- a\n- a ja a\n\tb\ta"));
        QCOMPARE(e.korvaaKaikki(Haku{QStringLiteral("a")}, QStringLiteral("aa")), 5);   // korvausta ei korvata uudelleen
        QCOMPARE(e.teksti(), QStringLiteral("- aa\n- aa jaa aa\n\tb\taa"));
        e.kumoa();
        QCOMPARE(e.teksti(), QStringLiteral("- a\n- a ja a\n\tb\ta"));
        QVERIFY(!e.document()->isUndoAvailable());
    }

    void korvaaYksi()
    {
        Editori e;
        e.asetaTeksti(QStringLiteral("x y x"));
        const Haku h{QStringLiteral("x")};
        QVERIFY(!e.korvaa(h, QStringLiteral("z")));   // ensin valitaan osuma
        QVERIFY(e.korvaa(h, QStringLiteral("z")));
        QCOMPARE(e.teksti(), QStringLiteral("z y x"));
        QCOMPARE(e.valitunOsumanNumero(h), 1);         // seuraava valittuna
    }

    void siirryRiville()
    {
        Editori e;
        e.asetaTeksti(QStringLiteral("a\nb\nc"));
        e.siirryRiville(3);
        QCOMPARE(e.textCursor().blockNumber(), 2);
        e.siirryRiville(99);
        QCOMPARE(e.textCursor().blockNumber(), 2);
        e.siirryRiville(0);
        QCOMPARE(e.textCursor().blockNumber(), 0);
    }

    // --- Taittaminen ---

    void taittaminen()
    {
        Editori e;
        const QString t = QStringLiteral("# A\na1\n## A.1\na2\n# B\nb1");
        e.asetaTeksti(t);
        auto nakyy = [&e](int n) { return e.document()->findBlockByNumber(n).isVisible(); };
        e.vaihdaTaitto(0);
        QVERIFY(e.onTaitettu(0));
        QVERIFY(!nakyy(1) && !nakyy(2) && !nakyy(3));
        QVERIFY(nakyy(4) && nakyy(5));
        QCOMPARE(e.teksti(), t);                 // tiedosto ennallaan
        QVERIFY(!e.document()->isModified());
        QVERIFY(!e.document()->isUndoAvailable());

        // Alaotsikon taitto: vain sen osio.
        e.vaihdaTaitto(0);
        e.vaihdaTaitto(2);
        QVERIFY(nakyy(1) && nakyy(2) && !nakyy(3) && nakyy(4));

        // Haku taitetusta osiosta avaa sen.
        QVERIFY(e.etsi(Haku{QStringLiteral("a2")}));
        QVERIFY(nakyy(3));
        QVERIFY(!e.onTaitettu(2));

        e.taitaKaikki(true);
        QVERIFY(!nakyy(1) && !nakyy(5) && nakyy(0) && nakyy(4));
        QVERIFY(e.textCursor().block().isVisible());
        e.taitaKaikki(false);
        for (int i = 0; i < 6; ++i)
            QVERIFY(nakyy(i));
    }

    void taitonTyhjatRivitNakyviin()
    {
        Editori e;
        e.asetaTeksti(QStringLiteral("# A\na1\n\n\n# B"));
        e.vaihdaTaitto(0);
        auto nakyy = [&e](int n) { return e.document()->findBlockByNumber(n).isVisible(); };
        QVERIFY(!nakyy(1));
        QVERIFY(nakyy(2) && nakyy(3) && nakyy(4));
    }

    void taitettuOtsikkoPoistuu()
    {
        // Kun otsikkomerkki poistetaan, piilotetut rivit tulevat näkyviin.
        Editori e;
        e.asetaTeksti(QStringLiteral("# A\na1\na2"));
        e.vaihdaTaitto(0);
        QTextCursor c(e.document());
        c.deleteChar();   // "#" pois
        QCoreApplication::processEvents();
        QVERIFY(e.document()->findBlockByNumber(1).isVisible());
        e.kumoa();
        QCOMPARE(e.teksti(), QStringLiteral("# A\na1\na2"));
    }

    void kursoriOhittaaTaiton()
    {
        Editori e;
        e.asetaTeksti(QStringLiteral("# A\na1\na2\n# B"));
        e.vaihdaTaitto(0);
        QTextCursor c(e.document());
        c.movePosition(QTextCursor::EndOfBlock);
        e.setTextCursor(c);
        e.moveCursor(QTextCursor::Right);   // otsikon lopusta eteenpäin: seuraava näkyvä rivi
        QCOMPARE(e.textCursor().blockNumber(), 3);
        e.moveCursor(QTextCursor::Left);
        QCOMPARE(e.textCursor().blockNumber(), 0);
    }

    // --- Zoomaus ---

    void zoomausSailyttaaKumoamisen()
    {
        Editori e;
        e.asetaTeksti(QStringLiteral("\tpitkä sisennetty rivi"));
        QTextCursor c(e.document());
        c.movePosition(QTextCursor::End);
        c.insertText(QStringLiteral(" lisää"));
        QCoreApplication::processEvents();
        const qreal ennen = e.document()->firstBlock().blockFormat().leftMargin();
        QFont f = e.font();
        f.setPointSizeF(f.pointSizeF() * 2);
        e.asetaZoomFontti(f);
        const qreal jalkeen = e.document()->firstBlock().blockFormat().leftMargin();
        QVERIFY(jalkeen > ennen * 1.5);
        QVERIFY(e.document()->isUndoAvailable());   // historia säilyi
        e.kumoa();
        QCOMPARE(e.teksti(), QStringLiteral("\tpitkä sisennetty rivi"));
        QCoreApplication::processEvents();
        // Sisennys vastaa yhä nykyistä fonttia.
        QVERIFY(qAbs(e.document()->firstBlock().blockFormat().leftMargin() - jalkeen) < 0.5);
    }

    // --- Rivikomennot (v0.4.0) ---

    void rivienSiirto()
    {
        Editori e;
        e.asetaTeksti(QStringLiteral("a\nb\nc\nd"));
        e.setTextCursor(QTextCursor(e.document()->findBlockByNumber(1)));
        QTest::keyClick(&e, Qt::Key_Down, Qt::AltModifier);
        QCOMPARE(e.teksti(), QStringLiteral("a\nc\nb\nd"));
        QCOMPARE(e.textCursor().blockNumber(), 2);
        QTest::keyClick(&e, Qt::Key_Up, Qt::AltModifier);
        QTest::keyClick(&e, Qt::Key_Up, Qt::AltModifier);
        QCOMPARE(e.teksti(), QStringLiteral("b\na\nc\nd"));
        QTest::keyClick(&e, Qt::Key_Up, Qt::AltModifier);   // jo ylimpänä: ei mitään
        QCOMPARE(e.teksti(), QStringLiteral("b\na\nc\nd"));
        // Usean rivin valinta siirtyy kerralla.
        QTextCursor c(e.document()->findBlockByNumber(0));
        c.setPosition(e.document()->findBlockByNumber(1).position() + 1, QTextCursor::KeepAnchor);
        e.setTextCursor(c);
        QTest::keyClick(&e, Qt::Key_Down, Qt::AltModifier);
        QCOMPARE(e.teksti(), QStringLiteral("c\nb\na\nd"));
        QCOMPARE(e.textCursor().selectedText(), QStringLiteral("b") + QChar::ParagraphSeparator + u'a');
        e.kumoa();
        QCOMPARE(e.teksti(), QStringLiteral("b\na\nc\nd"));
    }

    void rivienMonistusJaPoisto()
    {
        Editori e;
        e.asetaTeksti(QStringLiteral("- yksi\n- kaksi"));
        QTest::keyClick(&e, Qt::Key_D, Qt::ControlModifier);
        QCOMPARE(e.teksti(), QStringLiteral("- yksi\n- yksi\n- kaksi"));
        QCOMPARE(e.textCursor().blockNumber(), 1);
        QTest::keyClick(&e, Qt::Key_K, Qt::ControlModifier | Qt::ShiftModifier);
        QCOMPARE(e.teksti(), QStringLiteral("- yksi\n- kaksi"));
        e.moveCursor(QTextCursor::End);
        QTest::keyClick(&e, Qt::Key_K, Qt::ControlModifier | Qt::ShiftModifier);   // viimeinen rivi
        QCOMPARE(e.teksti(), QStringLiteral("- yksi"));
        e.kumoa();
        QCOMPARE(e.teksti(), QStringLiteral("- yksi\n- kaksi"));
    }

    void paivays()
    {
        Editori e;
        QTest::keyClick(&e, Qt::Key_F5);
        QCOMPARE(e.teksti(), QDate::currentDate().toString(QStringLiteral("d.M.yyyy")));
    }

    // --- Varmuuskopiot (v0.4.0) ---

    void varmuusTallentaaJaOhittaaSaman()
    {
        QTemporaryDir d;
        Varmuus v(d.path());
        const QString t = QStringLiteral("C:/muistiot/a.txt");
        const QDateTime nyt(QDate(2026, 12, 16), QTime(21, 0));
        QVERIFY(v.tallenna(t, "eka", nyt));
        QVERIFY(v.tallenna(t, "eka", nyt.addSecs(10)));   // sama sisältö: ei uutta
        QCOMPARE(v.versiot(t).size(), 1);
        QVERIFY(v.tallenna(t, "toka", nyt.addSecs(600)));
        QCOMPARE(v.versiot(t).size(), 2);
        QVERIFY(v.versiot(t).first().aika > v.versiot(t).last().aika);   // uusin ensin
        QVERIFY(v.kansio(t) != v.kansio(QStringLiteral("C:/muistiot/b.txt")));
    }

    void varmuusSailyttaaVanhimmanJaksosta()
    {
        // Avaus 21.00, sotkeminen ja automaattitallennukset 21.01–21.03: avausversio säilyy.
        QTemporaryDir d;
        Varmuus v(d.path());
        const QString t = QStringLiteral("/m/a.txt");
        const QDateTime alku(QDate(2026, 12, 16), QTime(21, 0));
        v.tallenna(t, "alkuperäinen", alku);
        v.tallenna(t, "sotku 1", alku.addSecs(60));
        v.tallenna(t, "sotku 2", alku.addSecs(120));
        v.tallenna(t, "sotku 3", alku.addSecs(180));
        const QList<Versio> l = v.versiot(t);
        QCOMPARE(l.size(), 2);   // jakson vanhin + uusin
        QFile f(l.last().polku);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(f.readAll(), QByteArray("alkuperäinen"));
    }

    void varmuusKarsinta()
    {
        QTemporaryDir d;
        Varmuus v(d.path());
        const QString t = QStringLiteral("/m/b.txt");
        const QDateTime nyt(QDate(2026, 12, 16), QTime(12, 0));
        // 40 päivää, kopio puolen tunnin välein.
        int n = 0;
        for (QDateTime a = nyt.addDays(-40); a <= nyt; a = a.addSecs(1800))
            v.tallenna(t, QByteArray::number(n++), a);
        v.karsi(t, nyt);
        const QList<Versio> l = v.versiot(t);
        for (const Versio &x : l)
            QVERIFY(x.aika.daysTo(nyt) <= 30);
        int paivia = 0, tunteja = 0;
        for (const Versio &x : l) {
            const qint64 ika = x.aika.secsTo(nyt);
            paivia += ika >= 24 * 3600;
            tunteja += ika >= 2 * 3600 && ika < 24 * 3600;
        }
        QVERIFY2(paivia >= 28 && paivia <= 31, qPrintable(QString::number(paivia)));
        QVERIFY2(tunteja >= 21 && tunteja <= 23, qPrintable(QString::number(tunteja)));
        QVERIFY(l.size() < 70);
        QCOMPARE(l.first().aika, nyt);   // uusin säilyy aina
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
