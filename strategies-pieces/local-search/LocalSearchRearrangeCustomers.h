//
// Created by italo-fernandes on 3/7/24.
//

#ifndef MASTERDEGREE_LOCALSEARCHREARRANGECUSTOMERS_H
#define MASTERDEGREE_LOCALSEARCHREARRANGECUSTOMERS_H


#include "../../commons/Chromosome.h"
#include "AbstractLocalSearch.h"

class LocalSearchRearrangeCustomers : public AbstractLocalSearch {
public:
    void execute(Chromosome &chromosome, const Instance &instance) override;
    LocalSearchRearrangeCustomers();

    static bool rearrangeRoute(Route &route, const Instance &instance);

    static double getLengthConsideringDepot(const Instance &instance, const Route &route);

    static double
    getLengthConsideringDepotAndSwapIndexes(int idx1, int idx2, const Instance &instance, const Route &route);
};


#endif //MASTERDEGREE_LOCALSEARCHREARRANGECUSTOMERS_H
