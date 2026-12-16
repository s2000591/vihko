#include "sisennys.h"

#include <QRegularExpression>

Sisennys laskeSisennys(const QString &rivi)
{
    Sisennys s;
    while (s.tabit < rivi.size() && rivi.at(s.tabit) == u'\t')
        ++s.tabit;

    // Listamerkit: "- ", "* ", "1. ", "[ ] ", "[x] ", "> ", ja lista + tehtävä ("- [ ] ").
    static const QRegularExpression merkki(
        QStringLiteral(R"((?:(?:[-*]|\d+\.) (?:\[[ xX]\] )?|\[[ xX]\] |> ))"));
    const auto osuma = merkki.match(rivi, s.tabit, QRegularExpression::NormalMatch,
                                    QRegularExpression::AnchorAtOffsetMatchOption);
    if (osuma.hasMatch())
        s.merkki = osuma.captured(0);
    return s;
}
