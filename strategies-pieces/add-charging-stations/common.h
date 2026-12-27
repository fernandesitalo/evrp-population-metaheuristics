//
// Created by italo-fernandes on 7/8/24.
//

#ifndef MASTERDEGREE_COMMON_H
#define MASTERDEGREE_COMMON_H

#include <queue>
#include <map>
#include "../../commons/Constants.h"

namespace common {

    static double calcFitness(const vector<int> &path, const Instance &instance) {
        // Cálculo do fitness e outras métricas
        double batteryCurrent = instance.getBatteryCapacity();
        double newFitness = 0.0;
        double newTime = 0.0;
        double newCapacity = 0.0;

        for (size_t i = 1; i < path.size(); ++i) {
            int from = path[i - 1];
            int to = path[i];

            double distance = instance.nodeDist(from, to);
            double neededBattery = distance * instance.getBatteryConsumptionRate();
            //double neededTime = (distance / instance.getVelocity()) + instance.getServicesTimes(to);

            newFitness += distance;
            //newTime += neededTime;
            newCapacity += instance.getDemandDouble(to);

            if (COMPARE_IF_IS_GREATER(neededBattery, batteryCurrent)) {
                throw std::domain_error("should never happens: BATTERY   " + to_string(neededBattery - batteryCurrent));
            }

            if (instance.isChargingStation(to)) {
                batteryCurrent = instance.getBatteryCapacity();
                //newTime += instance.getServicesTimes(to);
            } else {
                batteryCurrent -= neededBattery;
            }
        }

        if (COMPARE_IF_IS_GREATER(newCapacity, instance.getLoadCapacity())) {
            // pode acontecer! e vai ser normal acontecer
            // se usar as charging stations na representacao da solucao
            return INF_DOUBLE_VALUE;
        }

        return newFitness;
    }


    // Battery-unaware shortest-path helper retained for compatibility.
    // Phase 2 exposes a battery-aware Dijkstra decoder in AddChargingStationsDijkstra.
    static double djikstra(
            int source,
            int target,
            const typeGraph &graph,
            const Instance &instance,
            const vector<int> &route,
            map<int, int> mapa) {
        // Inicializa os vetores de distância e predecessores
        vector<double> dist(instance.getNumberOfNodes() + 2000, INF_DOUBLE_VALUE);
        vector<int> p(instance.getNumberOfNodes() + 2000, -1);

        // Fila de prioridade para a implementação de Dijkstra
        priority_queue<pair<double, int>, vector<pair<double, int>>, greater<>> pq;
        pq.emplace(0.0, source);
        dist[source] = 0.0;

        // Loop principal do algoritmo de Dijkstra
        while (!pq.empty()) {
            int cur = pq.top().second;
            double distHere = pq.top().first;
            pq.pop();

            // Verificação de consistência da distância
            if (distHere > dist[cur]) continue;

            // Relaxamento das arestas
            for (auto &toPair: graph[cur]) {
                int next = toPair.first;
                double cost = toPair.second;

                if (dist[next] > dist[cur] + cost) {
                    dist[next] = dist[cur] + cost;
                    p[next] = cur;
                    pq.emplace(dist[next], next);
                }
            }
        }

        if (std::isinf(dist[target])) {
            cout << "DIJKSTRA N ENCONTROU!\n";
            return INF_DOUBLE_VALUE;
        }

        // Construção do caminho a partir dos predecessores
        vector<int> path;
        for (int v = target; v != -1; v = p[v]) {
            int aux = instance.isCustomer(v) ? v : mapa[v];
            path.push_back(aux);
        }
        reverse(path.begin(), path.end());


        // nao é para ter DEPOT nem target aqui
        assert(*route.begin() != instance.getDepotNode());
        assert(route.back() != instance.getDepotNode());
        assert(route.back() != source);

        set<int> customersHere(route.begin(), route.end());
        for (auto aux: path) {
            customersHere.erase(aux);
        }

        // checar se passamos por todos clientes da nova rota com dijkstra
        if (!customersHere.empty()) {
            cout << "SOLUCAO NAO PASSOU POR TODOS CLIENTES: ";
            for (auto k: customersHere) cout << k << " ";
            cout << "\n";
            return INF_DOUBLE_VALUE;
        }

        return calcFitness(path, instance);
    }


    static string cs_or_cus(int node, const Instance &instance) {
        if (node == instance.getDepotNode()) return "(D)";
        if (instance.isCustomer(node)) return "(C)";
        if (instance.isChargingStation(node)) return "(CS)";
        return "(ERROR!)";
    }


    static bool checkIfTotalCapacityIsAllowed(Route &route_, const Instance &instance) {
        double capacityHere = 0.0;
        for (auto node: *route_.getNodesRef()) {
            capacityHere += instance.getDemandDouble(node);
        }
        return COMPARE_IF_IS_GREATER(capacityHere,instance.getLoadCapacity());
    }

    static void checkIfAllCustomerAreInRouteWithCustomers(vector<pair<int, int>> &routeWithCS, vector<int> &route, const Instance &instance){
        for (auto cus: route) {
            if (instance.isCustomer(cus)) {
                bool found = false;
                for (auto rwcs: routeWithCS) {
                    if (rwcs.first == cus) {
                        found = true;
                        break;
                    }
                }
                assert(found == true);
            }
        }
    }

    static pair<map<int, int>, typeGraph> buildGraph(
            const int startNode,
            const int destinationNode,
            vector<pair<int, int>> &routeWithCS,
            vector<int> &route,
            const Instance &instance) {

        assert(routeWithCS.back().first == instance.getDepotNode());
        // remove DEPOT do final
        routeWithCS.pop_back();
        // adiciona o target
        routeWithCS.emplace_back(destinationNode, IS_NOT_CS);


        assert(routeWithCS[0].first == instance.getDepotNode());
        // remove DEPOT do inicio
        routeWithCS.erase(routeWithCS.begin());
        // Adiciona source no inicio
        routeWithCS.insert(routeWithCS.begin(), {startNode, IS_NOT_CS});

        // Construindo o grafo
        int idx = 1;
        vector<int> fromSet{routeWithCS[0].first}; // vai ser o deposito
        map<int, int> mappingG = {{destinationNode, instance.getDepotNode()},
                                  {startNode, instance.getDepotNode()}};
        typeGraph graph(instance.getNumberOfNodes() + 1000);

        int idx_cs = instance.getNumberOfNodes() + 200;

        while (routeWithCS.size() > idx) {
            vector<int> toSet;

            if (routeWithCS[idx].second == IS_NOT_CS) {
                assert(instance.isCustomer(routeWithCS[idx].first)
                       || routeWithCS[idx].first == instance.getDepotNode()
                       || routeWithCS[idx].first == destinationNode);
                toSet.push_back(routeWithCS[idx].first);
                idx++;
            } else { // Conjunto de estações de recarga
                int aux = routeWithCS[idx].second;
                while (routeWithCS.size() > idx && routeWithCS[idx].second == aux) {
                    assert(instance.isChargingStation(routeWithCS[idx].first));
                    assert(mappingG.find(idx_cs) == mappingG.end());
                    mappingG[idx_cs] = routeWithCS[idx].first;
                    toSet.emplace_back(idx_cs);
                    idx_cs++;
                    idx++;
                }
            }

            // Construindo arestas
            for (auto from_: fromSet) {
                for (auto to_: toSet) {

                    int fromHere = instance.isCustomer(from_) ? from_ : mappingG[from_];
                    int toHere = instance.isCustomer(to_) ? to_ : mappingG[to_];

                    assert(instance.isCustomer(fromHere)
                           || instance.isChargingStation(fromHere)
                           || fromHere == instance.getDepotNode());

                    assert(instance.isCustomer(toHere)
                           || instance.isChargingStation(toHere)
                           || toHere == instance.getDepotNode());


                    graph[to_].emplace_back(from_, instance.nodeDist(fromHere, toHere));
                }
            }

            fromSet = toSet;
        }

        // remove DEPOT do final
        assert(route.back() == instance.getDepotNode());
        route.pop_back();
        // remove DEPOT do inicio
        assert(*route.begin() == instance.getDepotNode());
        route.erase(route.begin());

        return {mappingG, graph};
    }


}
#endif //MASTERDEGREE_COMMON_H
