#include "PreferredRoute.h"
#include "Network.h"

PreferredRoute::PreferredRoute()
    : RoutingPolicy("PreferredRoute") {
}

std::vector<char> PreferredRoute::chooseRoute(const Network& network,
                                              char from) const {
    // First usable stored route, in stored order.
    for (const std::vector<char>& candidate : network.getRoutes(from)) {
        if (isRouteUsable(network, candidate)) {
            return candidate;
        }
    }
    return std::vector<char>();  // no usable route
}
