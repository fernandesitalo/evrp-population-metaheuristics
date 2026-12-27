//
// Created by italo-fernandes on 3/2/24.
//

#ifndef MASTERDEGREE_OPTIMALSPLITDECODER_H
#define MASTERDEGREE_OPTIMALSPLITDECODER_H


#include "AbstractDecoder.h"
#include "../../commons/Instance.h"
#include "../../strategies-pieces/add-charging-stations/AddChargingStationsDynamicProgramming.h"

#include <string>

class OptimalSplitDecoder : public AbstractDecoder {
private:
    Instance instance;
    string csStrategy = "greedy";
public:

    OptimalSplitDecoder(Instance instance);

    int getBrkgaChromosomeSize() const override;

    vector<int> getClientsSequence(const vector<double> &chromosome) const;

    double decode(const vector<double> &chromosome) const override;

    double createChromosomeAndAddChargingStations(const vector<vector<int>> &routes) const;

    vector<vector<int>> decodeRoutes(const vector<double> &chromosome) const override;

    void setChargingStationStrategy(const string &strategy) override;
};


#endif //MASTERDEGREE_OPTIMALSPLITDECODER_H
