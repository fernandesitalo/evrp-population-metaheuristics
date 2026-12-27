//
// Created by italo-fernandes on 1/20/24.
//

#include "CrossoverProposedMethodOne.h"
#include <iostream>

#include <vector>

#include <algorithm>
#include <cassert>

vector<Chromosome>
CrossoverProposedMethodOne::execute(const Chromosome &chromosomeA, const Chromosome &chromosomeB, const Instance &instance) const {

    chromosomeA.validate(instance);
    chromosomeB.validate(instance);

    int customerRef = instance.getRandomCustomer();

    auto routeAux = chromosomeA.getRouteFromCustomer(customerRef);
    vector<int> routeA;
    for(auto node: routeAux) {
        if(instance.isCustomer(node)) {
            routeA.push_back(node);
        }
    }
    routeAux = chromosomeB.getRouteFromCustomer(customerRef);
    vector<int> routeB;
    for(auto node: routeAux) {
        if(instance.isCustomer(node)) {
            routeB.push_back(node);
        }
    }

    vector<int> sub1 = routeA;
    vector<int> sub2;
    for (int customer: routeB) {
        if (find(routeA.begin(), routeA.end(), customer) == routeA.end()) {
            sub2.push_back(customer);
        }
    }

    Chromosome children1 = chromosomeA;
    Chromosome children2 = chromosomeB;
    children1.removeChargingStations(instance);
    children2.removeChargingStations(instance);

    vector<int> sub1Sub2 = sub1;
    sub1Sub2.insert(sub1Sub2.end(), sub2.begin(), sub2.end());

    auto it = sub1Sub2.begin();
    // make the children1
    for(int i = 0 ; i < children1.getNumberOfGenes() && it != sub1Sub2.end(); ++i) {
        int customer = children1.getGene(i);
        if(std::find(sub1Sub2.begin(), sub1Sub2.end(), customer) != std::end(sub1Sub2)) {
            children1.setGene(i, *it, instance);
            it++;
        }
    }


    vector<int> revSub1RevSub2 = sub1;
    reverse(revSub1RevSub2.begin(), revSub1RevSub2.end());
    reverse(sub2.begin(), sub2.end());
    revSub1RevSub2.insert(revSub1RevSub2.end(), sub2.begin(), sub2.end());


    assert(revSub1RevSub2.size() == sub1Sub2.size());

    it = revSub1RevSub2.begin();

    // make the children2
    for(int i = 0 ; i < children2.getNumberOfGenes() && it != revSub1RevSub2.end(); ++i) {

        int geneValue = children2.getGene(i);

        if (std::find(revSub1RevSub2.begin(), revSub1RevSub2.end(), geneValue) != std::end(revSub1RevSub2)) {
            children2.setGene(i, *it, instance);
            it++;
        }
    }

    children1.validate(instance);
    children2.validate(instance);

    vector<Chromosome> children12 = vector<Chromosome>();
    children12.push_back(children1);
    children12.push_back(children2);
    return children12;
}

CrossoverProposedMethodOne::CrossoverProposedMethodOne() = default;
