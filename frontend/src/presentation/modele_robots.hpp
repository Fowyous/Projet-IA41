#pragma once
// Liste des robots pour le QML : lettre, colonne, ligne.

#include <QAbstractListModel>
#include <QtQml/qqmlregistration.h>

#include <vector>

#include "ports/types.hpp"

class ModeleRobots : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("fourni par ModelePartie")

public:
    enum Role { Lettre = Qt::UserRole + 1, Colonne, Ligne };

    using QAbstractListModel::QAbstractListModel;

    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // Premier appel (ou nombre de robots différent) : réinitialise ; ensuite, dataChanged sur les lignes modifiées.
    void mettreAJour(const std::vector<rr::Robot>& robots);

private:
    std::vector<rr::Robot> robots_;
};
