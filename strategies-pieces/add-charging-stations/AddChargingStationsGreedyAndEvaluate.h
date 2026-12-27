//
// Created by italo-fernandes on 3/9/24.
//

#ifndef MASTERDEGREE_ADDCHARGINGSTATIONSGREEDYANDEVALUATE_H
#define MASTERDEGREE_ADDCHARGINGSTATIONSGREEDYANDEVALUATE_H


#include "AbstractAddChargingStations.h"
#include <map>


class AddChargingStationsGreedyAndEvaluate  : public AbstractAddChargingStations {
public:

    AddChargingStationsGreedyAndEvaluate();
    void execute(Chromosome &chromosome, const Instance &instance) override;
    bool executeForThisRoute(Route &route_, const Instance &instance);
};


#endif //MASTERDEGREE_ADDCHARGINGSTATIONSGREEDYANDEVALUATE_H
