# 🏥 Patient Queue Management System

<div align="center">

![C++](https://img.shields.io/badge/C++-17-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![Platform](https://img.shields.io/badge/Platform-Windows%20%7C%20Linux%20%7C%20macOS-lightgrey?style=for-the-badge)
![Status](https://img.shields.io/badge/Status-Active-22c55e?style=for-the-badge)
![License](https://img.shields.io/badge/License-MIT-7c3aed?style=for-the-badge)

**A CLI-based hospital triage system that prioritizes patients by medical urgency using a min-heap priority queue.**

</div>

---

## 📋 Overview

In hospital emergency settings, patients must be treated based on the **severity of their condition**, not just arrival order. This system simulates a real-world triage queue where:

- 🔴 **CRITICAL** patients are always served first
- 🟡 **HIGH** urgency patients follow
- 🔵 **MEDIUM** and 🟢 **LOW** priority patients wait accordingly
- Within the same priority, patients are served in **FIFO order** (arrival time)

The queue **persists across sessions** via file storage, and every action is recorded in a timestamped **audit log** — mirroring real healthcare system requirements.

---

## ✨ Features

| Feature | Description |
|---|---|
| 🧑‍⚕️ **Register Patient** | Add patient with name, age, condition & priority level |
| ⚡ **Serve Next** | Automatically serves the most critical patient |
| 📋 **View Queue** | Displays all patients ranked by urgency |
| 🔍 **Search by ID** | Instantly locate any patient by their unique ID |
| ❌ **Remove Patient** | Cancel or discharge a patient from the queue |
| 📊 **Statistics** | Live count breakdown by each priority level |
| 💾 **Persistence** | Queue saved to file and restored on next launch |
| 📝 **Audit Log** | Every serve/remove action logged with timestamp |

---

## 🎯 Priority Levels

```
┌─────────────┬────────────────────────────────┬─────────┐
│  Priority   │  Condition                     │  Value  │
├─────────────┼────────────────────────────────┼─────────┤
│ 🔴 CRITICAL │ Life-threatening emergency     │    1    │
│ 🟡 HIGH     │ Urgent care needed              │    2    │
│ 🔵 MEDIUM   │ Moderate, stable condition      │    3    │
│ 🟢 LOW      │ Non-urgent / routine checkup    │    4    │
└─────────────┴────────────────────────────────┴─────────┘
```

---

## 🚀 Getting Started

### Prerequisites

- `g++` compiler with **C++17** support
- Works on **Windows**, **Linux**, and **macOS**

### Build & Run

```bash
# Clone the repository
git clone https://github.com/yourusername/patient-queue-management.git
cd patient-queue-management

# Compile
g++ -std=c++17 -Wall -o patient_queue patient_queue.cpp

# Run
./patient_queue          # Linux / macOS
patient_queue.exe        # Windows
```

---

## 🖥️ Demo

```
╔══════════════════════════════════════════════════╗
║      🏥 PATIENT QUEUE MANAGEMENT SYSTEM          ║
║            Hospital Triage — CLI v1.0            ║
╚══════════════════════════════════════════════════╝

  [1] Register New Patient
  [2] Serve Next Patient (highest priority)
  [3] View Full Queue
  [4] Search Patient by ID
  [5] Remove Patient by ID
  [6] Queue Statistics
  [7] View Audit Log
  [0] Exit

  Select option: 1

  ── Register New Patient ──
  Name       : Anya Singh
  Age        : 45
  Condition  : Chest pain

  1. CRITICAL  (Life-threatening)
  2. HIGH      (Urgent care needed)
  3. MEDIUM    (Moderate condition)
  4. LOW       (Non-urgent / routine)
  Select [1-4]: 1

  ✓ Patient registered successfully!
  [CRITICAL]  ID:1001  Anya Singh  Age:45  Condition: Chest pain
     Arrived: 2026-03-06 15:30:00
```

---

## 🏗️ System Architecture

```
patient_queue.cpp
│
├── Data Layer
│   ├── Patient struct         → Core data model
│   ├── PatientHeap            → std::priority_queue (min-heap)
│   ├── queue_data.txt         → Persistent queue storage
│   └── audit_log.txt          → Action history log
│
├── Core Modules
│   ├── registerPatient()      → Add to heap + save
│   ├── serveNext()            → Pop top + log + save
│   ├── viewQueue()            → Drain copy, display ranked
│   ├── searchPatient()        → Linear scan by ID
│   ├── removePatient()        → Rebuild heap without target
│   └── showStats()            → Count per priority level
│
└── Utility Layer
    ├── saveQueue()            → Serialize heap → file
    ├── loadQueue()            → Deserialize file → heap
    ├── auditLog()             → Append action to log file
    └── safeIntInput()         → Validated integer input
```

---

## 🧠 Key Concepts & Data Structures

### Min-Heap Priority Queue
```cpp
// Custom comparator — lowest priority value (CRITICAL=1) served first
// Tie-breaking by arrivalTime ensures FIFO within same priority
bool operator>(const Patient& other) const {
    if (priority != other.priority)
        return priority > other.priority;
    return arrivalTime > other.arrivalTime;
}

using PatientHeap = std::priority_queue<
    Patient,
    std::vector<Patient>,
    std::greater<Patient>   // min-heap
>;
```

### Persistence Format
```
# queue_data.txt
1003                              ← next available ID
1001|Anya Singh|45|Chest pain|1|1741275000
1002|Raj Kumar|22|Fever|3|1741275120
```

### Audit Log Format
```
# audit_log.txt
[2026-03-06 15:30:00] SERVED  | ID:1001 | Anya Singh | CRITICAL | Chest pain
[2026-03-06 15:45:00] REMOVED | ID:1002 | Raj Kumar  | MEDIUM   | Fever
```

---

## 📁 Project Structure

```
patient-queue-management/
├── patient_queue.cpp     ← Main source file
├── queue_data.txt        ← Auto-generated: persisted queue
├── audit_log.txt         ← Auto-generated: action history
└── README.md
```

---

## 🔧 Concepts Demonstrated

- **Object-Oriented Programming** — Encapsulated Patient model with operator overloading
- **Data Structures** — Min-heap for O(log n) insert and O(log n) serve operations
- **File I/O & Persistence** — Queue state survives process restarts
- **SDLC Principles** — Modular design, input validation, error handling, logging
- **OS Fundamentals** — Timestamps, cross-platform terminal control, file system operations
- **System Debugging** — Structured audit logs for traceability and issue investigation

---

## 📈 Time Complexity

| Operation | Complexity |
|---|---|
| Register patient | O(log n) |
| Serve next (highest priority) | O(log n) |
| View full queue | O(n log n) |
| Search by ID | O(n) |
| Remove by ID | O(n log n) |

---

## 🛣️ Future Enhancements

- [ ] Doctor assignment per patient
- [ ] Estimated wait time calculation
- [ ] Multi-department queue routing
- [ ] Export audit log to CSV
- [ ] Unit tests with Google Test framework

---

## 👩‍💻 Author

**Radhika Sharma**  
B.E. Computer Science Engineering — Chitkara University  
📧 radhikasharma081645@gmail.com  

---

<div align="center">
<sub>Built with C++17 · Designed for healthcare triage simulation</sub>
</div>
