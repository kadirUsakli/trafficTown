/*
 * FixedTimeController.cpp
 *
 *  Created on: Oct 7, 2026
 *      Author: Abdulkadir Uşakli
 */

#include "FixedTimeController.h"

FixedTimeController::FixedTimeController(float greentime) {
	greentimes.assign(1, greentime);
}

FixedTimeController::~FixedTimeController() {
}

int FixedTimeController::decide(const SignalObservation& observation) {
	if(observation.state != SignalObservation::STATE_GREEN) return observation.phase;
	if(observation.phasetime + 0.001f >= getGreenTime(observation.phase)) return observation.getNextPhase();
	return observation.phase;
}

void FixedTimeController::setGreenTimes(const std::vector<float>& greentimes) {
	if(greentimes.empty()) return;
	this->greentimes = greentimes;
}

float FixedTimeController::getGreenTime(int phase) const {
	if(phase < 0 || phase >= (int)greentimes.size()) return greentimes.back();
	return greentimes[phase];
}
