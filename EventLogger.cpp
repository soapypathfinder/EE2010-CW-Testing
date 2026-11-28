#include "EventLogger.h"

void EventLogger::addEvent(std::string type, int step,
                           int messageId,
                           std::vector<char> stationIds) {
    events.push_back({type, step, messageId, stationIds});
}

const std::vector<Event>& EventLogger::getEvents() const {
    return events;
}

void EventLogger::clear() {
    events.clear();
}