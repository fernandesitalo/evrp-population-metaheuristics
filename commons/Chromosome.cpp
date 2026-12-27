//
// Created by italo-fernandes on 11/23/23.
//

#include <iostream>
#include "Chromosome.h"
#include <array>
#include <cassert>
#include <utility>
#include "Constants.h"
#include "Utils.h"
#include "../strategies-pieces/add-charging-stations/AddChargingStationsGreedyAndEvaluate.h"


vector<Route> Chromosome::getGenes() const {
    return this->routes;
}

vector<Route> * Chromosome::getRoutesRef() {
    return &this->routes;
}

double Chromosome::getFitnessAndViolations(const Instance &instance) {
//    calculateFitness(instance);

    return getOnlyFitness() + getOnlyViolations();
}

double Chromosome::getOnlyViolations() const {
    return getBatteryViolations() + getCapacityViolations() + getTimeViolations();
}

double Chromosome::getBatteryViolations() const {
    double getBatteryViolations = 0.0;
    for(auto &route: routes) {
        getBatteryViolations += route.getBatteryViolations();
    }
    return getBatteryViolations;
}

double Chromosome::getCapacityViolations() const {
    double sumCapacityViolations = 0.0;
    for(auto &route: routes) {
        sumCapacityViolations += route.getCapacityViolations();
    }
    return sumCapacityViolations;
}

double Chromosome::getTimeViolations() const {
    double sumTimeViolations = 0.0;
    for(auto &route: routes) {
        sumTimeViolations += route.getTimeViolations();
    }
    return sumTimeViolations;
}

//void Chromosome::calculateFitness(const Instance &instance) {
//    for (auto &route: routes) {
//        route.calculateFitness(instance);
//    }
//}

Chromosome::Chromosome(vector<Route> newRoutes, ChromosomeOrigin origin) {
    this->routes = std::move(newRoutes);
    this->origin = origin;
}

Chromosome::Chromosome(const vector<vector<int>>& newRoutes, ChromosomeOrigin origin) {
    this->routes = vector<Route>();
    for(const auto& route: newRoutes) {
        routes.emplace_back(route, false);
    }
    this->origin = origin;
}

int Chromosome::getNumberOfGenes() const{
    int size = 0;
    for(const auto& route : this->routes) {
        size += (int) route.size();
    }
    return size;
}

int Chromosome::getCustomerGenePosition(int customer, const Instance &instance) const {
    int position = 0;
    for(const auto& route: this->routes){
        int posHere = route.getNodePosition(customer, instance);
        if(posHere != -1) {
            return position + posHere;
        }
        position += (int) route.size();
    }
    throw std::domain_error("impossible case! this customer should be in the chromosome");
}

int Chromosome::getGene(int idx) const {
    if (idx >= getNumberOfGenes()) {
        throw std::range_error("invalid gene position");
    }
    int route = 0;
    while(idx >= this->routes[route].size()) {
        idx -= (int) this->routes[route].size();
        route++;
    }
    return this->routes[route].getNode(idx);
}

void Chromosome::setGene(int idx, int value, const Instance &instance) {
    if(idx >= getNumberOfGenes()) throw std::range_error("invalid gene position");
    int route = 0;
    while(idx >= this->routes[route].size()) {
        idx -= (int) this->routes[route].size();
        route++;
    }

    int oldGeneValue = routes[route].getNode(idx);

    string newGene = instance.isCustomer(value) ? "Customer" : instance.isChargingStation(value) ? "ChargingStation" : "?";
    string oldGene = instance.isCustomer(oldGeneValue) ? "Customer" : instance.isChargingStation(oldGeneValue) ? "ChargingStation" : "?";

//    cout << "SETTING GENE IN IDX: " << idx << " || new gene value: " << value << " " << newGene <<  "  || old gene value: " << oldGeneValue << " " << oldGene << "\n";

    this->routes[route].setNode(idx, value, instance);
}

vector<int> Chromosome::getRouteFromCustomer(int customer) const {
    for(const auto& route: this->routes) {
        if(route.contains(customer)) {
            return route.getNodes();
        }
    }
    throw std::domain_error("impossible! the customer '" + to_string(customer) + "' should be present in the chromosome");
}

void Chromosome::removeChargingStations(const Instance &instance) {
    for(auto& route: this->routes){
        route.removeChargingStations(instance);
    }
}

void Chromosome::validate(const Instance &instance) const {
//    return;
    set<int> customers = instance.getCustomers();
    for(const auto& route: this->routes) {
        for(auto node: route.getNodes()) {
            customers.erase(node);
        }
    }
    if(!customers.empty()) {
        throw std::domain_error("chromosome is not valid: validate -> " + to_string(customers.size()));
    }
}

void Chromosome::checkBatteryAndCapacityViolations(const Instance &instance) {
    double fitnessBefore = getFitnessAndViolations(instance);

    for (auto &route: routes) {
        route.resetFitnessAndViolations(instance);
    }

    AddChargingStationsGreedyAndEvaluate aaa;
    aaa.execute(*this, instance);

    double fitnessAfter = getFitnessAndViolations(instance);

    if(!Utils::areSame(fitnessBefore,fitnessAfter)) {
        throw std::domain_error("MY ERRORRRRRR");
    }
}

double Chromosome::getOnlyFitness() const {
    double onlyFitness = 0.0;
    for(auto &route: routes) {
        onlyFitness += route.getOnlyFitness();
    }
    return onlyFitness;
}

void Chromosome::moveNodeFromTo(int fromIdx, int toIdx, const Instance &instance) {
    int auxGene = getGene(fromIdx);
    removeNodeIdx(fromIdx, auxGene, instance);
    addGeneIdx(max(toIdx-1,0), auxGene, instance);
}

void Chromosome::removeNodeIdx(int idx, int value, const Instance &instance) {
    if(idx >= getNumberOfGenes()) throw std::range_error("invalid gene position");

    int route = 0;
    while(idx >= this->routes[route].size()) {
        idx -= (int) this->routes[route].size();
        route++;
    }

    assert(routes[route].getNode(idx) == value);
    this->routes[route].removeNodeIdx(idx, value, instance);

    if(this->routes[route].empty()) {
        routes.erase(routes.begin() + route);
    }
}

void Chromosome::addGeneIdx(int idx, int gene, const Instance &instance) {
    if(idx > getNumberOfGenes()) throw std::range_error("invalid gene position");
    int route = 0;
    while(idx >= this->routes[route].size()) {
        idx -= (int) this->routes[route].size();
        route++;
    }
    this->routes[route].addNodeIdx(idx, gene, instance);
}

void Chromosome::swapGenes(int idx1, int idx2, const Instance &instance) {
//    validate(instance);
    int geneAux1 = getGene(idx1);
    int geneAux2 = getGene(idx2);

    setGene(idx1, geneAux2, instance);
    setGene(idx2, geneAux1, instance);

}

void Chromosome::print(const Instance &instance) const {
    int idx = 1;
    for(const auto& route: this->routes) {
        cout << "route " << idx << ": ";
        idx++;
        route.print(instance);
    }
    cout << "\n";
}

int Chromosome::getNumberOfRoutes() const {
    return (int) this->routes.size();
}

string Chromosome::getOrigin() const {
    return enumToString(origin);
}

void Chromosome::setOrigin(ChromosomeOrigin newOrigin) {
    this->origin = newOrigin;
}

vector<Route> Chromosome::getRoutes() const {
    return this->routes;
}

void Chromosome::addCsInARandomRoute(const Instance &instance) {
    this->routes[Utils::generateRandomNumber(0, getNumberOfRoutes() - 1)].addRandomChargingStation(instance);
}

void Chromosome::removeCsInARandomRoute(const Instance &instance) {
    this->routes[Utils::generateRandomNumber(0, getNumberOfRoutes() - 1)].removeRandomChargingStations(instance);
}

Chromosome &Chromosome::operator=(const Chromosome &other) {
    this->routes = other.routes;
    this->origin = other.origin;
    return *this;
}

