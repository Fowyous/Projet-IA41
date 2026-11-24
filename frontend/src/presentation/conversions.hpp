#pragma once
// Conversions communes vers le QML (partie et Atelier) : diagonales du plateau, coudes d'un déplacement.

#include <QString>
#include <QVariantList>
#include <QVariantMap>

#include "ports/types.hpp"

inline QVariantMap caseVersQml(rr::Case c) { return {{"colonne", c.colonne}, {"ligne", c.ligne}}; }

// [{colonne, ligne, lettre, montante}]
inline QVariantList diagonalesVersQml(const rr::Plateau& p)
{
    QVariantList l;
    for (const rr::Diagonale& d : p.diagonales) {
        QVariantMap m = caseVersQml(d.position);
        m.insert("lettre", QString(QChar(rr::lettre(d.couleur))));
        m.insert("montante", d.montante);
        l.append(m);
    }
    return l;
}

// [{colonne, ligne}], dans l'ordre du trajet
inline QVariantList coudesVersQml(const std::vector<rr::Case>& coudes)
{
    QVariantList l;
    for (const rr::Case& c : coudes)
        l.append(caseVersQml(c));
    return l;
}
