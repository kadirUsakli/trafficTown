/*
 * TrafficScenario.cpp
 *
 *  Created on: Oct 7, 2026
 *      Author: Hasan Cem Eren
 */

#include "TrafficScenario.h"
#include <algorithm>
#include <cmath>

TrafficScenario::TrafficScenario() {
}

TrafficScenario::~TrafficScenario() {
}

bool TrafficScenario::generate(const RoadNetwork& network, const ScenarioConfig& config) {
	trips.clear();
	std::vector<int> usable;
	for(int i = 0; i < (int)network.getSources().size(); i++) {
		if(!network.getReachableSinks(i).empty()) usable.push_back(i);
	}
	if(usable.empty()) return false;
	float maxrate = config.profile.getMaxRate(config.starttime, config.duration) * config.demandscale;
	if(maxrate <= 0.0f) return true;
	RandomGenerator random;
	random.seed(config.seed);
	float time = 0.0f;
	while((int)trips.size() < config.maxvehicles) {
		time += -std::log(1.0f - random.uniform()) / maxrate;
		if(time >= config.duration) break;
		float rate = config.profile.getRate(config.starttime + time) * config.demandscale;
		if(random.uniform() * maxrate > rate) continue;
		int sourceindex = pick(random, usable);
		int destination = pick(random, network.getReachableSinks(sourceindex));
		Trip trip;
		trip.departtime = time;
		trip.origin = network.getSources()[sourceindex];
		trip.destination = destination;
		trip.speedfactor = random.uniform(0.85f, 1.15f);
		trip.variant = random.range(1024);
		trips.push_back(trip);
	}
	return true;
}

void TrafficScenario::setTrips(const std::vector<Trip>& trips) {
	this->trips = trips;
}

const std::vector<Trip>& TrafficScenario::getTrips() const {
	return trips;
}

int TrafficScenario::getTripNum() const {
	return trips.size();
}

int TrafficScenario::pick(RandomGenerator& random, const std::vector<int>& candidates) {
	return candidates[std::min((int)(random.uniform() * candidates.size()), (int)candidates.size() - 1)];
}
