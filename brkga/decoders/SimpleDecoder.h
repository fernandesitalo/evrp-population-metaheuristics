//
// Created by italo-fernandes on 3/3/24.
//

#ifndef MASTERDEGREE_SIMPLEDECODER_H
#define MASTERDEGREE_SIMPLEDECODER_H


#include "AbstractDecoder.h"
#include "../../commons/Instance.h"

#define SEPARATE_ROUTES (-1)
class SimpleDecoder : public AbstractDecoder {
private:
    Instance instance;
public:

    SimpleDecoder(Instance instance);

    double decode(const vector<double> &chromosome) const override;

    int getBrkgaChromosomeSize() const override;

    double evaluateSingleRoute(const vector<int>& route) const;

    double evaluateSingleRouteLegacy(const vector<int>& route) const;

    double evaluateSingleRouteNormalized(const vector<int>& route) const;

    vector<int> getCustomersAndChargingStationsSequence(const vector<double> &chromosome) const;

    double evaluate(vector<int> customerAndChargingStationsSequence) const;

    vector<vector<int>> decodeRoutes(const vector<double> &chromosome) const override;
};

#endif //MASTERDEGREE_SIMPLEDECODER_H
