// ============================================================================
//  Backend.h  =  THE BRAIN of the project
//
//  This file does all the THINKING. It does not draw anything.
//  The GUI only shows the result that this file calculates.
//
//  DSA used in this file (all written by us, not ready-made):
//    1. HASH TABLE      -> find a sector quickly by its name, e.g. "G-11"
//    2. PRIORITY QUEUE  -> most urgent sector always comes first
//    3. GRAPH           -> sectors = points, roads = lines joining them
//    4. DIJKSTRA        -> finds the shortest road (in km) to a sector
//
//  TIP: press Ctrl+F and search  >>> DSA TOPIC  to jump to each topic.
// ============================================================================
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <list>
#include <string>
#include <vector>

using namespace std;   // write vector/string instead of the longer std:: forms


// HashEntry: one key and its value, e.g. key "F-6", value 5.
class HashEntry {
public:
    string key;
    int value;
};

// >>> DSA TOPIC: HASH TABLE (separate chaining) + LINKED LIST (the chains)
// HashTable: stores key -> value pairs and finds them very fast by key.
class HashTable {
private:
    // 64 buckets. Each bucket is a small list of entries.
    vector<list<HashEntry>> buckets;

    // bucketIndex: turns a key into its bucket number (the hash function).
    int bucketIndex(string key) const {
        int hashValue = (int)hash<string>{}(key);
        if (hashValue < 0) {
            hashValue = -hashValue;
        }
        return hashValue % (int)buckets.size();
    }

public:
    // Constructor: creates the table with 64 empty buckets.
    HashTable() {
        buckets.resize(64);
    }

    // put: adds a key/value pair, or updates the value if the key exists.
    void put(string key, int value) {
        int index = bucketIndex(key);

        for (HashEntry& entry : buckets[index]) {
            if (entry.key == key) {
                entry.value = value;   // key found: just update the value
                return;
            }
        }

        HashEntry newEntry;
        newEntry.key = key;
        newEntry.value = value;
        buckets[index].push_back(newEntry);
    }

    // get: returns the value for a key, or a default value if not found.
    int get(string key, int defaultValue) const {
        int index = bucketIndex(key);

        for (const HashEntry& entry : buckets[index]) {
            if (entry.key == key) {
                return entry.value;
            }
        }
        return defaultValue;
    }

    // erase: removes one key from the table.
    void erase(string key) {
        int index = bucketIndex(key);

        list<HashEntry>::iterator it = buckets[index].begin();
        while (it != buckets[index].end()) {
            if (it->key == key) {
                it = buckets[index].erase(it);
            } else {
                it++;
            }
        }
    }

    // clear: removes everything from the table.
    void clear() {
        for (int i = 0; i < (int)buckets.size(); i++) {
            buckets[i].clear();
        }
    }

    // getAllEntries: returns every key/value pair stored in the table.
    vector<HashEntry> getAllEntries() const {
        vector<HashEntry> allEntries;

        for (int i = 0; i < (int)buckets.size(); i++) {
            for (const HashEntry& entry : buckets[i]) {
                allEntries.push_back(entry);
            }
        }
        return allEntries;
    }
};


// >>> DSA TOPIC: GRAPH (weighted, undirected) -- node and edge types
// Node: one place on the map (a sector or the truck stand).
class Node {
public:
    string name;         // e.g. "G-11" (or "Truck Stand (I-9)")
    double lat, lon;     // real position on the map
    char letter = 0;     // sector letter, e.g. 'G'  (0 for the truck stand)
    int number = 0;      // sector number, e.g. 11
};

// Edge: one road between two places, with its length in km.
class Edge {
public:
    int neighbour;       // the place this road leads to
    double lengthKm;     // road length in km (the edge weight)
};

// Request: one garbage pickup (which sector + how urgent).
class Request {
public:
    int sector;          // sector asking for pickup
    int urgency;         // 1 = Low ... 5 = Critical
};


// >>> DSA TOPIC: BINARY HEAP / PRIORITY QUEUE (array-based complete tree)
// RequestPriorityQueue: most urgent request always stays on top.
class RequestPriorityQueue {
private:
    vector<Request> items;   // the heap, stored as an array

    // comesFirst: true if the first request should be served before the second.
    bool comesFirst(Request first, Request second) const {
        if (first.urgency != second.urgency) {
            return first.urgency > second.urgency;   // higher urgency first
        }
        return first.sector < second.sector;
    }

public:
    // empty: tells whether the queue has no requests.
    bool empty() const {
        return items.empty();
    }

    // top: returns the most urgent request without removing it.
    Request top() const {
        return items[0];
    }

    // push: adds a request and bubbles it up to its correct place.
    void push(Request newRequest) {
        items.push_back(newRequest);

        int index = (int)items.size() - 1;
        while (index > 0) {
            int parent = (index - 1) / 2;
            if (!comesFirst(items[index], items[parent])) {
                break;   // parent is more urgent: we are in place
            }
            swap(items[index], items[parent]);
            index = parent;
        }
    }

    // pop: removes the top request and bubbles the replacement down.
    void pop() {
        items[0] = items.back();
        items.pop_back();

        int index = 0;
        int total = (int)items.size();
        while (true) {
            int leftChild = 2 * index + 1;
            int rightChild = leftChild + 1;
            int smallest = index;

            if (leftChild < total && comesFirst(items[leftChild], items[smallest])) {
                smallest = leftChild;
            }
            if (rightChild < total && comesFirst(items[rightChild], items[smallest])) {
                smallest = rightChild;
            }
            if (smallest == index) {
                break;   // already in the right place
            }
            swap(items[index], items[smallest]);
            index = smallest;
        }
    }
};


// Distance: a sector and its distance from the truck, used by Dijkstra.
class Distance {
public:
    double km;
    int sector;
};

// >>> DSA TOPIC: BINARY HEAP / PRIORITY QUEUE inside Dijkstra
// DistancePriorityQueue: smallest distance always stays on top.
class DistancePriorityQueue {
private:
    vector<Distance> items;   // the heap, stored as an array

public:
    // empty: tells whether the queue has no items.
    bool empty() const {
        return items.empty();
    }

    // top: returns the smallest distance without removing it.
    Distance top() const {
        return items[0];
    }

    // push: adds a distance and bubbles it up to its correct place.
    void push(Distance newDistance) {
        items.push_back(newDistance);

        int index = (int)items.size() - 1;
        while (index > 0) {
            int parent = (index - 1) / 2;
            if (items[index].km >= items[parent].km) {
                break;   // parent is closer: we are in place
            }
            swap(items[index], items[parent]);
            index = parent;
        }
    }

    // pop: removes the top distance and bubbles the replacement down.
    void pop() {
        items[0] = items.back();
        items.pop_back();

        int index = 0;
        int total = (int)items.size();
        while (true) {
            int leftChild = 2 * index + 1;
            int rightChild = leftChild + 1;
            int smallest = index;

            if (leftChild < total && items[leftChild].km < items[smallest].km) {
                smallest = leftChild;
            }
            if (rightChild < total && items[rightChild].km < items[smallest].km) {
                smallest = rightChild;
            }
            if (smallest == index) {
                break;   // already in the right place
            }
            swap(items[index], items[smallest]);
            index = smallest;
        }
    }
};


// roadKm: road distance in km between two places (haversine x 1.25).
inline double roadKm(const Node& from, const Node& to) {
    double degreesToRadians = 3.14159265358979 / 180;

    double latDifference = (to.lat - from.lat) * degreesToRadians;
    double lonDifference = (to.lon - from.lon) * degreesToRadians;

    double haversineValue =
        sin(latDifference / 2) * sin(latDifference / 2)
        + cos(from.lat * degreesToRadians) * cos(to.lat * degreesToRadians)
        * sin(lonDifference / 2) * sin(lonDifference / 2);

    double straightLineKm = 2 * 6371 * asin(sqrt(haversineValue));
    return straightLineKm * 1.25;   // roads wind, so they are longer
}


// City: holds all sectors, roads and requests, and plans the route.
class City {
public:
    // Plan: the finished route, ready for the GUI to animate.
    class Plan {
    public:
        vector<int> route;           // every place the truck drives through
        vector<int> collections;     // sectors where garbage is collected
        vector<double> collectionKm; // distance along the route of each collection
        double totalKm = 0;          // total route length
    };

    vector<Node> sectors;            // 72 sectors + 1 truck stand = 73 places
    vector<vector<Edge>> roads;      // roads of each place (the GRAPH)

    // >>> DSA TOPIC: HASH TABLE in use -- both lookups below are average O(1)
    HashTable sectorId;              // sector name -> number in the list
    HashTable requests;              // sector name -> urgency (1 to 5)

    int truckStand = 0;              // index of the truck stand in the list

    // Constructor: creates all 72 sectors, the truck stand, and the roads.
    City() {
        // The truck stand, in the I-9 industrial area.
        Node stand;
        stand.name = "Truck Stand (I-9)";
        stand.lat = 33.6500;
        stand.lon = 73.0500;
        sectors.push_back(stand);

        // All Islamabad sectors:
        //   B: 17-18    C: 13-17    D: 11-17    E: 7-17
        //   F: 5-17     G: 5-17     H: 8-17     I: 8-18
        addSeries('B', 17, 18);
        addSeries('C', 13, 17);
        addSeries('D', 11, 17);
        addSeries('E',  7, 17);
        addSeries('F',  5, 17);
        addSeries('G',  5, 17);
        addSeries('H',  8, 17);
        addSeries('I',  8, 18);

        // >>> DSA TOPIC: GRAPH in use -- adjacency list: one list per node
        roads.assign(sectors.size(), vector<Edge>());

        // >>> DSA TOPIC: HASH TABLE insertion -- name -> number in list
        for (int i = 0; i < (int)sectors.size(); i++) {
            sectorId.put(sectors[i].name, i);
        }

        // Connect each sector to its grid neighbours:
        //   next number in the same series  (F-6 -> F-7)
        //   same number in the next series  (F-6 -> G-6)
        for (int i = 1; i < (int)sectors.size(); i++) {
            char letter = sectors[i].letter;
            int number = sectors[i].number;

            // >>> DSA TOPIC: HASH TABLE lookup -- find neighbour sector by name
            string nextNumberName = string(1, letter) + "-" + to_string(number + 1);
            string nextLetterName = string(1, char(letter + 1)) + "-" + to_string(number);

            addRoad(i, sectorId.get(nextNumberName, -1));
            addRoad(i, sectorId.get(nextLetterName, -1));
        }

        // Roads from the truck stand into the city.
        addRoad(truckStand, sectorId.get("I-9", -1));
        addRoad(truckStand, sectorId.get("I-10", -1));
        addRoad(truckStand, sectorId.get("H-9", -1));
    }

    // addSector: creates one sector at its real map position.
    void addSector(char letter, int number) {
        // Islamabad's sectors are tilted, not straight up-down.
        // Bigger number = more south-west, next letter = more south-east.
        // We step from the real centre of F-6, so every pin is correct.
        Node sector;
        sector.name = string(1, letter) + "-" + to_string(number);
        sector.lat = 33.7278 + (letter - 'F') * -0.0144 + (number - 6) * -0.0088;
        sector.lon = 73.0730 + (letter - 'F') *  0.0117 + (number - 6) * -0.0173;
        sector.letter = letter;
        sector.number = number;
        sectors.push_back(sector);
    }

    // addSeries: creates a full series of sectors, e.g. F-5 to F-17.
    void addSeries(char letter, int fromNumber, int toNumber) {
        for (int number = fromNumber; number <= toNumber; number++) {
            addSector(letter, number);
        }
    }

    // addRoad: connects two places with a road (both ways).
    void addRoad(int from, int to) {
        if (from < 0 || to < 0 || from == to) {
            return;   // not a real neighbour (sector does not exist)
        }

        // >>> DSA TOPIC: LINEAR SEARCH -- is this road already added?
        for (int i = 0; i < (int)roads[from].size(); i++) {
            if (roads[from][i].neighbour == to) {
                return;
            }
        }

        double lengthKm = roadKm(sectors[from], sectors[to]);

        // >>> DSA TOPIC: GRAPH edge insertion -- undirected, so add both ways
        Edge roadToNeighbour;
        roadToNeighbour.neighbour = to;
        roadToNeighbour.lengthKm = lengthKm;
        roads[from].push_back(roadToNeighbour);

        Edge roadBack;
        roadBack.neighbour = from;
        roadBack.lengthKm = lengthKm;
        roads[to].push_back(roadBack);
    }

    // >>> DSA TOPIC: DIJKSTRA'S ALGORITHM (shortest path)
    // shortestPath: Dijkstra - shortest road from start to target.
    vector<int> shortestPath(int start, int target, double& totalDistance) const {
        double infinity = 1e18;

        vector<double> distance(sectors.size(), infinity);  // best known distance
        vector<int> cameFrom(sectors.size(), -1);           // previous place on path

        // >>> DSA TOPIC: PRIORITY QUEUE inside Dijkstra -- closest node first
        DistancePriorityQueue frontier;

        distance[start] = 0;
        Distance startDistance;
        startDistance.km = 0;
        startDistance.sector = start;
        frontier.push(startDistance);

        while (!frontier.empty()) {
            Distance current = frontier.top();
            frontier.pop();

            // Skip old entries: a shorter path was already found.
            if (current.km > distance[current.sector]) {
                continue;
            }

            for (int i = 0; i < (int)roads[current.sector].size(); i++) {
                Edge road = roads[current.sector][i];
                double newDistance = current.km + road.lengthKm;

                // >>> DSA TOPIC: EDGE RELAXATION -- the heart of Dijkstra
                if (newDistance < distance[road.neighbour]) {
                    distance[road.neighbour] = newDistance;
                    cameFrom[road.neighbour] = current.sector;

                    Distance neighbourDistance;
                    neighbourDistance.km = newDistance;
                    neighbourDistance.sector = road.neighbour;
                    frontier.push(neighbourDistance);
                }
            }
        }

        totalDistance = distance[target];

        vector<int> path;
        if (distance[target] >= infinity / 10) {
            return path;   // no road exists (should not happen in our city)
        }

        // >>> DSA TOPIC: PATH RECONSTRUCTION -- follow cameFrom back to start
        int place = target;
        while (place != -1) {
            path.push_back(place);
            place = cameFrom[place];
        }
        reverse(path.begin(), path.end());   // we built it backwards
        return path;
    }

    // >>> DSA TOPIC: PRIORITY QUEUE in use -- heap sort by urgency
    // byPriority: returns all requests in order, most urgent first.
    vector<Request> byPriority() const {
        RequestPriorityQueue queue;

        vector<HashEntry> allRequests = requests.getAllEntries();
        for (int i = 0; i < (int)allRequests.size(); i++) {
            Request request;
            request.sector = sectorId.get(allRequests[i].key, -1);
            request.urgency = allRequests[i].value;
            queue.push(request);
        }

        vector<Request> sortedRequests;
        while (!queue.empty()) {
            sortedRequests.push_back(queue.top());
            queue.pop();
        }
        return sortedRequests;
    }

    // >>> DSA TOPIC: GREEDY ALGORITHM (best choice at every step)
    // plan: greedy planner - builds the full collection route.
    Plan plan() const {
        Plan result;
        int currentSector = truckStand;
        result.route.push_back(truckStand);

        // >>> DSA TOPIC: PRIORITY QUEUE order = the starting order of work
        vector<Request> remaining = byPriority();   // most urgent first

        while (!remaining.empty()) {
            int highestUrgency = remaining[0].urgency;

            // Among the equally urgent sectors, find the NEAREST one.
            int target = -1;
            double bestDistance = 1e18;
            vector<int> bestPath;

            for (int i = 0; i < (int)remaining.size(); i++) {
                if (remaining[i].urgency != highestUrgency) {
                    break;   // only the most urgent group is considered
                }

                // >>> DSA TOPIC: DIJKSTRA in use -- distance to each tied sector
                double distance;
                vector<int> path = shortestPath(currentSector, remaining[i].sector, distance);

                if (!path.empty() && distance < bestDistance - 1e-9) {
                    target = remaining[i].sector;
                    bestDistance = distance;
                    bestPath = path;
                }
            }

            if (target < 0) {
                // No road to any of them (should not happen): skip one.
                remaining.erase(remaining.begin());
                continue;
            }

            // Add this leg to the full route (skip the first place,
            // because the truck is already standing there).
            for (int i = 1; i < (int)bestPath.size(); i++) {
                result.route.push_back(bestPath[i]);
            }

            // Drive the leg place by place. Collect every pending
            // sector we pass -- this is the en-route pickup.
            double legKm = 0;
            for (int i = 1; i < (int)bestPath.size(); i++) {
                int place = bestPath[i];
                legKm = legKm + roadKm(sectors[bestPath[i - 1]], sectors[place]);

                // >>> DSA TOPIC: LINEAR SEARCH -- is this sector still pending?
                int foundIndex = -1;
                for (int j = 0; j < (int)remaining.size(); j++) {
                    if (remaining[j].sector == place) {
                        foundIndex = j;
                        break;
                    }
                }

                if (foundIndex != -1) {
                    result.collections.push_back(place);
                    result.collectionKm.push_back(result.totalKm + legKm);
                    remaining.erase(remaining.begin() + foundIndex);
                }
            }

            result.totalKm = result.totalKm + bestDistance;
            currentSector = target;
        }

        // All garbage collected: drive back to the truck stand.
        // >>> DSA TOPIC: DIJKSTRA in use -- shortest way back to the stand
        double returnDistance;
        vector<int> returnPath = shortestPath(currentSector, truckStand, returnDistance);

        if (returnPath.size() > 1) {
            for (int i = 1; i < (int)returnPath.size(); i++) {
                result.route.push_back(returnPath[i]);
            }
            result.totalKm = result.totalKm + returnDistance;
        }

        return result;
    }
};
