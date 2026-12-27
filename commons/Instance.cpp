//
// Created by italo-fernandes on 11/22/23.
//

#include "Instance.h"
#include <algorithm>
#include <utility>
#include <fstream>
#include <assert.h>
#include "../commons/Utils.h"
#include <stack>
#include <tuple>
#include <regex>
#include <optional>
#include <sstream>
#include "Constants.h"

static bool instanceFileExists(const string &path);
static string resolveInstancePath(const string &filename);
static optional<int> parseVehiclesFromFile(const string &filename);
static optional<int> parseVehiclesFromFilename(const string &filename);
static string originalSiblingPath(const string &filename);

Instance::Instance() = default;

Instance::Instance(const string &filename, double fleetSizeFactor) {
    this->demands = vector<double>();
    this->nodesCoordinates = vector<Coord>();
    this->availableTime = NEGATIVE_INF_DOUBLE_VALUE;
    this->servicesTimes = vector<double>();
    this->customersNodes = set<int>();
    this->chargeStationsNodes = set<int>();
    this->depotNode = -1;
    this->velocity = INF_DOUBLE_VALUE;
    this->batteryCapacity = INF_DOUBLE_VALUE;
    this->loadCapacity = INF_DOUBLE_VALUE;
    this->batteryConsumptionRate = INF_DOUBLE_VALUE;
    this->batteryChargeRate = INF_DOUBLE_VALUE;
    readFromArchive(resolveInstancePath(filename));
}

static bool instanceFileExists(const string &path) {
    ifstream file(path);
    return file.good();
}

static string resolveInstancePath(const string &filename) {
    const vector<string> candidates = {
            filename,
            string("../") + filename,
            string("instances/") + filename,
            string("../instances/") + filename,
            string("../../instances/") + filename
    };
    for (const auto &candidate: candidates) {
        if (instanceFileExists(candidate)) {
            return candidate;
        }
    }
    throw std::domain_error("instance file not found: '" + filename + "'");
}

double Instance::extractDouble(string s) {
    s.erase(remove(s.begin(), s.end(), '/'), s.end());
    return atof(s.data());
}

void Instance::readFromArchive(const string &filename) {
    ifstream myfile;
    myfile.open(filename);

    string aux, type;

    int nodeIdx = 0;
    double x, y, demand, readyTime, dueDate, serviceTime;

    for (int i = 0; i < 8; ++i) {
        myfile >> aux;
    }

    myfile >> aux; // StringID

    do {
        myfile >> type;
        myfile >> x;
        myfile >> y;
        myfile >> demand;
        myfile >> readyTime;
        myfile >> dueDate;
        myfile >> serviceTime;


        if (type == "f") { // charging station
            chargeStationsNodes.insert(nodeIdx);
        } else if (type == "c") { // customer
            customersNodes.insert(nodeIdx);
        } else if (type == "d") {
            depotNode = nodeIdx;
        } else {
            throw std::domain_error("invalid type '" + type + "' in instance '" + filename + "'. Stopped execution");
        }
        nodeIdx++;

        nodesCoordinates.emplace_back(x, y);
        demands.push_back(demand);
        availableTime = max(availableTime, dueDate);
        servicesTimes.push_back(serviceTime);

        myfile >> aux; // StringID or Q

    } while (aux != "Q");

    for (int i = 0; i < 4; ++i) myfile >> aux;
    myfile >> aux;
    batteryCapacity = extractDouble(aux);

    for (int i = 0; i < 4; ++i) myfile >> aux;
    myfile >> aux;
    loadCapacity = extractDouble(aux);

    for (int i = 0; i < 4; ++i) myfile >> aux;
    myfile >> aux;
    batteryConsumptionRate = extractDouble(aux);

    for (int i = 0; i < 4; ++i) myfile >> aux;
    myfile >> aux;
    batteryChargeRate = extractDouble(aux);

    for (int i = 0; i < 3; ++i) myfile >> aux;
    myfile >> aux;
    velocity = extractDouble(aux);

    setFleetSize(filename);
    instanceValidations();
    buildCaches();
}

void Instance::buildCaches() {
    const int n = static_cast<int>(nodesCoordinates.size());
    distanceMatrix.assign(static_cast<size_t>(n) * static_cast<size_t>(n), 0.0);
    customerFlags.assign(n, 0);
    chargingStationFlags.assign(n, 0);
    customerIds.assign(customersNodes.begin(), customersNodes.end());
    chargingStationIds.assign(chargeStationsNodes.begin(), chargeStationsNodes.end());
    for (int customer: customerIds) {
        if (customer >= 0 && customer < n) {
            customerFlags[customer] = 1;
        }
    }
    for (int station: chargingStationIds) {
        if (station >= 0 && station < n) {
            chargingStationFlags[station] = 1;
        }
    }
    for (int i = 0; i < n; ++i) {
        distanceMatrix[static_cast<size_t>(i) * n + i] = 0.0;
        for (int j = i + 1; j < n; ++j) {
            double dist = nodesCoordinates[i].dist(nodesCoordinates[j]);
            distanceMatrix[static_cast<size_t>(i) * n + j] = dist;
            distanceMatrix[static_cast<size_t>(j) * n + i] = dist;
        }
    }
}

static optional<int> parseVehiclesFromFile(const string &filename) {
    ifstream file(filename);
    if (!file.good()) {
        return nullopt;
    }
    string line;
    regex pattern(R"(VEHICLES\s*:\s*(\d+))", regex::icase);
    while (getline(file, line)) {
        smatch matches;
        if (regex_search(line, matches, pattern) && matches.size() > 1) {
            return stoi(matches[1].str());
        }
    }
    return nullopt;
}

static optional<int> parseVehiclesFromFilename(const string &filename) {
    regex pattern(R"(k(\d+)\.)");
    smatch matches;
    if (regex_search(filename, matches, pattern) && matches.size() > 1) {
        return stoi(matches[1].str());
    }
    return nullopt;
}

static string originalSiblingPath(const string &filename) {
    string sibling = filename;
    const string adapted = "/adapted/";
    auto pos = sibling.find(adapted);
    if (pos != string::npos) {
        sibling.replace(pos, adapted.size(), "/original/");
        return sibling;
    }
    pos = sibling.find("adapted/");
    if (pos != string::npos) {
        sibling.replace(pos, string("adapted/").size(), "original/");
        return sibling;
    }
    return "";
}

void Instance::setFleetSize(const string& filename) {
    if (auto vehicles = parseVehiclesFromFile(filename)) {
        this->fleetSize = *vehicles;
        return;
    }
    string sibling = originalSiblingPath(filename);
    if (!sibling.empty()) {
        if (auto vehicles = parseVehiclesFromFile(sibling)) {
            this->fleetSize = *vehicles;
            return;
        }
        string resolvedSibling = resolveInstancePath(sibling);
        if (auto vehicles = parseVehiclesFromFile(resolvedSibling)) {
            this->fleetSize = *vehicles;
            return;
        }
    }
    if (auto vehicles = parseVehiclesFromFilename(filename)) {
        this->fleetSize = *vehicles;
        return;
    }
    throw std::domain_error("could not read VEHICLES from instance header or filename: " + filename);
}

void Instance::instanceValidations() const {
    if(depotNode == -1) {
        throw std::domain_error("depot node not identified in instance.");
    }
    if(std::isinf(this->availableTime)) {
        throw std::domain_error("error! avaiableTime field is empty, check the instance.");
    }
    if(std::isinf(this->velocity)) {
        throw std::domain_error("error! velocity field is empty, check the instance.");
    }
    if(std::isinf(this->batteryCapacity)) {
        throw std::domain_error("error! batteryCapacity field is empty, check the instance.");
    }
    if(std::isinf(this->loadCapacity)) {
        throw std::domain_error("error! loadCapacity field is empty, check the instance.");
    }
    if(std::isinf(this->batteryConsumptionRate)) {
        throw std::domain_error("error! batteryConsumptionRate field is empty, check the instance.");
    }
    if(std::isinf(this->batteryChargeRate)) {
        throw std::domain_error("error! batteryChargeRate field is empty, check the instance.");
    }
    if(this->customersNodes.empty()) {
        throw std::domain_error("error! customersNodes field is empty, check the instance.");
    }
    if(this->chargeStationsNodes.empty()) {
        throw std::domain_error("error! chargeStationsNodes field is empty, check the instance.");
    }
    if(this->servicesTimes.empty()) {
        throw std::domain_error("error! servicesTimes field is empty, check the instance.");
    }
    if(this->nodesCoordinates.empty()) {
        throw std::domain_error("error! nodesCoordinates field is empty, check the instance.");
    }
    if(this->demands.empty()) {
        throw std::domain_error("error! demands field is empty, check the instance.");
    }
}



bool Instance::isChargingStation(int node) const {
    if (node < 0 || node >= static_cast<int>(chargingStationFlags.size())) {
        return false;
    }
    return chargingStationFlags[node] != 0;
}

double Instance::nodeDist(int node1, int node2) const {
    const int n = static_cast<int>(nodesCoordinates.size());
    if(node1 < 0 || node2 < 0 || node1 >= n || node2 >= n) {
        throw std::domain_error("invalid node index to calculate the dist!");
    }
    if (!distanceMatrix.empty()) {
        return distanceMatrix[static_cast<size_t>(node1) * n + node2];
    }
    return nodesCoordinates[node1].dist(nodesCoordinates[node2]);
}

int Instance::getNumberOfNodes() const {
    return (int) nodesCoordinates.size();
}

int Instance::getCustomerSize() const {
    return int(customersNodes.size());
}

double Instance::getDemandDouble(int i) const {
    if (i >= demands.size())
        throw std::domain_error("impossible! getDemandDouble");
    return demands[i];
}

int Instance::getDemand(int i) const {
    return int(demands[i]);
}

double Instance::getBatteryCapacity() const {
    return batteryCapacity;
}

double Instance::getLoadCapacity() const {
    return loadCapacity;
}

double Instance::getBatteryConsumptionRate() const {
    return batteryConsumptionRate;
}

double Instance::getBatteryChargeRate() const {
    return batteryChargeRate;
}

double Instance::getVelocity() const {
    return velocity;
}

double Instance::getAvailableTime() const {
    return availableTime;
}

int Instance::getDepotNode() const {
    return depotNode;
}

int Instance::getFleetSize() const {
    return fleetSize;
}

int Instance::getRandomCustomer() const {
    return *Utils::select_random(customersNodes);
}

set<int> Instance::getCustomers() const {
    return customersNodes;
}

int Instance::getClosestCustomerFromClientGroup(const int &customer, const set<int> &setCustomers) const {
    int closestCustomer = *setCustomers.begin();
    double closestDist = nodeDist(customer, closestCustomer);
    for (auto thisCustomer: setCustomers) {
        auto dist = nodeDist(customer, thisCustomer);
        if (closestDist > dist) {
            closestDist = dist;
            closestCustomer = thisCustomer;
        }
    }
    return closestCustomer;
}

pair<int, int> Instance::getClosestCustomerFromRoutes(int customer, vector<vector<int>> &clusters) const {

    int closestCustomer = -1;
    double closestDist = -1;
    int closestCluster = 0;
    int idxCluster = 0;
    for (auto cluster: clusters) {
        int thisClosestCustomer = getClosestCustomerFromClientGroup(customer, set<int>(cluster.begin(), cluster.end()));
        auto dist = nodeDist(customer, thisClosestCustomer);
        if (closestCustomer == -1 || closestDist > dist) {
            closestDist = dist;
            closestCustomer = thisClosestCustomer;
            closestCluster = idxCluster;
        }
        idxCluster++;
    }
    assert(closestCustomer != 1);
    return {closestCluster, closestCustomer};
}

double Instance::getDemandFromRoute(vector<int> &route) const {
    double totalDemand = 0;
    for (auto customer: route) {
        totalDemand += getDemandDouble(customer);
    }
    return totalDemand;
}

double Instance::calcChargingStationCost(double distance, double remainingBattery, double weightDistance, double weightBattery) const {
    double maxDistance = 2.0 * (getBatteryCapacity() / getBatteryConsumptionRate());
    double normalizedDistance = distance / maxDistance;
    double normalizedBattery = remainingBattery / getBatteryCapacity();
    double cost = weightDistance * normalizedDistance - weightBattery * normalizedBattery;
    return cost;
}

vector<int>
Instance::getSatisfyChargingStationSize1(const double &currentBattery, const int &from, const int &to, const double &weightBattery) const {

    // pegar o conjunto de charging stations que MAXIMIZA a chegada de energia em 'to'
    int csAns = -1;
    double totalCost = 0;

    const vector<int> fallbackStations(chargeStationsNodes.begin(), chargeStationsNodes.end());
    const vector<int> &stations = chargingStationIds.empty() ? fallbackStations : chargingStationIds;
    for (auto cs: stations) {

        if(cs == from || cs == to) continue;

        double distancePart1 = nodeDist(from, cs);
        double distancePart2 = nodeDist(cs, to);
        double neededBatteryLeft = distancePart1 * getBatteryConsumptionRate();
        double neededBatteryRight = distancePart2 * getBatteryConsumptionRate();

        if (COMPARE_IF_IS_LESS_OR_EQUAL(neededBatteryLeft,currentBattery)
                && COMPARE_IF_IS_LESS_OR_EQUAL(neededBatteryRight, getBatteryCapacity())) {
            double remainingBattery = getBatteryCapacity() - neededBatteryRight;

            double currentCost = calcChargingStationCost(distancePart1 + distancePart2,
                                                         remainingBattery,
                                                         10.0 - weightBattery,
                                                         weightBattery);

            if (csAns == -1 || COMPARE_IF_IS_GREATER(totalCost, currentCost)) {
                csAns = cs;
                totalCost = currentCost;
            }
        }
    }
    auto satisfyCS = vector<int>();
    if (csAns != -1) {
        satisfyCS.push_back(csAns);
    }

    return satisfyCS;
}

set<int> Instance::getChargeStationsNodes() const {
    return chargeStationsNodes;
}

bool Instance::isCustomer(int node) const {
    if (node < 0 || node >= static_cast<int>(customerFlags.size())) {
        return false;
    }
    return customerFlags[node] != 0;
}

const vector<int> &Instance::getCustomerIds() const {
    return customerIds;
}

const vector<int> &Instance::getChargingStationIds() const {
    return chargingStationIds;
}

double Instance::getServicesTimes(int i) const {
    if (i >= servicesTimes.size())
        throw std::domain_error("impossible! getServicesTimes");
    return servicesTimes[i];
}

int Instance::getClosestCustomerFromRoute(int customer, const vector<int> &route) const {

    double dist = -1;
    int otherCustomer = -1;
    for (auto node: route) {
        if (isCustomer(node)) {
            double thisDist = nodeDist(customer, node);

            if (otherCustomer == -1 || dist > thisDist) {
                dist = thisDist;
                otherCustomer = node;
            }
        }
    }

    return otherCustomer;
}

vector<int> Instance::getCustomersVector() const {
    return {customersNodes.begin(), customersNodes.end()};
}

double Instance::getAngleBetweenCustomers(int origin, int customer) const {
    return atan2(nodesCoordinates[customer].getY() - nodesCoordinates[origin].getY(),
                 nodesCoordinates[customer].getX() - nodesCoordinates[origin].getX());
}

double Instance::getAngleFromCustomer(Coord ref, int customer) const {
    return atan2(nodesCoordinates[customer].getY() - ref.getY(),
                 nodesCoordinates[customer].getX() - ref.getX());
}


Coord Instance::getCoordNode(int idx) const {
    if (idx >= nodesCoordinates.size()) {
        throw std::invalid_argument("impossible! invalid position to getCoordNode");
    }
    return nodesCoordinates[idx];
}

int Instance::getChargeStationsSize() const {
    return (int) chargeStationsNodes.size();
}

int Instance::getRandomCustomerFromRoute(const vector<int>& nodesRoute) const {
    vector<int> onlyCustomers{};
    for(auto node: nodesRoute) {
        if(isCustomer(node)) {
            onlyCustomers.push_back(node);
        }
    }
    return *Utils::select_random(onlyCustomers);
}

int Instance::getRandomCS() const{
    return *Utils::select_random(chargeStationsNodes);
}
