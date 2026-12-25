/*
 * QLearningController.cpp
 *
 *  Created on: Oct 28, 2026
 *      Author: Abdulkadir Uşakli
 */

#include "QLearningController.h"
#include <algorithm>

static const float fullexitspace = 1.1f;

static int toLevel(float value, float low, float middle, float high) {
	return (value >= low) + (value >= middle) + (value >= high);
}

QLearningController::QLearningController() {
	learning = true;
	neighborinfo = true;
	switchcost = 1.0f;
	recorder = nullptr;
}

QLearningController::~QLearningController() {
}

void QLearningController::reset() {
	lastdecisions.clear();
	if(learning) table.decayEpsilon();
}

int QLearningController::decide(const SignalObservation& observation) {
	if(observation.phasetime < observation.mingreen) return observation.phase;
	int state = encodeState(observation);
	float cost = getCost(observation);
	auto last = lastdecisions.find(observation.signal);
	if(last != lastdecisions.end()) {
		float reward = last->second.cost - cost - (last->second.action == 1 ? switchcost : 0.0f);
		if(learning) table.update(last->second.state, last->second.action, reward, state);
		if(recorder) recorder->push_back({(uint64_t)last->second.state, last->second.action, reward, (uint64_t)state});
	}
	bool exploring = learning || recorder;
	int action = exploring ? table.selectAction(state) : table.getGreedyAction(state);
	lastdecisions[observation.signal] = {state, action, cost};
	return action == 1 ? observation.getNextPhase() : observation.phase;
}

void QLearningController::setLearning(bool learning) {
	this->learning = learning;
}

void QLearningController::setNeighborInfo(bool enabled) {
	neighborinfo = enabled;
}

void QLearningController::setSwitchCost(float cost) {
	switchcost = cost;
}

bool QLearningController::usesNeighborInfo() const {
	return neighborinfo;
}

void QLearningController::setRecorder(std::vector<Transition>* recorder) {
	this->recorder = recorder;
}

QTable& QLearningController::getTable() {
	return table;
}

int QLearningController::encodeState(const SignalObservation& observation) const {
	int state = 0;
	for(int side = 0; side < 4; side++) state = state * 4 + toLevel(observation.queues[side], 1, 3, 6);
	bool northsouthgreen = observation.isArmInPhase(0, observation.phase) || observation.isArmInPhase(2, observation.phase);
	state = state * 2 + (northsouthgreen ? 0 : 1);
	state = state * 4 + toLevel(observation.phasetime, 10, 20, 40);
	state = state * 4 + toLevel(observation.headwait, 10, 30, 60);
	int approaching = 0;
	int blocked = 0;
	if(neighborinfo) {
		int waitingsides = northsouthgreen ? 1 : 0;
		int redapproach = observation.approaching[waitingsides] + observation.approaching[waitingsides + 2];
		approaching = std::min(toLevel(redapproach, 1, 3, 1000), 2);
		for(int side = 0; side < 4; side++) {
			if(observation.exitspace[side] >= 0.0f && observation.exitspace[side] < fullexitspace) blocked = 1;
		}
	}
	return (state * 3 + approaching) * 2 + blocked;
}

float QLearningController::getCost(const SignalObservation& observation) {
	float queue = 0.0f;
	for(int side = 0; side < 4; side++) queue += observation.queues[side];
	return queue + observation.headwait * 0.1f;
}
