#pragma once
// Modèle de vue de l'Atelier (décisions 24 et 37) : la position en cours, ses modifications (validées par la
// logique), sa référence. Aucune règle ici : tirage, validation et référence viennent du port Jeu.

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include "ports/port_jeu.hpp"
#include "ports/port_solveur.hpp"
#include "presentation/modele_robots.hpp"

class ModeleAtelier : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("fourni par l'application")

    Q_PROPERTY(ModeleRobots* robots READ robots CONSTANT)
    Q_PROPERTY(QList<int> murs READ murs NOTIFY positionChanged)
    Q_PROPERTY(QVariantMap cible READ cible NOTIFY positionChanged)          // {colonne, ligne, forme, lettre}
    Q_PROPERTY(QVariantList cibles READ cibles NOTIFY positionChanged)       // cibles du plateau, avec {index}
    Q_PROPERTY(QString reference READ reference NOTIFY positionChanged)
    Q_PROPERTY(QString robotSelectionne READ robotSelectionne NOTIFY selectionChanged)
    Q_PROPERTY(QVariantMap curseur READ curseur NOTIFY selectionChanged)     // {colonne, ligne} ou vide
    Q_PROPERTY(QString refus READ refus NOTIFY refusChanged)
    Q_PROPERTY(QVariantMap caseRefus READ caseRefus NOTIFY refusChanged)     // {colonne, ligne} ou vide

public:
    ModeleAtelier(rr::PortJeu& jeu, rr::PortSolveur& solveur, QObject* parent = nullptr);

    ModeleRobots* robots() { return &robots_; }
    QList<int> murs() const;
    QVariantMap cible() const;
    QVariantList cibles() const;
    QString reference() const;
    QString robotSelectionne() const { return selection_; }
    QVariantMap curseur() const { return curseur_; }
    QString refus() const { return refus_; }
    QVariantMap caseRefus() const { return caseRefus_; }
    const rr::EtatPartie& position() const { return position_; }

    Q_INVOKABLE void tirer();
    Q_INVOKABLE bool collerReference(const QString& texte);    // faux : raison dans refus, position inchangée
    Q_INVOKABLE void choisirRobot(const QString& lettre);      // même lettre : désélectionne
    Q_INVOKABLE bool placerRobot(const QString& lettre, int colonne, int ligne);
    Q_INVOKABLE bool cliquerCase(int colonne, int ligne);      // robot choisi : le place ; sinon sans effet
    Q_INVOKABLE void choisirCible(int index);
    // Clavier sur le plan (décision 37) : R V B J N, flèches (curseur), Entrée (placer), Échap (annuler).
    Q_INVOKABLE bool toucheAppuyee(int codeTouche, const QString& texte);

signals:
    void positionChanged();
    void selectionChanged();
    void refusChanged();

protected:
    rr::PortJeu& jeu_;
    rr::PortSolveur& solveur_;

private:
    bool essayer(const rr::EtatPartie& p);                     // validée par la logique, puis appliquée
    void appliquer(const rr::EtatPartie& p);
    void ecrireRefus(const QString& raison, const QVariantMap& c = {});
    void deselectionner();

    rr::EtatPartie position_;
    ModeleRobots robots_{this};
    QString selection_;
    QVariantMap curseur_;
    QString refus_;
    QVariantMap caseRefus_;
};
