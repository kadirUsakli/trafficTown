/*
 * WebsterController.cpp
 *
 *  Created on: Oct 21, 2026
 *      Author: Abdulkadir Uşakli
 */

#include "WebsterController.h"
#include <algorithm>

static const float saturationflow = 0.55f;
static const float updateinterval = 60.0f;
static const float mincycle = 30.0f;
static const float maxcycle = 120.0f;
static const float initialgreen = 20.0f;
static const float smoothing = 0.5f;

WebsterController::WebsterController() {
}

WebsterController::~WebsterController() {
}

void WebsterController::reset() {
	plans.clear();
}

int WebsterController::decide(const SignalObservation& observation) {
	auto found = plans.find(observation.signal);
	if(found == plans.end()) {
		WebsterPlan plan;
		plan.lastupdate = observation.time;
		for(int side = 0; side < 4; side++) plan.lastarrivals[side] = observation.arrivals[side];
		for(int phase = 0; phase < SignalObservation::maxphasenum; phase++) plan.greens[phase] = initialgreen;
		plan.losttime = observation.phasenum * observation.changetime;
		found = plans.insert(std::make_pair(observation.signal, plan)).first;
	}
	WebsterPlan& plan = found->second;
	if(observation.time - plan.lastupdate >= updateinterval) updatePlan(plan, observation);
	if(observation.state != SignalObservation::STATE_GREEN) return observation.phase;
	if(observation.phasetime + 0.001f >= plan.greens[observation.phase]) return observation.getNextPhase();
	return observation.phase;
}

const WebsterPlan* WebsterController::getPlan(int signal) const {
	auto found = plans.find(signal);
	if(found == plans.end()) return nullptr;
	return &found->second;
}

void WebsterController::updatePlan(WebsterPlan& plan, const SignalObservation& observation) {
	float elapsed = std::max(1.0f, observation.time - plan.lastupdate);
	for(int side = 0; side < 4; side++) {
		float measured = (observation.arrivals[side] - plan.lastarrivals[side]) / elapsed;
		plan.flows[side] = plan.hasflows ? smoothing * measured + (1.0f - smoothing) * plan.flows[side] : measured;
		plan.lastarrivals[side] = observation.arrivals[side];
	}
	plan.hasflows = true;
	plan.lastupdate = observation.time;
	plan.updates++;
	plan.losttime = observation.phasenum * observation.changetime;
	plan.totalratio = 0.0f;
	for(int phase = 0; phase < observation.phasenum; phase++) {
		float maxflow = 0.0f;
		for(int side = 0; side < 4; side++) {
			if(observation.isArmInPhase(side, phase)) maxflow = std::max(maxflow, plan.flows[side]);
		}
		plan.flowratios[phase] = maxflow / saturationflow;
		plan.totalratio += plan.flowratios[phase];
	}
	plan.cycle = maxcycle;
	if(plan.totalratio < 0.95f) plan.cycle = std::min(std::max((1.5f * plan.losttime + 5.0f) / (1.0f - plan.totalratio), mincycle), maxcycle);
	float effective = std::max(0.0f, plan.cycle - plan.losttime);
	for(int phase = 0; phase < observation.phasenum; phase++) {
		float green = plan.totalratio > 0.01f ? effective * plan.flowratios[phase] / plan.totalratio : effective / std::max(1, observation.phasenum);
		plan.greens[phase] = std::min(std::max(green, observation.mingreen), observation.maxgreen);
	}
}
