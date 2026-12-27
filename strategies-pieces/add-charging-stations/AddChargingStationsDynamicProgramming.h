#ifndef MASTERDEGREE_ADDCHARGINGSTATIONSDYNAMICPROGRAMMING_H
#define MASTERDEGREE_ADDCHARGINGSTATIONSDYNAMICPROGRAMMING_H

#include "AbstractAddChargingStations.h"

class AddChargingStationsDynamicProgramming : public AbstractAddChargingStations {
public:
    void execute(Chromosome &chromosome, const Instance &instance) override;
    AddChargingStationsDynamicProgramming();

    static bool insertStationsProcedure(vector<int> &route, const Instance &instance);
    static bool insertStationsProcedure(const vector<int> &customerRoute,
                                        const Instance &instance,
                                        vector<int> &decodedRoute,
                                        double &fitness);
};

#endif //MASTERDEGREE_ADDCHARGINGSTATIONSDYNAMICPROGRAMMING_H
