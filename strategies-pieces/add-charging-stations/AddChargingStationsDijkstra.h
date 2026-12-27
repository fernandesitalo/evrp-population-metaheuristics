#ifndef MASTERDEGREE_ADDCHARGINGSTATIONSDIJKSTRA_H
#define MASTERDEGREE_ADDCHARGINGSTATIONSDIJKSTRA_H

#include "AbstractAddChargingStations.h"

class AddChargingStationsDijkstra : public AbstractAddChargingStations {
public:
    AddChargingStationsDijkstra();
    void execute(Chromosome &chromosome, const Instance &instance) override;
    static bool decodeRoute(const vector<int> &customerRoute,
                            const Instance &instance,
                            vector<int> &decodedRoute,
                            double &fitness);
};

#endif //MASTERDEGREE_ADDCHARGINGSTATIONSDIJKSTRA_H
