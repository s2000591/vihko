#pragma once
// Yksi Vihko kerrallaan (v0.3.0): kun Vihko käynnistetään tiedostolla (tuplaklikkaus,
// "Avaa sovelluksessa") ja Vihko on jo auki, tiedosto avataan auki olevaan ikkunaan
// uudeksi välilehdeksi ja uusi käynnistys lopetetaan. Viestit kulkevat paikallisen
// nimetyn putken (QLocalServer) kautta, vain saman käyttäjän kesken.

#include <QObject>
#include <QStringList>

class QLocalServer;

class Yksiinstanssi : public QObject {
    Q_OBJECT
public:
    explicit Yksiinstanssi(const QString &nimi = oletusnimi(), QObject *parent = nullptr);
    static QString oletusnimi();

    // Lähettää polut jo käynnissä olevalle Vihkolle. true = se otti ne vastaan (tämä lopettaa).
    bool lahetaToiselle(const QStringList &polut);
    bool kuuntele();   // tästä tulee se Vihko, jolle muut lähettävät

signals:
    void tiedostotSaapuivat(const QStringList &polut);   // tyhjä lista = ikkuna esiin

private:
    QString nimi_;
    QLocalServer *palvelin_ = nullptr;
};
