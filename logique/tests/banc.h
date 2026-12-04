#ifndef BANC_H
#define BANC_H
// Banc d'essai d'une partie : un plateau sans mur intérieur, une horloge réglée à la main, un exécuteur de coups.
// Pion rouge en (3,5) ; cible du premier tour : rouge cercle en (15,0), que « NORD puis EST » gagne en 2 mouvements
// avec ricochet. Les autres pions sont dans un coin, loin des trajets.

#include <doctest/doctest.h>

#include "Jeux.h"
#include "executeurCoups/ExecuteurCoup.h"
#include "rules/Rule.h"

#include <chrono>
#include <memory>
#include <optional>
#include <string>
#include <vector>

using namespace std::chrono_literals;
using ms = std::chrono::milliseconds;

const Mouvement ROUGE_NORD{Couleur::ROUGE, NORD};
const Mouvement ROUGE_EST{Couleur::ROUGE, EST};
const Mouvement ROUGE_SUD{Couleur::ROUGE, SUD};
const Mouvement ROUGE_OUEST{Couleur::ROUGE, OUEST};

struct Banc {
    std::shared_ptr<ms> temps = std::make_shared<ms>(0);
    Jeux jeux;
    ExecuteurCoup executeur;
    std::vector<Joueur*> j;

    // plateau : celui du banc s'il est vide.
    explicit Banc(int nbJoueurs = 3, ReglagesChrono chrono = ReglagesChrono::classique(),
                  Edition edition = Edition::E1999, std::optional<Plateaux> plateau = std::nullopt)
    {
        jeux.setHorloge(std::make_shared<Horloge>([t = temps] { return *t; }));
        jeux.setRegles(Regles::pourEdition(edition));
        jeux.setReglagesChrono(chrono);
        jeux.setGraine(42);
        jeux.setPlateau(plateau ? *plateau : plateauDuBanc(edition));
        for (int i = 0; i < nbJoueurs; ++i)
            j.push_back(&jeux.ajouterJoueur("J" + std::to_string(i)));
        jeux.imposerPremiereCible(jeux.getPlateau().getCibles().front().cible);
        jeux.prochainTour();
    }

    // Rouge en (3,5), cible du premier tour rouge cercle en (15,0) (la première ligne par ligne).
    static Plateaux plateauDuBanc(Edition edition)
    {
        Plateaux p;
        p.placerCible(15, 0, Cible(Couleur::ROUGE, Forme::CERCLE, false));
        p.placerCible(0, 10, Cible(Couleur::VERT, Forme::TRIANGLE, false));
        p.placerCible(10, 15, Cible(Couleur::BLEU, Forme::CARRE, false));
        p.placerCible(2, 12, Cible(Couleur::JAUNE, Forme::HEXAGONE, false));
        p.placerCible(11, 2, Cible::vortex(false));
        p.placerPion(3, 5, Pion(Couleur::ROUGE));
        p.placerPion(13, 13, Pion(Couleur::VERT));
        p.placerPion(14, 13, Pion(Couleur::BLEU));
        p.placerPion(13, 14, Pion(Couleur::JAUNE));
        if (edition == Edition::E2013)
            p.placerPion(14, 14, Pion(Couleur::NOIR));
        return p;
    }

    // Le plateau du banc, un pion déplacé.
    static Plateaux avecPion(Plateaux p, Couleur c, int x, int y)
    {
        p.retirerPion(c);
        REQUIRE(p.placerPion(x, y, Pion(c)));
        return p;
    }

    // Avance le temps de la partie (source de l'horloge) puis traite les échéances, comme le ferait l'interface.
    void a(ms instant)
    {
        *temps = instant;
        jeux.avancerEtatTour();
    }

    std::optional<CodeRegle> annoncer(int joueur, int n, std::optional<ms> appui = std::nullopt)
    {
        Coup c(*j[static_cast<std::size_t>(joueur)], n, 0s);
        if (appui)
            c.setInstant(*appui);
        return executer(c);
    }

    std::optional<CodeRegle> jouer(int joueur, std::vector<Mouvement> m)
    {
        Coup c(*j[static_cast<std::size_t>(joueur)], std::move(m));
        return executer(c);
    }

    std::optional<CodeRegle> executer(Coup& c)
    {
        const ResultatVerification r = executeur.executer(c, jeux);
        if (r.valide)
            return std::nullopt;
        return r.regleViolee->code();
    }

    Tour& tour() { return jeux.getCeTour(); }
    Type etat() { return tour().getEtat(); }

    // L'ordre des démonstrations : indices des joueurs.
    std::vector<int> ordre()
    {
        std::vector<int> r;
        for (const MouvesJoueurs& m : tour().getAnnonces())
            for (std::size_t i = 0; i < j.size(); ++i)
                if (j[i] == m.joueur)
                    r.push_back(static_cast<int>(i));
        return r;
    }

    std::array<int, 2> position(Couleur c)
    {
        const Case* k = jeux.getPlateau().trouverPion(c);
        return {k->getX(), k->getY()};
    }
};

using XY = std::array<int, 2>;

#endif
