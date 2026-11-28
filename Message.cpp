#include "Message.h"

Message::Message(int newId, char from, Priority newPriority) {
    id = newId;
    source = from;
    destination = 'D';
    priority = newPriority;
    currentStation = from;
    routeIndex = 0;
    status = MessageStatus::Queued;
}

int Message::getId() const { return id; }
char Message::getSource() const { return source; }
char Message::getDestination() const { return destination; }
Priority Message::getPriority() const { return priority; }
char Message::getCurrentStation() const { return currentStation; }
const std::vector<char>& Message::getRoute() const { return route; }
MessageStatus Message::getStatus() const { return status; }

void Message::setRoute(const std::vector<char>& newRoute) {
    route = newRoute;
    routeIndex = 0;
    if (!route.empty()) {
        currentStation = route.front();
    }
}

void Message::setStatus(MessageStatus newStatus) {
    status = newStatus;
}

void Message::advanceOneHop() {
    if (routeIndex + 1 >= route.size()) {
        return;
    }
    ++routeIndex;
    currentStation = route[routeIndex];
    if (currentStation == destination) {
        status = MessageStatus::Delivered;
    }
}
