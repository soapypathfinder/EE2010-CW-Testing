#include "CommunicationLink.h"

CommunicationLink::CommunicationLink(char a, char b) {
    endpointA = a;
    endpointB = b;
    active = true;
}

bool CommunicationLink::connects(char a, char b) const {
    // Links are bidirectional.
    return (endpointA == a && endpointB == b) ||
           (endpointA == b && endpointB == a);
}

bool CommunicationLink::isActive() const {
    return active;
}

void CommunicationLink::setActive(bool newActive) {
    active = newActive;
}

char CommunicationLink::getEndpointA() const {
    return endpointA;
}

char CommunicationLink::getEndpointB() const {
    return endpointB;
}
