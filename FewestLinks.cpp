#include "FewestLinks.h"
#include "Network.h"

FewestLinks::FewestLinks()
    : RoutingPolicy("FewestLinks") {
}

std::vector<char> FewestLinks::chooseRoute(const Network& network,
                                           char from) const {
    std::vector<char> best;
    for (const std::vector<char>& candidate : network.getRoutes(from)) {
        if (!isRouteUsable(network, candidate)) {
            continue;
        }
        // Fewest connections wins; ties broken alphabetically.
        if (best.empty() ||
            candidate.size() < best.size() ||
            (candidate.size() == best.size() && candidate < best)) {
            best = candidate;
        }
    }
    return best;  // empty if no usable route
}
