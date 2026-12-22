#pragma once
// Client des solveurs (décision 7) : chaque recherche lance le programme du solveur choisi (Python ou Prolog,
// BFS, DFS, IDDFS, IDA* ou A*, dossier ia/ du dépôt) et lui parle en JSON, une ligne par message, par l'entrée et la
// sortie standard. La position est envoyée en notation de référence (celle de la logique), ou, si elle n'en a
// pas (plateau modifié dans l'Atelier), le plateau entier. Un solveur qui plante ou ne répond pas donne une fin
// sans solution : le jeu continue.

#include <QObject>
#include <QString>
#include <QStringList>

#include <functional>
#include <map>
#include <optional>

#include "ports/port_solveur.hpp"

class QProcess;

namespace rr {

struct CommandeSolveur {
    QString programme;
    QStringList arguments;
    QString dossier;                           // dossier de travail
    QString nom;                               // nom affiché, par exemple « A* (Python) »
    std::optional<bool> iteratif = std::nullopt; // Uniquement pour DFS et IDDFS.
};

// langage : « python » ou « prolog » ; algorithme : « bfs », « dfs », « iddfs », « ida » ou « astar ».
CommandeSolveur commandeSolveur(const QString& dossierIa, const QString& langage, const QString& algorithme);

// Temps de réflexion minimal de l'IA adversaire : elle n'annonce pas avant (0 sans niveau, dans l'Atelier).
std::int64_t delaiReflexion(std::optional<NiveauIA> niveau);

class ClientSolveurs final : public PortSolveur {
public:
    using Reference = std::function<std::string(const EtatPartie&)>; // vide : position sans notation, plateau envoyé
    ClientSolveurs(std::function<CommandeSolveur()> commande, Reference reference);
    ~ClientSolveurs() override;

    void resoudre(const EtatPartie& depart, Rappel rappel) override;
    int chercher(const EtatPartie& depart, std::optional<NiveauIA> niveau, Ecouteur ecouteur) override;
    void suspendre(int recherche) override;
    void reprendre(int recherche) override;
    void arreter(int recherche) override;

    // Demande sa version au solveur choisi ; rappel(nom) si il répond, rappel("") sinon.
    void verifier(std::function<void(QString)> rappel);

private:
    struct EnCours;
    void lire(int recherche);
    void finir(int recherche, std::optional<Solution> solution, std::int64_t explorees,
               std::int64_t dureeMs = -1); // -1 : temps mesuré ici
    void livrer(int recherche);

    std::function<CommandeSolveur()> commande_;
    Reference reference_;
    QObject garde_;                            // parent des processus et contexte des minuteries
    std::map<int, EnCours> enCours_;
    int dernier_ = 0;
};

} // namespace rr
