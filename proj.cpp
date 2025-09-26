#include <iostream>
#include <limits>
#include <vector>
#include <queue>
#include <string>
#include <algorithm>

using namespace std;

const int OP_DURATION = 5;

enum OperationType { TAKEOFF, LANDING };

string opTypeToStr(OperationType t) {
    return t == LANDING ? "Landing" : "Takeoff";
}

struct Flight {
    string id;
    OperationType op;
    bool emergency;
    int request_time;
    int duration;
    Flight(string id_, OperationType op_, bool em_, int rt_, int d_ = OP_DURATION)
        : id(id_), op(op_), emergency(em_), request_time(rt_), duration(d_) {}
};

struct ScheduleEntry {
    string flight_id;
    OperationType op;
    bool emergency;
    int request_time;
    int assigned_time;
    int finish_time;
    int runway_id;
};

struct Runway {
    int id;
    int busy_until;
    Runway(int id_ = 0) : id(id_), busy_until(0) {}
};

class RunwayManagementSystem {
public:
    RunwayManagementSystem(int numRunways)
        : current_time(0), runways(numRunways) {
        for (int i = 0; i < numRunways; i++) runways[i] = Runway(i+1);
    }

    void addFlight(const Flight& f) {
        if (f.emergency) {
            emergency_queue.push(f);
        } else {
            if (f.op == LANDING) normal_landing.push(f);
            else normal_takeoff.push(f);
        }
    }

    void autoSimulate() {
        while (hasPending() || anyRunwayBusy()) {
            stepOnce();
        }
        cout << "All flights scheduled. Current time: " << current_time << "\n";
    }

    void stepOnce() {
        freeRunwaysAt(current_time);
        assignToAvailableRunways();
        current_time++;
    }

    void printSchedule() const {
        cout << "=== Runway Operations Schedule ===\n";
        for (auto& e : schedule) {
            cout << "Flight " << e.flight_id << " (" << opTypeToStr(e.op)
                 << ", " << (e.emergency ? "Emergency" : "Normal")
                 << ") assigned to Runway#" << e.runway_id
                 << ", requested at t=" << e.request_time
                 << ", started t=" << e.assigned_time << ", finished t=" << e.finish_time << "\n";
        }
    }

private:
    int current_time;
    vector<Runway> runways;
    queue<Flight> normal_landing;
    queue<Flight> normal_takeoff;
    queue<Flight> emergency_queue;
    vector<ScheduleEntry> schedule;

    bool hasPending() const {
        return !emergency_queue.empty() || !normal_landing.empty() || !normal_takeoff.empty();
    }

    bool anyRunwayBusy() const {
        for (const auto& r : runways)
            if (r.busy_until > current_time) return true;
        return false;
    }

    void freeRunwaysAt(int t) {
        for (auto& r : runways)
            if (r.busy_until <= t) r.busy_until = t;
    }

    void assignToAvailableRunways() {
        for (auto& r : runways) {
            if (r.busy_until <= current_time) {
                // Priority: emergency, landing, takeoff
                Flight f = getNextFlight();
                if (!f.id.empty()) {
                    ScheduleEntry e;
                    e.flight_id = f.id;
                    e.op = f.op;
                    e.emergency = f.emergency;
                    e.request_time = f.request_time;
                    e.assigned_time = current_time;
                    e.finish_time = current_time + f.duration;
                    e.runway_id = r.id;
                    schedule.push_back(e);
                    r.busy_until = e.finish_time;
                }
            }
        }
    }

    Flight getNextFlight() {
        if (!emergency_queue.empty()) {
            Flight f = emergency_queue.front();
            emergency_queue.pop();
            return f;
        }
        if (!normal_landing.empty()) {
            Flight f = normal_landing.front();
            normal_landing.pop();
            return f;
        }
        if (!normal_takeoff.empty()) {
            Flight f = normal_takeoff.front();
            normal_takeoff.pop();
            return f;
        }
        return Flight("", TAKEOFF, false, 0); // Empty flight indicates no work
    }
};

OperationType parseOpType(const string& s) {
    string t = s;
    for (auto& c : t) c = tolower(c);
    if (t == "landing" || t == "l") return LANDING;
    return TAKEOFF;
}

int main() {
    cout << "=== Runway Management System ===\n";
    cout << "Enter number of runways: ";
    int nRunways;
    cin >> nRunways;
    RunwayManagementSystem sys(nRunways);

    int nFlights;
    cout << "Enter number of flights: ";
    cin >> nFlights;
    for (int i = 0; i < nFlights; i++) {
        string id, op_s, pr_s;
        int req_t;
        cout << "Flight ID: "; cin >> id;
        cout << "Operation Type (Landing/Takeoff/L/T): "; cin >> op_s;
        cout << "Priority (Normal/Emergency/N/E): "; cin >> pr_s;
        cout << "Request Time: "; cin >> req_t;
        OperationType op = parseOpType(op_s);
        bool emergency = (pr_s == "E" || pr_s == "e" || pr_s == "Emergency" || pr_s == "emergency");
        sys.addFlight(Flight(id, op, emergency, req_t));
    }

    sys.autoSimulate();
    cout << "\nSimulation completed. Printing schedule...\n";
    sys.printSchedule();
    cout << "\nPress Enter to exit...";
    cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    cin.get();
    return 0;
}
