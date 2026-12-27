//
// Created by italo-fernandes on 1/20/24.
//

#ifndef MASTERDEGREE_ABSTRACTADDCHARGINGSTATIONS_H
#define MASTERDEGREE_ABSTRACTADDCHARGINGSTATIONS_H


#include "../../commons/Instance.h"
#include "../../commons/Chromosome.h"

class AbstractAddChargingStations {

public:
    virtual ~AbstractAddChargingStations() = default;
    virtual void execute(Chromosome &chromosome, const Instance &instance) = 0;
    virtual void polish(Chromosome &chromosome, const Instance &instance) {
        execute(chromosome, instance);
    }
    virtual bool usesExactPolish() const {
        return false;
    }
};


#endif //MASTERDEGREE_ABSTRACTADDCHARGINGSTATIONS_H
