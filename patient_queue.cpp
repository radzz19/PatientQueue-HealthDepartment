/**
 * ============================================================
 *  Patient Queue Management System
 *  A CLI-based priority queue system for hospital triage
 *
 *  Author  : Radhika Sharma
 *  Language: C++17
 *  Concepts: OOP, Priority Queue (Min-Heap), Linked List,
 *            File I/O, SDLC, Modular Design
 * ============================================================
 *
 *  Features:
 *    - Priority-based triage (CRITICAL > HIGH > MEDIUM > LOW)
 *    - Register, serve, search, and remove patients
 *    - View full queue sorted by priority & arrival time
 *    - Persist queue to file and reload on startup
 *    - Audit log of all served/removed patients
 *    - Colored terminal output for better UX
 * ============================================================
 */

#include <iostream>
#include <fstream>
#include <sstream>
#include <queue>
#include <vector>
#include <string>
#include <chrono>
#include <ctime>
#include <iomanip>
#include <algorithm>
#include <limits>

// ─── ANSI Colors ─────────────────────────────────────────────
#define RESET   "\033[0m"
#define BOLD    "\033[1m"
#define RED     "\033[31m"
#define YELLOW  "\033[33m"
#define GREEN   "\033[32m"
#define CYAN    "\033[36m"
#define MAGENTA "\033[35m"
#define WHITE   "\033[97m"
#define DIM     "\033[2m"

// ─── Constants ───────────────────────────────────────────────
const std::string QUEUE_FILE = "queue_data.txt";
const std::string LOG_FILE   = "audit_log.txt";

// ─── Enums ───────────────────────────────────────────────────
enum Priority { LOW = 4, MEDIUM = 3, HIGH = 2, CRITICAL = 1 };

std::string priorityToString(Priority p) {
    switch (p) {
        case CRITICAL: return "CRITICAL";
        case HIGH:     return "HIGH";
        case MEDIUM:   return "MEDIUM";
        case LOW:      return "LOW";
        default:       return "UNKNOWN";
    }
}

std::string priorityColor(Priority p) {
    switch (p) {
        case CRITICAL: return RED;
        case HIGH:     return YELLOW;
        case MEDIUM:   return CYAN;
        case LOW:      return GREEN;
        default:       return WHITE;
    }
}

Priority intToPriority(int n) {
    switch (n) {
        case 1: return CRITICAL;
        case 2: return HIGH;
        case 3: return MEDIUM;
        case 4: return LOW;
        default: return LOW;
    }
}

// ─── Patient Struct ──────────────────────────────────────────
struct Patient {
    int         id;
    std::string name;
    int         age;
    std::string condition;
    Priority    priority;
    long long   arrivalTime;   // Unix timestamp for stable ordering

    // Comparison: lower priority value = higher urgency
    bool operator>(const Patient& other) const {
        if (priority != other.priority)
            return priority > other.priority;     // higher number = lower urgency
        return arrivalTime > other.arrivalTime;   // FIFO within same priority
    }
};

// ─── Min-Heap (most urgent first) ────────────────────────────
using PatientHeap = std::priority_queue<
    Patient,
    std::vector<Patient>,
    std::greater<Patient>
>;

// ─── Global State ────────────────────────────────────────────
PatientHeap g_queue;
int         g_nextId = 1001;

// ─── Utility: Get current timestamp ─────────────────────────
long long now() {
    return std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()
    ).count();
}

std::string timestampToStr(long long ts) {
    std::time_t t = static_cast<std::time_t>(ts);
    std::tm* tm_info = std::localtime(&t);
    char buf[20];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", tm_info);
    return std::string(buf);
}

// ─── Utility: Clear screen ───────────────────────────────────
void clearScreen() {
#ifdef _WIN32
    system("cls");
#else
    system("clear");
#endif
}

// ─── Utility: Safe int input ─────────────────────────────────
int safeIntInput(const std::string& prompt, int lo, int hi) {
    int val;
    while (true) {
        std::cout << prompt;
        if (std::cin >> val && val >= lo && val <= hi) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return val;
        }
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << RED << "  ✗ Invalid input. Enter a number between "
                  << lo << " and " << hi << ".\n" << RESET;
    }
}

// ─── File I/O: Save queue ────────────────────────────────────
void saveQueue() {
    std::ofstream file(QUEUE_FILE);
    if (!file) return;

    // Drain heap to vector, write, rebuild
    std::vector<Patient> tmp;
    PatientHeap copy = g_queue;
    while (!copy.empty()) {
        tmp.push_back(copy.top());
        copy.pop();
    }
    file << g_nextId << "\n";
    for (auto& p : tmp) {
        file << p.id << "|"
             << p.name << "|"
             << p.age << "|"
             << p.condition << "|"
             << static_cast<int>(p.priority) << "|"
             << p.arrivalTime << "\n";
    }
    file.close();
}

// ─── File I/O: Load queue ────────────────────────────────────
void loadQueue() {
    std::ifstream file(QUEUE_FILE);
    if (!file) return;

    std::string line;
    std::getline(file, line);
    try { g_nextId = std::stoi(line); } catch (...) { g_nextId = 1001; }

    while (std::getline(file, line)) {
        if (line.empty()) continue;
        std::istringstream ss(line);
        std::string tok;
        Patient p;
        try {
            std::getline(ss, tok, '|'); p.id          = std::stoi(tok);
            std::getline(ss, p.name,      '|');
            std::getline(ss, tok, '|'); p.age         = std::stoi(tok);
            std::getline(ss, p.condition, '|');
            std::getline(ss, tok, '|'); p.priority    = intToPriority(std::stoi(tok));
            std::getline(ss, tok, '|'); p.arrivalTime = std::stoll(tok);
            g_queue.push(p);
        } catch (...) { /* skip malformed lines */ }
    }
    file.close();
}

// ─── Audit Log ───────────────────────────────────────────────
void auditLog(const std::string& action, const Patient& p) {
    std::ofstream log(LOG_FILE, std::ios::app);
    if (!log) return;
    log << "[" << timestampToStr(now()) << "] "
        << action << " | ID:" << p.id
        << " | " << p.name
        << " | " << priorityToString(p.priority)
        << " | " << p.condition << "\n";
    log.close();
}

// ─── Display Helpers ─────────────────────────────────────────
void printBanner() {
    std::cout << BOLD << CYAN
        << "\n╔══════════════════════════════════════════════════╗\n"
        << "║      🏥  PATIENT QUEUE MANAGEMENT SYSTEM         ║\n"
        << "║            Hospital Triage — CLI v1.0            ║\n"
        << "╚══════════════════════════════════════════════════╝\n"
        << RESET;
}

void printDivider() {
    std::cout << DIM << "────────────────────────────────────────────────────\n" << RESET;
}

void printPatientRow(const Patient& p, int rank = -1) {
    std::string col = priorityColor(p.priority);
    if (rank > 0)
        std::cout << BOLD << WHITE << std::setw(3) << rank << ". " << RESET;
    std::cout << col << BOLD << "[" << priorityToString(p.priority) << "]" << RESET
              << "  ID:" << CYAN << p.id << RESET
              << "  " << BOLD << p.name << RESET
              << "  Age:" << p.age
              << "  Condition: " << p.condition
              << "\n" << DIM
              << "     Arrived: " << timestampToStr(p.arrivalTime)
              << RESET << "\n";
}

// ─── Feature 1: Register Patient ─────────────────────────────
void registerPatient() {
    std::cout << BOLD << "\n  ── Register New Patient ──\n" << RESET;
    Patient p;
    p.id          = g_nextId++;
    p.arrivalTime = now();

    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    std::cout << "  Name       : ";
    std::getline(std::cin, p.name);
    if (p.name.empty()) { std::cout << RED << "  ✗ Name cannot be empty.\n" << RESET; g_nextId--; return; }

    p.age = safeIntInput("  Age        : ", 0, 130);

    std::cout << "  Condition  : ";
    std::getline(std::cin, p.condition);
    if (p.condition.empty()) p.condition = "Not specified";

    std::cout << "\n  Priority Levels:\n"
              << RED    << "    1. CRITICAL  (Life-threatening)\n" << RESET
              << YELLOW << "    2. HIGH      (Urgent care needed)\n" << RESET
              << CYAN   << "    3. MEDIUM    (Moderate condition)\n" << RESET
              << GREEN  << "    4. LOW       (Non-urgent / routine)\n" << RESET;

    int pri = safeIntInput("  Select [1-4]: ", 1, 4);
    p.priority = intToPriority(pri);

    g_queue.push(p);
    saveQueue();

    std::cout << GREEN << BOLD
              << "\n  ✓ Patient registered successfully!\n" << RESET;
    printPatientRow(p);
}

// ─── Feature 2: Serve Next Patient ───────────────────────────
void serveNext() {
    if (g_queue.empty()) {
        std::cout << YELLOW << "\n  ⚠ Queue is empty. No patients to serve.\n" << RESET;
        return;
    }
    Patient p = g_queue.top();
    g_queue.pop();
    auditLog("SERVED", p);
    saveQueue();

    std::cout << GREEN << BOLD << "\n  ✓ Now serving:\n" << RESET;
    printPatientRow(p);
    std::cout << DIM << "  (Patient removed from queue and logged.)\n" << RESET;
}

// ─── Feature 3: View Queue ───────────────────────────────────
void viewQueue() {
    if (g_queue.empty()) {
        std::cout << YELLOW << "\n  ⚠ Queue is empty.\n" << RESET;
        return;
    }
    std::cout << BOLD << "\n  ── Current Queue (" << g_queue.size() << " patients) ──\n" << RESET;
    printDivider();

    PatientHeap copy = g_queue;
    int rank = 1;
    while (!copy.empty()) {
        printPatientRow(copy.top(), rank++);
        copy.pop();
        if (!copy.empty()) std::cout << "\n";
    }
    printDivider();
}

// ─── Feature 4: Search Patient by ID ────────────────────────
void searchPatient() {
    std::cout << BOLD << "\n  ── Search Patient ──\n" << RESET;
    std::cout << "  Enter Patient ID: ";
    int id;
    if (!(std::cin >> id)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << RED << "  ✗ Invalid ID.\n" << RESET;
        return;
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    PatientHeap copy = g_queue;
    bool found = false;
    while (!copy.empty()) {
        if (copy.top().id == id) {
            std::cout << GREEN << "  ✓ Patient found:\n" << RESET;
            printPatientRow(copy.top());
            found = true;
            break;
        }
        copy.pop();
    }
    if (!found)
        std::cout << RED << "  ✗ No patient with ID " << id << " found.\n" << RESET;
}

// ─── Feature 5: Remove Patient by ID ────────────────────────
void removePatient() {
    std::cout << BOLD << "\n  ── Remove Patient ──\n" << RESET;
    std::cout << "  Enter Patient ID to remove: ";
    int id;
    if (!(std::cin >> id)) {
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        std::cout << RED << "  ✗ Invalid ID.\n" << RESET;
        return;
    }
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');

    // Rebuild queue without the target
    std::vector<Patient> tmp;
    PatientHeap copy = g_queue;
    bool found = false;
    Patient removed;

    while (!copy.empty()) {
        if (copy.top().id == id && !found) {
            removed = copy.top();
            found   = true;
        } else {
            tmp.push_back(copy.top());
        }
        copy.pop();
    }

    if (!found) {
        std::cout << RED << "  ✗ Patient ID " << id << " not found.\n" << RESET;
        return;
    }

    // Rebuild heap
    g_queue = PatientHeap();
    for (auto& p : tmp) g_queue.push(p);
    auditLog("REMOVED", removed);
    saveQueue();

    std::cout << GREEN << "  ✓ Patient removed:\n" << RESET;
    printPatientRow(removed);
}

// ─── Feature 6: Queue Stats ──────────────────────────────────
void showStats() {
    int counts[5] = {0};
    PatientHeap copy = g_queue;
    while (!copy.empty()) {
        counts[static_cast<int>(copy.top().priority)]++;
        copy.pop();
    }
    std::cout << BOLD << "\n  ── Queue Statistics ──\n" << RESET;
    printDivider();
    std::cout << RED    << "  CRITICAL : " << counts[1] << " patient(s)\n" << RESET;
    std::cout << YELLOW << "  HIGH     : " << counts[2] << " patient(s)\n" << RESET;
    std::cout << CYAN   << "  MEDIUM   : " << counts[3] << " patient(s)\n" << RESET;
    std::cout << GREEN  << "  LOW      : " << counts[4] << " patient(s)\n" << RESET;
    printDivider();
    std::cout << BOLD   << "  TOTAL    : " << g_queue.size() << " patient(s)\n" << RESET;
}

// ─── Feature 7: View Audit Log ───────────────────────────────
void viewLog() {
    std::ifstream log(LOG_FILE);
    if (!log || log.peek() == std::ifstream::traits_type::eof()) {
        std::cout << YELLOW << "\n  ⚠ Audit log is empty.\n" << RESET;
        return;
    }
    std::cout << BOLD << "\n  ── Audit Log ──\n" << RESET;
    printDivider();
    std::string line;
    while (std::getline(log, line))
        std::cout << DIM << "  " << line << "\n" << RESET;
    printDivider();
    log.close();
}

// ─── Main Menu ───────────────────────────────────────────────
void printMenu() {
    printDivider();
    std::cout << BOLD
        << "  [1] Register New Patient\n"
        << "  [2] Serve Next Patient (highest priority)\n"
        << "  [3] View Full Queue\n"
        << "  [4] Search Patient by ID\n"
        << "  [5] Remove Patient by ID\n"
        << "  [6] Queue Statistics\n"
        << "  [7] View Audit Log\n"
        << "  [0] Exit\n"
        << RESET;
    printDivider();
}

// ─── Entry Point ─────────────────────────────────────────────
int main() {
    loadQueue();
    clearScreen();
    printBanner();

    if (!g_queue.empty())
        std::cout << DIM << "  Loaded " << g_queue.size()
                  << " patient(s) from previous session.\n" << RESET;

    int choice;
    do {
        printMenu();
        choice = safeIntInput("  Select option: ", 0, 7);

        switch (choice) {
            case 1: registerPatient(); break;
            case 2: serveNext();       break;
            case 3: viewQueue();       break;
            case 4: searchPatient();   break;
            case 5: removePatient();   break;
            case 6: showStats();       break;
            case 7: viewLog();         break;
            case 0:
                std::cout << CYAN << BOLD
                          << "\n  Queue saved. Goodbye 👋\n" << RESET;
                saveQueue();
                break;
        }
        if (choice != 0) {
            std::cout << "\n";
            std::cout << DIM << "  Press Enter to continue..." << RESET;
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
        }

    } while (choice != 0);

    return 0;
}
