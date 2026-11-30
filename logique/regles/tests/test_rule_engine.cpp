// RuleEngine (architecture de l'équipe : une règle dit si elle s'applique, puis si le coup la respecte),
// corrigé : chaque règle rend un code, et le moteur ne joue jamais un coup refusé (c'est l'appelant qui joue).
#include <doctest/doctest.h>

#include <rr/regles/rule_engine.hpp>

#include <array>
#include <memory>

using namespace rr::regles;

namespace {

Etat rougeEn(Case r)
{
    const std::array positions{r, Case{13, 13}, Case{14, 13}, Case{13, 14}};
    return Etat{positions};
}

// Une règle maison pour le test : interdit de déplacer le pion jaune.
class PasDeJaune final : public Rule {
public:
    bool estApplicable(const ContexteCoup& c) const override { return c.coup.pion == Couleur::JAUNE; }
    bool valide(const ContexteCoup&) const override { return false; }
    CodeVerdict code() const override { return CodeVerdict::COUP_NUL; }
};

} // namespace

TEST_CASE("le moteur standard refuse un coup nul et un rebond interdit, avec leur code")
{
    const Plateau p = ConstructeurPlateau{}.construire();
    const RuleEngine moteur = RuleEngine::standard();
    const Regles r1999 = Regles::pourEdition(Edition::E1999);

    const Etat contreLeBord = rougeEn(Case{3, 0});
    CHECK(moteur.refus(ContexteCoup{p, contreLeBord, r1999, std::nullopt, {Couleur::ROUGE, Directions::NORD}}) ==
          CodeVerdict::COUP_NUL);

    const Etat e = rougeEn(Case{3, 5});
    const Coup versSud{Couleur::ROUGE, Directions::SUD};
    CHECK(moteur.refus(ContexteCoup{p, e, r1999, Coup{Couleur::ROUGE, Directions::NORD}, versSud}) ==
          CodeVerdict::REBOND_INTERDIT);
    CHECK_FALSE(moteur.refus(ContexteCoup{p, e, Regles::pourEdition(Edition::E2013),
                                          Coup{Couleur::ROUGE, Directions::NORD}, versSud})
                    .has_value());
    CHECK_FALSE(moteur.refus(ContexteCoup{p, e, r1999, std::nullopt, versSud}).has_value());
}

TEST_CASE("le moteur s'arrête à la première règle applicable non respectée, dans l'ordre d'ajout")
{
    const Plateau p = ConstructeurPlateau{}.construire();
    const Regles r1999 = Regles::pourEdition(Edition::E1999);
    RuleEngine moteur;
    CHECK_FALSE(moteur.refus(ContexteCoup{p, rougeEn(Case{3, 0}), r1999, std::nullopt,
                                          {Couleur::ROUGE, Directions::NORD}})
                    .has_value()); // aucune règle : tout passe

    moteur.ajouter(std::make_unique<PasDeJaune>());
    const Etat e = rougeEn(Case{3, 5});
    CHECK(moteur.refus(ContexteCoup{p, e, r1999, std::nullopt, {Couleur::JAUNE, Directions::NORD}}) ==
          CodeVerdict::COUP_NUL);
    CHECK_FALSE(moteur.refus(ContexteCoup{p, e, r1999, std::nullopt, {Couleur::ROUGE, Directions::NORD}}).has_value());
    CHECK(moteur.nombreDeRegles() == 1);
}
