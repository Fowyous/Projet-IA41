#pragma once
// Planificateur des tests : les actions attendent qu'on avance le temps à la main.

#include <cstdint>
#include <functional>
#include <map>

#include "ports/port_solveur.hpp"

class PlanificateurManuel {
public:
    std::int64_t maintenant = 0;

    rr::Planificateur planificateur()
    {
        return [this](std::int64_t delaiMs, std::function<void()> action) {
            file_.emplace(maintenant + delaiMs, std::move(action));
        };
    }

    // Exécute dans l'ordre les actions prévues jusqu'à t inclus (y compris celles qu'elles planifient).
    void avancerA(std::int64_t t)
    {
        while (!file_.empty() && file_.begin()->first <= t) {
            auto it = file_.begin();
            maintenant = it->first;
            auto action = std::move(it->second);
            file_.erase(it);
            action();
        }
        maintenant = t;
    }

private:
    std::multimap<std::int64_t, std::function<void()>> file_;
};
