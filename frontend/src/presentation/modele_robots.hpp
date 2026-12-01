#pragma once
// Liste des robots pour le QML : lettre, colonne, ligne.

#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>

#include <array>
#include <vector>

#include "ports/types.hpp"

class ModeleRobots : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("fourni par ModelePartie")

public:
    enum Role { Lettre = Qt::UserRole + 1, Colonne, Ligne, Sens };   // Sens : "N", "E", "S", "O" (décision 39)

    using QAbstractListModel::QAbstractListModel;

    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Premier appel (ou nombre de robots différent) : réinitialise ; ensuite, dataChanged sur les lignes modifiées.
    // Le sens des robots déjà connus est gardé ; il repart à "N" si le nombre de robots change.
    void mettreAJour(const std::vector<rr::Robot>& robots);
    // Sens du dernier déplacement : l'œil capteur se place de ce côté.
    void orienter(rr::Couleur robot, rr::Direction sens);
    // Nouvelle partie : tous les yeux regardent de nouveau vers le haut.
    void reinitialiserSens();

private:
    std::vector<rr::Robot> robots_;
    std::array<char, 5> sens_{'N', 'N', 'N', 'N', 'N'};   // par couleur (et non par rang : l'ordre peut changer)
};
