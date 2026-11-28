#include "SimulationEngine.h"
#include "FewestLinks.h"
#include "PreferredRoute.h"

#include <cctype>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>

namespace {

void menu() {
    std::cout << "\n===== RescueMesh =====\n"
                 " 1. View network\n"
                 " 2. Send message\n"
                 " 3. Change routing policy\n"
                 " 4. Advance one step\n"
                 " 5. Run simulation to completion\n"
                 " 6. Fail station\n"
                 " 7. Restore station\n"
                 " 8. Fail connection\n"
                 " 9. Restore connection\n"
                 "10. View message statuses\n"
                 "11. View event log\n"
                 "12. Reset simulation\n"
                 " 0. Exit\n";
}

std::string statusName(MessageStatus s) {
    if (s == MessageStatus::Queued) return "Queued";
    if (s == MessageStatus::InTransit) return "InTransit";
    if (s == MessageStatus::Delivered) return "Delivered";
    return "Undeliverable";
}

std::string priorityName(Priority p) {
    return p == Priority::Emergency ? "Emergency" : "Normal";
}

std::string routeText(const std::vector<char>& route) {
    if (route.empty()) return "(none)";
    std::string s;
    for (std::size_t i = 0; i < route.size(); ++i) {
        if (i) s += "-";
        s += route[i];
    }
    return s;
}

bool readLine(const std::string& prompt, std::string& out) {
    std::cout << prompt;
    return static_cast<bool>(std::getline(std::cin, out));
}

char uppercase(char value) {
    return static_cast<char>(std::toupper(static_cast<unsigned char>(value)));
}

bool readStation(const std::string& line, char& station) {
    std::istringstream input(line);
    char extra;
    if (!(input >> station) || input >> extra) {
        return false;
    }
    station = uppercase(station);
    return true;
}

void showNetwork(const SimulationEngine& sim) {
    const Network& net = sim.getNetwork();
    std::cout << "\nPolicy: " << sim.getPolicy().getName()
              << "   Step: " << sim.getStepCount() << "\nStations:\n";
    for (const NetworkNode& n : net.getNodes()) {
        std::cout << "  " << n.getstationID() << " : "
                  << (n.isActive() ? "working" : "FAILED") << "\n";
    }
    std::cout << "Connections:\n";
    for (const CommunicationLink& l : net.getLinks()) {
        std::cout << "  " << l.getEndpointA() << "-" << l.getEndpointB() << " : "
                  << (l.isActive() ? "working" : "FAILED") << "\n";
    }
    std::cout << "Stored routes:\n";
    for (char from : std::string("ABCEF")) {
        for (const std::vector<char>& r : net.getRoutes(from)) {
            std::cout << "  " << routeText(r) << "\n";
        }
    }
}

void showMessages(const SimulationEngine& sim) {
    const std::vector<Message>& msgs = sim.getMessages();
    if (msgs.empty()) {
        std::cout << "No messages.\n";
        return;
    }
    for (const Message& m : msgs) {
        std::cout << "  #" << m.getId() << "  " << priorityName(m.getPriority())
                  << "|  from " << m.getSource() << " to " << m.getDestination()
                  << "|  at " << m.getCurrentStation()
                  << "|  status " << statusName(m.getStatus())
                  << "|  route " << routeText(m.getRoute()) << "\n";
    }
}

void showLog(const SimulationEngine& sim) {
    const std::vector<Event>& ev = sim.getLogger().getEvents();
    if (ev.empty()) {
        std::cout << "Event log is empty.\n";
        return;
    }
    for (const Event& e : ev) {
        std::cout << "  [step " << e.step << "] " << e.type;
        if (e.messageId != -1) std::cout << "  msg#" << e.messageId;
        if (!e.stationIds.empty()) std::cout << "  " << routeText(e.stationIds);
        std::cout << "\n";
    }
}

void sendMessage(SimulationEngine& sim) {
    std::string line;
    if (!readLine("Source station (A,B,C,E,F): ", line)) return;
    char src;
    if (!readStation(line, src)) {
        std::cout << "Invalid station.\n";
        return;
    }
    if (!sim.getNetwork().hasNode(src)) { std::cout << "Unknown station '" << src << "'.\n"; return; }
    if (src == 'D') { std::cout << "D is the destination; choose another source.\n"; return; }
    if (!sim.getNetwork().isNodeActive(src)) { std::cout << "Station " << src << " is failed.\n"; return; }
    if (!readLine("Priority (N = Normal, E = Emergency): ", line)) return;
    char priority;
    if (!readStation(line, priority) || (priority != 'E' && priority != 'N')) {
        std::cout << "Invalid priority.\n";
        return;
    }
    int id = sim.addMessage(src, priority == 'E' ? Priority::Emergency : Priority::Normal);
    std::cout << "Message #" << id << " queued.\n";
}

void changePolicy(SimulationEngine& sim) {
    std::string line;
    if (!readLine("Policy (1 = FewestLinks, 2 = PreferredRoute): ", line)) return;
    if (line == "1") {
        sim.setPolicy(std::make_unique<FewestLinks>());
        std::cout << "Policy set to FewestLinks.\n";
    } else if (line == "2") {
        sim.setPolicy(std::make_unique<PreferredRoute>());
        std::cout << "Policy set to PreferredRoute.\n";
    } else {
        std::cout << "Invalid policy choice.\n";
    }
}

void changeStation(SimulationEngine& sim, bool active) {
    std::string line;
    if (!readLine("Station: ", line)) return;
    char id;
    if (!readStation(line, id)) {
        std::cout << "Invalid station.\n";
        return;
    }
    if (!sim.getNetwork().hasNode(id)) { std::cout << "Unknown station '" << id << "'.\n"; return; }
    sim.setNodeActive(id, active);
    std::cout << "Station " << id << (active ? " restored.\n" : " failed.\n");
}

void changeLink(SimulationEngine& sim, bool active) {
    std::string line;
    if (!readLine("Connection (e.g. A-B or A B): ", line)) return;
    std::istringstream input(line);
    char a, b, extra;
    if (!(input >> a >> b) || ((b == '-' || b == ',') && !(input >> b)) || input >> extra) {
        std::cout << "Invalid connection format.\n";
        return;
    }
    a = uppercase(a);
    b = uppercase(b);
    if (!sim.getNetwork().hasLink(a, b)) {
        std::cout << "No such connection.\n";
        return;
    }
    sim.setLinkActive(a, b, active);
    std::cout << "Connection " << a << "-" << b << (active ? " restored.\n" : " failed.\n");
}

}  // end of namespace

int main() {
    SimulationEngine sim;
    std::string line;
    while (true) {
        menu();
        if (!readLine("Choice: ", line)) break;
        if (line == "1") showNetwork(sim);
        else if (line == "2") sendMessage(sim);
        else if (line == "3") changePolicy(sim);
        else if (line == "4") {
            if (!sim.hasPendingWork()) std::cout << "Nothing to do: no queued or travelling message.\n";
            else { sim.step(); showMessages(sim); }
        }
        else if (line == "5") {
            if (!sim.hasPendingWork()) std::cout << "Nothing to do: no queued or travelling message.\n";
            else { sim.run(); showMessages(sim); }
        }
        else if (line == "6") changeStation(sim, false);
        else if (line == "7") changeStation(sim, true);
        else if (line == "8") changeLink(sim, false);
        else if (line == "9") changeLink(sim, true);
        else if (line == "10") showMessages(sim);
        else if (line == "11") showLog(sim);
        else if (line == "12") { sim.reset(); std::cout << "Simulation reset.\n"; }
        else if (line == "0") break;
        else std::cout << "Invalid choice. Enter a number from the menu.\n";
    }
    std::cout << "Exiting...\n";
    return 0;
}
