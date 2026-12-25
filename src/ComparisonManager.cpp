/*
 * ComparisonManager.cpp
 *
 *  Created on: Nov 20, 2026
 *      Author: Hasan Cem Eren
 */

#include "ComparisonManager.h"
#include "TrafficSimulation.h"

std::vector<ComparisonRow> ComparisonManager::compare(const RoadNetwork& network, const ScenarioConfig& config, const std::vector<TrafficController*>& controllers, const std::vector<std::string>& names, int runs) {
	std::vector<ComparisonRow> rows(controllers.size());
	std::vector<std::vector<double>> travels(controllers.size());
	for(int i = 0; i < (int)controllers.size(); i++) rows[i].name = names[i];
	for(int run = 0; run < runs; run++) {
		ScenarioConfig runconfig = config;
		runconfig.seed = config.seed + run;
		TrafficScenario scenario;
		if(!scenario.generate(network, runconfig) || scenario.getTripNum() == 0) continue;
		for(int i = 0; i < (int)controllers.size(); i++) {
			TrafficSimulation simulation;
			if(!simulation.setup(network, scenario, controllers[i])) continue;
			simulation.run();
			SimResults results = simulation.getResults();
			rows[i].waits.push_back(results.meanwaittime);
			travels[i].push_back(results.meantraveltime);
			rows[i].finished += results.status == TrafficSimulation::STATUS_FINISHED;
			rows[i].collisions += results.collisions;
			rows[i].conflictinggreens += results.conflictinggreens;
		}
	}
	for(int i = 0; i < (int)rows.size(); i++) {
		rows[i].wait = Statistics::summarize(rows[i].waits);
		rows[i].travel = Statistics::summarize(travels[i]);
	}
	return rows;
}

CsvWriter ComparisonManager::toCsv(const std::vector<ComparisonRow>& rows) {
	CsvWriter csv;
	csv.addRow({"Kontrolcü", "Koşu", "Ort. bekleme (sn)", "Bekleme ss", "Bekleme %95 GA", "Ort. yolculuk (sn)", "Yolculuk ss", "Tamamlanan koşu", "Çarpışma", "Çakışan yeşil"});
	for(const ComparisonRow& row : rows) {
		csv.addRow({row.name, CsvWriter::number(row.wait.count, 0), CsvWriter::number(row.wait.mean, 2), CsvWriter::number(row.wait.sd, 2), CsvWriter::number(row.wait.ci, 2), CsvWriter::number(row.travel.mean, 2), CsvWriter::number(row.travel.sd, 2), CsvWriter::number(row.finished, 0), CsvWriter::number(row.collisions, 0), CsvWriter::number(row.conflictinggreens, 0)});
	}
	return csv;
}
