#include "EventLogger.h"

#include <utility>

EventLogger::EventLogger() {
}

void EventLogger::addEvent(std::string type, int step,
                           std::optional<int> messageId,
                           std::vector<char> stationIds) {
    Event e;
    e.type = std::move(type);
    e.step = step;
    e.messageId = messageId;
    e.stationIds = std::move(stationIds);
    events.push_back(std::move(e));
}

const std::vector<Event>& EventLogger::getEvents() const {
    return events;
}

void EventLogger::clear() {
    events.clear();
}
