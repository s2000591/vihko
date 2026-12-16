// Pääikkunan testit: välilehdet ja istunto.
#include "asiakirja.h"
#include "hakupalkki.h"
#include "paaikkuna.h"
#include "varmuus.h"
#include "yksiinstanssi.h"

#include <QDir>

#include <QElapsedTimer>
#include <QSignalSpy>

#include <atomic>
#include <thread>

#include <QLabel>
#include <QLineEdit>
#include <QSettings>
#include <QStandardPaths>
#include <QStatusBar>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTest>
#include <QTextBlock>

class Ikkunatestit : public QObject {
    Q_OBJECT
    QTemporaryDir kansio_;

    QString tiedosto(const QString &nimi, const QByteArray &sisalto)
    {
        const QString p = kansio_.filePath(nimi);
        QFile f(p);
        f.open(QIODevice::WriteOnly);
        f.write(sisalto);
        return p;
    }
    static QTabWidget *valilehdet(Paaikkuna &w)
    {
        for (auto *t : w.findChildren<QTabWidget *>())
            if (qobject_cast<Asiakirja *>(t->widget(0)))
                return t;
        return nullptr;
    }

private slots:
    void initTestCase()
    {
        QStandardPaths::setTestModeEnabled(true);   // varmuuskopiot ja asetukset testikansioon
        QCoreApplication::setOrganizationName(QStringLiteral("Vihko-testit"));
        QSettings().clear();
        QDir(Varmuus::oletusKansio()).removeRecursively();
    }

    void avaaminen()
    {
        Paaikkuna w;
        QTabWidget *t = valilehdet(w);
        QCOMPARE(t->count(), 1);   // tyhjä nimetön

        const QString a = tiedosto(QStringLiteral("a.txt"), "a\r\n");
        const QString b = tiedosto(QStringLiteral("b.txt"), "b\r\n");
        QVERIFY(w.avaa(a));
        QCOMPARE(t->count(), 1);   // tyhjä nimetön käytettiin uudelleen
        QVERIFY(w.avaa(b));
        QCOMPARE(t->count(), 2);
        QCOMPARE(t->currentIndex(), 1);
        QCOMPARE(t->tabText(1), QStringLiteral("b.txt"));

        QVERIFY(w.avaa(a));   // jo auki: ei uutta välilehteä, vaihtaa siihen
        QCOMPARE(t->count(), 2);
        QCOMPARE(t->currentIndex(), 0);
    }

    void tallentamatonMerkki()
    {
        Paaikkuna w;
        QTabWidget *t = valilehdet(w);
        w.avaa(tiedosto(QStringLiteral("c.txt"), "c"));
        auto *d = qobject_cast<Asiakirja *>(t->currentWidget());
        QTextCursor(d->document()).insertText(QStringLiteral("x"));
        QVERIFY(t->tabText(0).startsWith(QStringLiteral("c.txt ")));
        QVERIFY(w.windowTitle().contains(QStringLiteral("c.txt ")));
        d->document()->setModified(false);
        QCOMPARE(t->tabText(0), QStringLiteral("c.txt"));
    }

    void valilehtienVaihto()
    {
        Paaikkuna w;
        QTabWidget *t = valilehdet(w);
        w.avaa(tiedosto(QStringLiteral("d.txt"), "d"));
        w.avaa(tiedosto(QStringLiteral("e.txt"), "e"));
        w.show();
        QVERIFY(QTest::qWaitForWindowActive(&w));
        QCOMPARE(t->currentIndex(), 1);
        QTest::keyClick(t->currentWidget(), Qt::Key_Tab, Qt::ControlModifier);
        QCOMPARE(t->currentIndex(), 0);
        QTest::keyClick(t->currentWidget(), Qt::Key_Tab, Qt::ControlModifier | Qt::ShiftModifier);
        QCOMPARE(t->currentIndex(), 1);
        QCOMPARE(qobject_cast<Asiakirja *>(t->widget(0))->teksti(), QStringLiteral("d"));   // ei tabia tekstiin
        QTest::keyClick(t->currentWidget(), Qt::Key_W, Qt::ControlModifier);
        QCOMPARE(t->count(), 1);
    }

    void hakuNappaimilla()
    {
        Paaikkuna w;
        w.avaa(tiedosto(QStringLiteral("h.txt"), "omena\npäärynä\nomena"));
        w.show();
        QVERIFY(QTest::qWaitForWindowActive(&w));
        auto *a = qobject_cast<Asiakirja *>(valilehdet(w)->currentWidget());
        a->setFocus();
        QTest::keyClick(a, Qt::Key_F, Qt::ControlModifier);
        QVERIFY(w.hakupalkki()->isVisible());
        auto *kentta = w.hakupalkki()->findChildren<QLineEdit *>().first();
        QVERIFY(kentta->hasFocus());
        QTest::keyClicks(kentta, QStringLiteral("omena"));
        QCOMPARE(a->textCursor().selectedText(), QStringLiteral("omena"));
        QCOMPARE(a->textCursor().blockNumber(), 0);
        QTest::keyClick(kentta, Qt::Key_Return);
        QCOMPARE(a->textCursor().blockNumber(), 2);
        QVERIFY(!a->extraSelections().isEmpty());   // osumat korostettu
        QTest::keyClick(kentta, Qt::Key_Escape);
        QVERIFY(!w.hakupalkki()->isVisible());
        QVERIFY(a->extraSelections().isEmpty());
        QVERIFY(!a->document()->isModified());
    }

    void zoomausNappaimilla()
    {
        QSettings().remove(QStringLiteral("zoomaus"));
        Paaikkuna w;
        w.avaa(tiedosto(QStringLiteral("z.txt"), "teksti"));
        w.show();
        QVERIFY(QTest::qWaitForWindowActive(&w));
        auto *a = qobject_cast<Asiakirja *>(valilehdet(w)->currentWidget());
        a->setFocus();
        QTest::keyClicks(a, QStringLiteral("x"));
        const qreal koko = a->font().pointSizeF();
        QTest::keyClick(a, Qt::Key_Plus, Qt::ControlModifier);
        QCOMPARE(w.zoomaus(), 110);
        QVERIFY(a->font().pointSizeF() > koko);
        QVERIFY(a->document()->isUndoAvailable());   // kumoamishistoria säilyi
        QTest::keyClick(a, Qt::Key_Minus, Qt::ControlModifier);
        QTest::keyClick(a, Qt::Key_Minus, Qt::ControlModifier);
        QCOMPARE(w.zoomaus(), 90);
        QTest::keyClick(a, Qt::Key_0, Qt::ControlModifier | Qt::KeypadModifier);
        QCOMPARE(w.zoomaus(), 100);
        QCOMPARE(a->teksti(), QStringLiteral("xteksti"));   // Ctrl+Numpad 0 ei tee otsikkoa
        QTest::keyClick(a, Qt::Key_1, Qt::ControlModifier);
        QCOMPARE(a->teksti(), QStringLiteral("# xteksti"));
        QTest::keyClick(a, Qt::Key_0, Qt::ControlModifier);   // Ctrl+0 poistaa otsikon kuten ennen
        QCOMPARE(a->teksti(), QStringLiteral("xteksti"));
        QSettings().remove(QStringLiteral("zoomaus"));
    }

    void tilarivi()
    {
        Paaikkuna w;
        w.avaa(tiedosto(QStringLiteral("t.txt"), "yksi kaksi\r\nkolme"));
        auto *a = qobject_cast<Asiakirja *>(valilehdet(w)->currentWidget());
        QTextCursor c(a->document()->findBlockByNumber(1));
        c.movePosition(QTextCursor::Right);
        a->setTextCursor(c);
        QStringList tekstit;
        for (QLabel *l : w.statusBar()->findChildren<QLabel *>())
            tekstit << l->text();
        const QString kaikki = tekstit.join(u'|');
        QVERIFY2(kaikki.contains(QStringLiteral("Rivi 2 / 2")), qPrintable(kaikki));
        QVERIFY2(kaikki.contains(QStringLiteral("Sarake 2")), qPrintable(kaikki));
        QVERIFY2(kaikki.contains(QStringLiteral("3 sanaa")), qPrintable(kaikki));
        QVERIFY2(kaikki.contains(QStringLiteral("CRLF")), qPrintable(kaikki));
    }

    void viimeisimmat()
    {
        QSettings().remove(QStringLiteral("viimeisimmat"));
        Paaikkuna w;
        const QString a = tiedosto(QStringLiteral("v1.txt"), "1");
        const QString b = tiedosto(QStringLiteral("v2.txt"), "2");
        w.avaa(a);
        w.avaa(b);
        w.avaa(a);
        const QStringList l = QSettings().value(QStringLiteral("viimeisimmat")).toStringList();
        QCOMPARE(l.size(), 2);
        QCOMPARE(QFileInfo(l.first()).fileName(), QStringLiteral("v1.txt"));
    }

    void yksiInstanssi()
    {
        // Toinen käynnistys lähettää tiedostot ensimmäiselle. Lähettäjä omassa säikeessään,
        // kuten oikeassa käytössä eri ohjelmana (Windowsin nimetty putki ei toimi yhdessä säikeessä).
        const QString nimi = QStringLiteral("Vihko-testi-%1").arg(QCoreApplication::applicationPid());
        auto laheta = [&nimi](const QStringList &polut) {
            bool ok = false;
            std::thread t([&] { ok = Yksiinstanssi(nimi).lahetaToiselle(polut); });
            // Pääsäie käsittelee tapahtumia sillä aikaa, kun lähettäjä odottaa.
            QElapsedTimer kello;
            kello.start();
            std::atomic<bool> valmis{false};
            std::thread odottaja([&] { t.join(); valmis = true; });
            while (!valmis && kello.elapsed() < 5000)
                QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
            odottaja.join();
            return ok;
        };
        QVERIFY(!laheta({QStringLiteral("x")}));   // kukaan ei kuuntele vielä
        Yksiinstanssi eka(nimi);
        QVERIFY(eka.kuuntele());
        QSignalSpy spy(&eka, &Yksiinstanssi::tiedostotSaapuivat);
        const QString polku = QStringLiteral("C:/muistiot/äöå ja välit.txt");
        QVERIFY(laheta({polku, QStringLiteral("/b.txt")}));
        QTRY_COMPARE(spy.count(), 1);
        QCOMPARE(spy.first().first().toStringList(), QStringList({polku, QStringLiteral("/b.txt")}));
        QVERIFY(laheta({}));   // ilman tiedostoja: ikkuna esiin
        QTRY_COMPARE(spy.count(), 2);
        QCOMPARE(spy.last().first().toStringList(), QStringList());
    }

    void automaattitallennus()
    {
        Paaikkuna w;
        w.asetaAutomaattitallennus(true);
        const QString p = tiedosto(QStringLiteral("auto.txt"), "alku\r\n");
        w.avaa(p);
        auto *a = qobject_cast<Asiakirja *>(valilehdet(w)->currentWidget());
        QTextCursor c(a->document());
        c.movePosition(QTextCursor::End);
        c.insertText(QStringLiteral("lisää"));
        QVERIFY(a->document()->isModified());
        QTRY_VERIFY_WITH_TIMEOUT(!a->document()->isModified(), Paaikkuna::tallennusViive + 2000);
        QFile f(p);
        QVERIFY(f.open(QIODevice::ReadOnly));
        QCOMPARE(f.readAll(), QByteArray("alku\r\nlisää"));   // CRLF säilyi
        // Varmuuskopiot: avaushetken sisältö ja tallennettu.
        const QList<Versio> v = Varmuus().versiot(p);
        QCOMPARE(v.size(), 2);
        QFile vanha(v.last().polku);
        QVERIFY(vanha.open(QIODevice::ReadOnly));
        QCOMPARE(vanha.readAll(), QByteArray("alku\r\n"));
    }

    void automaattitallennusValilehtiaVaihtaessa()
    {
        Paaikkuna w;
        w.asetaAutomaattitallennus(true);
        const QString p = tiedosto(QStringLiteral("vaihto.txt"), "x");
        w.avaa(p);
        w.avaa(tiedosto(QStringLiteral("toinen.txt"), "y"));
        QTabWidget *t = valilehdet(w);
        t->setCurrentIndex(0);
        auto *a = qobject_cast<Asiakirja *>(t->currentWidget());
        QTextCursor(a->document()).insertText(QStringLiteral("z"));
        t->setCurrentIndex(1);   // heti, ei odoteta viivettä
        QVERIFY(!a->document()->isModified());
    }

    void automaattitallennusPois()
    {
        Paaikkuna w;
        w.asetaAutomaattitallennus(false);
        const QString p = tiedosto(QStringLiteral("pois.txt"), "x");
        w.avaa(p);
        auto *a = qobject_cast<Asiakirja *>(valilehdet(w)->currentWidget());
        QTextCursor(a->document()).insertText(QStringLiteral("z"));
        QTest::qWait(Paaikkuna::tallennusViive + 500);
        QVERIFY(a->document()->isModified());
        a->document()->setModified(false);   // ei kyselyä testin lopussa
        w.asetaAutomaattitallennus(true);
    }

    void muutoslokiOhjelmassa()
    {
        QFile f(QStringLiteral(":/docs/historia.md"));
        QVERIFY(f.open(QIODevice::ReadOnly));
        QVERIFY(QString::fromUtf8(f.readAll()).contains(QStringLiteral("## v0.4.0")));
        QVERIFY(QFile::exists(QStringLiteral(":/docs/pikanappaimet.md")));
    }

    void istunto()
    {
        const QString f = tiedosto(QStringLiteral("f.txt"), "f");
        const QString g = tiedosto(QStringLiteral("g.txt"), "g");
        {
            Paaikkuna w;
            w.avaa(f);
            w.avaa(g);
            valilehdet(w)->setCurrentIndex(0);
            w.close();
        }
        Paaikkuna w;
        w.palautaIstunto();
        QTabWidget *t = valilehdet(w);
        QCOMPARE(t->count(), 2);
        QCOMPARE(t->tabText(1), QStringLiteral("g.txt"));
        QCOMPARE(t->currentIndex(), 0);
    }
};

QTEST_MAIN(Ikkunatestit)
#include "ikkunatestit.moc"
