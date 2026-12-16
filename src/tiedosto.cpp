#include "tiedosto.h"

#include <QStringDecoder>
#include <QStringEncoder>

QString puraTiedosto(const QByteArray &data, TiedostonMuoto &muoto)
{
    QByteArray tavut = data;
    QString teksti;
    if (tavut.startsWith("\xEF\xBB\xBF")) {
        muoto.merkisto = TiedostonMuoto::Utf8Bom;
        teksti = QString::fromUtf8(tavut.mid(3));
    } else {
        QStringDecoder utf8(QStringDecoder::Utf8);
        teksti = utf8(tavut);
        if (utf8.hasError()) {
            // Ei kelvollista UTF-8:aa: vanha Notepadin "ANSI"-tiedosto.
            muoto.merkisto = TiedostonMuoto::Ansi;
            teksti = QStringDecoder(QStringDecoder::System)(tavut);
        } else {
            muoto.merkisto = TiedostonMuoto::Utf8;
        }
    }
    // Rivinvaihdot: jos tiedostossa on yksikin CRLF, tallennetaan CRLF:nä.
    // Tyhjä tai yksirivinen tiedosto säilyttää oletuksen.
    if (teksti.contains(u"\r\n"))
        muoto.crlf = true;
    else if (teksti.contains(u'\n'))
        muoto.crlf = false;
    teksti.replace(QStringLiteral("\r\n"), QStringLiteral("\n"));
    return teksti;
}

QByteArray koodaaTiedosto(const QString &teksti, const TiedostonMuoto &muoto)
{
    QString t = teksti;
    if (muoto.crlf)
        t.replace(QStringLiteral("\n"), QStringLiteral("\r\n"));
    switch (muoto.merkisto) {
    case TiedostonMuoto::Utf8Bom:
        return QByteArray("\xEF\xBB\xBF") + t.toUtf8();
    case TiedostonMuoto::Ansi:
        return QStringEncoder(QStringEncoder::System)(t);
    case TiedostonMuoto::Utf8:
        break;
    }
    return t.toUtf8();
}
