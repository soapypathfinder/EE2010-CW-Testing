#include "Network.h"

Network::Network() {
    initialise();
}

void Network::initialise() {
    nodes.clear();
    links.clear();

    for (char id = 'A'; id <= 'F'; ++id) {
        addNode(id);
    }

    // Exactly seven bidirectional links.
    addLink('A', 'B');
    addLink('A', 'E');
    addLink('B', 'C');
    addLink('B', 'E');
    addLink('C', 'D');
    addLink('E', 'F');
    addLink('F', 'D');

    // 12 predefined routes to D (SRS F2), in SRS order; the first listed
    // route for each start station is the PreferredRoute choice.
    routes['A'] = {
        {'A', 'E', 'F', 'D'},
        {'A', 'B', 'C', 'D'},
        {'A', 'B', 'E', 'F', 'D'}
    };
    routes['B'] = {
        {'B', 'E', 'F', 'D'},
        {'B', 'C', 'D'},
        {'B', 'A', 'E', 'F', 'D'}
    };
    routes['C'] = {
        {'C', 'D'},
        {'C', 'B', 'E', 'F', 'D'}
    };
    routes['E'] = {
        {'E', 'F', 'D'},
        {'E', 'B', 'C', 'D'}
    };
    routes['F'] = {
        {'F', 'D'},
        {'F', 'E', 'B', 'C', 'D'}
    };
}

bool Network::addNode(char id) {
    if (id < 'A' || id > 'F' || hasNode(id)) {
        return false;
    }
    nodes.push_back(NetworkNode(id));
    return true;
}

bool Network::addLink(char a, char b) {
    if (a == b || !hasNode(a) || !hasNode(b) || hasLink(a, b) || links.size() >= 7) {
        return false;
    }
    links.push_back(CommunicationLink(a, b));
    return true;
}

void Network::setNodeActive(char id, bool active) {
    for (NetworkNode& n : nodes) {
        if (n.getstationID() == id) {
            n.setActive(active);
            return;
        }
    }
}

void Network::setLinkActive(char a, char b, bool active) {
    for (CommunicationLink& l : links) {
        if (l.connects(a, b)) {
            l.setActive(active);
            return;
        }
    }
}

bool Network::isNodeActive(char id) const {
    for (const NetworkNode& n : nodes) {
        if (n.getstationID() == id) {
            return n.isActive();
        }
    }
    return false;
}

bool Network::isLinkActive(char a, char b) const {
    for (const CommunicationLink& l : links) {
        if (l.connects(a, b)) {
            return l.isActive();
        }
    }
    return false;
}

std::vector<std::vector<char>> Network::getRoutes(char from) const {
    auto found = routes.find(from);
    if (found == routes.end()) {
        return {};
    }
    return found->second;
}

bool Network::isRouteValid(const std::vector<char>& route) const {
    if (route.size() < 2 || route.front() == 'D' || route.back() != 'D') {
        return false;
    }
    for (std::size_t i = 0; i < route.size(); ++i) {
        if (!isNodeActive(route[i])) {
            return false;
        }
        if (i > 0 && !isLinkActive(route[i - 1], route[i])) {
            return false;
        }
    }
    return true;
}

bool Network::hasNode(char id) const {
    for (const NetworkNode& n : nodes) {
        if (n.getstationID() == id) {
            return true;
        }
    }
    return false;
}

bool Network::hasLink(char a, char b) const {
    for (const CommunicationLink& l : links) {
        if (l.connects(a, b)) {
            return true;
        }
    }
    return false;
}

const std::vector<NetworkNode>& Network::getNodes() const {
    return nodes;
}

const std::vector<CommunicationLink>& Network::getLinks() const {
    return links;
}
