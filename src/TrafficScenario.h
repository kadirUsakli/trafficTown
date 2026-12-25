/*
 * TrafficScenario.h
 *
 *  Created on: Oct 7, 2026
 *      Author: Hasan Cem Eren
 */

#ifndef TRAFFICSCENARIO_H_
#define TRAFFICSCENARIO_H_

#include "RoadNetwork.h"
#include "DemandProfile.h"
#include "RandomGenerator.h"
#include <vector>

struct Trip {
	float departtime = 0.0f;
	int origin = -1;
	int destination = -1;
	float speedfactor = 1.0f;
	int variant = 0;
};

struct ScenarioConfig {
	unsigned int seed = 1;
	DemandProfile profile;
	float starttime = 8.0f * 3600.0f;
	float duration = 240.0f;
	float demandscale = 1.0f;
	int maxvehicles = 2000;
};

class TrafficScenario {
public:
	TrafficScenario();
	virtual ~TrafficScenario();

	bool generate(const RoadNetwork& network, const ScenarioConfig& config);
	void setTrips(const std::vector<Trip>& trips);

	const std::vector<Trip>& getTrips() const;
	int getTripNum() const;

private:
	static int pick(RandomGenerator& random, const std::vector<int>& candidates);

	std::vector<Trip> trips;
};

#endif /* TRAFFICSCENARIO_H_ */
