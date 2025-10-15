// =================== Islamabad Metro Simulation ===================

#include <iostream>
#include <cstdlib>
#include <ctime>
using namespace std;

#define MAX_NAME 20

// -------------------- STOP CLASS --------------------
class Stop {
public:
    int id;
    char name[MAX_NAME];
    bool isOpen;
    int priority;
    int waiting;
    bool missedByExpress;
    Stop* next;
    Stop* prev;


    Stop(int _id = 0, const char* _name = "S", int _priority = 0) {
        id = _id;
        int i = 0;
        while (i < MAX_NAME - 1 && _name[i] != '\0') {
            name[i] = _name[i];
            ++i;
        }
        name[i] = '\0';
        isOpen = true;
        priority = _priority;
        waiting = 0;
        missedByExpress = false;
        next = prev = nullptr;
    }
};

// -------------------- BUS CLASS --------------------
class Bus {
private:
    bool express;
    int passengers;
    int capacity;
    bool forward;
    Stop* current;
    int loops;

public:
    // Initialize bus (express or regular)
    Bus(bool isExpress = false, int cap = 100) {
        express = isExpress;
        capacity = cap;
        passengers = 0;
        forward = true;
        current = nullptr;
        loops = 0;
    }

    void setStart(Stop* s) { current = s; }
    Stop* getStop() { return current; }
    bool isForward() const { return forward; }
    bool isExpressBus() const { return express; }
    int getPassengers() const { return passengers; }
    int getCapacity() const { return capacity; }
    void reverseDirection() { forward = !forward; }


    void boardPassengers() {
        if (!current || !current->isOpen) return;
        int available = current->waiting;
        int space = capacity - passengers;
        if (available <= 0 || space <= 0) return;

        int toBoard = 5 + rand() % 6;
        if (toBoard > available) toBoard = available;
        if (toBoard > space) toBoard = space;

        passengers += toBoard;
        current->waiting -= toBoard;
    }

    // Handle passengers leaving the bus
    void leavePassengers() {
        if (passengers == 0) return;

        int leaving = (passengers == capacity) ? (10 + rand() % 11) : (3 + rand() % 3);
        if (leaving > passengers) leaving = passengers;
        passengers -= leaving;
    }

    // Calculate bus occupancy
    float occupancy() const {
        return (capacity == 0) ? 0.0f : (passengers * 100.0f / capacity);
    }

    // Decide if bus should stop at current stop
    bool shouldStop() const {
        if (!current || !current->isOpen) return false;
        if (!express) return true; // regular stops everywhere
        if (current->prev == nullptr || current->next == nullptr) return true;
        if (current->priority > 0) return true;
        return current->id % 2 != 0; // skip even stops
    }

    // Move to next or previous stop
    void move() {
        if (!current) return;
        if (forward && current->next == nullptr) reverseDirection();
        else if (!forward && current->prev == nullptr) reverseDirection();
        current = forward ? current->next : current->prev;
    }

    // Simulate single step for this bus
    void simulate() {
        if (!current) return;
        bool stopNow = shouldStop();

        if (stopNow) {
            leavePassengers();
            boardPassengers();
            cout << (express ? "[Express]" : "[Regular]") << " stopped at Stop "
                << current->id << " (" << current->name << ") | Passengers: "
                << passengers << "/" << capacity
                << " | Waiting: " << current->waiting << endl;

            if (!express && current->missedByExpress) current->missedByExpress = false;
        }
        else {
            cout << (express ? "[Express]" : "[Regular]") << " skipped Stop "
                << current->id << " (" << current->name << ")\n";
            if (express) current->missedByExpress = true;
        }

        float occ = occupancy();
        if (occ < 30.0f) {
            loops++;
            if (loops <= 2) {
                cout << "Low occupancy (" << occ << "%) ? Looping (" << loops << "/2)\n";
                return;
            }
        }
        else loops = 0;

        move();
    }
};

// -------------------- CORRIDOR CLASS --------------------
class Corridor {
private:
    Stop* head;
    Stop* tail;
    int count;
    Bus regular;
    Bus express;

public:
    // Initialize corridor and buses
    Corridor() : head(nullptr), tail(nullptr), count(0),
        regular(false, 100), express(true, 100) {
    }

    // Free all stops on destruction
    ~Corridor() {
        Stop* cur = head;
        while (cur) {
            Stop* nxt = cur->next;
            delete cur;
            cur = nxt;
        }
    }

    // Add a new stop
    void addStop(const char* name, int priority = 0) {
        Stop* s = new Stop(count, name, priority);
        if (!head) {
            head = tail = s;
            regular.setStart(head);
            express.setStart(head);
        }
        else {
            tail->next = s;
            s->prev = tail;
            tail = s;
        }
        count++;
        cout << "Added stop: " << name << " (ID " << s->id
            << (priority ? ", Priority" : "") << ")\n";
    }

    // Find a stop by ID
    Stop* findStop(int id) {
        Stop* t = head;
        while (t) {
            if (t->id == id) return t;
            t = t->next;
        }
        return nullptr;
    }

    // Remove a stop and handle bus relocation
    void removeStop(int id) {
        Stop* s = findStop(id);
        if (!s) { cout << "Stop not found.\n"; return; }

        if (s == head) head = s->next;
        if (s == tail) tail = s->prev;
        if (s->prev) s->prev->next = s->next;
        if (s->next) s->next->prev = s->prev;

        if (regular.getStop() == s)
            regular.setStart(s->next ? s->next : s->prev);
        if (express.getStop() == s)
            express.setStart(s->next ? s->next : s->prev);

        delete s;
        cout << "Removed stop ID " << id << endl;
    }

    // Close a stop
    void closeStop(int id) {
        Stop* s = findStop(id);
        if (!s) { cout << "Stop not found.\n"; return; }
        s->isOpen = false;
        cout << "Closed stop " << s->name << endl;
    }

    // Reopen a stop
    void openStop(int id) {
        Stop* s = findStop(id);
        if (!s) { cout << "Stop not found.\n"; return; }
        s->isOpen = true;
        cout << "Reopened stop " << s->name << endl;
    }

    // Show all stops in route
    void displayRoute() {
        if (!head) { cout << "No stops in the route.\n"; return; }
        cout << "Current Metro Route:\n";
        Stop* t = head;
        while (t) {
            cout << "[" << t->id << ":" << t->name
                << (t->isOpen ? "" : " (Closed)")
                << (t->priority ? " *Priority*" : "")
                << (t->missedByExpress ? " (Missed)" : "")
                << " | Waiting=" << t->waiting << "]";
            if (t->next) cout << " <=> ";
            t = t->next;
        }
        cout << endl;
    }

    // Add random passengers to each stop
    void randomArrivals() {
        Stop* t = head;
        while (t) {
            if (t->isOpen) t->waiting += 5 + rand() % 8;
            t = t->next;
        }
    }

    // Simulate one global step
    void simulateStep() {
        if (!head) { cout << "No stops to simulate.\n"; return; }
        randomArrivals();

        cout << "\n--- Simulation Step ---\n";
        regular.simulate();
        express.simulate();
    }

    // Reverse both buses
    void reverseBuses() {
        regular.reverseDirection();
        express.reverseDirection();
        cout << "Buses reversed direction.\n";
    }

    // Show status of both buses
    void showStatus() {
        Stop* r = regular.getStop();
        Stop* e = express.getStop();
        cout << "\n--- BUS STATUS ---\n";
        cout << "[Regular] at " << (r ? r->name : "None")
            << " | " << regular.getPassengers() << "/" << regular.getCapacity()
            << " | " << (regular.isForward() ? "Forward" : "Backward") << endl;
        cout << "[Express] at " << (e ? e->name : "None")
            << " | " << express.getPassengers() << "/" << express.getCapacity()
            << " | " << (express.isForward() ? "Forward" : "Backward") << endl;
    }
};

// -------------------- MAIN --------------------
int main() {
    srand((unsigned)time(nullptr));
    Corridor metro;
    int choice;

    while (true) {
        cout << "\n==== ISLAMABAD METRO MENU ====\n";
        cout << "1. Add Stop\n2. Remove Stop\n3. Close Stop\n4. Reopen Stop\n";
        cout << "5. Display Route\n6. Simulate Step\n7. Reverse Direction\n";
        cout << "8. Show Bus Status\n9. Exit\nChoice: ";
        if (!(cin >> choice)) break;

        if (choice == 1) {
            char name[MAX_NAME]; int pri;
            cout << "Enter stop name: "; cin >> name;
            cout << "Enter priority (0/1): "; cin >> pri;
            metro.addStop(name, pri);
        }
        else if (choice == 2) {
            int id; cout << "Enter stop id: "; cin >> id;
            metro.removeStop(id);
        }
        else if (choice == 3) {
            int id; cout << "Enter stop id: "; cin >> id;
            metro.closeStop(id);
        }
        else if (choice == 4) {
            int id; cout << "Enter stop id: "; cin >> id;
            metro.openStop(id);
        }
        else if (choice == 5) {
            metro.displayRoute();
        }
        else if (choice == 6) {
            metro.simulateStep();
        }
        else if (choice == 7) {
            metro.reverseBuses();
        }
        else if (choice == 8) {
            metro.showStatus();
        }
        else if (choice == 9) {
            cout << "Exiting simulation.\n"; break;
        }
        else {
            cout << "Invalid choice.\n";
        }
    }
    return 0;
}
