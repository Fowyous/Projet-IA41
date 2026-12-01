#include "adaptateurs/fausse_logique/faux_solveur.hpp"

#include "adaptateurs/fausse_logique/position_de_test.hpp"

#include <algorithm>

namespace rr {

namespace {

constexpr std::int64_t pasMs = 1000; // un progrès par seconde simulée

const RechercheEnregistree* trouver(const EtatPartie& depart)
{
    for (const RechercheEnregistree& r : recherchesDeTest())
        if (r.depart == depart)
            return &r;
    return nullptr;
}

std::int64_t total(const RechercheEnregistree* r)
{
    if (!r)
        return 50000; // position inconnue : une activité quelconque
    std::int64_t n = 0;
    for (const Marche& m : r->marches)
        n += m.explorees;
    return n;
}

} // namespace

std::int64_t delaiFauxSolveur(std::optional<NiveauIA> n)
{
    if (!n)
        return 3000;
    switch (*n) {
    case NiveauIA::Facile: return 20000;
    case NiveauIA::Moyen: return 10000;
    case NiveauIA::Difficile: return 4000;
    }
    return 10000;
}

FauxSolveur::FauxSolveur(Planificateur planifier) : planifier_(std::move(planifier)) {}

void FauxSolveur::resoudre(const EtatPartie& depart, Rappel rappel)
{
    const RechercheEnregistree* r = trouver(depart);
    rappel(r ? std::optional<Solution>(r->solution) : std::nullopt);
}

int FauxSolveur::chercher(const EtatPartie& depart, std::optional<NiveauIA> niveau, Ecouteur ecouteur)
{
    const int id = ++dernier_;
    enCours_.emplace(id, EnCours{depart, delaiFauxSolveur(niveau), 0, false, !niveau, std::move(ecouteur)});
    planifier_(pasMs, [this, id] { tic(id); });
    return id;
}

void FauxSolveur::tic(int recherche)
{
    auto it = enCours_.find(recherche);
    if (it == enCours_.end())
        return; // arrêtée
    EnCours& e = it->second;
    if (!e.suspendue)
        e.ecouleMs += pasMs;
    const RechercheEnregistree* r = trouver(e.depart);
    if (e.ecouleMs >= e.delaiMs) {
        FinRecherche fin{r ? std::optional<Solution>(r->solution) : std::nullopt,
                         r ? r->marches : std::vector<Marche>{}, e.delaiMs, nomFauxSolveur};
        const auto rappel = e.ecouteur.fin;
        enCours_.erase(it);
        if (rappel)
            rappel(fin);
        return;
    }
    if (!e.suspendue && e.ecouteur.progres) {
        Progres p{total(r) * e.ecouleMs / e.delaiMs, {}};
        if (e.enDirect && r) { // ⌈k × n / pas⌉ marches dévoilées
            const std::int64_t n = static_cast<std::int64_t>(r->marches.size());
            const std::int64_t k = (n * e.ecouleMs + e.delaiMs - 1) / e.delaiMs;
            p.marches.assign(r->marches.begin(), r->marches.begin() + std::min(k, n));
        }
        e.ecouteur.progres(p);
    }
    planifier_(pasMs, [this, recherche] { tic(recherche); });
}

void FauxSolveur::suspendre(int recherche)
{
    if (auto it = enCours_.find(recherche); it != enCours_.end())
        it->second.suspendue = true;
}

void FauxSolveur::reprendre(int recherche)
{
    if (auto it = enCours_.find(recherche); it != enCours_.end())
        it->second.suspendue = false;
}

void FauxSolveur::arreter(int recherche) { enCours_.erase(recherche); }

} // namespace rr
