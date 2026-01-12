#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <iomanip>
#include <cstring>
#include <climits>
#include <thread>
#include <mutex>
#include <queue>
#include <map>
#include <set>
#include <algorithm>
#include <sstream>
#include <conio.h>

using namespace std;

const int MAX_NODES = 60;
const int NUM_BINS = 50;
const int NUM_DUMPS = 5;
const int NUM_DEPOTS = 5;
const int BINS_PER_DEPOT = 10;
const int FILL_ALERT_THRESHOLD = 75;

// ============ CUSTOM HEAP IMPLEMENTATION ============
struct HeapNode {
    int vertex;
    int distance;
    
    HeapNode(int v = -1, int d = INT_MAX) : vertex(v), distance(d) {}
    
    bool operator>(const HeapNode& other) const {
        return distance > other.distance;
    }
};

class MinHeap {
private:
    vector<HeapNode> heap;
    
    void siftUp(int index) {
        while (index > 0) {
            int parent = (index - 1) / 2;
            if (heap[index].distance < heap[parent].distance) {
                swap(heap[index], heap[parent]);
                index = parent;
            } else {
                break;
            }
        }
    }
    
    void siftDown(int index) {
        int size = heap.size();
        while (index < size) {
            int left = 2 * index + 1;
            int right = 2 * index + 2;
            int smallest = index;
            
            if (left < size && heap[left].distance < heap[smallest].distance) {
                smallest = left;
            }
            if (right < size && heap[right].distance < heap[smallest].distance) {
                smallest = right;
            }
            
            if (smallest != index) {
                swap(heap[index], heap[smallest]);
                index = smallest;
            } else {
                break;
            }
        }
    }
    
public:
    void insert(int vertex, int distance) {
        heap.push_back(HeapNode(vertex, distance));
        siftUp(heap.size() - 1);
    }
    
    HeapNode extractMin() {
        if (heap.empty()) return HeapNode(-1, INT_MAX);
        HeapNode min = heap[0];
        if (heap.size() > 1) {
            heap[0] = heap.back();
            heap.pop_back();
            siftDown(0);
        } else {
            heap.pop_back();
        }
        return min;
    }
    
    bool isEmpty() const {
        return heap.empty();
    }
    
    int size() const {
        return heap.size();
    }
    
    void clear() {
        heap.clear();
    }
};

// ============ GRAPH DATA STRUCTURE ============
class Graph {
private:
    int vertices;
    vector<vector<int>> adjMatrix;
    
public:
    Graph(int v) : vertices(v) {
        adjMatrix.resize(v, vector<int>(v, INT_MAX));
        for (int i = 0; i < v; i++) {
            adjMatrix[i][i] = 0;
        }
    }
    
    ~Graph() {}
    
    void addEdge(int u, int v, int weight) {
        if (u < vertices && v < vertices && u >= 0 && v >= 0) {
            adjMatrix[u][v] = weight;
        }
    }
    
    int getEdge(int u, int v) const {
        if (u < vertices && v < vertices && u >= 0 && v >= 0) {
            return adjMatrix[u][v];
        }
        return INT_MAX;
    }
    
    int getVertices() const {
        return vertices;
    }
    
    vector<int> getAdjacent(int u) const {
        vector<int> adj;
        for (int i = 0; i < vertices; i++) {
            if (adjMatrix[u][i] != INT_MAX && adjMatrix[u][i] > 0) {
                adj.push_back(i);
            }
        }
        return adj;
    }
};

// ============ LOCATION STRUCTURE ============
struct Location {
    int id;
    string type;
    string name;
    string sector;
    string street;
    double latitude;
    double longitude;
};

// ============ BIN FILL LEVEL ============
struct BinFillRecord {
    int binID;
    int day;
    int hour;
    int fillLevel;
};

// ============ COLLECTION EVENT ============
struct CollectionEvent {
    int truckID;
    int binID;
    int time;
    string timestamp;
};

// ============ TRUCK STATUS ============
struct TruckStatus {
    int truckID;
    int depotID;
    string assignedDriver;
    vector<int> initialBins;
    vector<int> collectedBins;
    vector<int> remainingBins;
    int currentBinIndex;
    int currentLocation;
    int totalTimeElapsed;
    bool isActive;
    bool dumpedWaste;
    vector<CollectionEvent> events;
    vector<int> currentPath;
    int pathIndex;
    int lastAlertTime;
    bool hasNewAlert;
    string alertMessage;
};

// ============ ROUTE STRUCTURE ============
struct Route {
    vector<int> path;
    int totalDistance;
    vector<string> locationNames;
};

// ============ USER ACCOUNTS ============
class UserAccount {
public:
    string username;
    string password;
    string type;
    string fullName;
    
    UserAccount() {}
    UserAccount(string u, string p, string t, string n) 
        : username(u), password(p), type(t), fullName(n) {}
};

// ============ GLOBAL DATA STRUCTURES ============
vector<Location> locations;
vector<BinFillRecord> binFillData;
vector<UserAccount> accounts;
map<int, TruckStatus> trucks;
Graph* mainGraph = NULL;
mutex dataMutex;
int currentSimulationDay = 1;
int currentSimulationHour = 8;
vector<string> usedTimeSlots;
map<string, int> driverToTruck;
vector<int> newFullBins;

// ============ TIME AND ALERTS ============
string getTimeSlotKey(int day, int hour) {
    return to_string(day) + "_" + to_string(hour);
}

bool isTimeSlotUsed(int day, int hour) {
    string key = getTimeSlotKey(day, hour);
    return find(usedTimeSlots.begin(), usedTimeSlots.end(), key) != usedTimeSlots.end();
}

void markTimeSlotUsed(int day, int hour) {
    string key = getTimeSlotKey(day, hour);
    if (!isTimeSlotUsed(day, hour)) {
        usedTimeSlots.push_back(key);
    }
}

void checkForNewFullBins(int threshold) {
    newFullBins.clear();
    for (const auto& record : binFillData) {
        if (record.day == currentSimulationDay && record.hour == currentSimulationHour && 
            record.fillLevel >= threshold) {
            bool alreadyScheduled = false;
            for (const auto& truckPair : trucks) {
                const vector<int>& allBins = truckPair.second.initialBins;
                if (find(allBins.begin(), allBins.end(), record.binID) != allBins.end()) {
                    alreadyScheduled = true;
                    break;
                }
            }
            if (!alreadyScheduled) {
                if (find(newFullBins.begin(), newFullBins.end(), record.binID) == newFullBins.end()) {
                    newFullBins.push_back(record.binID);
                }
            }
        }
    }
}

// ============ FILE I/O FUNCTIONS ============
void loadLocations() {
    ifstream file("locations.csv");
    if (!file) {
        cerr << "Error: Cannot open locations.csv" << endl;
        return;
    }
    
    string line;
    getline(file, line);
    
    while (getline(file, line)) {
        if (line.empty()) continue;
        
        Location loc;
        int commaCount = 0;
        string current = "";
        
        for (size_t i = 0; i < line.length(); i++) {
            if (line[i] == ',') {
                if (commaCount == 0) loc.id = stoi(current);
                else if (commaCount == 1) loc.type = current;
                else if (commaCount == 2) loc.name = current;
                else if (commaCount == 3) loc.sector = current;
                else if (commaCount == 4) loc.street = current;
                else if (commaCount == 5) loc.latitude = stod(current);
                current = "";
                commaCount++;
            } else {
                current += line[i];
            }
        }
        if (commaCount == 6) loc.longitude = stod(current);
        
        locations.push_back(loc);
    }
    
    file.close();
}

void loadTravelTimes() {
    ifstream file("travel_times.csv");
    if (!file) {
        cerr << "Error: Cannot open travel_times.csv" << endl;
        return;
    }
    
    if (mainGraph != NULL) delete mainGraph;
    mainGraph = new Graph(MAX_NODES);
    
    string line;
    getline(file, line);
    
    while (getline(file, line)) {
        if (line.empty()) continue;
        
        int from = 0, to = 0, time = 0;
        int commaCount = 0;
        string current = "";
        
        for (size_t i = 0; i < line.length(); i++) {
            if (line[i] == ',') {
                if (commaCount == 0) from = stoi(current) - 1;
                else if (commaCount == 1) to = stoi(current) - 1;
                current = "";
                commaCount++;
            } else {
                current += line[i];
            }
        }
        if (commaCount == 2) time = stoi(current);
        
        if (from >= 0 && to >= 0) {
            mainGraph->addEdge(from, to, time);
        }
    }
    
    file.close();
}

void loadBinFillData() {
    ifstream file("bin_fill_levels.csv");
    if (!file) {
        cerr << "Error: Cannot open bin_fill_levels.csv" << endl;
        return;
    }
    
    string line;
    getline(file, line);
    
    while (getline(file, line)) {
        if (line.empty()) continue;
        
        BinFillRecord record;
        int commaCount = 0;
        string current = "";
        
        for (size_t i = 0; i < line.length(); i++) {
            if (line[i] == ',') {
                if (commaCount == 0) record.binID = stoi(current);
                else if (commaCount == 1) record.day = stoi(current);
                else if (commaCount == 2) record.hour = stoi(current);
                current = "";
                commaCount++;
            } else {
                current += line[i];
            }
        }
        if (commaCount == 3) record.fillLevel = stoi(current);
        
        binFillData.push_back(record);
    }
    
    file.close();
}

void loadAccounts() {
    ifstream file("accounts.txt");
    if (file) {
        string line;
        while (getline(file, line)) {
            if (line.empty()) continue;
            istringstream iss(line);
            string u, p, t, n;
            if (iss >> u >> p >> t) {
                if (iss >> ws && getline(iss, n)) {
                    accounts.push_back(UserAccount(u, p, t, n));
                }
            }
        }
        file.close();
    }
}

void saveAccounts() {
    ofstream file("accounts.txt");
    for (const auto& acc : accounts) {
        file << acc.username << " " << acc.password << " " 
             << acc.type << " " << acc.fullName << endl;
    }
    file.close();
}

// ============ DIJKSTRA'S ALGORITHM WITH HEAP ============
struct DijkstraResult {
    vector<int> distances;
    vector<int> previousNode;
    vector<bool> visited;
};

DijkstraResult dijkstra(int source, int target) {
    DijkstraResult result;
    result.distances.assign(MAX_NODES, INT_MAX);
    result.previousNode.assign(MAX_NODES, -1);
    result.visited.assign(MAX_NODES, false);
    
    MinHeap pq;
    
    result.distances[source] = 0;
    pq.insert(source, 0);
    
    while (!pq.isEmpty()) {
        HeapNode current = pq.extractMin();
        
        if (current.vertex == -1) break;
        if (current.vertex == target) break;
        if (result.visited[current.vertex]) continue;
        
        result.visited[current.vertex] = true;
        
        vector<int> adjacent = mainGraph->getAdjacent(current.vertex);
        for (int neighbor : adjacent) {
            if (!result.visited[neighbor]) {
                int edgeWeight = mainGraph->getEdge(current.vertex, neighbor);
                if (edgeWeight != INT_MAX) {
                    int newDistance = result.distances[current.vertex] + edgeWeight;
                    
                    if (newDistance < result.distances[neighbor]) {
                        result.distances[neighbor] = newDistance;
                        result.previousNode[neighbor] = current.vertex;
                        pq.insert(neighbor, newDistance);
                    }
                }
            }
        }
    }
    
    return result;
}

vector<int> buildPathFromDijkstra(const DijkstraResult& result, int source, int target) {
    vector<int> path;
    int current = target;
    
    if (result.distances[target] == INT_MAX) {
        return path;
    }
    
    while (current != -1) {
        path.insert(path.begin(), current);
        current = result.previousNode[current];
    }
    
    return path;
}

// ============ ROUTE OPTIMIZATION ============
Route findOptimalRoute(int depot, const vector<int>& collectibleBins, int dumpLocation) {
    Route route;
    route.totalDistance = 0;
    
    if (collectibleBins.empty()) {
        return route;
    }
    
    int current = depot - 1;
    route.path.push_back(current);
    route.locationNames.push_back(locations[current].name);
    
    vector<int> remaining = collectibleBins;
    vector<bool> visited(collectibleBins.size(), false);
    
    // Nearest neighbor with Dijkstra
    while (!remaining.empty()) {
        int nearestIdx = -1;
        int nearestDist = INT_MAX;
        
        for (size_t i = 0; i < remaining.size(); i++) {
            if (!visited[i]) {
                int binNode = remaining[i] - 1;
                int dist = mainGraph->getEdge(current, binNode);
                if (dist < nearestDist) {
                    nearestDist = dist;
                    nearestIdx = i;
                }
            }
        }
        
        if (nearestIdx != -1) {
            visited[nearestIdx] = true;
            current = remaining[nearestIdx] - 1;
            route.path.push_back(current);
            route.locationNames.push_back(locations[current].name);
            route.totalDistance += nearestDist;
        } else {
            break;
        }
    }
    
    // Return to dump
    int dumpDist = mainGraph->getEdge(current, dumpLocation - 1);
    if (dumpDist != INT_MAX) {
        route.path.push_back(dumpLocation - 1);
        route.locationNames.push_back(locations[dumpLocation - 1].name);
        route.totalDistance += dumpDist;
    }
    
    return route;
}

vector<int> replanRoute(int currentLocation, const vector<int>& remainingBins, int dumpLocation) {
    vector<int> path;
    path.push_back(currentLocation);
    
    if (remainingBins.empty()) {
        path.push_back(dumpLocation - 1);
        return path;
    }
    
    int current = currentLocation;
    vector<int> remaining = remainingBins;
    vector<bool> visited(remainingBins.size(), false);
    
    while (!remaining.empty()) {
        int nearestIdx = -1;
        int nearestDist = INT_MAX;
        
        for (size_t i = 0; i < remaining.size(); i++) {
            if (!visited[i]) {
                int binNode = remaining[i] - 1;
                int dist = mainGraph->getEdge(current, binNode);
                if (dist < nearestDist && dist != INT_MAX) {
                    nearestDist = dist;
                    nearestIdx = i;
                }
            }
        }
        
        if (nearestIdx != -1) {
            visited[nearestIdx] = true;
            current = remaining[nearestIdx] - 1;
            path.push_back(current);
        } else {
            break;
        }
    }
    
    if (mainGraph->getEdge(current, dumpLocation - 1) != INT_MAX) {
        path.push_back(dumpLocation - 1);
    }
    
    return path;
}

// ============ PASSWORD MASKING ============
string getMaskedPassword() {
    string password = "";
    char ch;
    while (true) {
        ch = _getch();
        if (ch == '\r') {
            cout << endl;
            break;
        } else if (ch == '\b') {
            if (!password.empty()) {
                password.pop_back();
                cout << "\b \b";
            }
        } else {
            password += ch;
            cout << '*';
        }
    }
    return password;
}

// ============ AUTHENTICATION ============
bool controllerLogin(string& username) {
    system("cls");
    cout << "\n=== CONTROLLER LOGIN ===" << endl;
    cout << "Username: ";
    cin >> username;
    
    string password;
    cout << "Password: ";
    password = getMaskedPassword();
    
    for (const auto& acc : accounts) {
        if (acc.username == username && acc.password == password && acc.type == "CONTROLLER") {
            cout << "\nWelcome, " << acc.fullName << "!" << endl;
            return true;
        }
    }
    
    cout << "\nLogin failed!" << endl;
    return false;
}

bool driverLogin(string& username) {
    system("cls");
    cout << "\n=== DRIVER LOGIN ===" << endl;
    cout << "Username: ";
    cin >> username;
    
    string password;
    cout << "Password: ";
    password = getMaskedPassword();
    
    for (const auto& acc : accounts) {
        if (acc.username == username && acc.password == password && acc.type == "DRIVER") {
            cout << "\nWelcome, " << acc.fullName << "!" << endl;
            return true;
        }
    }
    
    cout << "\nLogin failed!" << endl;
    return false;
}

void registerNewUser() {
    system("cls");
    cout << "\n=== REGISTRATION ===" << endl;
    
    string username, password, fullName, type;
    cout << "Username: ";
    cin >> username;
    
    for (const auto& acc : accounts) {
        if (acc.username == username) {
            cout << "Username exists!" << endl;
            cin.ignore();
            cin.get();
            return;
        }
    }
    
    cout << "Password: ";
    password = getMaskedPassword();
    
    cout << "Full Name: ";
    cin.ignore();
    getline(cin, fullName);
    
    cout << "Type (CONTROLLER/DRIVER): ";
    cin >> type;
    
    accounts.push_back(UserAccount(username, password, type, fullName));
    saveAccounts();
    
    cout << "\nAccount created!" << endl;
    cin.ignore();
    cin.get();
}

// ============ CONTROLLER FUNCTIONS - PHASE 1 & 2 ============
void controllerViewBinData(const string& username) {
    system("cls");
    cout << "\n=== VIEW BIN DATA ===" << endl;
    cout << "Current Simulation Time: Day " << currentSimulationDay << ", Hour " << currentSimulationHour << ":00" << endl;
    cout << "\nAvailable Data: Days 1-3, Hours 0-23" << endl;
    cout << "Total Bins: 1-50 (Bin 1-10: Depot 56, Bin 11-20: Depot 57, etc.)" << endl;
    cout << "\nUsed time slots: ";
    for (const auto& slot : usedTimeSlots) {
        cout << slot << " ";
    }
    cout << endl;
    
    cout << "\nEnter Day (1, 2, or 3): ";
    int day;
    cin >> day;
    
    cout << "Enter Hour (0-23): ";
    int hour;
    cin >> hour;
    
    if (day < 1 || day > 3 || hour < 0 || hour > 23) {
        cout << "Invalid input!" << endl;
        cin.ignore();
        cin.get();
        return;
    }
    
    markTimeSlotUsed(day, hour);
    currentSimulationDay = day;
    currentSimulationHour = hour;
    
    cout << "\n--- Bin Fill Levels (Day " << day << ", Hour " << hour << ":00) [MARKED AS USED] ---" << endl;
    cout << setw(8) << "Bin" << setw(20) << "Location" << setw(12) << "Fill %" << endl;
    cout << string(40, '-') << endl;
    
    for (const auto& record : binFillData) {
        if (record.day == day && record.hour == hour) {
            cout << setw(8) << record.binID 
                 << setw(20) << locations[record.binID - 1].name 
                 << setw(10) << record.fillLevel << "%" << endl;
        }
    }
    
    cout << "\nPress Enter...";
    cin.ignore();
    cin.get();
}

void controllerScheduleCollection(const string& username) {
    system("cls");
    cout << "\n=== SCHEDULE COLLECTION ===" << endl;
    cout << "Current Simulation Time: Day " << currentSimulationDay << ", Hour " << currentSimulationHour << ":00" << endl;
    
    cout << "\n--- Step 1: Select Time Slot ---" << endl;
    cout << "Enter Day (1-3) [Current: " << currentSimulationDay << "]: ";
    int day;
    cin >> day;
    
    cout << "Enter Hour (0-23) [Current: " << currentSimulationHour << "]: ";
    int hour;
    cin >> hour;
    
    if (day < 1 || day > 3 || hour < 0 || hour > 23) {
        cout << "Invalid day or hour!" << endl;
        cin.ignore();
        cin.get();
        return;
    }
    
    cout << "\n--- Step 2: Set Threshold ---" << endl;
    cout << "Enter Fill Threshold % (e.g., 75 for bins >= 75%): ";
    int threshold;
    cin >> threshold;
    
    if (threshold < 0 || threshold > 100) {
        cout << "Invalid threshold!" << endl;
        cin.ignore();
        cin.get();
        return;
    }
    
    // Show preview of all depots
    cout << "\n--- Step 3: Preview Collectible Bins ---" << endl;
    cout << "Available Depots and their collectible bins at Day " << day << ", Hour " << hour << ":00 (>= " << threshold << "%):" << endl;
    cout << string(70, '-') << endl;
    
    for (int depotID = 56; depotID <= 60; depotID++) {
        int depotIndex = depotID - 56;
        int startBin = depotIndex * BINS_PER_DEPOT + 1;
        int endBin = startBin + BINS_PER_DEPOT;
        
        vector<int> previewBins;
        for (const auto& record : binFillData) {
            if (record.day == day && record.hour == hour && 
                record.binID >= startBin && record.binID < endBin &&
                record.fillLevel >= threshold) {
                if (find(previewBins.begin(), previewBins.end(), record.binID) == previewBins.end()) {
                    previewBins.push_back(record.binID);
                }
            }
        }
        
        cout << "Depot " << depotID << " - ";
        if (depotID == 56) cout << "F-10 (Bins 1-10):  ";
        else if (depotID == 57) cout << "E-11 (Bins 11-20): ";
        else if (depotID == 58) cout << "G-10 (Bins 21-30): ";
        else if (depotID == 59) cout << "H-8 (Bins 31-40):  ";
        else if (depotID == 60) cout << "I-9 (Bins 41-50):  ";
        
        if (previewBins.empty()) {
            cout << "No collectible bins" << endl;
        } else {
            cout << previewBins.size() << " bins -> ";
            for (int bin : previewBins) {
                cout << bin << " ";
            }
            cout << endl;
        }
    }
    
    cout << string(70, '-') << endl;
    cout << "\n--- Step 4: Select Depot/Truck ---" << endl;
    cout << "Note: Depot ID = Truck ID (Depot 56 becomes Truck 56, etc.)" << endl;
    cout << "Select Depot/Truck ID (56-60) or 0 to cancel: ";
    int depot;
    cin >> depot;
    
    if (depot == 0) {
        cout << "Cancelled!" << endl;
        cin.ignore();
        cin.get();
        return;
    }
    
    if (depot < 56 || depot > 60) {
        cout << "Invalid depot!" << endl;
        cin.ignore();
        cin.get();
        return;
    }
    
    int depotIndex = depot - 56;
    int startBin = depotIndex * BINS_PER_DEPOT + 1;
    int endBin = startBin + BINS_PER_DEPOT;
    
    vector<int> collectibleBins;
    for (const auto& record : binFillData) {
        if (record.day == day && record.hour == hour && 
            record.binID >= startBin && record.binID < endBin &&
            record.fillLevel >= threshold) {
            if (find(collectibleBins.begin(), collectibleBins.end(), record.binID) == collectibleBins.end()) {
                collectibleBins.push_back(record.binID);
            }
        }
    }
    
    if (collectibleBins.empty()) {
        cout << "\n[!] No collectible bins found for Depot " << depot << " at this time/threshold!" << endl;
        cout << "Try a different depot, lower threshold, or different time." << endl;
        cin.ignore();
        cin.get();
        return;
    }
    
    cout << "\n=== CONFIRMATION ===" << endl;
    cout << "Depot/Truck: " << depot << endl;
    cout << "Driver: driver" << (depot - 55) << endl;
    cout << "Collectible Bins (" << collectibleBins.size() << "): ";
    for (int bin : collectibleBins) {
        cout << bin << " ";
    }
    cout << "\n\nCalculating optimal route using Dijkstra's algorithm..." << endl;
    
    int dumpLocation = 51;
    int truckID = depot;
    string driverName = "driver" + to_string(depot - 55);
    
    Route route = findOptimalRoute(depot, collectibleBins, dumpLocation);
    
    system("cls");
    cout << "\n=== OPTIMIZED ROUTE (DIJKSTRA) ===" << endl;
    cout << "Truck " << truckID << " - Driver: " << driverName << endl;
    cout << "Collection Time: Day " << day << ", Hour " << hour << ":00" << endl;
    cout << "Total Travel Time: " << route.totalDistance << " minutes" << endl;
    cout << "\nRoute Path:" << endl;
    for (size_t i = 0; i < route.locationNames.size(); i++) {
        cout << (i + 1) << ". " << route.locationNames[i] << endl;
    }
    
    TruckStatus status;
    status.truckID = truckID;
    status.depotID = depot;
    status.assignedDriver = driverName;
    status.initialBins = collectibleBins;
    status.remainingBins = collectibleBins;
    status.currentLocation = depot - 1;
    status.isActive = true;
    status.dumpedWaste = false;
    status.currentPath = route.path;
    status.pathIndex = 0;
    status.hasNewAlert = false;
    status.collectedBins.clear();
    
    trucks[truckID] = status;
    driverToTruck[driverName] = truckID;
    
    markTimeSlotUsed(day, hour);
    currentSimulationDay = day;
    currentSimulationHour = hour;
    
    cout << "\n[SUCCESS] Truck " << truckID << " allocated to " << driverName << "!" << endl;
    cout << "Collection scheduled for Day " << day << ", Hour " << hour << ":00" << endl;
    cout << "This time slot is now marked as USED." << endl;
    cout << "\nPress Enter to continue...";
    cin.ignore();
    cin.get();
}

void simulateTruckMovement() {
    for (auto& truckPair : trucks) {
        if (truckPair.second.isActive && !truckPair.second.dumpedWaste) {
            TruckStatus& status = truckPair.second;
            if (status.pathIndex < status.currentPath.size()) {
                int nextLocation = status.currentPath[status.pathIndex];
                status.currentLocation = nextLocation;
                status.pathIndex++;
                
                // Check if this location is a bin
                int binID = nextLocation + 1;
                if (binID >= 1 && binID <= NUM_BINS) {
                    auto it = find(status.remainingBins.begin(), status.remainingBins.end(), binID);
                    if (it != status.remainingBins.end()) {
                        status.collectedBins.push_back(binID);
                        status.remainingBins.erase(it);
                    }
                }
            }
        }
    }
}

void controllerLiveTracking(const string& username) {
    system("cls");
    cout << "\n=== LIVE TRUCK TRACKING - PHASE 2 ===" << endl;
    cout << "Current Time: Day " << currentSimulationDay << ", Hour " << currentSimulationHour << ":00" << endl;
    
    // Check for new full bins
    checkForNewFullBins(FILL_ALERT_THRESHOLD);
    if (!newFullBins.empty()) {
        cout << "\n[!] ALERT: New bins reached threshold " << FILL_ALERT_THRESHOLD << "%: ";
        for (int bin : newFullBins) {
            cout << bin << " ";
        }
        cout << endl;
    }
    
    if (trucks.empty()) {
        cout << "\nNo trucks dispatched yet!" << endl;
        cin.ignore();
        cin.get();
        return;
    }
    
    simulateTruckMovement();
    
    for (const auto& truckPair : trucks) {
        const TruckStatus& status = truckPair.second;
        cout << "\n[Truck " << status.truckID << " - Driver: " << status.assignedDriver << "]" << endl;
        cout << "Status: " << (status.isActive ? "Active" : "Inactive") << endl;
        cout << "Current: " << locations[status.currentLocation].name << endl;
        cout << "Progress: " << status.collectedBins.size() << "/" << status.initialBins.size() << " bins collected" << endl;
        cout << "Collected: ";
        for (int bin : status.collectedBins) {
            cout << bin << " ";
        }
        if (status.collectedBins.empty()) cout << "(none)";
        cout << endl;
        cout << "Remaining: ";
        for (int bin : status.remainingBins) {
            cout << bin << " ";
        }
        if (status.remainingBins.empty()) cout << "(none)";
        cout << endl;
    }
    
    cout << "\nPress Enter...";
    cin.ignore();
    cin.get();
}

void controllerDynamicReplan(const string& username) {
    system("cls");
    cout << "\n=== DYNAMIC PATH REPLANNING - PHASE 2 ===" << endl;
    
    if (trucks.empty()) {
        cout << "No active trucks!" << endl;
        cin.ignore();
        cin.get();
        return;
    }
    
    cout << "\nActive Trucks:" << endl;
    for (const auto& truckPair : trucks) {
        cout << "  Truck " << truckPair.first << " - Current Location: " 
             << locations[truckPair.second.currentLocation].name << endl;
    }
    
    cout << "\nSelect Truck ID to replan: ";
    int truckID;
    cin >> truckID;
    
    if (trucks.find(truckID) == trucks.end()) {
        cout << "Truck not found!" << endl;
        cin.ignore();
        cin.get();
        return;
    }
    
    TruckStatus& status = trucks[truckID];
    cout << "\nCurrent remaining bins for Truck " << truckID << ": ";
    for (int bin : status.remainingBins) {
        cout << bin << " ";
    }
    cout << "\n\nEnter new Bin ID to add (1-50): ";
    int newBin;
    cin >> newBin;
    
    if (find(status.remainingBins.begin(), status.remainingBins.end(), newBin) == status.remainingBins.end()) {
        status.remainingBins.push_back(newBin);
        status.currentPath = replanRoute(status.currentLocation, status.remainingBins, 51);
        status.pathIndex = 0;
        status.hasNewAlert = true;
        status.alertMessage = "New bin added: " + to_string(newBin) + ". Route updated!";
        
        cout << "Route updated for Truck " << truckID << "!" << endl;
        cout << "Alert sent to driver: " << status.assignedDriver << endl;
        cout << "New remaining bins: ";
        for (int bin : status.remainingBins) {
            cout << bin << " ";
        }
        cout << endl;
    } else {
        cout << "Bin " << newBin << " already in route!" << endl;
    }
    
    cout << "\nPress Enter...";
    cin.ignore();
    cin.get();
}

// ============ DRIVER FUNCTIONS ============
void driverViewRoute(const string& username) {
    system("cls");
    cout << "\n=== YOUR ASSIGNED ROUTE - PHASE 1 ===" << endl;
    cout << "Driver: " << username << endl;
    
    int driverTruckID = -1;
    if (driverToTruck.find(username) != driverToTruck.end()) {
        driverTruckID = driverToTruck[username];
    }
    
    if (driverTruckID != -1 && trucks.find(driverTruckID) != trucks.end()) {
        const TruckStatus& status = trucks[driverTruckID];
        cout << "Truck ID: " << driverTruckID << endl;
        cout << "Status: " << (status.isActive ? "Active" : "Inactive") << endl;
        
        cout << "\nYour Route:" << endl;
        for (size_t i = 0; i < status.currentPath.size(); i++) {
            cout << (i + 1) << ". " << locations[status.currentPath[i]].name << endl;
        }
        
        cout << "\nBins to collect: ";
        for (int bin : status.initialBins) {
            cout << bin << " ";
        }
        cout << endl;
    } else {
        cout << "\nNo route assigned yet!" << endl;
    }
    
    cout << "\nPress Enter...";
    cin.ignore();
    cin.get();
}

void driverViewTracking(const string& username) {
    system("cls");
    cout << "\n=== YOUR LIVE TRACKING - PHASE 2 ===" << endl;
    cout << "Driver: " << username << endl;
    cout << "Current Time: Day " << currentSimulationDay << ", Hour " << currentSimulationHour << ":00" << endl;
    
    int driverTruckID = -1;
    if (driverToTruck.find(username) != driverToTruck.end()) {
        driverTruckID = driverToTruck[username];
    }
    
    if (driverTruckID != -1 && trucks.find(driverTruckID) != trucks.end()) {
        TruckStatus& status = trucks[driverTruckID];
        
        // Show alerts
        if (status.hasNewAlert) {
            cout << "\n[!] NEW ALERT: " << status.alertMessage << endl;
            status.hasNewAlert = false;
        }
        
        simulateTruckMovement();
        
        cout << "\nTruck ID: " << status.truckID << endl;
        cout << "Current Location: " << locations[status.currentLocation].name << endl;
        cout << "Progress: " << status.collectedBins.size() << "/" << status.initialBins.size() << " bins" << endl;
        cout << "\nCollected Bins: ";
        for (int bin : status.collectedBins) {
            cout << bin << " ";
        }
        if (status.collectedBins.empty()) cout << "(none)";
        cout << endl;
        cout << "Remaining: ";
        for (int bin : status.remainingBins) {
            cout << bin << " ";
        }
        if (status.remainingBins.empty()) cout << "(all collected!)";
        cout << endl;
        
        cout << "\n[Simulating movement with 2-second delay...]" << endl;
        this_thread::sleep_for(chrono::seconds(2));
    } else {
        cout << "\nNo active route assigned!" << endl;
    }
    
    cout << "\nPress Enter...";
    cin.ignore();
    cin.get();
}

// ============ MENUS ============
// Forward declarations
void controllerMenu(const string& username);
void driverMenu(const string& username);

void mainMenu() {
    while (true) {
        system("cls");
        cout << "\n===== WASTE COLLECTION ROUTING OPTIMIZATION =====" << endl;
        cout << "Smart City Islamabad - Phase 2" << endl;
        cout << "=================================================" << endl;
        cout << "1. Controller Login" << endl;
        cout << "2. Driver Login" << endl;
        cout << "3. Register" << endl;
        cout << "4. Exit" << endl;
        cout << "=================================================" << endl;
        cout << "Choice: ";
        
        int choice;
        cin >> choice;
        
        switch (choice) {
            case 1: {
                string username;
                if (controllerLogin(username)) {
                    controllerMenu(username);
                }
                break;
            }
            case 2: {
                string username;
                if (driverLogin(username)) {
                    driverMenu(username);
                }
                break;
            }
            case 3: {
                registerNewUser();
                break;
            }
            case 4: {
                cout << "Exiting..." << endl;
                return;
            }
            default: {
                cout << "Invalid choice!" << endl;
                cin.ignore();
                cin.get();
            }
        }
    }
}

void controllerMenu(const string& username) {
    while (true) {
        system("cls");
        cout << "\n========== CONTROLLER MENU ==========" << endl;
        cout << "1. View Bin Data (Phase 1)" << endl;
        cout << "2. Schedule Collection (Phase 1)" << endl;
        cout << "3. Live Tracking (Phase 2)" << endl;
        cout << "4. Dynamic Replanning (Phase 2)" << endl;
        cout << "5. Logout" << endl;
        cout << "=====================================" << endl;
        cout << "Choice: ";
        
        int choice;
        cin >> choice;
        
        switch (choice) {
            case 1:
                controllerViewBinData(username);
                break;
            case 2:
                controllerScheduleCollection(username);
                break;
            case 3:
                controllerLiveTracking(username);
                break;
            case 4:
                controllerDynamicReplan(username);
                break;
            case 5:
                return;
            default:
                cout << "Invalid!" << endl;
                cin.ignore();
                cin.get();
        }
    }
}

void driverMenu(const string& username) {
    while (true) {
        system("cls");
        cout << "\n========== DRIVER MENU ==========" << endl;
        cout << "1. View Route (Phase 1)" << endl;
        cout << "2. Live Tracking (Phase 2)" << endl;
        cout << "3. Logout" << endl;
        cout << "================================" << endl;
        cout << "Choice: ";
        
        int choice;
        cin >> choice;
        
        switch (choice) {
            case 1:
                driverViewRoute(username);
                break;
            case 2:
                driverViewTracking(username);
                break;
            case 3:
                return;
            default:
                cout << "Invalid!" << endl;
                cin.ignore();
                cin.get();
        }
    }
}

// ============ MAIN ============
int main() {
    system("color 0A");
    
    loadLocations();
    loadTravelTimes();
    loadBinFillData();
    loadAccounts();
    
    if (accounts.empty()) {
        accounts.push_back(UserAccount("controller1", "pass123", "CONTROLLER", "Admin Controller"));
        accounts.push_back(UserAccount("driver1", "pass123", "DRIVER", "Ahmed Khan"));
        accounts.push_back(UserAccount("driver2", "pass123", "DRIVER", "Fatima Ali"));
        accounts.push_back(UserAccount("driver3", "pass123", "DRIVER", "Hassan Ahmed"));
        accounts.push_back(UserAccount("driver4", "pass123", "DRIVER", "Zainab Malik"));
        accounts.push_back(UserAccount("driver5", "pass123", "DRIVER", "Muhammad Hassan"));
        saveAccounts();
    }
    
    mainMenu();
    
    if (mainGraph != NULL) delete mainGraph;
    
    return 0;
}
