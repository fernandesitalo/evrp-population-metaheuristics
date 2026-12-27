//
// Created by Italo Goncalves on 24/04/23.
//

#include "OptimalSplitDecoder.h"
#include "../../commons/FleetRule.h"
#include "../../commons/OptimalSplit.h"
#include "../../strategies-pieces/add-charging-stations/AddChargingStationsGreedyAndEvaluate.h"
#include "../../strategies-pieces/add-charging-stations/ChargingStationStrategy.h"
#include <queue>
#include <map>
#include <utility>
#include <algorithm>
#include <assert.h>
#include <iostream>

/*
Neste decodificador:
 * O chromosome representa somente os clientes
 * 1) transformar chormosome em sequencia de cliente
 * 2) rodar split optimo na sequencia de clientes
 * 3) rodar insert Stations procedure em cada rota
 */

OptimalSplitDecoder::OptimalSplitDecoder(Instance instance): instance(std::move(instance)) {}

vector<int> OptimalSplitDecoder::getClientsSequence(const vector<double> &chromosome) const {
    vector<pair<double, int>> sequence;
    int idx_chromosome = 0;
    for (auto client: instance.getCustomers()) {
        sequence.emplace_back(chromosome[idx_chromosome], client);
        idx_chromosome++;
    }
    std::sort(sequence.begin(), sequence.end());
    vector<int> clients_sequence;
    for(auto key_client: sequence){
        clients_sequence.push_back(key_client.second);
    }
    assert(clients_sequence.size() == chromosome.size());
    return clients_sequence;
}

double OptimalSplitDecoder::decode(const vector<double> &chromosome) const {
    // FIRST - TRANSFORM THE CHROMOSOME IN A CLIENTS SEQUENCE
    vector<int> clientsSequence = getClientsSequence(chromosome);

    // SECOND - GET THE OPTIMAL SPLIT - ACCORDING TO CAPACITY
    vector<vector<int>> routes = FleetRule::isCap()
            ? OptimalSplit::optimalSplitProcedureWithFleetConsideration(clientsSequence, instance)
            : OptimalSplit::optimalSplitProcedureWithoutFleetConsideration(clientsSequence, instance);
    FleetRule::ensureMinimumRoutes(routes, instance);

    // THIRD - INSERT ROUTES IN EACH ROTE WHEN NEEDED - ACCORDING TO BATTERY AND TIME
    double decodeValue =  createChromosomeAndAddChargingStations(routes);
//    cout << "decode: " << decodeValue << "\n";
//    if ( decodeValue < 200 ) {
//        cout << "epa\n";
//    }
    return decodeValue;
}

double OptimalSplitDecoder::createChromosomeAndAddChargingStations(const vector<vector<int>> &routes) const {
    auto strategy = makeChargingStationStrategy(csStrategy);
    Chromosome thisChromosome(routes, ChromosomeOrigin::Decoder);
    strategy->execute(thisChromosome, instance);
    return thisChromosome.getFitnessAndViolations(instance);
}

vector<vector<int>> OptimalSplitDecoder::decodeRoutes(const vector<double> &chromosome) const {
    vector<int> clientsSequence = getClientsSequence(chromosome);
    vector<vector<int>> routes = FleetRule::isCap()
            ? OptimalSplit::optimalSplitProcedureWithFleetConsideration(clientsSequence, instance)
            : OptimalSplit::optimalSplitProcedureWithoutFleetConsideration(clientsSequence, instance);
    FleetRule::ensureMinimumRoutes(routes, instance);
    return routes;
}

void OptimalSplitDecoder::setChargingStationStrategy(const string &strategy) {
    csStrategy = strategy;
}

int OptimalSplitDecoder::getBrkgaChromosomeSize() const {
    return instance.getCustomerSize();
}
