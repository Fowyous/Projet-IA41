#pragma once
// Lignes des joueurs du cartouche (décision 19) : prénom, touche, cibles gagnées, annonce, rang, saisie.

#include <QAbstractListModel>
#include <QStringList>
#include <QtQml/qqmlregistration.h>

#include "ports/partie.hpp"

class ModeleJoueurs : public QAbstractListModel {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("fourni par ModelePartie")

public:
    enum Role { Prenom = Qt::UserRole + 1, Touche, Cibles, Annonce, Rang, Saisie, Demontre, EstIA };

    using QAbstractListModel::QAbstractListModel;

    int rowCount(const QModelIndex& parent = {}) const override;
    QVariant data(const QModelIndex& index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

    // niveaux : vide, ou un par joueur ("" pour un humain, sinon le niveau de l'IA).
    void definir(const QStringList& prenoms, const QStringList& touches, const QStringList& niveaux = {});
    bool estIA(int joueur) const { return !niveaux_.value(joueur).isEmpty(); }
    // saisies : nombre en cours de frappe par joueur (vide si aucune saisie).
    void mettreAJour(const rr::EtatManche& manche, const QStringList& saisies);

    QString touche(int joueur) const { return touches_.value(joueur); }
    Q_INVOKABLE QString prenom(int joueur) const { return prenoms_.value(joueur); }

private:
    QStringList prenoms_;
    QStringList touches_;
    QStringList niveaux_;
    QStringList saisies_;
    rr::EtatManche manche_;
};
