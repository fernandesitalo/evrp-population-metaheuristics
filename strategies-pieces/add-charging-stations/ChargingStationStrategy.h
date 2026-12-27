#ifndef MASTERDEGREE_CHARGINGSTATIONSTRATEGY_H
#define MASTERDEGREE_CHARGINGSTATIONSTRATEGY_H

#include "AbstractAddChargingStations.h"
#include "AddChargingStationsDijkstra.h"
#include "AddChargingStationsDynamicProgramming.h"
#include "AddChargingStationsGreedyAndEvaluate.h"
#include "AddChargingStationsHybrid.h"

#include <memory>
#include <stdexcept>
#include <string>

inline std::unique_ptr<AbstractAddChargingStations> makeChargingStationStrategy(const std::string &name) {
    if (name == "greedy") {
        return std::make_unique<AddChargingStationsGreedyAndEvaluate>();
    }
    if (name == "dijkstra") {
        return std::make_unique<AddChargingStationsDijkstra>();
    }
    if (name == "dp") {
        return std::make_unique<AddChargingStationsDynamicProgramming>();
    }
    if (name == "hybrid") {
        return std::make_unique<AddChargingStationsHybrid>();
    }
    throw std::invalid_argument("unknown charging-station strategy: " + name);
}

#endif //MASTERDEGREE_CHARGINGSTATIONSTRATEGY_H
