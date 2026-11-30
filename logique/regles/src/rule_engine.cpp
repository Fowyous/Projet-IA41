#include <rr/regles/rule_engine.hpp>

#include <rr/regles/deplacement.hpp>

namespace rr::regles {

namespace {

// Le coup doit déplacer son pion, et ne pas finir sur une barrière diagonale. Successeur de la règle
// PassePasParMur de l'équipe : un pion ne traverse jamais un mur, par construction du déplacement ; ce qu'il
// reste à refuser, c'est le coup sans effet (ou interdit en 2013).
class RegleCoupNul final : public Rule {
public:
    bool estApplicable(const ContexteCoup&) const override { return true; }
    bool valide(const ContexteCoup& c) const override { return !trajet(c.plateau, c.etat, c.coup).empty(); }
    CodeVerdict code() const override { return CodeVerdict::COUP_NUL; }
};

// Repartir à l'opposé juste après, avec le même pion, quand les règles l'interdisent (1999).
class RegleRebond final : public Rule {
public:
    bool estApplicable(const ContexteCoup& c) const override { return !c.regles.rebondAutorise && c.dernierCoup; }
    bool valide(const ContexteCoup& c) const override { return !estRebond(*c.dernierCoup, c.coup); }
    CodeVerdict code() const override { return CodeVerdict::REBOND_INTERDIT; }
};

} // namespace

RuleEngine RuleEngine::standard()
{
    RuleEngine moteur;
    moteur.ajouter(std::make_unique<RegleCoupNul>());
    moteur.ajouter(std::make_unique<RegleRebond>());
    return moteur;
}

void RuleEngine::ajouter(std::unique_ptr<Rule> regle)
{
    regles_.push_back(std::move(regle));
}

std::optional<CodeVerdict> RuleEngine::refus(const ContexteCoup& contexte) const
{
    for (const auto& regle : regles_)
        if (regle->estApplicable(contexte) && !regle->valide(contexte))
            return regle->code();
    return std::nullopt;
}

} // namespace rr::regles
