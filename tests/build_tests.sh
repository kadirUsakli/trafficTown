#!/bin/sh
cd "$(dirname "$0")/.."
WINCLANG="$(pwd)/../../zbin/glistzbin-win64/clang64/bin"
if [ "$OS" = "Windows_NT" ]; then export PATH="$WINCLANG:$PATH"; fi
CORE="src/RoadNetwork.cpp src/TrafficScenario.cpp src/TrafficSimulation.cpp src/DemandProfile.cpp src/TrafficController.cpp src/FixedTimeController.cpp src/WebsterController.cpp src/QTable.cpp src/QLearningController.cpp src/DqnController.cpp src/ScenarioSet.cpp src/Statistics.cpp src/TrainingManager.cpp src/ComparisonManager.cpp src/CsvWriter.cpp"
FLAGS="-std=c++17 -O2 -Wall -Wno-deprecated-literal-operator -Isrc -I../../glistplugins/gipJson/libs/include -I../../GlistEngine/libs/include"
mkdir -p tests/_build
clang++ $FLAGS tests/simtests.cpp $CORE -o tests/_build/simtests || exit 1
./tests/_build/simtests
if [ "$1" = "experiments" ]; then
	clang++ $FLAGS tests/experiments.cpp $CORE -o tests/_build/experiments || exit 1
	./tests/_build/experiments tests/_build $2 $3 $4
fi
