#include "Network.h"

Network::Network() {
    initialise();
}

void Network::initialise() {
    nodes.clear();
    links.clear();
    routes.clear();

    for (char id = 'A'; id <= 'F'; ++id) {
        nodes.push_back(NetworkNode(id));
    }

    // Exactly seven bidirectional links.
    links.push_back(CommunicationLink('A', 'B'));
    links.push_back(CommunicationLink('A', 'E'));
    links.push_back(CommunicationLink('B', 'C'));
    links.push_back(CommunicationLink('B', 'E'));
    links.push_back(CommunicationLink('C', 'D'));
    links.push_back(CommunicationLink('E', 'F'));
    links.push_back(CommunicationLink('F', 'D'));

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
    auto it = routes.find(from);
    if (it == routes.end()) {
        return std::vector<std::vector<char>>();
    }
    return it->second;
}

bool Network::isRouteValid(const std::vector<char>& route) const {
    if (route.empty()) {
        return false;
    }
    for (std::size_t i = 0; i < route.size(); ++i) {
        if (!hasNode(route[i]) || !isNodeActive(route[i])) {
            return false;
        }
        if (i > 0 && (!hasLink(route[i - 1], route[i]) ||
                      !isLinkActive(route[i - 1], route[i]))) {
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
