# Le modèle du jeu, écrit par Elio et Fowyous (src/model), corrigé et complété : voir
# docs/logique/journal-des-modifications.md pour chaque changement et sa raison.
add_library(rr_model STATIC
    Alea.cpp
    Coup.cpp
    Entree.cpp
    Horloge.cpp
    Jeux.cpp
    Joueur.cpp
    Pion.cpp
    Plateaux.cpp
    PointsJoueurs.cpp
    Tour.cpp
    Verification.cpp
    executeurCoups/ApplicateurChoixChemin.cpp
    executeurCoups/ApplicateurChoixNbMouves.cpp
    executeurCoups/ExecuteurCoup.cpp
    rules/PassePasParMur.cpp
    rules/RegleAnnonceDansLesLimites.cpp
    rules/RegleAnnonceUnique.cpp
    rules/RegleBonnePhase.cpp
    rules/RegleCouleurDuPion.cpp
    rules/RegleEnPause.cpp
    rules/RegleFinDePartie.cpp
    rules/RegleJoueurInscrit.cpp
    rules/RegleJoueurQuiDemontre.cpp
    rules/RegleMouvementsMax.cpp
    rules/RegleRebond.cpp
    rules/RuleEngine.cpp
)
target_include_directories(rr_model PUBLIC .)
add_library(rr::model ALIAS rr_model)
rr_avertissements(rr_model)
