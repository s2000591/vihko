#include "varmuus.h"

#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QHash>
#include <QSaveFile>
#include <QStandardPaths>

namespace {
const QString aikamuoto = QStringLiteral("yyyyMMdd-HHmmss-zzz");
}

Varmuus::Varmuus(const QString &juuri) : juuri_(juuri) {}

QString Varmuus::oletusKansio()
{
    return QStandardPaths::writableLocation(QStandardPaths::AppLocalDataLocation) + QStringLiteral("/varmuus");
}

QString Varmuus::kansio(const QString &tiedosto) const
{
    // Windowsissa polun kirjainkoolla ei ole väliä: sama tiedosto, sama kansio.
    QString p = QFileInfo(tiedosto).absoluteFilePath();
#ifdef Q_OS_WIN
    p = p.toLower();
#endif
    const QByteArray h = QCryptographicHash::hash(p.toUtf8(), QCryptographicHash::Sha1).toHex().left(16);
    return juuri_ + u'/' + QString::fromLatin1(h);
}

QList<Versio> Varmuus::versiot(const QString &tiedosto) const
{
    QList<Versio> l;
    const QDir d(kansio(tiedosto));
    for (const QFileInfo &f : d.entryInfoList({QStringLiteral("2*.txt")}, QDir::Files, QDir::Name | QDir::Reversed)) {
        const QDateTime aika = QDateTime::fromString(f.completeBaseName(), aikamuoto);
        if (aika.isValid())
            l.append({f.absoluteFilePath(), aika, f.size()});
    }
    return l;
}

bool Varmuus::tallenna(const QString &tiedosto, const QByteArray &sisalto, const QDateTime &nyt)
{
    const QString k = kansio(tiedosto);
    if (!QDir().mkpath(k))
        return false;
    const QList<Versio> vanhat = versiot(tiedosto);
    if (!vanhat.isEmpty()) {
        QFile f(vanhat.first().polku);
        if (f.size() == sisalto.size() && f.open(QIODevice::ReadOnly) && f.readAll() == sisalto)
            return true;   // ei muuttunut
    }
    QFile nimi(k + QStringLiteral("/tiedosto.txt"));
    if (!nimi.exists() && nimi.open(QIODevice::WriteOnly))
        nimi.write(QFileInfo(tiedosto).absoluteFilePath().toUtf8() + "\n");

    QString polku = k + u'/' + nyt.toString(aikamuoto) + QStringLiteral(".txt");
    for (int i = 1; QFileInfo::exists(polku); ++i)   // sama millisekunti (testit)
        polku = k + u'/' + nyt.addMSecs(i).toString(aikamuoto) + QStringLiteral(".txt");
    QSaveFile f(polku);
    if (!f.open(QIODevice::WriteOnly) || f.write(sisalto) < 0 || !f.commit())
        return false;
    karsi(tiedosto, nyt);
    return true;
}

void Varmuus::karsi(const QString &tiedosto, const QDateTime &nyt)
{
    // Jokaisesta jaksosta vanhin (lista on uusin ensin, joten viimeinen voittaa).
    QHash<QString, QString> sailyvat;
    QStringList poistettavat;
    const QList<Versio> l = versiot(tiedosto);
    for (const Versio &v : l) {
        const qint64 ika = v.aika.secsTo(nyt);
        const qint64 s = v.aika.toSecsSinceEpoch();
        QString jakso;
        if (ika < 2 * 3600)
            jakso = QStringLiteral("m%1").arg(s / 300);
        else if (ika < 24 * 3600)
            jakso = QStringLiteral("h%1").arg(s / 3600);
        else if (ika < 30 * 24 * 3600)
            jakso = QStringLiteral("d") + v.aika.date().toString(Qt::ISODate);
        else {
            poistettavat.append(v.polku);
            continue;
        }
        if (sailyvat.contains(jakso))
            poistettavat.append(sailyvat.value(jakso));
        sailyvat.insert(jakso, v.polku);
    }
    // Uusin kopio säilyy aina (se vastaa viimeksi tallennettua tiedostoa).
    if (!l.isEmpty())
        poistettavat.removeAll(l.first().polku);
    for (const QString &p : poistettavat)
        QFile::remove(p);
}
