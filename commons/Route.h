//
// Created by italo-fernandes on 3/5/24.
//

#ifndef MASTERDEGREE_ROUTE_H
#define MASTERDEGREE_ROUTE_H

#include <vector>
#include "Instance.h"

using namespace std;

class Route {
private:
    Route(vector<int> newNodes);

    vector<int> nodes;
//    vector<double> battery;
//    vector<double> fitness;
//    vector<double> loadCapacity;

    double batteryViolations;
    double capacityViolations;
    double timeViolations;

    double fitness;

    bool isFitnessValid;
    bool isAddedCs;

public:

    Route& operator=(const Route & other);

    Route(vector<int> newNodes, bool isCsAdded);

    int getNode(int idx) const;

    int size() const;

    bool getFitnessValid() const;

    vector<int> getNodes() const;

    double getFitnessAndViolations(const Instance &instance);

    double getOnlyViolations() const;

    bool contains(int node) const;

    int getNodePosition(int node, const Instance &instance) const;

    void removeChargingStations(const Instance &instance);

    double getOnlyFitness() const;

    void swapGenes(int idx1, int idx2, const Instance &instance);

    double getBatteryViolations() const;

    double getCapacityViolations() const;

    double getTimeViolations() const;

    void setNode(int idx, int value, const Instance &instance);

    void removeNodeIdx(int idx, int value, const Instance &instance);

    void addNodeIdx(int idx, int value, const Instance &instance);

    int empty() const;

    void print() const;

    vector<int> * getNodesRef();

    void resetFitnessAndViolations(const Instance &instance);

    void addRandomChargingStation(const Instance &instance);

    void removeRandomChargingStations(const Instance &instance);

    void setFitness(double newFitness);

    void setValidFitness(bool validFitness);

    void print(const Instance &instance) const;

    void addDepot(int depot);
    void removeDepot(int depot);
};


#endif //MASTERDEGREE_ROUTE_H
