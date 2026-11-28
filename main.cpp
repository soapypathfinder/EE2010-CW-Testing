#include "SimulationEngine.h"
#include "FewestLinks.h"
#include "PreferredRoute.h"

#include <cctype>
#include <iostream>
#include <memory>
#include <sstream>
#include <string>

namespace {

const char* statusName(MessageStatus s) {
    switch (s) {
        case MessageStatus::Queued:        return "Queued";
        case MessageStatus::InTransit:     return "InTransit";
        case MessageStatus::Delivered:     return "Delivered";
        case MessageStatus::Undeliverable: return "Undeliverable";
    }
    return "?";
}

const char* priorityName(Priority p) {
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

// Reads a line; returns false on end of input.
bool readLine(const std::string& prompt, std::string& out) {
    std::cout << prompt;
    if (!std::getline(std::cin, out)) return false;
    return true;
}

// Parses a single station letter A-F (doesn't need to be capital letter).
bool parseStation(const std::string& text, char& out) {
    std::string t;
    for (char c : text) {
        if (!std::isspace(static_cast<unsigned char>(c))) t += c;
    }
    if (t.size() != 1) return false;
    out = static_cast<char>(std::toupper(static_cast<unsigned char>(t[0])));
    return true;
}

// Parses "A B", "A-B" or "AB" into two station letters.
bool parseLink(const std::string& text, char& a, char& b) {
    std::string letters;
    for (char c : text) {
        if (std::isspace(static_cast<unsigned char>(c)) || c == '-' || c == ',') continue;
        letters += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    if (letters.size() != 2) return false;
    a = letters[0];
    b = letters[1];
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
                  << "  from " << m.getSource() << " to " << m.getDestination()
                  << "  at " << m.getCurrentStation()
                  << "  status " << statusName(m.getStatus())
                  << "  route " << routeText(m.getRoute()) << "\n";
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
        if (e.messageId.has_value()) std::cout << "  msg#" << *e.messageId;
        if (!e.stationIds.empty()) std::cout << "  " << routeText(e.stationIds);
        std::cout << "\n";
    }
}

void menu() {
    std::cout << "\n===== Communication Network Simulation =====\n"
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

void sendMessage(SimulationEngine& sim) {
    std::string line;
    char src;
    if (!readLine("Source station (A,B,C,E,F): ", line)) return;
    if (!parseStation(line, src)) { std::cout << "Invalid station.\n"; return; }
    if (!sim.getNetwork().hasNode(src)) { std::cout << "Unknown station '" << src << "'.\n"; return; }
    if (src == 'D') { std::cout << "D is the destination; choose another source.\n"; return; }
    if (!sim.getNetwork().isNodeActive(src)) { std::cout << "Station " << src << " is failed; messages can only be sent from active stations.\n"; return; }
    if (!readLine("Priority (N = Normal, E = Emergency): ", line)) return;
    Priority p;
    if (line == "N" || line == "n") p = Priority::Normal;
    else if (line == "E" || line == "e") p = Priority::Emergency;
    else { std::cout << "Invalid priority.\n"; return; }
    int id = sim.addMessage(src, p);
    if (id < 0) std::cout << "Message rejected.\n";
    else std::cout << "Message #" << id << " queued.\n";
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
    char id;
    if (!readLine("Station: ", line)) return;
    if (!parseStation(line, id)) { std::cout << "Invalid station.\n"; return; }
    if (!sim.getNetwork().hasNode(id)) { std::cout << "Unknown station '" << id << "'.\n"; return; }
    if (sim.getNetwork().isNodeActive(id) == active) {
        std::cout << "Station " << id << " is already " << (active ? "working" : "failed") << ".\n";
        return;
    }
    sim.setNodeActive(id, active);
    std::cout << "Station " << id << (active ? " restored.\n" : " failed.\n");
}

void changeLink(SimulationEngine& sim, bool active) {
    std::string line;
    char a, b;
    if (!readLine("Connection (e.g. A-B): ", line)) return;
    if (!parseLink(line, a, b)) { std::cout << "Invalid connection format.\n"; return; }
    if (a == b) { std::cout << "A connection needs two different stations.\n"; return; }
    if (!sim.getNetwork().hasNode(a) || !sim.getNetwork().hasNode(b)) {
        std::cout << "Unknown station in connection.\n"; return;
    }
    if (!sim.getNetwork().hasLink(a, b)) {
        std::cout << "No such connection " << a << "-" << b << ".\n"; return;
    }
    if (sim.getNetwork().isLinkActive(a, b) == active) {
        std::cout << "Connection " << a << "-" << b << " is already "
                  << (active ? "working" : "failed") << ".\n";
        return;
    }
    sim.setLinkActive(a, b, active);
    std::cout << "Connection " << a << "-" << b << (active ? " restored.\n" : " failed.\n");
}

}  // namespace

int main() {
    SimulationEngine sim;
    std::string line;
    while (true) {
        menu();
        if (!readLine("Choice: ", line)) break;
        std::string choice;
        {
            std::istringstream iss(line);
            iss >> choice;
        }
        if (choice == "1") showNetwork(sim);
        else if (choice == "2") sendMessage(sim);
        else if (choice == "3") changePolicy(sim);
        else if (choice == "4") {
            if (!sim.hasPendingWork()) std::cout << "Nothing to do: no queued or travelling message.\n";
            else { sim.step(); showMessages(sim); }
        }
        else if (choice == "5") {
            if (!sim.hasPendingWork()) std::cout << "Nothing to do: no queued or travelling message.\n";
            else { sim.run(); showMessages(sim); }
        }
        else if (choice == "6") changeStation(sim, false);
        else if (choice == "7") changeStation(sim, true);
        else if (choice == "8") changeLink(sim, false);
        else if (choice == "9") changeLink(sim, true);
        else if (choice == "10") showMessages(sim);
        else if (choice == "11") showLog(sim);
        else if (choice == "12") { sim.reset(); std::cout << "Simulation reset.\n"; }
        else if (choice == "0") break;
        else std::cout << "Invalid choice. Enter a number from the menu.\n";
    }
    std::cout << "Exiting...\n";
    return 0;
}
