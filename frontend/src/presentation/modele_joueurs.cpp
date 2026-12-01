#include "presentation/modele_joueurs.hpp"

#include <algorithm>

int ModeleJoueurs::rowCount(const QModelIndex& parent) const
{
    return parent.isValid() ? 0 : static_cast<int>(prenoms_.size());
}

QVariant ModeleJoueurs::data(const QModelIndex& index, int role) const
{
    if (!index.isValid() || index.row() >= rowCount())
        return {};
    const int j = index.row();
    const auto& annonces = manche_.annonces;
    const auto annonce = std::ranges::find(annonces, j, &rr::Annonce::joueur);
    switch (role) {
    case Prenom: return prenoms_[j];
    case Touche: return touches_[j];
    case Cibles: return j < static_cast<int>(manche_.ciblesGagnees.size()) ? manche_.ciblesGagnees[j] : 0;
    case Annonce: return annonce == annonces.end() ? 0 : annonce->coups;
    case Rang: return annonce == annonces.end() ? 0 : static_cast<int>(annonce - annonces.begin()) + 1;
    case Saisie: return saisies_.value(j);
    case EstIA: return estIA(j);
    case Demontre: return manche_.demonstrateur == j && manche_.phase == rr::Phase::Demonstration;
    default: return {};
    }
}

QHash<int, QByteArray> ModeleJoueurs::roleNames() const
{
    return {{Prenom, "prenom"}, {Touche, "touche"}, {Cibles, "cibles"}, {Annonce, "annonce"},
            {Rang, "rang"},     {Saisie, "saisie"}, {Demontre, "demontre"}, {EstIA, "estIA"}};
}

void ModeleJoueurs::definir(const QStringList& prenoms, const QStringList& touches, const QStringList& niveaux)
{
    beginResetModel();
    prenoms_ = prenoms;
    touches_ = touches;
    niveaux_ = niveaux;
    saisies_ = QStringList(prenoms.size());
    manche_ = {};
    endResetModel();
}

void ModeleJoueurs::mettreAJour(const rr::EtatManche& manche, const QStringList& saisies)
{
    if (manche == manche_ && saisies == saisies_)
        return;
    manche_ = manche;
    saisies_ = saisies;
    if (rowCount() > 0)
        emit dataChanged(index(0), index(rowCount() - 1));
}
