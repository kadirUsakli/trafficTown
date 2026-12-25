/*
 * ScenarioSet.h
 *
 *  Created on: Nov 12, 2026
 *      Author: Abdulkadir Uşakli
 */

#ifndef SCENARIOSET_H_
#define SCENARIOSET_H_

#include "RoadNetwork.h"
#include "DemandProfile.h"
#include "TrafficScenario.h"
#include <string>
#include <vector>

struct ScenarioSpec {
	std::string name;
	int demo = RoadNetwork::DEMO_SINGLE;
	std::string profile;
	float starttime = 8.0f * 3600.0f;
	float duration = 300.0f;
	unsigned int firstseed = 1;
	unsigned int lastseed = 1;
	bool test = false;
};

class ScenarioSet {
public:
	ScenarioSet();
	virtual ~ScenarioSet();

	bool loadFromJson(const std::string& text, std::string* error = nullptr);

	int getSpecNum() const;
	const ScenarioSpec& getSpec(int index) const;
	std::vector<ScenarioSpec> getSpecs(bool test) const;

	static bool build(const ScenarioSpec& spec, const DemandProfileSet& profiles, unsigned int seed, RoadNetwork& network, TrafficScenario& scenario);

private:
	std::vector<ScenarioSpec> specs;
};

#endif /* SCENARIOSET_H_ */
