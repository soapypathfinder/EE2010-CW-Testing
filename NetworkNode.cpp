#include "NetworkNode.h"

NetworkNode::NetworkNode(char id) {
    stationID = id;
    active = true;
}

char NetworkNode::getstationID() const {
    return stationID;
}

bool NetworkNode::isActive() const {
    return active;
}

void NetworkNode::setActive(bool newActive) {
    active = newActive;
}
