#ifndef NETWORK_H
#define NETWORK_H

#include "NetworkNode.h"
#include "CommunicationLink.h"
#include <map>
#include <vector>

/* holds all stations, links and routes
   but doesn't send messages as that is handled by SimulationEngine
 */
class Network {
private:
    std::vector<NetworkNode> nodes;
    std::vector<CommunicationLink> links;
    std::map<char, std::vector<std::vector<char>>> routes;

public:
    Network();
    void initialise();
    bool addNode(char id);
    bool addLink(char a, char b);
    void setNodeActive(char id, bool active);
    void setLinkActive(char a, char b, bool active);
    bool isNodeActive(char id) const;
    bool isLinkActive(char a, char b) const;
    std::vector<std::vector<char>> getRoutes(char from) const;
    bool isRouteValid(const std::vector<char>& route) const;
    // extra helpers (validation and read-only access for display)
    bool hasNode(char id) const;
    bool hasLink(char a, char b) const;
    const std::vector<NetworkNode>& getNodes() const;
    const std::vector<CommunicationLink>& getLinks() const;
};

#endif
