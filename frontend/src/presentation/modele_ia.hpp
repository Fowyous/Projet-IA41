#pragma once
// Modèle de vue de l'IA adversaire (décisions 19, 20, 35, 36). Il ne décide rien du comportement de l'IA :
// il relaie ses recherches (une par IA) vers le port Jeu, et prépare ce qu'affichent sa ligne et son panneau.

#include <QObject>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

#include <algorithm>
#include <optional>
#include <vector>

#include "ports/partie.hpp"
#include "ports/port_jeu.hpp"
#include "ports/port_solveur.hpp"

class ModeleIA : public QObject {
    Q_OBJECT
    QML_ELEMENT
    QML_UNCREATABLE("fourni par ModelePartie")

    Q_PROPERTY(bool actif READ actif NOTIFY changed)                    // au moins une IA dans la partie
    Q_PROPERTY(QVariantList etats READ etats NOTIFY changed)            // par joueur : {estIA, cherche, explorees, sansSolution, horsTemps}
    Q_PROPERTY(bool escalierVisible READ escalierVisible NOTIFY changed)
    Q_PROPERTY(QVariantList escalier READ escalier NOTIFY changed)      // [{profondeur, explorees, terminee}], vide si caché
    Q_PROPERTY(QString preuve READ preuve NOTIFY changed)               // au résultat, si la solution est optimale
    Q_PROPERTY(bool horsTemps READ horsTemps NOTIFY changed)            // recherche interrompue avant sa fin

public:
    ModeleIA(rr::PortJeu& jeu, rr::PortSolveur& solveur, QObject* parent = nullptr);
    ~ModeleIA() override;

    // Nouvelle partie : niveaux vide ou un par joueur (nullopt pour un humain).
    void definir(const std::vector<std::optional<rr::NiveauIA>>& niveaux, int nombreJoueurs);
    // Après chaque changement d'état : lance, suspend, reprend ou arrête les recherches.
    void surEtat(const rr::EtatManche& manche, const rr::EtatPartie& depart, bool enPartie);
    void arreterTout();

    bool actif() const { return !ias_.empty(); }
    bool estIA(int joueur) const { return std::ranges::find(ias_, joueur, &IA::joueur) != ias_.end(); }
    static constexpr std::int64_t intervalleDemoMs = 700;
    QVariantList etats() const;
    bool escalierVisible() const;
    QVariantList escalier() const;
    QString preuve() const;
    // « Aucune solution en moins de N coups · X positions · Y s · solveur » ; vide si la solution n'est pas optimale.
    static QString textePreuve(const rr::FinRecherche& fin);
    bool horsTemps() const;                                             // décision 20 : pas fini à temps

signals:
    void changed();
    void aAnnonce();                                                    // une IA a annoncé : il faut resynchroniser
    void coupAJouer(const QString& robot, const QString& direction);    // démonstration de l'IA (tâche 4)

private:
    struct IA {
        int joueur;
        rr::NiveauIA niveau;
        int recherche = 0;                                              // 0 : pas de recherche en cours
        std::int64_t explorees = 0;
        std::optional<rr::FinRecherche> fin;
        bool aAnnoncer = false;                                         // solution reçue pendant la pause
        bool horsTemps = false;                                         // recherche coupée par la fin du sablier
    };
    void lancer(std::size_t k, const rr::EtatPartie& depart);
    void terminer(std::size_t k, const rr::FinRecherche& fin);
    const IA* meilleure() const;                                        // l'IA dont on montre la recherche
    void demontrer(const rr::EtatManche& manche, bool enPartie);

    rr::PortJeu& jeu_;
    rr::PortSolveur& solveur_;
    std::vector<IA> ias_;
    int nombreJoueurs_ = 0;
    int generation_ = 0;                // change à chaque arrêt : une réponse d'avant est ignorée
    bool cleValide_ = false;            // la manche et la cible pour lesquelles on a lancé les recherches
    int numero_ = 0;
    rr::Cible cible_{};
    bool pause_ = false;
    rr::EtatManche manche_;
    int demoJoueur_ = -1;               // IA en train de démontrer
    int demoNumero_ = 0;
    std::int64_t prochainMs_ = 0;       // instant du prochain coup (temps de partie)
    bool demoPause_ = false;
};
