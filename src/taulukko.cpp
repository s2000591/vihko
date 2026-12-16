#include "taulukko.h"

bool onTaulukkoRivi(const QString &rivi)
{
    int i = 0;
    while (i < rivi.size() && rivi.at(i) == u'\t')
        ++i;
    return rivi.indexOf(u'\t', i) > i;
}

QList<qreal> sarakkeidenAlut(const QStringList &sisalto, const std::function<qreal(const QString &)> &leveys,
                             qreal rako)
{
    QList<qreal> leveimmat;   // sarakkeen k leveys (vain solut, joiden perässä on tabi)
    for (const QString &rivi : sisalto) {
        const QStringList solut = rivi.split(u'\t');
        for (int k = 0; k + 1 < solut.size(); ++k) {
            const qreal l = leveys(solut.at(k)) + rako;
            if (k >= leveimmat.size())
                leveimmat.append(l);
            else
                leveimmat[k] = qMax(leveimmat.at(k), l);
        }
    }
    QList<qreal> alut;
    qreal x = 0;
    for (qreal l : leveimmat) {
        x += l;
        alut.append(x);
    }
    return alut;
}
