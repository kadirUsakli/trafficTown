/*
 * TrafficController.cpp
 *
 *  Created on: Oct 7, 2026
 *      Author: Abdulkadir Uşakli
 */

#include "TrafficController.h"

int SignalObservation::getNextPhase() const {
	if(phasenum <= 1) return phase;
	return (phase + 1) % phasenum;
}

bool SignalObservation::isArmInPhase(int side, int phaseindex) const {
	if(side < 0 || side > 3 || phaseindex < 0 || phaseindex >= phasenum) return false;
	return (phasearms[phaseindex] & (1 << side)) != 0;
}

TrafficController::TrafficController() {
}

TrafficController::~TrafficController() {
}

void TrafficController::reset() {
}
