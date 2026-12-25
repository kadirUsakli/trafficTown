/*
 * HistoryManager.h
 *
 *  Created on: Nov 20, 2026
 *      Author: Semih Arda Pirlioğlu
 */

#ifndef HISTORYMANAGER_H_
#define HISTORYMANAGER_H_

#include "gDatabase.h"
#include "RoadNetwork.h"
#include "TrafficScenario.h"
#include "TrafficSimulation.h"
#include <string>
#include <vector>

struct HistoryRecord {
	int id = 0;
	std::string created;
	std::string map;
	unsigned int seed = 1;
	std::string profile;
	float starttime = 0.0f;
	float duration = 0.0f;
	int controller = 0;
	int status = 0;
	float meanwait = 0.0f;
	float meantravel = 0.0f;
	int arrived = 0;
	int tripnum = 0;
};

class HistoryManager {
public:
	HistoryManager();
	virtual ~HistoryManager();

	bool open(const std::string& filename);
	bool isReady() const;
	const std::string& getError() const;

	bool save(const RoadNetwork& network, const ScenarioConfig& config, int controller, const SimResults& results);
	std::vector<HistoryRecord> getRecent(int count);

private:
	bool check(const std::string& query, const std::string& expected);
	static std::string quote(const std::string& text);
	static float parseFloat(const std::string& text);

	gDatabase database;
	bool ready;
	std::string error;
};

#endif /* HISTORYMANAGER_H_ */
