#ifndef EVENTLOGGER_H
#define EVENTLOGGER_H

#include <string>
#include <vector>

struct Event {
    std::string type;
    int step;
    int messageId;   // -1 means the event has no message
    std::vector<char> stationIds;
};

class EventLogger {
private:
    std::vector<Event> events;

public:
    void addEvent(std::string type, int step,
                  int messageId,
                  std::vector<char> stationIds);
    const std::vector<Event>& getEvents() const;
    void clear();
};

#endif