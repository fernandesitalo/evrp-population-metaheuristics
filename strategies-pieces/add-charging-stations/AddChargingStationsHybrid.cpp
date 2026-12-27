#include "AddChargingStationsHybrid.h"

#include "../../commons/EvaluationBudget.h"

#include <vector>

AddChargingStationsHybrid::AddChargingStationsHybrid() = default;

void AddChargingStationsHybrid::execute(Chromosome &chromosome, const Instance &instance) {
    greedy_.execute(chromosome, instance);
}

void AddChargingStationsHybrid::polish(Chromosome &chromosome, const Instance &instance) {
    chromosome.removeChargingStations(instance);
    greedy_.execute(chromosome, instance);

    auto &routes = *chromosome.getRoutesRef();
    for (auto &route: routes) {
        std::vector<int> customers;
        for (int node: route.getNodes()) {
            if (instance.isCustomer(node)) {
                customers.push_back(node);
            }
        }
        std::vector<int> decoded;
        double fitness = 0.0;
        if (EvaluationBudget::exhausted()) {
            break;
        }
        bool ok = AddChargingStationsDijkstra::decodeRoute(customers, instance, decoded, fitness);
        if (ok && fitness + 1e-9 < route.getOnlyFitness()) {
            *route.getNodesRef() = decoded;
            route.setFitness(fitness);
            route.setValidFitness(true);
        }
    }
}

bool AddChargingStationsHybrid::usesExactPolish() const {
    return true;
}
