//
// Created by italo-fernandes on 11/22/23.
//

#ifndef MASTERDEGREE_INSTANCE_H
#define MASTERDEGREE_INSTANCE_H


#include "Coord.h"
#include <set>
#include <vector>
#include <string>

using namespace std;

class Instance {
private:
    double batteryCapacity;
    double loadCapacity;
    double batteryConsumptionRate;
    double batteryChargeRate;
    double velocity;
    vector<double> demands;
    vector<Coord> nodesCoordinates;
    double availableTime;
    vector<double> servicesTimes;
    set<int> customersNodes;
    set<int> chargeStationsNodes;
    int depotNode;
    int fleetSize; // unused! because the fleet size is handled by the algorithm
    const string FILE_PREFIX_INPUT = "../instances/";
    vector<double> distanceMatrix;
    vector<char> customerFlags;
    vector<char> chargingStationFlags;
    vector<int> customerIds;
    vector<int> chargingStationIds;
    void buildCaches();

public:
    Instance();
    Instance(const string& filename, double fleetSizeFactor);
    static double extractDouble(string s);
    void readFromArchive(const string& filename);
    int getRandomCustomer() const;
    bool isChargingStation(int node) const;
    bool isCustomer(int node) const;
    int getNumberOfNodes() const;
    int getCustomerSize() const;
    set<int> getCustomers() const;
    double nodeDist(int node1, int node2) const;
    int getDemand(int idx) const;
    double getDemandDouble(int idx) const;
    double getBatteryCapacity() const;
    double getLoadCapacity() const;
    double getBatteryConsumptionRate() const;
    double getBatteryChargeRate() const;
    double getVelocity() const;
    double getAvailableTime() const;
    int getDepotNode() const;
    int getFleetSize() const;
    set<int> getChargeStationsNodes() const;

    int getClosestCustomerFromClientGroup(const int &customer, const set<int>& setCustomers) const;

    // closest route, closest customer
    pair<int,int> getClosestCustomerFromRoutes(int customer, vector<vector<int>> &clusters) const;

    double getDemandFromRoute(vector<int> &route) const;

    double getServicesTimes(int i) const;

    int getClosestCustomerFromRoute(int customer, const vector<int>& route) const;

    vector<int> getCustomersVector() const;

    double getAngleBetweenCustomers(int origin, int customer) const;

    Coord getCoordNode(int idx) const;

    double getAngleFromCustomer(Coord ref, int customer) const;

    void instanceValidations() const;

    int getChargeStationsSize() const;

    const vector<int> &getCustomerIds() const;
    const vector<int> &getChargingStationIds() const;

    int getRandomCustomerFromRoute(const vector<int>& nodesRoute) const;

    int getRandomCS() const;

    double calcChargingStationCost(double distance, double remainingBattery, double weightDistance, double weightBattery) const;

    vector<int> getSatisfyChargingStationSize1(const double &currentBattery, const int &from, const int &to,
                                               const double &weightBattery) const;

    void setFleetSize(const string& filename);
};


#endif //MASTERDEGREE_INSTANCE_H
