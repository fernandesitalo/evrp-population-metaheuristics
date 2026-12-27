//
// Created by italo-fernandes on 3/5/24.
//

#include "Route.h"
#include <iostream>
#include <algorithm>
#include <array>
#include <cassert>
#include <utility>
#include "Constants.h"
#include "Utils.h"


Route::Route(vector<int> newNodes, bool isCsAdded) {
    this->nodes = std::move(newNodes);
//    this->battery = vector<double>();
//    this->fitness = vector<double>();
//    this->loadCapacity = vector<double>();

    this->fitness = 0.0;
    this->isFitnessValid = false;
    this->capacityViolations = 0.0;
    this->batteryViolations = 0.0;
    this->timeViolations = 0.0;
}


Route::Route(vector<int> newNodes) {
    this->nodes = std::move(newNodes);
//    this->battery = vector<double>();
//    this->fitness = vector<double>();
//    this->loadCapacity = vector<double>();


    this->fitness = 0.0;
    this->isFitnessValid = false;
    this->capacityViolations = 0.0;
    this->batteryViolations = 0.0;
    this->timeViolations = 0.0;

//    this->capacityViolations = 0.0;
//    this->batteryViolations = 0.0;
//    this->timeViolations = 0.0;
}

int Route::getNode(int idx) const {
    if (0 > idx || idx >= size()) {
        throw std::range_error("invalid node position");
    }
    return this->nodes[idx];
}

void Route::setNode(int idx, int value, const Instance &instance) {
    if(0 > idx || idx >= size()) throw std::range_error("invalid gene position");
    this->nodes[idx] = value;
//    recalculateFromIdx(instance, max(idx,0));
    this->isFitnessValid = false;
}

int Route::size() const {
    return (int) this->nodes.size();
}

int Route::empty() const {
    return (int) this->nodes.size() == 0;
}

void Route::resetFitnessAndViolations(const Instance &instance) {
    this->isFitnessValid = false;
//    this->battery.clear();
//    this->fitness.clear();
//    this->loadCapacity.clear();

//    battery.push_back(instance.getBatteryCapacity());
//    loadCapacity.push_back(instance.getLoadCapacity());
    this->fitness = 0.0;

    this->batteryViolations = 0.0;
    this->capacityViolations = 0.0;
    this->timeViolations = 0.0;
}

bool Route::getFitnessValid() const {
    return this->isFitnessValid;
}

vector<int> Route::getNodes() const {
    return this->nodes;
}

double Route::getFitnessAndViolations(const Instance &instance) {
    if(!getFitnessValid()) {
        throw std::domain_error("ERROR!!!! fitness is not calculated");
    }
    return getOnlyFitness() + getOnlyViolations();
}

double Route::getOnlyViolations() const {
    if(!getFitnessValid()) {
        throw std::domain_error("impossible error! testing phase getOnlyViolations");
    }

    return getBatteryViolations() + getCapacityViolations() + getTimeViolations();
}

//void Route::evaluate(const Instance &instance, int fromIdx) {
//
//    if(fromIdx == 0) {
//        resetFitnessAndViolations(instance);
//    }
//
//    if (this->empty()) {
//        battery.push_back(instance.getBatteryCapacity());
//        loadCapacity.push_back(instance.getLoadCapacity());
//        fitness.push_back(0.0);
//        isFitnessValid = true;
//        return;
//    }
//
//    if(0 > fromIdx || fromIdx >= size()) {
//        throw std::domain_error("error! evaluate from idx error Route " + to_string(fromIdx));
//    }
//
//    if(fromIdx != 0){
//        assert(battery.size() == fitness.size());
//        assert(battery.size() == loadCapacity.size());
//        while (battery.size() > fromIdx + 1) {
//            battery.pop_back(), fitness.pop_back(), loadCapacity.pop_back();
//        }
//    }
//
//    nodes.push_back(instance.getDepotNode());
//    nodes.insert(nodes.begin(), instance.getDepotNode());
//
//
//    //double time_ = instance.getAvailableTime();
//
//    for (int i = fromIdx + 1; i < this->nodes.size(); i++) {
//        int from = this->nodes[i - 1];
//        int to = this->nodes[i];
//
//        double costDist = instance.nodeDist(from, to);
//        double neededLoadCapacity = instance.getDemandDouble(to);
//        double neededBattery = (costDist / instance.getBatteryConsumptionRate());
//        //double neededTime = (costDist / instance.getVelocity()) + instance.getServicesTimes(to);
//
//        double loadCapacity_ = loadCapacity.back() - neededLoadCapacity;
//        double battery_ = battery.back() - neededBattery;
//        //time_ -= neededTime;
//
//        // If is a charge Station
//        if (instance.isChargingStation(to)) {
//            //time_ -= (instance.getBatteryCapacity() - battery_) * instance.getBatteryConsumptionRate();
//            battery_ = instance.getBatteryCapacity();
//        }
//
//        battery.push_back(battery_);
//        fitness.push_back(fitness.back() + costDist);
//        loadCapacity.push_back(loadCapacity_);
//
//    }
//
//    batteryViolations = 0.0;
//    capacityViolations = 0.0;
//    timeViolations = 0.0;
//
//    // Historical static penalties. Live GA/GSGA evaluation does not use this
//    // commented path: charging-station insertion stores the route distance, and
//    // an infeasible insertion receives infinite fitness. BRKGA Simple/DP
//    // decoders apply Penalty (normalized by default, legacy behind a flag).
//    for(auto bat : battery) {
//        if(0 > bat) {
//            batteryViolations += fabs(bat) * BATTERY_VIOLATIONS_VALUE;
//        }
//    }
//
//    // Apply Time penalty
//    /*
//    if (time_ < 0) {
//        timeViolationRoute += fabs(time_) * PENALTY_TIME;
//    }*/
//
//    // Apply loadCapacity penalty
//    if (loadCapacity.back() < 0) {
//        capacityViolations = fabs(loadCapacity.back()) * CAPACITY_VIOLATIONS_VALUE;
//    }
//
//    this->nodes.pop_back();
//    this->nodes.erase(nodes.begin());
//
////    cout << battery.size() << " " << nodes.size()  +2 << "\n";
//    assert(battery.size() == nodes.size() + 2);
//    assert(loadCapacity.size() == nodes.size() + 2);
//    assert(fitness.size() == nodes.size() + 2);
//
//    this->isFitnessValid = true;
//}
//
//
//void Route::recalculateFromIdx(const Instance &instance, int fromIdx) {
//    if(!getFitnessValid()) {
//        return;
//    }
//    evaluate(instance, fromIdx);
//}


//void Route::calculateFitness(const Instance &instance) {
//    if(!getCsAdded()) {
//        throw std::domain_error("error! Need to add Charging Stations to Calculate the fitness");
//    }


//void Route::recalculateFromIdx(const Instance &instance, int fromIdx) {
//    if(!getFitnessValid()) {
//        return;
//    }
//    evaluate(instance, fromIdx);
//}


//void Route::calculateFitness(const Instance &instance) {
////    if(!getCsAdded()) {
////        throw std::domain_error("error! Need to add Charging Stations to Calculate the fitness");
////    }
//
//    if(getFitnessValid()) {
//
//        return;
//
//
//        double fitnessBefore = getOnlyFitness();
//        double violationsBefore = getOnlyViolations();
//
//        double fitnessAndValidationBefore = fitnessBefore + violationsBefore;
//
//        resetFitnessAndViolations(instance);
//        evaluate(instance);
//        double fitnessAfter = getOnlyFitness();
//        double violationsAfter = getOnlyViolations();
//
//        double fitnessAndValidationAfter = fitnessAfter + violationsAfter;
//
////        cout << "[FITNESS]$$ before: " << fitnessBefore << " after: " << fitnessAfter << " diff: " << fitnessBefore - fitnessAfter << "\n";
////        cout << "[VIOLATIONS]$$ before: " << violationsBefore << " after: " << violationsAfter << " diff: " << violationsBefore - violationsAfter << "\n";
//        assert(fitnessAfter == fitnessBefore);
//        assert(violationsAfter == violationsBefore);
//        assert(fitnessAndValidationAfter == fitnessAndValidationBefore);
//        return;
//    }
//    evaluate(instance);
//}

bool Route::contains(int node) const {
    return std::find(nodes.begin(), nodes.end(), node) != std::end(nodes);
}

int Route::getNodePosition(int node, const Instance &instance) const {
    auto it = std::find(nodes.begin(), nodes.end(), node);

    if(it == std::end(nodes)) return -1;
    return (int) (it - std::begin(nodes));
}

void Route::removeChargingStations(const Instance &instance) {
    vector<int> newNodes;

    for (const auto &node: nodes) {
        if (instance.isCustomer(node)) {
            newNodes.push_back(node);
        }
    }

    nodes = newNodes;
    resetFitnessAndViolations(instance);
}

double Route::getOnlyFitness() const {
    if(!this->isFitnessValid)
        throw std::domain_error("Impossible case! testing phase getFitnessAndViolations");
    return this->fitness;
}

void Route::removeNodeIdx(int idx, int value, const Instance &instance) {
    if(idx >= size()) throw std::range_error("invalid gene position");
    assert(value == nodes[idx]);
    this->nodes.erase(nodes.begin() + idx);
//    recalculateFromIdx(instance, min(idx, (int)nodes.size() -1)); // here
    this->isFitnessValid = false;
}

void Route::addNodeIdx(int idx, int value, const Instance &instance) {
    if(idx > size()) throw std::range_error("invalid value position");
    this->nodes.insert(nodes.begin() + idx, value);
//    recalculateFromIdx(instance, max(idx, 0)); // here 2
    this->isFitnessValid = false;
}

double Route::getBatteryViolations() const {
    if(!getFitnessValid()) {
        throw std::domain_error("fitness is not calculated");
    }
    return this->batteryViolations;
}

double Route::getCapacityViolations() const {
    if(!getFitnessValid()) {
        throw std::domain_error("fitness is not calculated");
    }
    return this->capacityViolations;
}

double Route::getTimeViolations() const {
    if(!getFitnessValid()) {
        throw std::domain_error("fitness is not calculated");
    }
    return this->timeViolations;
}

void Route::print(const Instance &instance) const {
    for(auto node: this->nodes) {
        cout << node << " (" << (instance.isChargingStation(node)?"CS)  ->":"C)  ->");
    }
    cout << "\n";
}

vector<int> * Route::getNodesRef() {
    return &this->nodes;
}

void Route::addRandomChargingStation(const Instance &instance) {
    addNodeIdx(Utils::generateRandomNumber(0, max(size() - 1, 0)), instance.getRandomCS(), instance);
}

void Route::removeRandomChargingStations(const Instance &instance) {
    vector<int> onlyCS;
    for(auto node : nodes) {
        if(instance.isChargingStation(node)) {
            onlyCS.push_back(node);
        }
    }
    if(onlyCS.empty()) return;
    int randomCSToRemove = *Utils::select_random(onlyCS);
    int position = getNodePosition(randomCSToRemove, instance);
    removeNodeIdx(position, randomCSToRemove, instance);
}


void Route::swapGenes(int idx1, int idx2, const Instance &instance) {

    if (idx1 >= size() || idx2 >= size() || 0 > idx1 || 0 > idx2) {
        throw std::range_error("invalid gene position");
    }

    int geneAux = getNode(idx1);
    int geneAux2 = getNode(idx2);

    setNode(idx1, geneAux2, instance);
    setNode(idx2, geneAux, instance);

//    int minIdx = min(idx1, idx2);

//    recalculateFromIdx(instance, max(minIdx, 0));
    this->isFitnessValid = false;
}

Route &Route::operator=(const Route &other) {
    this->nodes = other.nodes;
//    this->battery = other.battery;
    this->fitness = other.fitness;
//    this->loadCapacity = other.loadCapacity;
    this->batteryViolations = other.batteryViolations;
    this->capacityViolations = other.capacityViolations;
    this->timeViolations = other.timeViolations;
    this->isFitnessValid = other.isFitnessValid;
    return *this;
}

void Route::setFitness(double newFitness) {
    this->fitness = newFitness;
}

void Route::setValidFitness(bool validFitness) {
    this->isFitnessValid = validFitness;
}

void Route::addDepot(int depot) {
    if(this->nodes.size() > 0 && *this->nodes.begin() == depot && this->nodes.back() == depot) {
        return;
    }
    this->nodes.push_back(depot);
    this->nodes.insert(this->nodes.begin(), depot);
}

void Route::removeDepot(int depot) {
    if(this->nodes.size() > 0 && *this->nodes.begin() != depot && this->nodes.back() != depot) {
        return;
    }
    if(this->nodes.size() > 0 || *this->nodes.begin() == depot && this->nodes.back() == depot) {
        this->nodes.pop_back();
        this->nodes.erase(this->nodes.begin());
    } else {
        throw std::domain_error("Tentativa de remover o DEPOT da rota de clientes falhou.");
    }
}
