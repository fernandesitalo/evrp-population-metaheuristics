#ifndef MASTERDEGREE_ADDCHARGINGSTATIONSHYBRID_H
#define MASTERDEGREE_ADDCHARGINGSTATIONSHYBRID_H

#include "AbstractAddChargingStations.h"
#include "AddChargingStationsDijkstra.h"
#include "AddChargingStationsGreedyAndEvaluate.h"

class AddChargingStationsHybrid : public AbstractAddChargingStations {
public:
    AddChargingStationsHybrid();
    void execute(Chromosome &chromosome, const Instance &instance) override;
    void polish(Chromosome &chromosome, const Instance &instance) override;
    bool usesExactPolish() const override;

private:
    AddChargingStationsGreedyAndEvaluate greedy_;
    AddChargingStationsDijkstra dijkstra_;
};

#endif //MASTERDEGREE_ADDCHARGINGSTATIONSHYBRID_H
