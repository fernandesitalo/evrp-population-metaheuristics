//
// Created by italo-fernandes on 2/29/24.
//

#include "MyUnitTests.h"
#include <iostream>
#include <algorithm>
#include <cassert>
#include "../commons/Instance.h"
#include "../strategies-pieces/add-charging-stations/AddChargingStationsDynamicProgramming.h"



void MyUnitTests::testAddChargingStations() {
    Instance instance = Instance("instances/gokeSchneider2014/c101C10.txt", 1.5);

    AddChargingStationsDynamicProgramming addChargingStationsDynamicProgramming;

    set<int> customerSet = instance.getCustomers();
//    vector<int> customers(customerSet.begin(), customerSet.end());
    vector<int> customers{13, 8, 11, 15, 10, 6, 14, 7, 12, 9};

    int idxPermutation = 0;

    do {

        int l[] = {0};
        int r[] = {(int)customers.size() - 1};

        vector<vector<int>> routes;
        for(int routeIdx = 0 ; routeIdx < size(l); routeIdx++) {
            routes.emplace_back();
            //routes[routeIdx].push_back(instance.getDepotNode());
            for (int idx = l[routeIdx]; idx <= r[routeIdx]; ++idx) {
                routes[routeIdx].push_back(customers[idx]);
            }
            //routes[routeIdx].push_back(instance.getDepotNode());
        }

        Chromosome chromosome(routes, ChromosomeOrigin::Testing);
        addChargingStationsDynamicProgramming.execute(chromosome, instance);

//        chromosome.calculateFitness(instance);

        if(chromosome.getOnlyFitness() < 300) {
            for(auto & route : chromosome.getGenes()) {
                for(int node : route.getNodes()) {
                    cout << node << " ";
                } cout << " | ";
            }
            idxPermutation++;
            cout << ">> idxPermutation: " << idxPermutation << "   route: |";

            cout << "result: " << chromosome.getOnlyFitness() << " ";
            cout << "battery: " << chromosome.getBatteryViolations() << " ";
            cout << "capacity: " << chromosome.getCapacityViolations() << " ";
            cout << "time: " << chromosome.getTimeViolations() << " ";

            cout << "\n";
        }

    } while(std::next_permutation(customers.begin()+1, customers.end()-1));



}

void MyUnitTests::testAddChargingStationsOnePermutation(){
    Instance instance = Instance("instances/gokeSchneider2014/c101C10.txt", 1.5);

    AddChargingStationsDynamicProgramming addChargingStationsDynamicProgramming;
//    AddChargingStationsGreedySplitImpl addChargingStationsGreedySplit;


    vector<int> customers{13, 12, 7, 14, 6, 10, 15, 11, 8, 9};

    int l[] = {0};
    int r[] = {(int)customers.size() - 1};


    vector<vector<int>> routes;
    for(int routeIdx = 0 ; routeIdx < size(l); routeIdx++) {
        routes.emplace_back();
        for (int idx = l[routeIdx]; idx <= r[routeIdx]; ++idx) {
            routes[routeIdx].push_back(customers[idx]);
        }
    }

    Chromosome chromosome(routes, ChromosomeOrigin::Testing);
    addChargingStationsDynamicProgramming.execute(chromosome, instance);

//    chromosome.calculateFitness(instance);

    cout << ">>   route: |";
    for(auto & route : chromosome.getGenes()) {
        for(int node : route.getNodes()) {
            cout << " " << node ;
        } cout << " |";
    }


    cout << "result: " << chromosome.getOnlyFitness() << " ";
    cout << "battery: " << chromosome.getBatteryViolations() << " ";
    cout << "capacity: " << chromosome.getCapacityViolations() << " ";
    cout << "time: " << chromosome.getTimeViolations() << " ";


    cout << "\n";



}

void MyUnitTests::evaluateChromosomeTest(){
    //

    Instance instance = Instance("instances/gokeSchneider2014/c101C10.txt", 1.5);

    AddChargingStationsDynamicProgramming addChargingStationsDynamicProgramming;
//    AddChargingStationsGreedySplitImpl addChargingStationsGreedySplit;

    vector<int> route{13, 12, 4, 7, 2, 14, 6, 10, 15, 3, 11, 8, 9};

    vector<vector<int>> routes;
    routes.push_back(route);

//    Chromosome chromosome(routes, true, ChromosomeOrigin::Testing);
    Chromosome chromosome(routes, ChromosomeOrigin::Testing);

//    chromosome.calculateFitness(instance);

    cout << ">>   route: |";

    cout << "result: " << chromosome.getOnlyFitness() << " ";
    cout << "battery: " << chromosome.getBatteryViolations() << " ";
    cout << "capacity: " << chromosome.getCapacityViolations() << " ";
    cout << "time: " << chromosome.getTimeViolations() << " ";
}



void MyUnitTests::executeUnitTests() {
    testAddChargingStationsOnePermutation();
    //testAddChargingStations();
    //evaluateChromosomeTest();
}
