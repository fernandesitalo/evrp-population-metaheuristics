#include "CliOptions.h"

#include <stdexcept>
#include <string>

using namespace std;

static string requireValue(int &index, int argc, char **argv, const string &flag) {
    if (index + 1 >= argc) {
        throw std::invalid_argument("missing value for " + flag);
    }
    return argv[++index];
}

string cliUsage(const char *programName) {
    return string("Usage: ") + programName + " [options]\n"
         + "  --algorithm NAME     brkga-simple | brkga-dp | brkga-opt | ga | gsga | gsga-rvnd (default: gsga)\n"
         + "  --instance PATH      instance file or legacy path under instances/\n"
         + "  --batch              run every adapted 2020 contest instance\n"
         + "  --seed N             RNG seed (default: 1)\n"
         + "  --generations N      generations / BRKGA iterations (default: 100)\n"
         + "  --time-limit SEC     wall-clock stopping criterion shared by every algorithm\n"
         + "  --max-evals N        stop after N counted objective evaluations (0 = unlimited)\n"
         + "  --protocol NAME      fast | official (official uses the IEEE WCCI 2020 budget 25000 * n)\n"
         + "  --penalty NAME       legacy | normalized (default: normalized; instance-scaled constraint penalty)\n"
         + "  --fleet-rule NAME    official | cap (default: official; VEHICLES is a minimum, cap restores the old ceiling)\n"
         + "  --wcci-budget        alias for --protocol official\n"
         + "                       official n = |I| + 1 + |F| = customers + depot + charging stations\n"
         + "                       (DIMENSION + STATIONS on the original .evrp headers)\n"
         + "  --population N       population size (default: 50)\n"
         + "  --mutation-rate X    mutation rate (default: 0.1)\n"
         + "  --crossover-rate X   crossover rate for GA/GSGA (default: 0.95)\n"
         + "  --cs-strategy NAME   greedy | dijkstra | dp | hybrid (default: greedy; gsga-rvnd uses hybrid unless set)\n"
         + "  --local-search NAME  none | rvnd | auto (default: auto)\n"
         + "  --brkga-rvnd         apply RVND polish to the BRKGA elite / final solution\n"
         + "  --rvnd-rate X        probability of applying RVND to a chromosome (default: 0.40)\n"
         + "  --rvnd-period N      apply RVND every N generations (default: 1)\n"
         + "  --constructive-init on|off|auto  seed part of the population with CW/NN/Sweep (default: auto; on when n > 60)\n"
         + "  --constructive-fraction X  fraction of the initial population built constructively (default: 0.50; 1.0 when n >= 300)\n"
         + "  --granular on|off|auto  restrict large-n RVND inter-route moves to nearest neighbors (default: auto)\n"
         + "  --granular-k N       granular neighbor count; default depends on instance size\n"
         + "  --dump-solution PATH write the decoded route set for independent verification\n"
         + "  --verify-solution PATH  re-check a dumped solution with the official IEEE WCCI 2020 rules\n"
         + "  --output-dir DIR     directory for per-run logs (default: outputs)\n"
         + "  --unit-tests         run the EVRP unit tests and exit\n"
         + "  --dump-config        print the parsed CLI configuration and exit\n"
         + "  --help               show this message\n";
}

CliOptions parseCliOptions(int argc, char **argv) {
    CliOptions config;
    for (int i = 1; i < argc; ++i) {
        string arg = argv[i];
        if (arg == "--help" || arg == "-h") {
            config.help = true;
        } else if (arg == "--unit-tests") {
            config.unitTests = true;
        } else if (arg == "--dump-config") {
            config.dumpConfig = true;
        } else if (arg == "--batch") {
            config.batch = true;
        } else if (arg == "--algorithm") {
            config.algorithm = requireValue(i, argc, argv, arg);
        } else if (arg == "--instance") {
            config.instancePath = requireValue(i, argc, argv, arg);
        } else if (arg == "--output-dir") {
            config.outputDir = requireValue(i, argc, argv, arg);
        } else if (arg == "--dump-solution") {
            config.dumpSolutionPath = requireValue(i, argc, argv, arg);
        } else if (arg == "--verify-solution") {
            config.verifySolutionPath = requireValue(i, argc, argv, arg);
        } else if (arg == "--seed") {
            config.seed = static_cast<unsigned int>(stoul(requireValue(i, argc, argv, arg)));
        } else if (arg == "--generations") {
            config.generations = stoi(requireValue(i, argc, argv, arg));
            config.generationsExplicit = true;
        } else if (arg == "--time-limit") {
            config.timeLimitSec = stod(requireValue(i, argc, argv, arg));
        } else if (arg == "--max-evals") {
            config.maxEvals = stoll(requireValue(i, argc, argv, arg));
            config.maxEvalsExplicit = true;
        } else if (arg == "--protocol") {
            config.protocol = requireValue(i, argc, argv, arg);
            config.protocolExplicit = true;
        } else if (arg == "--penalty") {
            config.penalty = requireValue(i, argc, argv, arg);
        } else if (arg == "--fleet-rule") {
            config.fleetRule = requireValue(i, argc, argv, arg);
        } else if (arg == "--wcci-budget") {
            config.protocol = "official";
            config.protocolExplicit = true;
        } else if (arg == "--population") {
            config.population = stoi(requireValue(i, argc, argv, arg));
        } else if (arg == "--mutation-rate") {
            config.mutationRate = stod(requireValue(i, argc, argv, arg));
        } else if (arg == "--crossover-rate") {
            config.crossoverRate = stod(requireValue(i, argc, argv, arg));
        } else if (arg == "--cs-strategy") {
            config.csStrategy = requireValue(i, argc, argv, arg);
            config.csStrategyExplicit = true;
        } else if (arg == "--local-search") {
            config.localSearch = requireValue(i, argc, argv, arg);
        } else if (arg == "--brkga-rvnd") {
            config.brkgaRvnd = true;
        } else if (arg == "--rvnd-rate") {
            config.rvndRate = stod(requireValue(i, argc, argv, arg));
        } else if (arg == "--rvnd-period") {
            config.rvndPeriod = stoi(requireValue(i, argc, argv, arg));
        } else if (arg == "--constructive-init") {
            config.constructiveInit = requireValue(i, argc, argv, arg);
        } else if (arg == "--constructive-fraction") {
            config.constructiveFraction = stod(requireValue(i, argc, argv, arg));
            config.constructiveFractionExplicit = true;
        } else if (arg == "--granular") {
            config.granular = requireValue(i, argc, argv, arg);
        } else if (arg == "--granular-k") {
            config.granularK = stoi(requireValue(i, argc, argv, arg));
        } else {
            throw std::invalid_argument("unknown argument: " + arg);
        }
    }
    if (config.timeLimitSec < 0.0) {
        throw std::invalid_argument("--time-limit must be non-negative");
    }
    if (config.maxEvals < 0) {
        throw std::invalid_argument("--max-evals must be non-negative");
    }
    if (config.protocol != "fast" && config.protocol != "official") {
        throw std::invalid_argument("unknown protocol: " + config.protocol);
    }
    if (config.penalty != "legacy" && config.penalty != "normalized") {
        throw std::invalid_argument("unknown penalty mode: " + config.penalty);
    }
    if (config.fleetRule != "official" && config.fleetRule != "cap") {
        throw std::invalid_argument("unknown fleet rule: " + config.fleetRule);
    }
    if (config.localSearch != "auto" && config.localSearch != "none" && config.localSearch != "rvnd") {
        throw std::invalid_argument("unknown local search: " + config.localSearch);
    }
    bool evaluationBudgetActive = config.maxEvalsExplicit || config.protocol == "official";
    if ((config.timeLimitSec > 0.0 || evaluationBudgetActive) && !config.generationsExplicit) {
        config.generations = 1000000;
    }
    return config;
}

bool cliWantsRvnd(const CliOptions &options) {
    if (options.brkgaRvnd || options.localSearch == "rvnd") {
        return true;
    }
    if (options.localSearch == "none") {
        return false;
    }
    return options.algorithm == "gsga-rvnd";
}
