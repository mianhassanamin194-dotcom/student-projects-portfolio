/*
 * ============================================================================
 *  MTS-222  Data Structures & Object-Oriented Programming  (Fall 2026)
 *  PROJECT : Smart Factory Automation and Production Management System
 *  GROUP   : Muhammad Hassan (561301), Muhammad Abdullah (558419)  |  MTS 47 B
 * ----------------------------------------------------------------------------
 *  A console-based simulation of an automated smart factory. Production orders
 *  are created, scheduled in a FIFO queue, and passed through four simulated
 *  machine stations (Cutting -> Assembly -> Inspection -> Packaging).
 *
 *  OOP concepts   : classes & encapsulation (Product), inheritance & abstraction
 *                   (Machine + 4 derived machines), polymorphism (virtual
 *                   process() called through base-class pointers), dynamic
 *                   memory management (new/delete, constructors/destructors),
 *                   templates (Queue<T>, Stack<T>).
 *  Data structures: singly linked list (production records), queue (FIFO
 *                   scheduling), stack (LIFO undo), binary search tree (search
 *                   by product ID, in-order traversal). All are hand-written.
 *  Extras         : file handling (persistent records), input validation,
 *                   menu-driven interface, statistics, built-in demo.
 *
 *  Standard C++11, standard library only. Single file - no extra libraries.
 *
 *  INSPECTION RULE (deterministic, so results are always reproducible):
 *  every order carries an "inspection quality score" (0-100) that simulates
 *  the sensor reading taken at the Inspection station. Score >= 60 PASSES,
 *  score < 60 is REJECTED.
 * ============================================================================
 */

#include <iostream>
#include <iomanip>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <set>
#include <cstdlib>
#include <cstddef>
#include <cctype>

using namespace std;

// ============================================================================
//  SECTION 1 : CONSTANTS, ENUMS AND SMALL HELPER FUNCTIONS
// ============================================================================

enum Status { PENDING = 0, IN_PROGRESS = 1, COMPLETED = 2, REJECTED = 3 };

const int STATION_COUNT     = 4;     // Cutting, Assembly, Inspection, Packaging
const int QUALITY_THRESHOLD = 60;    // minimum quality score to pass inspection
const int UNITS_PER_BOX     = 10;    // packaging capacity of one box
const int MIN_ID  = 1,  MAX_ID  = 999999;
const int MIN_QTY = 1,  MAX_QTY = 10000;

const int PRODUCT_TYPE_COUNT = 4;
const char* const PRODUCT_TYPES[PRODUCT_TYPE_COUNT] = {
    "Metal Bracket", "Gear Wheel", "Chassis Panel", "Sensor Housing"
};

const char* const SAVE_FILE   = "factory_records.txt";
const char* const FILE_HEADER = "SMART_FACTORY_V1";

string statusToString(Status s) {
    switch (s) {
        case PENDING:     return "Pending";
        case IN_PROGRESS: return "In Progress";
        case COMPLETED:   return "Completed";
        case REJECTED:    return "Rejected";
    }
    return "Unknown";
}

string toStr(long value) {
    ostringstream oss;
    oss << value;
    return oss.str();
}

string trim(const string& s) {
    size_t b = 0, e = s.size();
    while (b < e && isspace(static_cast<unsigned char>(s[b]))) ++b;
    while (e > b && isspace(static_cast<unsigned char>(s[e - 1]))) --e;
    return s.substr(b, e - b);
}

string toLower(string s) {
    for (size_t i = 0; i < s.size(); ++i)
        s[i] = static_cast<char>(tolower(static_cast<unsigned char>(s[i])));
    return s;
}

// Accepts only whole numbers made of digits (max 9 digits, so no overflow).
bool parseNonNegInt(const string& text, int& out) {
    string t = trim(text);
    if (t.empty() || t.size() > 9) return false;
    for (size_t i = 0; i < t.size(); ++i)
        if (!isdigit(static_cast<unsigned char>(t[i]))) return false;
    out = atoi(t.c_str());
    return true;
}

// Splits a line on '|' (keeps empty fields, including an empty last field).
vector<string> splitFields(const string& line) {
    vector<string> fields;
    string current;
    for (size_t i = 0; i < line.size(); ++i) {
        if (line[i] == '|') { fields.push_back(current); current.clear(); }
        else current += line[i];
    }
    fields.push_back(current);
    return fields;
}

// ============================================================================
//  SECTION 2 : SAFE CONSOLE INPUT (validation)
// ============================================================================

struct InputClosed {};   // thrown when the input stream ends (e.g. no stdin)

string readLine(const string& prompt) {
    cout << prompt << flush;
    string line;
    if (!getline(cin, line)) throw InputClosed();
    return trim(line);
}

int readInt(const string& prompt, int lo, int hi) {
    while (true) {
        string line = readLine(prompt);
        int value = 0;
        if (parseNonNegInt(line, value) && value >= lo && value <= hi) return value;
        cout << "  Invalid input. Please enter a whole number between "
             << lo << " and " << hi << ".\n";
    }
}

bool readYesNo(const string& prompt) {
    while (true) {
        string a = toLower(readLine(prompt + " (y/n): "));
        if (a == "y" || a == "yes") return true;
        if (a == "n" || a == "no")  return false;
        cout << "  Invalid input. Please type y or n.\n";
    }
}

// ============================================================================
//  SECTION 3 : PRODUCT CLASS  (classes and encapsulation)
// ============================================================================

class Product {
private:
    int    id;
    string type;
    int    quantity;
    int    quality;          // inspection quality score (0-100)
    Status status;
    int    stagesReached;    // how many stations have handled this order (0-4)
    string rejectReason;

public:
    Product(int productId, const string& productType, int qty, int qualityScore)
        : id(productId), type(productType), quantity(qty), quality(qualityScore),
          status(PENDING), stagesReached(0), rejectReason("") {}

    int           getId()            const { return id; }
    const string& getType()          const { return type; }
    int           getQuantity()      const { return quantity; }
    int           getQuality()       const { return quality; }
    Status        getStatus()        const { return status; }
    int           getStagesReached() const { return stagesReached; }
    const string& getRejectReason()  const { return rejectReason; }

    void setStatus(Status s)                  { status = s; }
    void setStagesReached(int n)              { stagesReached = n; }
    void setRejectReason(const string& r)     { rejectReason = r; }
    void resetToPending() { status = PENDING; stagesReached = 0; rejectReason = ""; }

    string getNote() const {
        switch (status) {
            case PENDING:     return "Waiting in scheduling queue";
            case IN_PROGRESS: return "Currently on the production line";
            case COMPLETED:   return "Passed all " + toStr(STATION_COUNT) + " stations";
            case REJECTED:    return rejectReason.empty() ? string("Rejected") : rejectReason;
        }
        return "";
    }

    static void printTableHeader() {
        cout << left << setw(8) << "ID" << setw(16) << "Type" << setw(7) << "Qty"
             << setw(9) << "Quality" << setw(13) << "Status" << "Note\n"
             << string(86, '-') << "\n";
    }

    void printRow() const {
        cout << left << setw(8) << id << setw(16) << type << setw(7) << quantity
             << setw(9) << quality << setw(13) << statusToString(status)
             << getNote() << "\n";
    }
};

// ============================================================================
//  SECTION 4 : MACHINES  (inheritance, abstraction, polymorphism)
// ============================================================================

class Machine {                       // abstract base class
protected:
    string name;
    int    timePerUnit;               // simulated seconds needed per unit

public:
    Machine(const string& machineName, int secondsPerUnit)
        : name(machineName), timePerUnit(secondsPerUnit) {}
    virtual ~Machine() {}             // virtual destructor -> safe delete via base pointer

    const string& getName()        const { return name; }
    int           getTimePerUnit() const { return timePerUnit; }

    // Pure virtual: every machine processes a product in its own way.
    // Returns true if the product may continue to the next station.
    // 'detail' receives a one-line description of what the machine did,
    // 'rejectReason' receives the reason if the product is rejected.
    virtual bool process(const Product& p, string& detail, string& rejectReason) const = 0;
};

class CuttingMachine : public Machine {
public:
    CuttingMachine() : Machine("Cutting Machine", 2) {}
    bool process(const Product& p, string& detail, string& rejectReason) const override {
        (void)rejectReason;
        detail = "cutting raw stock into " + toStr(p.getQuantity()) + " blank(s) of " + p.getType();
        return true;
    }
};

class AssemblyMachine : public Machine {
public:
    AssemblyMachine() : Machine("Assembly Machine", 3) {}
    bool process(const Product& p, string& detail, string& rejectReason) const override {
        (void)rejectReason;
        detail = "assembling " + toStr(p.getQuantity()) + " unit(s) of " + p.getType();
        return true;
    }
};

class InspectionMachine : public Machine {
public:
    InspectionMachine() : Machine("Inspection Machine", 1) {}
    bool process(const Product& p, string& detail, string& rejectReason) const override {
        string scores = "quality score " + toStr(p.getQuality()) +
                        " (minimum " + toStr(QUALITY_THRESHOLD) + ")";
        if (p.getQuality() >= QUALITY_THRESHOLD) {
            detail = scores + " -> PASS";
            return true;
        }
        detail = scores + " -> FAIL";
        rejectReason = "Failed inspection (quality " + toStr(p.getQuality()) +
                       " < minimum " + toStr(QUALITY_THRESHOLD) + ")";
        return false;
    }
};

class PackagingMachine : public Machine {
public:
    PackagingMachine() : Machine("Packaging Machine", 1) {}
    bool process(const Product& p, string& detail, string& rejectReason) const override {
        (void)rejectReason;
        int boxes = (p.getQuantity() + UNITS_PER_BOX - 1) / UNITS_PER_BOX;
        detail = "packing " + toStr(p.getQuantity()) + " unit(s) into " + toStr(boxes) +
                 " box(es) of up to " + toStr(UNITS_PER_BOX);
        return true;
    }
};

// ============================================================================
//  SECTION 5 : PRODUCTION LINE  (owns the machines, dynamic memory)
// ============================================================================

class ProductionLine {
private:
    Machine* stations[STATION_COUNT];   // base-class pointers -> polymorphism

public:
    ProductionLine() {
        stations[0] = new CuttingMachine();
        stations[1] = new AssemblyMachine();
        stations[2] = new InspectionMachine();
        stations[3] = new PackagingMachine();
    }
    ~ProductionLine() {
        for (int i = 0; i < STATION_COUNT; ++i) delete stations[i];
    }
    ProductionLine(const ProductionLine&) = delete;
    ProductionLine& operator=(const ProductionLine&) = delete;

    const string& stationName(int i)  const { return stations[i]->getName(); }
    int           timePerUnit(int i)  const { return stations[i]->getTimePerUnit(); }

    // Simulated machine time already spent on a product (only stations it reached).
    long timeFor(const Product& p) const {
        long total = 0;
        for (int i = 0; i < p.getStagesReached() && i < STATION_COUNT; ++i)
            total += static_cast<long>(p.getQuantity()) * stations[i]->getTimePerUnit();
        return total;
    }

    // Runs one product through all stations (stops at the first rejection).
    void run(Product& p) {
        p.setStatus(IN_PROGRESS);
        cout << "  Status: Pending -> In Progress\n";
        for (int i = 0; i < STATION_COUNT; ++i) {
            string detail, reason;
            bool passed = stations[i]->process(p, detail, reason);   // virtual call
            p.setStagesReached(i + 1);
            long seconds = static_cast<long>(p.getQuantity()) * stations[i]->getTimePerUnit();
            cout << "  [Station " << (i + 1) << "/" << STATION_COUNT << "] "
                 << left << setw(19) << stations[i]->getName() << ": "
                 << detail << " (" << seconds << " s)\n";
            if (!passed) {
                p.setStatus(REJECTED);
                p.setRejectReason(reason);
                cout << "  Remaining stations skipped.\n"
                     << "  Status: In Progress -> Rejected\n";
                return;
            }
        }
        p.setStatus(COMPLETED);
        cout << "  Status: In Progress -> Completed\n";
    }
};

// ============================================================================
//  SECTION 6 : LINKED LIST  (stores production records dynamically)
// ============================================================================

class RecordList {
private:
    struct Node {
        Product* data;
        Node*    next;
        explicit Node(Product* p) : data(p), next(NULL) {}
    };
    Node* head;
    Node* tail;
    int   count;

public:
    RecordList() : head(NULL), tail(NULL), count(0) {}
    ~RecordList() { clear(); }
    RecordList(const RecordList&) = delete;
    RecordList& operator=(const RecordList&) = delete;

    void append(Product* p) {                 // O(1) thanks to the tail pointer
        Node* node = new Node(p);
        if (tail == NULL) head = tail = node;
        else { tail->next = node; tail = node; }
        ++count;
    }

    // Unlinks the node holding p and frees both the node and the Product.
    bool removeAndDelete(const Product* p) {
        Node* prev = NULL;
        for (Node* cur = head; cur != NULL; prev = cur, cur = cur->next) {
            if (cur->data == p) {
                if (prev) prev->next = cur->next; else head = cur->next;
                if (cur == tail) tail = prev;
                delete cur->data;
                delete cur;
                --count;
                return true;
            }
        }
        return false;
    }

    int size() const { return count; }

    void clear() {
        Node* cur = head;
        while (cur != NULL) {
            Node* nxt = cur->next;
            delete cur->data;
            delete cur;
            cur = nxt;
        }
        head = tail = NULL;
        count = 0;
    }

    template <typename F>
    void forEach(F f) const {                 // visits records in arrival order
        for (Node* cur = head; cur != NULL; cur = cur->next) f(cur->data);
    }
};

// ============================================================================
//  SECTION 7 : QUEUE (FIFO scheduling) and STACK (LIFO undo) - class templates
// ============================================================================

template <typename T>
class Queue {
private:
    struct Node {
        T     data;
        Node* next;
        explicit Node(const T& d) : data(d), next(NULL) {}
    };
    Node* head;
    Node* tail;
    int   count;

public:
    Queue() : head(NULL), tail(NULL), count(0) {}
    ~Queue() { clear(); }
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;

    void enqueue(const T& value) {            // add at the back
        Node* node = new Node(value);
        if (tail == NULL) head = tail = node;
        else { tail->next = node; tail = node; }
        ++count;
    }

    void enqueueFront(const T& value) {       // used only by "undo" to restore order
        Node* node = new Node(value);
        node->next = head;
        head = node;
        if (tail == NULL) tail = node;
        ++count;
    }

    bool dequeue(T& out) {                    // remove from the front
        if (head == NULL) return false;
        Node* node = head;
        out = node->data;
        head = head->next;
        if (head == NULL) tail = NULL;
        delete node;
        --count;
        return true;
    }

    bool remove(const T& value) {             // remove a specific element (undo of "add")
        Node* prev = NULL;
        for (Node* cur = head; cur != NULL; prev = cur, cur = cur->next) {
            if (cur->data == value) {
                if (prev) prev->next = cur->next; else head = cur->next;
                if (cur == tail) tail = prev;
                delete cur;
                --count;
                return true;
            }
        }
        return false;
    }

    bool isEmpty() const { return head == NULL; }
    int  size()    const { return count; }

    void clear() {
        while (head != NULL) {
            Node* nxt = head->next;
            delete head;
            head = nxt;
        }
        tail = NULL;
        count = 0;
    }

    template <typename F>
    void forEach(F f) const {                 // front -> back
        for (Node* cur = head; cur != NULL; cur = cur->next) f(cur->data);
    }
};

template <typename T>
class Stack {
private:
    struct Node {
        T     data;
        Node* next;
        explicit Node(const T& d) : data(d), next(NULL) {}
    };
    Node* topNode;
    int   count;

public:
    Stack() : topNode(NULL), count(0) {}
    ~Stack() { clear(); }
    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;

    void push(const T& value) {
        Node* node = new Node(value);
        node->next = topNode;
        topNode = node;
        ++count;
    }

    bool pop(T& out) {
        if (topNode == NULL) return false;
        Node* node = topNode;
        out = node->data;
        topNode = topNode->next;
        delete node;
        --count;
        return true;
    }

    bool peek(T& out) const {
        if (topNode == NULL) return false;
        out = topNode->data;
        return true;
    }

    bool isEmpty() const { return topNode == NULL; }
    int  size()    const { return count; }

    void clear() {
        while (topNode != NULL) {
            Node* nxt = topNode->next;
            delete topNode;
            topNode = nxt;
        }
        count = 0;
    }

    template <typename F>
    void forEach(F f) const {                 // top -> bottom
        for (Node* cur = topNode; cur != NULL; cur = cur->next) f(cur->data);
    }
};

// One entry of the undo stack.
enum OpType { OP_ADD_ORDER, OP_PROCESS_ORDER };

struct Operation {
    OpType type;
    int    productId;
    string description;
    Operation() : type(OP_ADD_ORDER), productId(0), description("") {}
    Operation(OpType t, int id, const string& d) : type(t), productId(id), description(d) {}
};

// ============================================================================
//  SECTION 8 : BINARY SEARCH TREE  (search / display records by product ID)
//  The tree does NOT own the products (the linked list does); it only indexes
//  them by ID so a product can be found without scanning the whole list.
// ============================================================================

class BST {
private:
    struct Node {
        Product* data;
        Node*    left;
        Node*    right;
        explicit Node(Product* p) : data(p), left(NULL), right(NULL) {}
    };
    Node* root;
    int   count;

    static void destroy(Node* n) {
        if (n == NULL) return;
        destroy(n->left);
        destroy(n->right);
        delete n;
    }

    static int heightOf(const Node* n) {
        if (n == NULL) return 0;
        int l = heightOf(n->left), r = heightOf(n->right);
        return 1 + (l > r ? l : r);
    }

    static Node* removeNode(Node* n, int id, bool& removed) {
        if (n == NULL) return NULL;
        if (id < n->data->getId()) {
            n->left = removeNode(n->left, id, removed);
        } else if (id > n->data->getId()) {
            n->right = removeNode(n->right, id, removed);
        } else {
            removed = true;
            if (n->left == NULL)  { Node* r = n->right; delete n; return r; }
            if (n->right == NULL) { Node* l = n->left;  delete n; return l; }
            Node* successor = n->right;                 // smallest ID in right subtree
            while (successor->left != NULL) successor = successor->left;
            n->data = successor->data;
            bool ignored = false;
            n->right = removeNode(n->right, successor->data->getId(), ignored);
        }
        return n;
    }

    template <typename F>
    static void inorderRec(const Node* n, F& f) {       // left, node, right
        if (n == NULL) return;
        inorderRec(n->left, f);
        f(n->data);
        inorderRec(n->right, f);
    }

    static void printRec(const Node* n, int depth) {    // sideways tree
        if (n == NULL) return;
        printRec(n->right, depth + 1);
        cout << "  " << string(static_cast<size_t>(depth) * 8, ' ')
             << n->data->getId() << " [" << statusToString(n->data->getStatus()) << "]\n";
        printRec(n->left, depth + 1);
    }

public:
    BST() : root(NULL), count(0) {}
    ~BST() { clear(); }
    BST(const BST&) = delete;
    BST& operator=(const BST&) = delete;

    bool insert(Product* p) {                 // returns false for a duplicate ID
        Node* fresh = new Node(p);
        if (root == NULL) { root = fresh; ++count; return true; }
        Node* cur = root;
        while (true) {
            int cid = cur->data->getId();
            if (p->getId() == cid) { delete fresh; return false; }
            if (p->getId() < cid) {
                if (cur->left == NULL)  { cur->left = fresh;  break; }
                cur = cur->left;
            } else {
                if (cur->right == NULL) { cur->right = fresh; break; }
                cur = cur->right;
            }
        }
        ++count;
        return true;
    }

    // 'steps' receives the number of comparisons made during the search.
    Product* search(int id, int& steps) const {
        steps = 0;
        const Node* cur = root;
        while (cur != NULL) {
            ++steps;
            int cid = cur->data->getId();
            if (id == cid) return cur->data;
            cur = (id < cid) ? cur->left : cur->right;
        }
        return NULL;
    }

    bool remove(int id) {
        bool removed = false;
        root = removeNode(root, id, removed);
        if (removed) --count;
        return removed;
    }

    void clear() { destroy(root); root = NULL; count = 0; }
    int  size()   const { return count; }
    int  height() const { return heightOf(root); }

    template <typename F>
    void forEachInOrder(F f) const { inorderRec(root, f); }

    void printStructure() const { printRec(root, 0); }
};

// ============================================================================
//  SECTION 9 : FACTORY SYSTEM  (ties everything together + menu)
// ============================================================================

class FactorySystem {
private:
    RecordList        records;     // linked list : every production record
    Queue<Product*>   schedule;    // queue       : pending orders (FIFO)
    Stack<Operation>  history;     // stack       : undo history (LIFO)
    BST               index;       // BST         : search by product ID
    ProductionLine    line;        // the four machine stations
    bool              unsaved;     // true when memory differs from the save file

    // ---------------------------------------------------------------- helpers
    bool idExists(int id) const {
        int steps = 0;
        return index.search(id, steps) != NULL;
    }

    void clearAll() {              // order matters: users of Product* first
        index.clear();
        schedule.clear();
        history.clear();
        records.clear();
    }

    static void printDivider() { cout << string(86, '-') << "\n"; }

    // ----------------------------------------------------------- core actions
    bool addOrder(int id, const string& type, int qty, int quality) {
        if (idExists(id)) return false;
        Product* p = new Product(id, type, qty, quality);
        records.append(p);
        index.insert(p);
        schedule.enqueue(p);
        history.push(Operation(OP_ADD_ORDER, id,
            "Added order #" + toStr(id) + " (" + type + " x " + toStr(qty) + ")"));
        unsaved = true;
        cout << "  Order #" << id << " (" << type << " x " << qty << ", quality "
             << quality << ") added. Status: Pending. Queue position: "
             << schedule.size() << "\n";
        return true;
    }

    bool processNext() {
        Product* p = NULL;
        if (!schedule.dequeue(p)) {
            cout << "  The scheduling queue is empty - there is nothing to process.\n";
            return false;
        }
        cout << "\n=== Processing Order #" << p->getId() << " (" << p->getType()
             << " x " << p->getQuantity() << ") ===\n";
        line.run(*p);
        history.push(Operation(OP_PROCESS_ORDER, p->getId(),
            "Processed order #" + toStr(p->getId()) + " -> " + statusToString(p->getStatus())));
        unsaved = true;
        cout << "  Result: Order #" << p->getId() << " is "
             << (p->getStatus() == COMPLETED ? "COMPLETED" : "REJECTED")
             << ". Machine time used: " << line.timeFor(*p) << " s\n";
        return true;
    }

    void processAll() {
        if (schedule.isEmpty()) {
            cout << "  The scheduling queue is empty - there is nothing to process.\n";
            return;
        }
        int n = 0;
        while (!schedule.isEmpty()) { processNext(); ++n; }
        cout << "\n  Finished: " << n << " order(s) processed.\n";
    }

    void undoLast() {
        Operation op;
        if (!history.peek(op)) {
            cout << "  Nothing to undo - the undo stack is empty.\n";
            return;
        }
        int id = op.productId;
        int steps = 0;
        Product* p = index.search(id, steps);
        if (p == NULL) {
            history.pop(op);
            cout << "  Undo skipped: order #" << id << " no longer exists.\n";
            return;
        }
        if (op.type == OP_PROCESS_ORDER) {
            p->resetToPending();                 // machine statistics follow automatically
            schedule.enqueueFront(p);            // it was the front of the queue before
            history.pop(op);
            cout << "  Undone: " << op.description << "\n"
                 << "  Order #" << id << " is Pending again and is back at the FRONT of the queue.\n";
        } else {
            if (p->getStatus() != PENDING) {
                cout << "  Cannot undo: order #" << id << " is not pending.\n";
                return;
            }
            schedule.remove(p);
            index.remove(id);
            records.removeAndDelete(p);          // p is invalid after this line
            history.pop(op);
            cout << "  Undone: " << op.description << "\n"
                 << "  Order #" << id << " has been removed from the system.\n";
        }
        unsaved = true;
    }

    // ----------------------------------------------------------------- views
    void showQueue() const {
        cout << "\n--- Scheduling Queue (FIFO: front is processed first) ---\n";
        if (schedule.isEmpty()) { cout << "  The queue is empty.\n"; return; }
        cout << left << setw(6) << "Pos" << setw(8) << "ID" << setw(16) << "Type"
             << setw(7) << "Qty" << "Quality\n";
        printDivider();
        int pos = 1;
        schedule.forEach([&pos](Product* p) {
            cout << left << setw(6) << pos << setw(8) << p->getId() << setw(16) << p->getType()
                 << setw(7) << p->getQuantity() << p->getQuality()
                 << (pos == 1 ? "   <- next to be processed" : "") << "\n";
            ++pos;
        });
        cout << "  Orders waiting: " << schedule.size() << "\n";
    }

    void showAllRecords() const {
        cout << "\n--- All Production Records (linked list, arrival order) ---\n";
        if (records.size() == 0) { cout << "  No records yet.\n"; return; }
        Product::printTableHeader();
        records.forEach([](Product* p) { p->printRow(); });
        cout << "  Total records: " << records.size() << "\n";
    }

    void showSortedRecords() const {
        cout << "\n--- Records Sorted by Product ID (BST in-order traversal) ---\n";
        if (index.size() == 0) { cout << "  No records yet.\n"; return; }
        Product::printTableHeader();
        index.forEachInOrder([](Product* p) { p->printRow(); });
        cout << "  Total records: " << index.size() << "\n";
    }

    void showTreeStructure() const {
        cout << "\n--- BST Structure (root at far left, right subtree on top) ---\n";
        if (index.size() == 0) { cout << "  The tree is empty.\n"; return; }
        index.printStructure();
        cout << "  Nodes: " << index.size() << "   Height: " << index.height() << "\n";
    }

    void searchAndShow(int id) const {
        int steps = 0;
        Product* p = index.search(id, steps);
        if (p == NULL) {
            cout << "  Product ID " << id << " was NOT found (BST comparisons: " << steps << ").\n";
            return;
        }
        cout << "  Product found (BST comparisons: " << steps << ")\n";
        cout << "  ---------------------------------------------\n";
        cout << "  Product ID      : " << p->getId() << "\n";
        cout << "  Type            : " << p->getType() << "\n";
        cout << "  Quantity        : " << p->getQuantity() << "\n";
        cout << "  Quality score   : " << p->getQuality() << " (minimum " << QUALITY_THRESHOLD << ")\n";
        cout << "  Status          : " << statusToString(p->getStatus()) << "\n";
        cout << "  Stations reached: " << p->getStagesReached() << " / " << STATION_COUNT << "\n";
        cout << "  Machine time    : " << line.timeFor(*p) << " s\n";
        cout << "  Note            : " << p->getNote() << "\n";
    }

    void showHistory() const {
        cout << "\n--- Undo History (most recent operation first) ---\n";
        if (history.isEmpty()) { cout << "  The undo stack is empty.\n"; return; }
        int n = 1;
        history.forEach([&n](const Operation& op) {
            cout << "  " << n << ". " << op.description << (n == 1 ? "   <- will be undone next" : "") << "\n";
            ++n;
        });
    }

    void showStatistics() const {
        int  total = records.size();
        int  pending = 0, inProgress = 0, completed = 0, rejected = 0;
        long unitsOrdered = 0, unitsCompleted = 0, unitsRejected = 0, unitsPending = 0;
        long handled[STATION_COUNT]    = {0, 0, 0, 0};
        long rejectedAt[STATION_COUNT] = {0, 0, 0, 0};

        records.forEach([&](const Product* p) {
            long q = p->getQuantity();
            unitsOrdered += q;
            switch (p->getStatus()) {
                case PENDING:     ++pending;    unitsPending   += q; break;
                case IN_PROGRESS: ++inProgress;                      break;
                case COMPLETED:   ++completed;  unitsCompleted += q; break;
                case REJECTED:    ++rejected;   unitsRejected  += q; break;
            }
            for (int i = 0; i < p->getStagesReached() && i < STATION_COUNT; ++i) handled[i] += q;
            if (p->getStatus() == REJECTED && p->getStagesReached() >= 1 &&
                p->getStagesReached() <= STATION_COUNT)
                rejectedAt[p->getStagesReached() - 1] += q;
        });

        cout << "\n================ PRODUCTION STATISTICS ================\n";
        cout << "  Total orders     : " << total << "\n";
        cout << "    Pending        : " << pending << "\n";
        cout << "    In Progress    : " << inProgress << "\n";
        cout << "    Completed      : " << completed << "\n";
        cout << "    Rejected       : " << rejected << "\n";
        cout << "  Units ordered    : " << unitsOrdered << "  (completed " << unitsCompleted
             << ", rejected " << unitsRejected << ", pending " << unitsPending << ")\n";

        cout << fixed << setprecision(1);
        if (completed + rejected > 0) {
            double pass = 100.0 * completed / (completed + rejected);
            cout << "  Pass rate        : " << pass << " %  (of finished orders)\n";
            cout << "  Rejection rate   : " << (100.0 - pass) << " %\n";
        } else {
            cout << "  Pass rate        : N/A (no order has finished yet)\n";
        }
        cout.unsetf(ios::floatfield);

        cout << "\n  Machine station summary:\n";
        cout << "  " << left << setw(21) << "Station" << setw(15) << "Units handled"
             << setw(16) << "Units rejected" << setw(13) << "Time/unit(s)" << "Total time(s)\n";
        cout << "  " << string(72, '-') << "\n";
        long totalTime = 0;
        for (int i = 0; i < STATION_COUNT; ++i) {
            long t = handled[i] * line.timePerUnit(i);
            totalTime += t;
            cout << "  " << left << setw(21) << line.stationName(i) << setw(15) << handled[i]
                 << setw(16) << rejectedAt[i] << setw(13) << line.timePerUnit(i) << t << "\n";
        }
        cout << "  Total simulated machine time: " << totalTime << " s\n";

        cout << "\n  Data structure status:\n";
        cout << "    Linked list records : " << records.size() << "\n";
        cout << "    Queue length        : " << schedule.size() << "\n";
        cout << "    Undo stack depth    : " << history.size() << "\n";
        cout << "    BST nodes / height  : " << index.size() << " / " << index.height() << "\n";
        cout << "=======================================================\n";
    }

    // ----------------------------------------------------------- file handling
    static bool parseRecordLine(const string& text, Product*& out) {
        out = NULL;
        vector<string> f = splitFields(text);
        if (f.size() != 7) return false;
        int id = 0, qty = 0, quality = 0, st = 0, stages = 0;
        if (!parseNonNegInt(f[0], id) || !parseNonNegInt(f[2], qty) ||
            !parseNonNegInt(f[3], quality) || !parseNonNegInt(f[4], st) ||
            !parseNonNegInt(f[5], stages)) return false;
        string type = trim(f[1]);
        if (type.empty() || id < MIN_ID || id > MAX_ID || qty < MIN_QTY || qty > MAX_QTY ||
            quality < 0 || quality > 100) return false;

        Status status = PENDING;
        if (st == PENDING && stages == 0)                               status = PENDING;
        else if (st == COMPLETED && stages == STATION_COUNT)            status = COMPLETED;
        else if (st == REJECTED && stages >= 1 && stages <= STATION_COUNT) status = REJECTED;
        else return false;

        Product* p = new Product(id, type, qty, quality);
        p->setStatus(status);
        p->setStagesReached(stages);
        p->setRejectReason(trim(f[6]));
        out = p;
        return true;
    }

    bool saveToFile() {
        ofstream out(SAVE_FILE);
        if (!out.is_open()) {
            cout << "  Error: could not open '" << SAVE_FILE
                 << "' for writing (some online compilers block file creation).\n";
            return false;
        }
        out << FILE_HEADER << "\n" << records.size() << "\n";
        records.forEach([&out](const Product* p) {
            out << p->getId() << '|' << p->getType() << '|' << p->getQuantity() << '|'
                << p->getQuality() << '|' << static_cast<int>(p->getStatus()) << '|'
                << p->getStagesReached() << '|' << p->getRejectReason() << '\n';
        });
        out.flush();
        if (!out.good()) {
            cout << "  Error: writing to '" << SAVE_FILE << "' failed.\n";
            return false;
        }
        out.close();
        unsaved = false;
        cout << "  Saved " << records.size() << " record(s) to '" << SAVE_FILE << "'.\n";
        return true;
    }

    // Reads into temporary storage first; memory is changed only if the whole
    // file is valid, so a damaged file can never corrupt the running system.
    bool loadFromFile(bool atStartup) {
        ifstream in(SAVE_FILE);
        if (!in.is_open()) {
            if (atStartup) cout << "  No saved data file ('" << SAVE_FILE
                                << "') found. Starting with an empty system.\n";
            else           cout << "  Error: '" << SAVE_FILE
                                << "' was not found. Save records first (option 12).\n";
            return false;
        }
        vector<Product*> loaded;
        set<int> seen;
        string text;
        int expected = 0;
        bool ok = true;

        if (!getline(in, text) || trim(text) != FILE_HEADER) ok = false;
        if (ok && (!getline(in, text) || !parseNonNegInt(text, expected))) ok = false;
        for (int i = 0; ok && i < expected; ++i) {
            Product* p = NULL;
            if (!getline(in, text) || !parseRecordLine(text, p)) { ok = false; break; }
            if (!seen.insert(p->getId()).second) { delete p; ok = false; break; }
            loaded.push_back(p);
        }
        if (!ok) {
            for (size_t i = 0; i < loaded.size(); ++i) delete loaded[i];
            cout << "  Error: '" << SAVE_FILE << "' is damaged or has an unknown format. "
                 << "Current data was NOT changed.\n";
            return false;
        }

        clearAll();
        for (size_t i = 0; i < loaded.size(); ++i) {
            Product* p = loaded[i];
            records.append(p);
            index.insert(p);
            if (p->getStatus() == PENDING) schedule.enqueue(p);   // file order = arrival order
        }
        unsaved = false;
        cout << "  Loaded " << loaded.size() << " record(s) from '" << SAVE_FILE
             << "' (" << schedule.size() << " pending in the queue).\n";
        return true;
    }

    // ------------------------------------------------------- interactive menus
    void addOrderInteractive() {
        cout << "\n--- Add Production Order ---\n";
        int id = 0;
        while (true) {
            id = readInt("Enter Product ID (" + toStr(MIN_ID) + "-" + toStr(MAX_ID) + "): ", MIN_ID, MAX_ID);
            if (!idExists(id)) break;
            cout << "  Error: Product ID " << id << " already exists. Enter a different ID.\n";
        }
        cout << "Product types:\n";
        for (int i = 0; i < PRODUCT_TYPE_COUNT; ++i)
            cout << "  " << (i + 1) << ". " << PRODUCT_TYPES[i] << "\n";
        int t = readInt("Select product type (1-" + toStr(PRODUCT_TYPE_COUNT) + "): ", 1, PRODUCT_TYPE_COUNT);
        int qty = readInt("Enter quantity (" + toStr(MIN_QTY) + "-" + toStr(MAX_QTY) + "): ", MIN_QTY, MAX_QTY);
        int quality = readInt("Enter inspection quality score (0-100, minimum " +
                              toStr(QUALITY_THRESHOLD) + " to pass): ", 0, 100);
        addOrder(id, PRODUCT_TYPES[t - 1], qty, quality);
    }

    void resetInteractive() {
        if (records.size() == 0 && history.isEmpty()) {
            cout << "  The system is already empty.\n";
            return;
        }
        if (!readYesNo("  This deletes ALL records from memory. Continue?")) {
            cout << "  Reset cancelled.\n";
            return;
        }
        clearAll();
        unsaved = true;
        cout << "  System reset. (The save file is untouched until you save again.)\n";
    }

    void loadInteractive() {
        if (records.size() > 0 &&
            !readYesNo("  Loading replaces all records currently in memory. Continue?")) {
            cout << "  Load cancelled.\n";
            return;
        }
        loadFromFile(false);
    }

    void runDemo() {
        cout << "\n=========== BUILT-IN DEMO SCENARIO ===========\n";
        if (records.size() != 0) {
            cout << "  The demo needs an empty system. Use option 14 (Reset) first, then run it again.\n";
            return;
        }
        cout << "\n[Step 1] Adding three production orders...\n";
        addOrder(101, "Gear Wheel",    20, 85);
        addOrder(102, "Metal Bracket", 15, 40);
        addOrder(103, "Chassis Panel", 10, 90);

        cout << "\n[Step 2] Processing two orders through the machine stations...\n";
        processNext();
        processNext();

        cout << "\n[Step 3] Searching for product ID 101 (BST search)...\n";
        searchAndShow(101);

        cout << "\n[Step 4] Undoing the last operation (stack)...\n";
        undoLast();

        cout << "\n[Step 5] Scheduling queue after the undo:";
        showQueue();

        cout << "\n[Step 6] Production statistics:";
        showStatistics();
        cout << "\n  Demo finished. Order 101 passed, order 102 was rejected and then restored\n"
             << "  to the queue by the undo, and order 103 is still waiting.\n";
    }

    void showMenu() const {
        cout << "\n================== SMART FACTORY - MAIN MENU ==================\n"
             << "   1. Add production order\n"
             << "   2. Process next order in the queue\n"
             << "   3. Process ALL pending orders\n"
             << "   4. View scheduling queue (FIFO)\n"
             << "   5. View all production records (linked list)\n"
             << "   6. Search product by ID (BST)\n"
             << "   7. Display records sorted by ID (BST in-order)\n"
             << "   8. Display BST structure\n"
             << "   9. Undo last operation (stack)\n"
             << "  10. View undo history\n"
             << "  11. View production statistics\n"
             << "  12. Save records to file\n"
             << "  13. Load records from file\n"
             << "  14. Reset system (clear all records)\n"
             << "  15. Run built-in demo scenario\n"
             << "   0. Exit\n"
             << "================================================================\n";
    }

public:
    FactorySystem() : unsaved(false) {}

    void run() {
        cout << "################################################################\n"
             << "#     SMART FACTORY AUTOMATION & PRODUCTION MANAGEMENT SYSTEM  #\n"
             << "#     MTS-222 DS & OOP Project   |   Console Application (C++) #\n"
             << "################################################################\n";
        loadFromFile(true);

        bool running = true;
        while (running) {
            showMenu();
            int choice = readInt("Enter your choice (0-15): ", 0, 15);
            switch (choice) {
                case 1:  addOrderInteractive(); break;
                case 2:  processNext(); break;
                case 3:  processAll(); break;
                case 4:  showQueue(); break;
                case 5:  showAllRecords(); break;
                case 6: {
                    cout << "\n--- Search Product by ID ---\n";
                    int id = readInt("Enter Product ID to search (" + toStr(MIN_ID) + "-" +
                                     toStr(MAX_ID) + "): ", MIN_ID, MAX_ID);
                    searchAndShow(id);
                    break;
                }
                case 7:  showSortedRecords(); break;
                case 8:  showTreeStructure(); break;
                case 9:  undoLast(); break;
                case 10: showHistory(); break;
                case 11: showStatistics(); break;
                case 12: saveToFile(); break;
                case 13: loadInteractive(); break;
                case 14: resetInteractive(); break;
                case 15: runDemo(); break;
                case 0:
                    if (unsaved && readYesNo("  You have unsaved changes. Save before exiting?"))
                        saveToFile();
                    running = false;
                    break;
            }
        }
        cout << "\nThank you for using the Smart Factory system. Goodbye!\n";
    }
};

// ============================================================================
//  SECTION 10 : MAIN
// ============================================================================

int main() {
    try {
        FactorySystem system;      // destructors free every dynamic object on exit
        system.run();
    } catch (const InputClosed&) {
        cout << "\n[Input stream closed - program terminated.]\n";
    }
    return 0;
}