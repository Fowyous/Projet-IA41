#pragma once
// Les deux implémentations du port Jeu : la doublure de développement et la vraie logique (jonction). Chaque classe
// de tests de contrat s'exécute sur l'une puis sur l'autre ; ce qui ne vaut que pour la doublure (ordre fixe de sa
// pile, échéances qu'elle n'a pas) est marqué comme tel.

#include <QCoreApplication>
#include <QtTest>

#include <cstdint>
#include <memory>
#include <vector>

#include "adaptateurs/fausse_logique/fausse_logique.hpp"
#include "adaptateurs/fausse_logique/position_de_test.hpp"
#include "adaptateurs/logique_reelle/logique_reelle.hpp"

namespace contrat {

enum class Implementation { Doublure, Logique };

inline const char* nom(Implementation i)
{
    return i == Implementation::Doublure ? "doublure" : "logique";
}

// La vraie logique reçoit les 17 cibles du plateau de test (il n'est fait d'aucune de ses faces) et tire au hasard ;
// la doublure reçoit la pile, qu'elle déroule dans l'ordre.
inline std::unique_ptr<rr::PortJeu> creer(Implementation i, rr::EtatPartie depart = rr::positionDeTest(),
                                          std::vector<rr::Cible> pile = rr::pileDeTest(),
                                          rr::Horloge horloge = rr::horlogeSysteme())
{
    if (i == Implementation::Doublure)
        return std::make_unique<rr::FausseLogique>(std::move(depart), std::move(pile), std::move(horloge));
    return std::make_unique<rr::LogiqueReelle>(std::move(depart), rr::ciblesDeTest(), std::move(horloge), 1);
}

// Exécute la classe de tests sur les deux implémentations ; le code de retour compte les échecs des deux.
template <class Tests>
int executerSurLesDeux(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    Tests doublure{Implementation::Doublure};
    Tests logique{Implementation::Logique};
    return QTest::qExec(&doublure, argc, argv) + QTest::qExec(&logique, argc, argv);
}

} // namespace contrat
