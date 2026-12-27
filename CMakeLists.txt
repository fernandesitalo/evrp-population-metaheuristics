cmake_minimum_required(VERSION 3.25)
project(MasterDegree)

set(CMAKE_CXX_STANDARD 17)

# Third-party BRKGA framework: brkgaAPI by Rodrigo F. Toso and Mauricio G. C. Resende.
# It is not vendored; CMake downloads the official source archive at configure time.
include(FetchContent)
set(BRKGAAPI_ARCHIVE ${CMAKE_BINARY_DIR}/_third_party/brkgaAPI-src.tar.gz)
execute_process(
        COMMAND ${CMAKE_COMMAND} -DDEST=${BRKGAAPI_ARCHIVE} -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/FetchBrkgaApi.cmake
        RESULT_VARIABLE BRKGAAPI_DOWNLOAD_RESULT
)
if(NOT BRKGAAPI_DOWNLOAD_RESULT EQUAL 0)
    message(FATAL_ERROR "brkgaAPI download failed")
endif()
FetchContent_Declare(brkgaapi
        URL file://${BRKGAAPI_ARCHIVE}
        URL_HASH SHA256=1a66c1b463d4cf8c24fa26c019550111fa4640c751291eb7186dd6d43bd8fd50
        DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)
FetchContent_MakeAvailable(brkgaapi)
# Expose the headers under brkgaAPI/src/ so the existing #include "brkgaAPI/src/..." paths keep working.
set(BRKGAAPI_INCLUDE_DIR ${CMAKE_BINARY_DIR}/_third_party)
file(MAKE_DIRECTORY ${BRKGAAPI_INCLUDE_DIR}/brkgaAPI)
file(COPY ${brkgaapi_SOURCE_DIR}/ DESTINATION ${BRKGAAPI_INCLUDE_DIR}/brkgaAPI/src)  # CMake strips the archive top-level src/


add_executable(MasterDegree
        main.cpp
        commons/Coord.h
        commons/Instance.cpp
        commons/Instance.h
        commons/Chromosome.cpp
        commons/Chromosome.h
        commons/Feasibility.cpp
        commons/Feasibility.h
        commons/OfficialVerifier.cpp
        commons/OfficialVerifier.h
        commons/EvaluationBudget.cpp
        commons/EvaluationBudget.h
        commons/Penalty.cpp
        commons/Penalty.h
        commons/FleetRule.cpp
        commons/FleetRule.h
        commons/FleetPacker.cpp
        commons/FleetPacker.h
        commons/CliOptions.cpp
        commons/CliOptions.h
        strategies-pieces/add-charging-stations/AbstractAddChargingStations.h
        strategies-pieces/balancing/AbstractBalancing.h
        strategies-pieces/clustering/AbstractClustering.h
        strategies-pieces/crossover/AbstractCrossover.h
        strategies-pieces/local-search/AbstractLocalSearch.h
        strategies-pieces/make-feasible/AbstractMakeFeasible.h
        strategies-pieces/mutation/AbstractMutation.h
        strategies-pieces/selection/AbstractSelection.h
        genetic-algorithm/GeneticAlgorithm.cpp
        genetic-algorithm/GeneticAlgorithm.h
        strategies-pieces/add-charging-stations/AddChargingStationsDynamicProgramming.cpp
        strategies-pieces/add-charging-stations/AddChargingStationsDynamicProgramming.h
        strategies-pieces/add-charging-stations/AddChargingStationsDijkstra.cpp
        strategies-pieces/add-charging-stations/AddChargingStationsDijkstra.h
        strategies-pieces/add-charging-stations/AddChargingStationsHybrid.cpp
        strategies-pieces/add-charging-stations/AddChargingStationsHybrid.h
        strategies-pieces/add-charging-stations/ChargingStationStrategy.h
        strategies-pieces/initialization/ConstructiveInitialization.cpp
        strategies-pieces/initialization/ConstructiveInitialization.h
        strategies-pieces/balancing/BalancingStrategyProposedMethodImpl.cpp
        strategies-pieces/balancing/BalancingStrategyProposedMethodImpl.h
        strategies-pieces/clustering/NearestNeighborClustering.cpp
        strategies-pieces/clustering/NearestNeighborClustering.h
        strategies-pieces/crossover/CrossoverProposedMethodOne.cpp
        strategies-pieces/crossover/CrossoverProposedMethodOne.h
        strategies-pieces/local-search/LocalSearchTwoOptCompleteImpl.cpp
        strategies-pieces/local-search/LocalSearchTwoOptCompleteImpl.h
        strategies-pieces/local-search/LocalSearchRvndImpl.cpp
        strategies-pieces/local-search/LocalSearchRvndImpl.h
        strategies-pieces/make-feasible/MakeFeasibleProposedMethodImpl.cpp
        strategies-pieces/make-feasible/MakeFeasibleProposedMethodImpl.h
        strategies-pieces/mutation/MutationHeuristicSwapImpl.cpp
        strategies-pieces/mutation/MutationHeuristicSwapImpl.h
        strategies-pieces/selection/SelectionProposedMethodImpl.cpp
        strategies-pieces/selection/SelectionProposedMethodImpl.h
        commons/Utils.h
        strategies-pieces/mutation/MutationHeuristicMoveImpl.cpp
        strategies-pieces/mutation/MutationHeuristicMoveImpl.h
        strategies-pieces/selection/SelectionElitismImpl.cpp
        strategies-pieces/selection/SelectionElitismImpl.h
        strategies-pieces/clustering/ShuffleAndOptimalSplitImpl.cpp
        strategies-pieces/clustering/ShuffleAndOptimalSplitImpl.h
        commons/MinQueue.cpp
        tests/MyUnitTests.cpp
        tests/MyUnitTests.h
        tests/EvrpUnitTests.cpp
        tests/EvrpUnitTests.h
        strategies-pieces/clustering/OrderingByAngleByRandomClientAndOptimalSplit.cpp
        strategies-pieces/clustering/OrderingByAngleByRandomClientAndOptimalSplit.h
        commons/OptimalSplit.h
        strategies-pieces/clustering/HierarchicalClustering.cpp
        strategies-pieces/clustering/HierarchicalClustering.h
        brkga/decoders/sampleDecoder/SampleDecoder.cpp
        brkga/decoders/DpDecoder.cpp
        brkga/BrkgaEvrp.cpp
        brkga/decoders/AbstractDecoder.h
        brkga/decoders/OptimalSplitDecoder.cpp
        brkga/decoders/SimpleDecoder.cpp
        brkga/decoders/SimpleDecoder.h
        commons/Constants.h
        commons/Route.cpp
        commons/Route.h
        commons/Utils.cpp
        commons/Utils.h
        strategies-pieces/mutation/with-charging-stations/MutationHeuristicRemoveCS.cpp
        strategies-pieces/mutation/with-charging-stations/MutationHeuristicRemoveCS.h
        strategies-pieces/local-search/LocalSearchRearrangeCustomers.cpp
        strategies-pieces/local-search/LocalSearchRearrangeCustomers.h
        strategies-pieces/mutation/with-charging-stations/MutationHeuristicAddCS.cpp
        strategies-pieces/mutation/with-charging-stations/MutationHeuristicAddCS.h
        strategies-pieces/local-search/LocalSearchTwoOptShortImpl.cpp
        strategies-pieces/local-search/LocalSearchTwoOptShortImpl.h
        strategies-pieces/add-charging-stations/AddChargingStationsGreedyAndEvaluate.cpp
        strategies-pieces/add-charging-stations/AddChargingStationsGreedyAndEvaluate.h
        strategies-pieces/add-charging-stations/common.h
        strategies-pieces/mutation/MutationNaiveSwapImpl.cpp
        strategies-pieces/mutation/MutationNaiveSwapImpl.h
        strategies-pieces/mutation/MutationNaiveMoveImpl.cpp
        strategies-pieces/mutation/MutationNaiveMoveImpl.h
)

enable_testing()

add_executable(evrp_tests
        commons/Instance.cpp
        commons/Chromosome.cpp
        commons/Feasibility.cpp
        commons/OfficialVerifier.cpp
        commons/EvaluationBudget.cpp
        commons/Penalty.cpp
        commons/FleetRule.cpp
        commons/FleetPacker.cpp
        commons/CliOptions.cpp
        commons/MinQueue.cpp
        commons/Route.cpp
        commons/Utils.cpp
        genetic-algorithm/GeneticAlgorithm.cpp
        strategies-pieces/add-charging-stations/AddChargingStationsDynamicProgramming.cpp
        strategies-pieces/add-charging-stations/AddChargingStationsDijkstra.cpp
        strategies-pieces/add-charging-stations/AddChargingStationsHybrid.cpp
        strategies-pieces/add-charging-stations/AddChargingStationsGreedyAndEvaluate.cpp
        strategies-pieces/initialization/ConstructiveInitialization.cpp
        strategies-pieces/balancing/BalancingStrategyProposedMethodImpl.cpp
        strategies-pieces/clustering/NearestNeighborClustering.cpp
        strategies-pieces/clustering/ShuffleAndOptimalSplitImpl.cpp
        strategies-pieces/clustering/OrderingByAngleByRandomClientAndOptimalSplit.cpp
        strategies-pieces/clustering/HierarchicalClustering.cpp
        strategies-pieces/crossover/CrossoverProposedMethodOne.cpp
        strategies-pieces/local-search/LocalSearchTwoOptCompleteImpl.cpp
        strategies-pieces/local-search/LocalSearchRvndImpl.cpp
        strategies-pieces/local-search/LocalSearchRearrangeCustomers.cpp
        strategies-pieces/local-search/LocalSearchTwoOptShortImpl.cpp
        strategies-pieces/make-feasible/MakeFeasibleProposedMethodImpl.cpp
        strategies-pieces/mutation/MutationHeuristicSwapImpl.cpp
        strategies-pieces/mutation/MutationHeuristicMoveImpl.cpp
        strategies-pieces/mutation/MutationNaiveSwapImpl.cpp
        strategies-pieces/mutation/MutationNaiveMoveImpl.cpp
        strategies-pieces/mutation/with-charging-stations/MutationHeuristicRemoveCS.cpp
        strategies-pieces/mutation/with-charging-stations/MutationHeuristicAddCS.cpp
        strategies-pieces/selection/SelectionProposedMethodImpl.cpp
        strategies-pieces/selection/SelectionElitismImpl.cpp
        brkga/decoders/sampleDecoder/SampleDecoder.cpp
        brkga/decoders/DpDecoder.cpp
        brkga/decoders/OptimalSplitDecoder.cpp
        brkga/decoders/SimpleDecoder.cpp
        brkga/BrkgaEvrp.cpp
        tests/EvrpUnitTests.cpp
)
target_compile_definitions(evrp_tests PRIVATE EVRP_TEST_MAIN)
add_test(NAME evrp_unit_tests COMMAND evrp_tests WORKING_DIRECTORY ${CMAKE_SOURCE_DIR})

target_include_directories(MasterDegree PRIVATE ${BRKGAAPI_INCLUDE_DIR})
target_include_directories(evrp_tests PRIVATE ${BRKGAAPI_INCLUDE_DIR})
