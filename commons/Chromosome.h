//
// Created by italo-fernandes on 11/23/23.
//

#ifndef MASTERDEGREE_CHROMOSOME_H
#define MASTERDEGREE_CHROMOSOME_H

#include <vector>
#include "Instance.h"
#include "Constants.h"
#include "Route.h"

using namespace std;

class Chromosome {
private:
    vector<Route> routes;
    // maybe I can create routes without CS and routes with CS to facilitate
    ChromosomeOrigin origin;

public:

    Chromosome & operator = (const Chromosome& other);

    Chromosome(vector<Route> newRoutes, ChromosomeOrigin origin);

    Chromosome(const vector<vector<int>>& newRoutes, ChromosomeOrigin origin);

    string getOrigin() const;

    int getGene(int idx) const;

    int getNumberOfGenes() const;

    vector<Route> getGenes() const;

    double getFitnessAndViolations(const Instance &instance);

    double getOnlyViolations() const;

//    void calculateFitness(const Instance &instance);

    vector<int> getRouteFromCustomer(int customer) const;

    int getCustomerGenePosition(int customer, const Instance &instance) const;

    void removeChargingStations(const Instance &instance);

    double getOnlyFitness() const;

    void moveNodeFromTo(int fromIdx, int toIdx, const Instance &instance);

    void validate(const Instance &instance) const;

    void swapGenes(int idx1, int idx2, const Instance &instance);

    double getBatteryViolations() const;

    double getCapacityViolations() const;

    double getTimeViolations() const;

    int getNumberOfRoutes() const;

    vector<Route> * getRoutesRef();

    vector<Route> getRoutes() const;

//    void checkBatteryAndCapacityViolations(const Instance &instance);

    void setGene(int idx, int value, const Instance &instance);

    void removeNodeIdx(int idx, int value, const Instance &instance);

    void addGeneIdx(int idx, int gene, const Instance &instance);

    void print() const;

    void setOrigin(ChromosomeOrigin newOrigin);

    void addCsInARandomRoute(const Instance &instance);

    void removeCsInARandomRoute(const Instance &instance);

    bool isValidFitness();

    void checkBatteryAndCapacityViolations(const Instance &instance);

    void print(const Instance &instance) const;
};


#endif //MASTERDEGREE_CHROMOSOME_H
