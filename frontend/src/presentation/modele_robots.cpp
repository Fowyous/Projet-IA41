#include "presentation/modele_robots.hpp"

int ModeleRobots::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(robots_.size());
}

QVariant ModeleRobots::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= rowCount())
        return {};
    const rr::Robot& r = robots_[static_cast<std::size_t>(index.row())];
    switch (role) {
    case Lettre: return QString(QChar(rr::lettre(r.couleur)));
    case Colonne: return r.position.colonne;
    case Ligne: return r.position.ligne;
    default: return {};
    }
}

QHash<int, QByteArray> ModeleRobots::roleNames() const
{
    return {{Lettre, "lettre"}, {Colonne, "colonne"}, {Ligne, "ligne"}};
}

void ModeleRobots::mettreAJour(const std::vector<rr::Robot>& robots)
{
    if (robots.size() != robots_.size()) {
        beginResetModel();
        robots_ = robots;
        endResetModel();
        return;
    }
    for (std::size_t i = 0; i < robots.size(); ++i) {
        if (robots[i] == robots_[i])
            continue;
        robots_[i] = robots[i];
        const QModelIndex idx = index(static_cast<int>(i));
        emit dataChanged(idx, idx, {Lettre, Colonne, Ligne});
    }
}
