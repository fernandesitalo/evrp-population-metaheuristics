#ifndef MASTERDEGREE_CLIOPTIONS_H
#define MASTERDEGREE_CLIOPTIONS_H

#include <string>

struct CliOptions {
    std::string algorithm = "gsga";
    std::string instancePath = "instances/2020Contest/adapted/E-n22-k4.evrp";
    std::string outputDir = "outputs";
    std::string dumpSolutionPath;
    std::string verifySolutionPath;
    bool batch = false;
    bool unitTests = false;
    bool help = false;
    bool dumpConfig = false;
    int generations = 100;
    bool generationsExplicit = false;
    int population = 50;
    unsigned int seed = 1;
    double mutationRate = 0.1;
    double crossoverRate = 0.95;
    std::string csStrategy = "greedy";
    bool csStrategyExplicit = false;
    double rvndRate = 0.40;
    int rvndPeriod = 1;
    std::string constructiveInit = "auto";
    double constructiveFraction = 0.50;
    bool constructiveFractionExplicit = false;
    std::string granular = "auto";
    int granularK = -1;
    double timeLimitSec = 0.0;
    std::string localSearch = "auto";
    bool brkgaRvnd = false;
    long long maxEvals = 0;
    bool maxEvalsExplicit = false;
    std::string protocol = "fast";
    bool protocolExplicit = false;
    std::string penalty = "normalized";
    std::string fleetRule = "official";
};

CliOptions parseCliOptions(int argc, char **argv);
std::string cliUsage(const char *programName);
bool cliWantsRvnd(const CliOptions &options);

#endif
