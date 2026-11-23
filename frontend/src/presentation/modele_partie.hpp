#pragma once
// Modèle de vue de la partie (couche 2) : prépare pour le QML ce que donnent les ports.
// Il ne contient aucune règle du jeu.

#include <QObject>
#include <QVariantList>
#include <QVariantMap>
#include <QtQml/qqmlregistration.h>

#include "ports/port_jeu.hpp"
#include "ports/port_solveur.hpp"
#include "presentation/modele_robots.hpp"

class ModelePartie : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("fourni par l'application")

    Q_PROPERTY(ModeleRobots* robots READ robots CONSTANT)
    Q_PROPERTY(QList<int> murs READ murs CONSTANT)
    Q_PROPERTY(QVariantMap cible READ cible CONSTANT)
    Q_PROPERTY(QString robotSelectionne READ robotSelectionne WRITE setRobotSelectionne NOTIFY robotSelectionneChanged)
    Q_PROPERTY(int nombreCoups READ nombreCoups NOTIFY etatChanged)
    Q_PROPERTY(bool cibleAtteinte READ cibleAtteinte NOTIFY etatChanged)
    Q_PROPERTY(QVariantList solution READ solution NOTIFY solutionChanged)

public:
    ModelePartie(rr::PortJeu& jeu, rr::PortSolveur& solveur, QObject* parent = nullptr);

    ModeleRobots* robots() { return &robots_; }
    QList<int> murs() const { return murs_; }
    QVariantMap cible() const { return cible_; }       // {colonne, ligne, forme, lettre}
    QString robotSelectionne() const { return selection_; }
    void setRobotSelectionne(const QString& lettre);
    int nombreCoups() const { return nombreCoups_; }
    bool cibleAtteinte() const { return jeu_.cibleAtteinte(); }
    // [{numero, lettre, direction, depart: {colonne, ligne}, arrivee: {colonne, ligne}}]
    QVariantList solution() const { return solution_; }

    Q_INVOKABLE void deplacer(const QString& direction);  // "N", "E", "S", "O" ; sinon ignoré
    Q_INVOKABLE void demanderSolution();                  // depuis la position de départ de la manche
    Q_INVOKABLE void recommencer();

signals:
    void robotSelectionneChanged();
    void etatChanged();
    void solutionChanged();

private:
    void lireDepart();

    rr::PortJeu& jeu_;
    rr::PortSolveur& solveur_;
    rr::EtatPartie depart_;
    ModeleRobots robots_;
    QList<int> murs_;
    QVariantMap cible_;
    QString selection_;
    int nombreCoups_ = 0;
    QVariantList solution_;
    int demande_ = 0;   // numéro de la dernière demande au solveur ; une réponse plus ancienne est ignorée
};
