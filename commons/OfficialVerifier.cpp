#include "OfficialVerifier.h"
#include "FleetRule.h"

#include <cmath>
#include <fstream>
#include <map>
#include <sstream>
#include <stdexcept>

using namespace std;

double OfficialVerifier::euclidean(const Instance &instance, int from, int to) {
    Coord a = instance.getCoordNode(from);
    Coord b = instance.getCoordNode(to);
    double dx = a.getX() - b.getX();
    double dy = a.getY() - b.getY();
    return sqrt(dx * dx + dy * dy);
}

static vector<int> closedRoute(const vector<int> &nodes, const Instance &instance) {
    vector<int> path;
    int depot = instance.getDepotNode();
    path.push_back(depot);
    for (int node: nodes) {
        if (node == depot) {
            continue;
        }
        path.push_back(node);
    }
    path.push_back(depot);
    return path;
}

OfficialVerificationReport OfficialVerifier::verifyRoutes(const vector<vector<int>> &routes,
                                                          const Instance &instance,
                                                          double reportedDistance) {
    OfficialVerificationReport report;
    report.reportedDistance = reportedDistance;
    map<int, int> customerCount;
    for (int customer: instance.getCustomers()) {
        customerCount[customer] = 0;
    }

    report.routesClosed = true;
    report.usedVehicles = 0;
    report.officialDistance = 0.0;
    bool batteryOk = true;
    bool capacityOk = true;

    for (const auto &rawRoute: routes) {
        vector<int> customers;
        for (int node: rawRoute) {
            if (instance.isCustomer(node)) {
                customers.push_back(node);
            }
        }
        if (customers.empty()) {
            continue;
        }
        report.usedVehicles++;
        vector<int> path = closedRoute(rawRoute, instance);
        if (path.size() < 3) {
            report.routesClosed = false;
        }

        double load = 0.0;
        double battery = instance.getBatteryCapacity();
        for (size_t i = 1; i < path.size(); ++i) {
            int from = path[i - 1];
            int to = path[i];
            if (from < 0 || to < 0 || from >= instance.getNumberOfNodes() || to >= instance.getNumberOfNodes()) {
                report.routesClosed = false;
                batteryOk = false;
                continue;
            }
            double dist = euclidean(instance, from, to);
            report.officialDistance += dist;
            battery -= dist * instance.getBatteryConsumptionRate();
            if (battery < -1e-6) {
                batteryOk = false;
            }
            if (instance.isCustomer(to)) {
                customerCount[to]++;
                load += instance.getDemandDouble(to);
            } else if (to != instance.getDepotNode() && !instance.isChargingStation(to)) {
                report.routesClosed = false;
            }
            if (to == instance.getDepotNode() || instance.isChargingStation(to)) {
                battery = instance.getBatteryCapacity();
            }
        }
        if (load - instance.getLoadCapacity() > 1e-6) {
            capacityOk = false;
        }
    }

    report.missingCustomers = 0;
    report.duplicateCustomers = 0;
    for (const auto &entry: customerCount) {
        if (entry.second == 0) {
            report.missingCustomers++;
        } else if (entry.second > 1) {
            report.duplicateCustomers += entry.second - 1;
        }
    }
    report.customerCoverage = report.missingCustomers == 0 && report.duplicateCustomers == 0;
    report.cargoCapacity = capacityOk;
    report.batteryAutonomy = batteryOk;
    report.fleetSize = FleetRule::acceptsRouteCount(report.usedVehicles, instance);
    if (reportedDistance >= 0.0) {
        report.distanceDelta = fabs(report.officialDistance - reportedDistance);
    }

    ostringstream message;
    message << (report.isFeasible() ? "feasible" : "infeasible")
            << " distance=" << report.officialDistance
            << " routes=" << report.usedVehicles
            << "/" << instance.getFleetSize();
    if (!report.customerCoverage) {
        message << " coverage_missing=" << report.missingCustomers
                << " duplicates=" << report.duplicateCustomers;
    }
    if (!report.cargoCapacity) {
        message << " capacity";
    }
    if (!report.batteryAutonomy) {
        message << " battery";
    }
    if (!report.fleetSize) {
        message << " fleet";
    }
    report.message = message.str();
    return report;
}

OfficialVerificationReport OfficialVerifier::verify(const Chromosome &chromosome, const Instance &instance,
                                                    double reportedDistance) {
    vector<vector<int>> routes;
    for (const auto &route: chromosome.getRoutes()) {
        routes.push_back(route.getNodes());
    }
    return verifyRoutes(routes, instance, reportedDistance);
}

Chromosome OfficialVerifier::loadSolution(const string &path, const Instance &instance) {
    ifstream in(path);
    if (!in.good()) {
        throw std::domain_error("could not open solution file: " + path);
    }
    vector<vector<int>> routes;
    string line;
    while (getline(in, line)) {
        if (line.empty() || line[0] == '#') {
            continue;
        }
        istringstream iss(line);
        string tag;
        iss >> tag;
        if (tag != "ROUTE" && tag != "Route" && tag != "route") {
            iss.clear();
            iss.str(line);
        }
        vector<int> route;
        int node = 0;
        while (iss >> node) {
            if (node == instance.getDepotNode()) {
                continue;
            }
            route.push_back(node);
        }
        if (!route.empty()) {
            routes.push_back(route);
        }
    }
    return Chromosome(routes, ChromosomeOrigin::Testing);
}

void OfficialVerifier::dumpSolution(const Chromosome &chromosome, const Instance &instance,
                                    const string &path, double reportedDistance) {
    ofstream out(path);
    if (!out.good()) {
        throw std::domain_error("could not write solution file: " + path);
    }
    auto report = verify(chromosome, instance, reportedDistance);
    out << "# official_distance " << report.officialDistance << "\n";
    out << "# reported_distance " << reportedDistance << "\n";
    out << "# feasible " << (report.isFeasible() ? "yes" : "no") << "\n";
    out << "# fleet_limit " << instance.getFleetSize() << "\n";
    int index = 0;
    for (const auto &route: chromosome.getRoutes()) {
        vector<int> customersOrStations;
        for (int node: route.getNodes()) {
            if (node != instance.getDepotNode()) {
                customersOrStations.push_back(node);
            }
        }
        if (customersOrStations.empty()) {
            continue;
        }
        out << "ROUTE";
        for (int node: customersOrStations) {
            out << " " << node;
        }
        out << "\n";
        index++;
    }
    (void) index;
}
