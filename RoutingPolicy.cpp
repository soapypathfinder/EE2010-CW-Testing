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
    // every station and connection on the route must be working
    return network.isRouteValid(route);
}