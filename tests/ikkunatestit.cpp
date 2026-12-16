// Pääikkunan testit: välilehdet ja istunto.
#include "asiakirja.h"
#include "paaikkuna.h"

#include <QSettings>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTest>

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
        QCoreApplication::setOrganizationName(QStringLiteral("Vihko-testit"));
        QSettings().clear();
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
