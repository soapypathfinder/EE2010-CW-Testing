#include "RoutingPolicy.h"
#include "Network.h"

RoutingPolicy::RoutingPolicy(std::string policyName) {
    name = policyName;
}

const std::string& RoutingPolicy::getName() const {
    return name;
}

bool RoutingPolicy::isRouteUsable(const Network& network,
                                  const std::vector<char>& route) const {
    // Non-empty, ends at the destination D, and every station and
    // connection on it is working.
    if (route.empty() || route.back() != 'D') {
        return false;
    }
    return network.isRouteValid(route);
}
