#include "yksiinstanssi.h"

#include <QCryptographicHash>
#include <QLocalServer>
#include <QLocalSocket>

#ifdef Q_OS_WIN
#define NOMINMAX
#include <windows.h>
#endif

namespace {
const QByteArray otsake = "VIHKO1\n";
}

Yksiinstanssi::Yksiinstanssi(const QString &nimi, QObject *parent) : QObject(parent), nimi_(nimi) {}

QString Yksiinstanssi::oletusnimi()
{
    QString kayttaja = qEnvironmentVariable("USERNAME");
    if (kayttaja.isEmpty())
        kayttaja = qEnvironmentVariable("USER");
    const QByteArray tiiviste = QCryptographicHash::hash(kayttaja.toUtf8(), QCryptographicHash::Sha1).toHex().left(12);
    return QStringLiteral("Vihko-") + QString::fromLatin1(tiiviste);
}

bool Yksiinstanssi::lahetaToiselle(const QStringList &polut)
{
    QLocalSocket s;
    s.connectToServer(nimi_);
    if (!s.waitForConnected(500))
        return false;   // ei toista Vihkoa
#ifdef Q_OS_WIN
    // Windows antaa tuoda ikkunan eteen vain ohjelmalle, jolla on fokus: annetaan lupa toiselle.
    AllowSetForegroundWindow(ASFW_ANY);
#endif
    QByteArray viesti = otsake;
    for (const QString &p : polut)
        viesti += p.toUtf8() + '\n';
    s.write(viesti);
    if (!s.waitForBytesWritten(2000))
        return false;
    s.disconnectFromServer();
    if (s.state() != QLocalSocket::UnconnectedState)
        s.waitForDisconnected(2000);
    return true;
}

bool Yksiinstanssi::kuuntele()
{
    palvelin_ = new QLocalServer(this);
    palvelin_->setSocketOptions(QLocalServer::UserAccessOption);
    if (!palvelin_->listen(nimi_)) {
        // Kaatuneen Vihkon jäänne (Linux/macOS): poistetaan ja yritetään uudelleen.
        QLocalServer::removeServer(nimi_);
        if (!palvelin_->listen(nimi_))
            return false;
    }
    connect(palvelin_, &QLocalServer::newConnection, this, [this] {
        while (QLocalSocket *s = palvelin_->nextPendingConnection()) {
            auto *puskuri = new QByteArray;
            connect(s, &QLocalSocket::readyRead, s, [s, puskuri] { *puskuri += s->readAll(); });
            connect(s, &QLocalSocket::disconnected, this, [this, s, puskuri] {
                *puskuri += s->readAll();
                if (puskuri->startsWith(otsake)) {
                    QStringList polut;
                    for (const QByteArray &rivi : puskuri->mid(otsake.size()).split('\n'))
                        if (!rivi.isEmpty())
                            polut.append(QString::fromUtf8(rivi));
                    emit tiedostotSaapuivat(polut);
                }
                delete puskuri;
                s->deleteLater();
            });
        }
    });
    return true;
}
