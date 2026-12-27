//
// Created by italo-fernandes on 3/9/24.
//

#include <cassert>
#include <queue>
#include <algorithm>
#include <iostream>
#include <map>
#include <stdexcept>
#include "AddChargingStationsGreedyAndEvaluate.h"
#include "common.h"
#include "../../commons/EvaluationBudget.h"
#include "../../commons/Constants.h"

AddChargingStationsGreedyAndEvaluate::AddChargingStationsGreedyAndEvaluate() = default;

void AddChargingStationsGreedyAndEvaluate::execute(Chromosome &chromosome, const Instance &instance) {
    for (auto &route: *chromosome.getRoutesRef()) {
        if(!route.getFitnessValid()){
            if (!EvaluationBudget::tryConsume()) {
                route.setFitness(INF_DOUBLE_VALUE);
                route.setValidFitness(true);
                continue;
            }
            executeForThisRoute(route, instance);
        }
    }
}

bool AddChargingStationsGreedyAndEvaluate::executeForThisRoute(Route &route_, const Instance &instance) {

    // se routes_ é vazia, já encerramos a execucao
    if (route_.getNodesRef()->empty()) {
        route_.setValidFitness(true);
        route_.setFitness(0);
        return true;
    }

    // se a capacidade total da rota é maior que a capacidade do veiculo
    if (common::checkIfTotalCapacityIsAllowed(route_, instance)) {
        route_.setValidFitness(true);
        route_.setFitness(INF_DOUBLE_VALUE);
        return true;
    }

    route_.addDepot(instance.getDepotNode());
    auto &route = *route_.getNodesRef();

    int satisfySetCSNumber = 1;

    vector<pair<int, int>> routeWithCS;
    routeWithCS.emplace_back(instance.getDepotNode(), IS_NOT_CS);

    // o primeiro é o depot, primeiro do routeWithCS tbm
    int idxCustomer = 1;

    double currentBattery = instance.getBatteryCapacity();

    bool mustGetCS = false;

    while (route.size() > idxCustomer) {
        int from = routeWithCS.back().first;
        bool fromIsCustomer = routeWithCS.back().second == IS_NOT_CS;
        int to = route[idxCustomer];

        // cout << "from: " << from << cs_or_cus(from, instance)  << "  to: " << to << cs_or_cus(to, instance) << "  routeWithCS.size(): "<< routeWithCS.size() << "  mustGetCS: " << mustGetCS << "\n";

        double distance = instance.nodeDist(from, to);
        double neededBattery = distance * instance.getBatteryConsumptionRate();

        // Guard against unbounded growth. When the route already contains a charging
        // station (stations are kept in the route after a previous insertion) and the
        // next node cannot be reached from it even at full charge, the greedy
        // backtracks over that station and re-inserts stations before it forever,
        // alternating stations (e.g. GA + greedy on X-n351-k40). Such a route is
        // infeasible for this decoder: mark it infeasible instead of aborting.
        // Every evaluation that stayed below the historical limit of 500 keeps its
        // previous result; the bound grows with the route so legitimately long
        // decoded routes are not cut.
        const size_t routeWithCSLimit = std::max<size_t>(500, 4 * route.size() + 4);
        if (routeWithCS.size() >= routeWithCSLimit) {
            route_.removeDepot(instance.getDepotNode());
            route_.setValidFitness(true);
            route_.setFitness(INF_DOUBLE_VALUE);
            return false;
        }

        if (COMPARE_IF_IS_GREATER_OR_EQUAL(currentBattery,neededBattery) && mustGetCS == false) {
            currentBattery -= neededBattery;
            routeWithCS.emplace_back(to, IS_NOT_CS), idxCustomer++;
        } else {

            // se estou procurando uma CS no inicio de uma rota, vou dar preferencia em ter energia de sobra com um peso maior
            // se estou procurando uma CS no final de uma rota, nao vou me importar tanto se vai ou nao sobrar energia
            double weightBattery = (((double)route.size() - (double) (idxCustomer + 1.0)) / (double) route.size()) * 2.5;
            // Buscando a estação de recarga mais próxima
            vector<int> satisfyCS = instance.getSatisfyChargingStationSize1(currentBattery, from, to, weightBattery);

            if (!satisfyCS.empty()) {
                // cout << "FOUND CS!\n";
                for (int cs: satisfyCS) { routeWithCS.emplace_back(cs, satisfySetCSNumber); }

                currentBattery = instance.getBatteryCapacity();
                satisfySetCSNumber++;
                mustGetCS = false;
            } else {
                if (routeWithCS.size() <= 1) {
                    // remove DEPOT do inicio e do final
                    route_.removeDepot(instance.getDepotNode());
                    route_.setValidFitness(true);
                    route_.setFitness(INF_DOUBLE_VALUE);
                    return false;
                }
                //cout << "NOT FOUND CS!\n";

                // nao fui para o proximo cliente
                // nao tem CS
                // eu vim de uma Customer
                // .: remove só 1, seja CS ou C
                if (fromIsCustomer) {
                    currentBattery +=
                            instance.nodeDist(routeWithCS.back().first, routeWithCS[routeWithCS.size() - 2].first) *
                            instance.getBatteryConsumptionRate();
                    int refSet = routeWithCS.back().second;
                    if (refSet == IS_NOT_CS) {
                        routeWithCS.pop_back(), idxCustomer--;
                    } else {
                        while (!routeWithCS.empty() && routeWithCS.back().second == refSet) { routeWithCS.pop_back(); }
                        currentBattery = instance.getBatteryCapacity();
                    }
                    mustGetCS = true;
                } else {
                    // nao fui para o proximo cliente
                    // nao tem CS
                    // eu vim de uma CS
                    // .: remove tudo que tem de CS e o ultimo cliente e forca passar por uma CS para ir para esse ultimo cliente
                    bool foundCustomer = false;
                    while (routeWithCS.size() >= 2 && foundCustomer == false) {
                        currentBattery +=
                                instance.nodeDist(routeWithCS.back().first, routeWithCS[routeWithCS.size() - 2].first) *
                                instance.getBatteryConsumptionRate();

                        int refSet = routeWithCS.back().second;
                        if (refSet == IS_NOT_CS) {
                            routeWithCS.pop_back(), idxCustomer--;
                            foundCustomer = true;
                        } else {
                            while (!routeWithCS.empty() &&
                                   routeWithCS.back().second == refSet) { routeWithCS.pop_back(); }
                            currentBattery = instance.getBatteryCapacity();
                        }
                    }
                    mustGetCS = true;
                }
            }
        }
    }

    common::checkIfAllCustomerAreInRouteWithCustomers(routeWithCS, route, instance);

    vector<int> originalCustomers;
    for (int node: route) {
        if (instance.isCustomer(node)) {
            originalCustomers.push_back(node);
        }
    }
    for (int customer: originalCustomers) {
        bool found = false;
        for (const auto &entry: routeWithCS) {
            if (entry.first == customer) {
                found = true;
                break;
            }
        }
        if (!found) {
            route_.removeDepot(instance.getDepotNode());
            route_.setValidFitness(true);
            route_.setFitness(INF_DOUBLE_VALUE);
            return false;
        }
    }

    vector<int> routeWithCSTemp;
    for (auto k: routeWithCS) routeWithCSTemp.push_back(k.first);

    double tempCalcFitness = 0.0;
    try {
        tempCalcFitness = common::calcFitness(routeWithCSTemp, instance);
    } catch (const std::exception &) {
        route_.removeDepot(instance.getDepotNode());
        route_.setValidFitness(true);
        route_.setFitness(INF_DOUBLE_VALUE);
        return false;
    }

    vector<int> stored;
    for (size_t i = 1; i + 1 < routeWithCSTemp.size(); ++i) {
        stored.push_back(routeWithCSTemp[i]);
    }
    *route_.getNodesRef() = stored;
    route_.setFitness(tempCalcFitness);
    route_.setValidFitness(true);
    return true;
}