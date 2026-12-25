/*
 * ComparisonManager.h
 *
 *  Created on: Nov 20, 2026
 *      Author: Hasan Cem Eren
 */

#ifndef COMPARISONMANAGER_H_
#define COMPARISONMANAGER_H_

#include "RoadNetwork.h"
#include "TrafficScenario.h"
#include "TrafficController.h"
#include "Statistics.h"
#include "CsvWriter.h"
#include <string>
#include <vector>

struct ComparisonRow {
	std::string name;
	Summary wait;
	Summary travel;
	int finished = 0;
	int collisions = 0;
	int conflictinggreens = 0;
	std::vector<double> waits;
};

class ComparisonManager {
public:
	static std::vector<ComparisonRow> compare(const RoadNetwork& network, const ScenarioConfig& config, const std::vector<TrafficController*>& controllers, const std::vector<std::string>& names, int runs);
	static CsvWriter toCsv(const std::vector<ComparisonRow>& rows);
};

#endif /* COMPARISONMANAGER_H_ */
