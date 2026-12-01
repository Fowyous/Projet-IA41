#include "ports/partie.hpp"

#include <chrono>

namespace rr {

Horloge horlogeSysteme()
{
    return [] {
        using namespace std::chrono;
        return duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
    };
}

} // namespace rr
