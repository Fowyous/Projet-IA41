#pragma once
// Les deux éditions jouables (décision B3) : 1999 (Hans im Glück, 4 robots) et 2013 (ABACUSSPIELE,
// 5 robots et barrières diagonales). L'ordre sert d'octet dans l'empreinte des faces.

#include <cstdint>

namespace rr::regles {

enum class Edition : std::uint8_t { E1999, E2013 };

} // namespace rr::regles
