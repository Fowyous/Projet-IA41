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
    case Sens: return QString(QChar(sens_[static_cast<std::size_t>(r.couleur)]));
    default: return {};
    }
}

QHash<int, QByteArray> ModeleRobots::roleNames() const
{
    return {{Lettre, "lettre"}, {Colonne, "colonne"}, {Ligne, "ligne"}, {Sens, "sens"}};
}

void ModeleRobots::mettreAJour(const std::vector<rr::Robot>& robots)
{
    if (robots.size() != robots_.size()) {
        beginResetModel();
        robots_ = robots;
        sens_.fill('N'); // autre édition ou autre position : on repart vers le haut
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

void ModeleRobots::orienter(rr::Couleur robot, rr::Direction sens)
{
    char& s = sens_[static_cast<std::size_t>(robot)];
    if (s == rr::lettre(sens))
        return;
    s = rr::lettre(sens);
    for (std::size_t i = 0; i < robots_.size(); ++i)
        if (robots_[i].couleur == robot) {
            const QModelIndex idx = index(static_cast<int>(i));
            emit dataChanged(idx, idx, {Sens});
        }
}

void ModeleRobots::reinitialiserSens()
{
    sens_.fill('N');
    if (!robots_.empty())
        emit dataChanged(index(0), index(static_cast<int>(robots_.size()) - 1), {Sens});
}
