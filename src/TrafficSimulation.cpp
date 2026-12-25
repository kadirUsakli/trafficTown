/*
 * TrafficSimulation.cpp
 *
 *  Created on: Oct 7, 2026
 *      Author: Hasan Cem Eren
 */

#include "TrafficSimulation.h"
#include <algorithm>
#include <cmath>
#include <map>

TrafficSimulation::TrafficSimulation() {
	validtripnum = 0;
	controller = nullptr;
}

TrafficSimulation::~TrafficSimulation() {
}

bool TrafficSimulation::setup(const RoadNetwork& network, const TrafficScenario& scenario, TrafficController* controller) {
	this->network = network;
	this->network.build();
	this->controller = controller;
	trips = scenario.getTrips();
	std::stable_sort(trips.begin(), trips.end(), [](const Trip& a, const Trip& b) {
		return a.departtime < b.departtime;
	});
	routes.clear();
	nextintersectionlegs.clear();
	triproutes.assign(trips.size(), -1);
	validtripnum = 0;
	std::map<std::pair<int, int>, int> routecache;
	for(int i = 0; i < (int)trips.size(); i++) {
		std::pair<int, int> key(trips[i].origin, trips[i].destination);
		auto found = routecache.find(key);
		if(found == routecache.end()) {
			std::vector<RouteLeg> legs;
			int route = -1;
			if(this->network.findRoute(key.first, key.second, legs)) {
				route = routes.size();
				routes.push_back(legs);
				std::vector<int> nextlegs(legs.size(), -1);
				int next = -1;
				for(int l = legs.size() - 1; l >= 0; l--) {
					if(this->network.isIntersection(legs[l].cell)) next = l;
					nextlegs[l] = next;
				}
				nextintersectionlegs.push_back(nextlegs);
			}
			found = routecache.insert(std::make_pair(key, route)).first;
		}
		triproutes[i] = found->second;
		if(found->second >= 0) validtripnum++;
	}
	return reset();
}

bool TrafficSimulation::reset() {
	state = SimState();
	signalofcell.assign(this->network.getCellNum(), -1);
	intersectionofcell.assign(this->network.getCellNum(), -1);
	phasearms.clear();
	for(int cell : this->network.getIntersections()) {
		if(!this->network.isSignalized(cell)) continue;
		int northsouth = 0;
		int eastwest = 0;
		for(int side = 0; side < 4; side++) {
			if(!this->network.hasInflow(cell, side)) continue;
			if(side % 2 == 0) northsouth |= 1 << side;
			else eastwest |= 1 << side;
		}
		std::vector<int> masks;
		if(northsouth) masks.push_back(northsouth);
		if(eastwest) masks.push_back(eastwest);
		if(masks.empty()) continue;
		Signal signal;
		signal.cell = cell;
		signal.phase = 0;
		signal.target = 0;
		signal.state = SignalObservation::STATE_GREEN;
		signal.timer = 0;
		signalofcell[cell] = state.signals.size();
		state.signals.push_back(signal);
		phasearms.push_back(masks);
	}
	state.pedestrianrandom.seed(trips.size() * 7919 + 17);
	for(int cell = 0; cell < this->network.getCellNum(); cell++) {
		if(!this->network.isCrossing(cell)) continue;
		int arms = 0;
		for(int side = 0; side < 4; side++) {
			if(this->network.hasInflow(cell, side)) arms |= 1 << side;
		}
		Signal signal;
		signal.cell = cell;
		signal.crossing = true;
		signal.state = SignalObservation::STATE_GREEN;
		signal.nextpedestrian = -std::log(1.0f - state.pedestrianrandom.uniform()) / pedestrianrate;
		signalofcell[cell] = state.signals.size();
		state.signals.push_back(signal);
		phasearms.push_back({arms, 0});
	}
	state.cellwait.assign(this->network.getCellNum(), 0.0f);
	for(int cell : this->network.getIntersections()) {
		IntersectionStats stats;
		stats.cell = cell;
		stats.signalized = signalofcell[cell] >= 0;
		intersectionofcell[cell] = state.intersections.size();
		state.intersections.push_back(stats);
	}
	occupancy.assign(this->network.getCellNum(), std::vector<Occupant>());
	entries.clear();
	entryof.clear();
	state.status = validtripnum > 0 ? STATUS_RUNNING : STATUS_INVALID;
	if(controller) controller->reset();
	return state.status == STATUS_RUNNING;
}

void TrafficSimulation::step() {
	if(state.status != STATUS_RUNNING) return;
	for(Vehicle& vehicle : state.vehicles) {
		vehicle.prevleg = vehicle.leg;
		vehicle.prevx = vehicle.x;
	}
	buildLaneIndex();
	updateSignals();
	updatePedestrians();
	sampleQueues();
	float dt = timestep / substeps;
	for(int k = 0; k < substeps; k++) substep(dt);
	state.stepcount++;
	state.time = state.stepcount * timestep;
	checkEnd();
}

void TrafficSimulation::substep(float dt) {
	releaseTrips();
	buildLaneIndex();
	insertVehicles();
	accumulateWaits(dt);
	buildOccupancy();
	grantEntries();
	computeAccelerations();
	moveVehicles(dt);
	state.substepcount++;
	state.time = state.substepcount * dt;
	detectCollisions();
}

void TrafficSimulation::run() {
	while(state.status == STATUS_RUNNING) step();
}

void TrafficSimulation::rewind(float seconds) {
	float target = std::max(0.0f, state.time - seconds);
	reset();
	while(state.status == STATUS_RUNNING && state.time < target) step();
}

int TrafficSimulation::getStatus() const {
	return state.status;
}

bool TrafficSimulation::isRunning() const {
	return state.status == STATUS_RUNNING;
}

bool TrafficSimulation::isFinished() const {
	return state.status == STATUS_FINISHED || state.status == STATUS_TIMEOUT || state.status == STATUS_DEADLOCK;
}

float TrafficSimulation::getTime() const {
	return state.time;
}

const SimState& TrafficSimulation::getState() const {
	return state;
}

const std::vector<Trip>& TrafficSimulation::getTrips() const {
	return trips;
}

int TrafficSimulation::getValidTripNum() const {
	return validtripnum;
}

int TrafficSimulation::getSignalNum() const {
	return state.signals.size();
}

int TrafficSimulation::getSignalIndex(int cell) const {
	if(cell < 0 || cell >= (int)signalofcell.size()) return -1;
	return signalofcell[cell];
}

int TrafficSimulation::getPhaseNum(int signal) const {
	if(signal < 0 || signal >= (int)phasearms.size()) return 0;
	return phasearms[signal].size();
}

int TrafficSimulation::getPhaseArms(int signal, int phase) const {
	if(phase < 0 || phase >= getPhaseNum(signal)) return 0;
	return phasearms[signal][phase];
}

int TrafficSimulation::getLampState(int signal, int side) const {
	if(signal < 0 || signal >= (int)state.signals.size()) return LAMP_NONE;
	const Signal& current = state.signals[signal];
	if(!network.hasInflow(current.cell, side)) return LAMP_NONE;
	bool active = (getPhaseArms(signal, current.phase) & (1 << side)) != 0;
	if(!active || current.state == SignalObservation::STATE_ALLRED) return LAMP_RED;
	return current.state == SignalObservation::STATE_GREEN ? LAMP_GREEN : LAMP_YELLOW;
}

SignalObservation TrafficSimulation::observe(int signal) const {
	SignalObservation observation;
	if(signal < 0 || signal >= (int)state.signals.size()) return observation;
	const Signal& current = state.signals[signal];
	observation.signal = signal;
	observation.phase = current.phase;
	observation.phasenum = std::min(getPhaseNum(signal), SignalObservation::maxphasenum);
	for(int i = 0; i < observation.phasenum; i++) observation.phasearms[i] = phasearms[signal][i];
	observation.state = current.state;
	observation.phasetime = current.timer * timestep;
	observation.time = state.time;
	observation.mingreen = mingreen * timestep;
	observation.maxgreen = maxgreen * timestep;
	observation.changetime = (yellowtime + allredtime) * timestep;
	for(int side = 0; side < 4; side++) {
		observation.arrivals[side] = current.arrivals[side];
		if(network.hasInflow(current.cell, side)) {
			observation.queues[side] = countQueue(current.cell, side, true);
			observation.approaching[side] = countQueue(current.cell, side, false);
		}
		int exitcell = network.getNeighbor(current.cell, side);
		if(network.isConnected(current.cell, side)) observation.exitspace[side] = getFreeSpace(exitcell, RoadNetwork::opposite(side));
	}
	for(const Vehicle& vehicle : state.vehicles) {
		const std::vector<RouteLeg>& legs = routes[vehicle.route];
		bool waitinghere = vehicle.requesttime >= 0.0f && vehicle.leg + 1 < (int)legs.size() && legs[vehicle.leg + 1].cell == current.cell;
		if(waitinghere) observation.headwait = std::max(observation.headwait, state.time - vehicle.requesttime);
	}
	return observation;
}

const RouteLeg& TrafficSimulation::getLeg(const Vehicle& vehicle) const {
	return routes[vehicle.route][vehicle.leg];
}

void TrafficSimulation::getVehiclePose(const Vehicle& vehicle, float alpha, glm::vec2& position, glm::vec2& direction) const {
	const std::vector<RouteLeg>& legs = routes[vehicle.route];
	if(vehicle.prevleg < 0 || vehicle.prevleg > vehicle.leg || alpha >= 1.0f) {
		network.samplePose(legs[vehicle.leg].group, vehicle.x, position, direction);
		return;
	}
	float total = 0.0f;
	if(vehicle.prevleg == vehicle.leg) {
		total = vehicle.x - vehicle.prevx;
	} else {
		total = network.getLaneGroup(legs[vehicle.prevleg].group).length - vehicle.prevx + vehicle.x;
		for(int l = vehicle.prevleg + 1; l < vehicle.leg; l++) total += network.getLaneGroup(legs[l].group).length;
	}
	int leg = vehicle.prevleg;
	float x = vehicle.prevx + std::max(0.0f, total) * std::max(0.0f, alpha);
	while(leg < vehicle.leg) {
		float length = network.getLaneGroup(legs[leg].group).length;
		if(x <= length) break;
		x -= length;
		leg++;
	}
	network.samplePose(legs[leg].group, x, position, direction);
}

SimResults TrafficSimulation::getResults() const {
	SimResults results;
	results.status = state.status;
	results.simtime = state.time;
	results.tripnum = trips.size();
	results.arrived = state.records.size();
	int count = state.records.size();
	if(count > 0) {
		double traveltotal = 0.0;
		double waittotal = 0.0;
		for(const TripRecord& record : state.records) {
			traveltotal += record.traveltime;
			waittotal += record.waittime;
		}
		double travelmean = traveltotal / count;
		double waitmean = waittotal / count;
		double travelvariance = 0.0;
		double waitvariance = 0.0;
		for(const TripRecord& record : state.records) {
			travelvariance += (record.traveltime - travelmean) * (record.traveltime - travelmean);
			waitvariance += (record.waittime - waitmean) * (record.waittime - waitmean);
		}
		results.meantraveltime = travelmean;
		results.meanwaittime = waitmean;
		if(count > 1) {
			results.stdtraveltime = std::sqrt(travelvariance / (count - 1));
			results.stdwaittime = std::sqrt(waitvariance / (count - 1));
			results.citraveltime = 1.96f * results.stdtraveltime / std::sqrt((float)count);
			results.ciwaittime = 1.96f * results.stdwaittime / std::sqrt((float)count);
		}
	}
	results.meanqueue = state.stepcount > 0 ? state.queuesum / state.stepcount : 0.0f;
	results.maxqueue = state.maxqueue;
	results.collisions = state.collisions;
	results.conflictinggreens = state.conflictinggreens;
	results.rejectedrequests = state.rejectedrequests;
	results.forcedswitches = state.forcedswitches;
	results.spillbackblocks = state.spillbackblocks;
	results.pedestriansserved = state.pedestriansserved;
	results.meanpedestrianwait = state.pedestriansserved > 0 ? state.pedestrianwaitsum / state.pedestriansserved : 0.0f;
	results.pedestrianconflicts = state.pedestrianconflicts;
	results.blockedtime = state.blockedtime;
	for(const IntersectionStats& stats : state.intersections) {
		IntersectionResult result;
		result.x = network.getCellX(stats.cell);
		result.z = network.getCellZ(stats.cell);
		result.signalized = stats.signalized;
		result.meanqueue = state.stepcount > 0 ? stats.queuesum / state.stepcount : 0.0f;
		result.maxqueue = stats.maxqueue;
		result.passed = stats.passed;
		result.meanwait = stats.passed > 0 ? stats.waitsum / stats.passed : 0.0f;
		result.collisions = stats.collisions;
		results.intersections.push_back(result);
	}
	return results;
}

int TrafficSimulation::laneKey(int cell, int inside) const {
	return cell * 5 + inside;
}

void TrafficSimulation::releaseTrips() {
	while(state.nexttrip < (int)trips.size() && trips[state.nexttrip].departtime <= state.time + 0.0001f) {
		if(triproutes[state.nexttrip] >= 0) state.pending.push_back(state.nexttrip);
		state.nexttrip++;
	}
}

void TrafficSimulation::buildLaneIndex() {
	entries.clear();
	entryof.assign(state.vehicles.size(), -1);
	for(int i = 0; i < (int)state.vehicles.size(); i++) {
		const RouteLeg& leg = getLeg(state.vehicles[i]);
		LaneEntry entry;
		entry.key = laneKey(leg.cell, leg.inside);
		entry.x = state.vehicles[i].x;
		entry.vehicle = i;
		entries.push_back(entry);
	}
	std::sort(entries.begin(), entries.end(), [](const LaneEntry& a, const LaneEntry& b) {
		if(a.key != b.key) return a.key < b.key;
		if(a.x != b.x) return a.x < b.x;
		return a.vehicle < b.vehicle;
	});
	for(int i = 0; i < (int)entries.size(); i++) entryof[entries[i].vehicle] = i;
}

void TrafficSimulation::insertVehicles() {
	if(state.pending.empty()) return;
	std::vector<int> blockedorigins;
	std::vector<int> remaining;
	bool inserted = false;
	for(int tripindex : state.pending) {
		const Trip& trip = trips[tripindex];
		if(std::find(blockedorigins.begin(), blockedorigins.end(), trip.origin) != blockedorigins.end()) {
			remaining.push_back(tripindex);
			continue;
		}
		blockedorigins.push_back(trip.origin);
		int route = triproutes[tripindex];
		if(!canInsert(route)) {
			remaining.push_back(tripindex);
			continue;
		}
		const RouteLeg& leg = routes[route][0];
		Vehicle vehicle;
		vehicle.id = state.nextvehicleid++;
		vehicle.trip = tripindex;
		vehicle.route = route;
		vehicle.leg = 0;
		vehicle.x = leg.startx;
		vehicle.desiredspeed = desiredspeed * trip.speedfactor;
		vehicle.speed = vehicle.desiredspeed * 0.5f;
		vehicle.waittime = std::max(0.0f, state.time - trip.departtime);
		vehicle.prevleg = 0;
		vehicle.prevx = vehicle.x;
		enterLeg(vehicle, -1);
		state.vehicles.push_back(vehicle);
		inserted = true;
	}
	state.pending = remaining;
	if(inserted) buildLaneIndex();
}

bool TrafficSimulation::canInsert(int route) const {
	const RouteLeg& leg = routes[route][0];
	int key = laneKey(leg.cell, leg.inside);
	float x = leg.startx;
	float length = vehiclelength;
	int first = findFirstEntry(key);
	if(first >= 0) {
		for(int i = first; i < (int)entries.size() && entries[i].key == key; i++) {
			float dx = entries[i].x - x;
			if(dx >= 0.0f) {
				if(dx < length + mingap) return false;
			} else {
				const Vehicle& follower = state.vehicles[entries[i].vehicle];
				if(-dx - length < mingap + follower.speed * headway) return false;
			}
		}
	}
	for(const Vehicle& vehicle : state.vehicles) {
		const std::vector<RouteLeg>& legs = routes[vehicle.route];
		if(vehicle.leg + 1 >= (int)legs.size()) continue;
		const RouteLeg& next = legs[vehicle.leg + 1];
		if(laneKey(next.cell, next.inside) != key) continue;
		float lanelength = network.getLaneGroup(legs[vehicle.leg].group).length;
		float distance = lanelength - vehicle.x + x - length;
		if(distance < mingap + vehicle.speed * headway) return false;
	}
	return true;
}

void TrafficSimulation::sampleQueues() {
	int total = 0;
	int maxarm = 0;
	for(IntersectionStats& stats : state.intersections) {
		int intersectiontotal = 0;
		for(int side = 0; side < 4; side++) {
			if(!network.isConnected(stats.cell, side)) continue;
			int queue = countQueue(stats.cell, side);
			intersectiontotal += queue;
			stats.maxqueue = std::max(stats.maxqueue, queue);
			maxarm = std::max(maxarm, queue);
		}
		stats.queuesum += intersectiontotal;
		if(intersectiontotal > 0 && state.time - stats.lastprogresstime >= stalltime) state.blockedtime += timestep;
		total += intersectiontotal;
		if(intersectiontotal == 0) stats.lastprogresstime = state.time;
	}
	state.currentqueue = total;
	state.queuesum += total;
	state.maxqueue = std::max(state.maxqueue, maxarm);
}

void TrafficSimulation::accumulateWaits(float dt) {
	for(Vehicle& vehicle : state.vehicles) {
		if(vehicle.speed >= haltspeed) continue;
		vehicle.waittime += dt;
		state.cellwait[getLeg(vehicle).cell] += dt;
		int next = nextintersectionlegs[vehicle.route][vehicle.leg];
		if(next < 0) continue;
		int index = intersectionofcell[routes[vehicle.route][next].cell];
		if(index >= 0) state.intersections[index].waitsum += dt;
	}
}

void TrafficSimulation::updateSignals() {
	for(int i = 0; i < (int)state.signals.size(); i++) {
		Signal& signal = state.signals[i];
		signal.timer++;
		if(signal.state == SignalObservation::STATE_GREEN) {
			int request = signal.crossing ? getCrossingRequest(i) : filterRequest(i, controller ? controller->decide(observe(i)) : signal.phase);
			if(request != signal.phase) {
				signal.state = SignalObservation::STATE_YELLOW;
				signal.target = request;
				signal.timer = 0;
			}
		} else if(signal.state == SignalObservation::STATE_YELLOW) {
			if(signal.timer >= yellowtime) {
				signal.state = SignalObservation::STATE_ALLRED;
				signal.timer = 0;
			}
		} else if(signal.timer >= allredtime) {
			signal.state = SignalObservation::STATE_GREEN;
			signal.phase = signal.target;
			signal.timer = 0;
		}
		int arms = phasearms[i][signal.phase];
		bool northsouth = arms & ((1 << RoadNetwork::SIDE_NORTH) | (1 << RoadNetwork::SIDE_SOUTH));
		bool eastwest = arms & ((1 << RoadNetwork::SIDE_EAST) | (1 << RoadNetwork::SIDE_WEST));
		if(signal.state != SignalObservation::STATE_ALLRED && northsouth && eastwest) state.conflictinggreens++;
	}
}

int TrafficSimulation::getCrossingRequest(int signal) const {
	const Signal& current = state.signals[signal];
	if(current.phase == 0) return !current.pedestrians.empty() && current.timer >= crossinggreen ? 1 : 0;
	return current.timer >= pedestriangreen ? 0 : 1;
}

void TrafficSimulation::updatePedestrians() {
	for(int i = 0; i < (int)state.signals.size(); i++) {
		Signal& signal = state.signals[i];
		if(!signal.crossing) continue;
		while(signal.nextpedestrian <= state.time) {
			signal.pedestrians.push_back(signal.nextpedestrian);
			signal.nextpedestrian += -std::log(1.0f - state.pedestrianrandom.uniform()) / pedestrianrate;
		}
		if(!isPedestrianGreen(i)) continue;
		for(float arrival : signal.pedestrians) state.pedestrianwaitsum += state.time - arrival;
		state.pedestriansserved += signal.pedestrians.size();
		signal.pedestrians.clear();
		for(const Vehicle& vehicle : state.vehicles) {
			if(getLeg(vehicle).cell == signal.cell) state.pedestrianconflicts++;
		}
	}
}

bool TrafficSimulation::isCrossingSignal(int signal) const {
	return signal >= 0 && signal < (int)state.signals.size() && state.signals[signal].crossing;
}

bool TrafficSimulation::isPedestrianGreen(int signal) const {
	if(!isCrossingSignal(signal)) return false;
	const Signal& current = state.signals[signal];
	return current.phase == 1 && current.state == SignalObservation::STATE_GREEN;
}

int TrafficSimulation::getWaitingPedestrians(int signal) const {
	if(!isCrossingSignal(signal)) return 0;
	return state.signals[signal].pedestrians.size();
}

float TrafficSimulation::getPedestrianProgress(int signal) const {
	if(!isPedestrianGreen(signal)) return 0.0f;
	return std::min(1.0f, (float)state.signals[signal].timer / pedestriangreen);
}

int TrafficSimulation::filterRequest(int signal, int request) {
	const Signal& current = state.signals[signal];
	int phasenum = getPhaseNum(signal);
	if(phasenum <= 1) return current.phase;
	if(request < 0 || request >= phasenum) {
		state.rejectedrequests++;
		request = current.phase;
	}
	if(request != current.phase && current.timer < mingreen) {
		state.rejectedrequests++;
		request = current.phase;
	}
	if(request == current.phase && current.timer >= maxgreen) {
		state.forcedswitches++;
		request = (current.phase + 1) % phasenum;
	}
	return request;
}

void TrafficSimulation::buildOccupancy() {
	for(int cell : network.getIntersections()) occupancy[cell].clear();
	for(const Signal& signal : state.signals) occupancy[signal.cell].clear();
	for(int i = 0; i < (int)state.vehicles.size(); i++) {
		const Vehicle& vehicle = state.vehicles[i];
		const std::vector<RouteLeg>& legs = routes[vehicle.route];
		int last = std::min(std::max(vehicle.leg, vehicle.grantedupto), (int)legs.size() - 1);
		for(int l = vehicle.leg; l <= last; l++) {
			if(!network.isControlled(legs[l].cell)) continue;
			Occupant occupant;
			occupant.vehicle = i;
			occupant.inside = legs[l].inside;
			occupant.outside = legs[l].outside;
			occupancy[legs[l].cell].push_back(occupant);
		}
	}
}

void TrafficSimulation::grantEntries() {
	std::vector<int> requests;
	for(int i = 0; i < (int)state.vehicles.size(); i++) {
		Vehicle& vehicle = state.vehicles[i];
		if(!needsStop(vehicle)) continue;
		float requestdistance = vehicle.speed * vehicle.speed / (2.0f * comfortdeceleration) + 0.35f;
		if(getStopGap(vehicle) > requestdistance) continue;
		int position = entryof[i];
		bool first = true;
		for(int j = position + 1; j < (int)entries.size() && entries[j].key == entries[position].key; j++) {
			const Vehicle& ahead = state.vehicles[entries[j].vehicle];
			if(ahead.leg + 1 >= (int)routes[ahead.route].size()) continue;
			if(ahead.grantedupto < ahead.leg + 1) {
				first = false;
				break;
			}
		}
		if(!first) continue;
		if(vehicle.requesttime < 0.0f) vehicle.requesttime = state.time;
		requests.push_back(i);
	}
	std::sort(requests.begin(), requests.end(), [this](int a, int b) {
		const Vehicle& first = state.vehicles[a];
		const Vehicle& second = state.vehicles[b];
		if(first.requesttime != second.requesttime) return first.requesttime < second.requesttime;
		return first.id < second.id;
	});
	for(int index : requests) tryGrant(index);
}

bool TrafficSimulation::tryGrant(int vehicleindex) {
	Vehicle& vehicle = state.vehicles[vehicleindex];
	const std::vector<RouteLeg>& legs = routes[vehicle.route];
	int first = vehicle.leg + 1;
	int last = first;
	while(last + 1 < (int)legs.size() && network.isIntersection(legs[last + 1].cell)) last++;
	if(last + 1 >= (int)legs.size()) return false;
	for(int l = first; l <= last; l++) {
		const RouteLeg& leg = legs[l];
		int signal = signalofcell[leg.cell];
		if(signal >= 0 && !isGreen(signal, leg.inside)) return false;
		for(const Occupant& occupant : occupancy[leg.cell]) {
			if(occupant.vehicle == vehicleindex) continue;
			if(network.isConflicting(leg.inside, leg.outside, occupant.inside, occupant.outside)) return false;
		}
	}
	const RouteLeg& lastleg = legs[last];
	const RouteLeg& exitleg = legs[last + 1];
	int samecount = 0;
	for(const Occupant& occupant : occupancy[lastleg.cell]) {
		if(occupant.vehicle != vehicleindex && occupant.outside == lastleg.outside) samecount++;
	}
	float freespace = getFreeSpace(exitleg.cell, exitleg.inside);
	if(freespace < (samecount + 1) * (vehiclelength + mingap)) {
		if(!vehicle.exitblocked) {
			vehicle.exitblocked = true;
			state.spillbackblocks++;
		}
		return false;
	}
	vehicle.exitblocked = false;
	vehicle.grantedupto = last;
	vehicle.requesttime = -1.0f;
	for(int l = first; l <= last; l++) {
		Occupant occupant;
		occupant.vehicle = vehicleindex;
		occupant.inside = legs[l].inside;
		occupant.outside = legs[l].outside;
		occupancy[legs[l].cell].push_back(occupant);
	}
	return true;
}

void TrafficSimulation::computeAccelerations() {
	int count = state.vehicles.size();
	accelerations.assign(count, 0.0f);
	leadgaps.assign(count, 1000000.0f);
	float length = vehiclelength;
	for(int i = 0; i < count; i++) {
		const Vehicle& vehicle = state.vehicles[i];
		const std::vector<RouteLeg>& legs = routes[vehicle.route];
		float lanelength = network.getLaneGroup(legs[vehicle.leg].group).length;
		float gap = 1000000.0f;
		float leadspeed = 0.0f;
		int position = entryof[i];
		if(position + 1 < (int)entries.size() && entries[position + 1].key == entries[position].key) {
			gap = entries[position + 1].x - vehicle.x - length;
			leadspeed = state.vehicles[entries[position + 1].vehicle].speed;
		} else {
			float distance = lanelength - vehicle.x;
			for(int l = vehicle.leg + 1; l < (int)legs.size() && distance < lookahead; l++) {
				int first = findFirstEntry(laneKey(legs[l].cell, legs[l].inside));
				if(first >= 0) {
					gap = distance + entries[first].x - length;
					leadspeed = state.vehicles[entries[first].vehicle].speed;
					break;
				}
				distance += network.getLaneGroup(legs[l].group).length;
			}
		}
		float acceleration = computeIdm(vehicle.speed, vehicle.desiredspeed, gap, leadspeed);
		if(needsStop(vehicle)) {
			float stopgap = getStopGap(vehicle);
			acceleration = std::min(acceleration, computeIdm(vehicle.speed, vehicle.desiredspeed, stopgap, 0.0f));
			gap = std::min(gap, stopgap);
		}
		accelerations[i] = acceleration;
		leadgaps[i] = gap;
	}
}

void TrafficSimulation::moveVehicles(float dt) {
	std::vector<bool> arrived(state.vehicles.size(), false);
	bool anyarrived = false;
	for(int i = 0; i < (int)state.vehicles.size(); i++) {
		Vehicle& vehicle = state.vehicles[i];
		const std::vector<RouteLeg>& legs = routes[vehicle.route];
		float limit = std::max(0.0f, leadgaps[i] - hardgap);
		float newspeed = std::max(0.0f, vehicle.speed + accelerations[i] * dt);
		newspeed = std::min(newspeed, std::sqrt(2.0f * maxdeceleration * limit));
		float displacement = std::max(0.0f, (vehicle.speed + newspeed) * 0.5f * dt);
		if(displacement > limit) {
			displacement = limit;
			newspeed = std::min(newspeed, limit / dt);
		}
		vehicle.speed = newspeed;
		vehicle.x += displacement;
		while(true) {
			const RouteLeg& leg = legs[vehicle.leg];
			if(vehicle.leg == (int)legs.size() - 1) {
				if(vehicle.x >= leg.endx) {
					arrived[i] = true;
					anyarrived = true;
				}
				break;
			}
			float lanelength = network.getLaneGroup(leg.group).length;
			if(vehicle.x < lanelength) break;
			vehicle.x -= lanelength;
			vehicle.leg++;
			enterLeg(vehicle, vehicle.leg - 1);
		}
	}
	if(!anyarrived) return;
	float arrivaltime = state.time + dt;
	std::vector<Vehicle> remaining;
	remaining.reserve(state.vehicles.size());
	for(int i = 0; i < (int)state.vehicles.size(); i++) {
		if(!arrived[i]) {
			remaining.push_back(state.vehicles[i]);
			continue;
		}
		const Vehicle& vehicle = state.vehicles[i];
		TripRecord record;
		record.traveltime = arrivaltime - trips[vehicle.trip].departtime;
		record.waittime = vehicle.waittime;
		state.records.push_back(record);
	}
	state.vehicles.swap(remaining);
}

void TrafficSimulation::enterLeg(Vehicle& vehicle, int previousleg) {
	const std::vector<RouteLeg>& legs = routes[vehicle.route];
	const RouteLeg& leg = legs[vehicle.leg];
	int index = intersectionofcell[leg.cell];
	if(index >= 0) {
		state.intersections[index].passed++;
		state.intersections[index].lastprogresstime = state.time;
	}
	bool fromintersection = previousleg < 0 || network.isIntersection(legs[previousleg].cell);
	if(!fromintersection) return;
	int next = nextintersectionlegs[vehicle.route][vehicle.leg];
	if(next < 0) return;
	int signal = signalofcell[legs[next].cell];
	if(signal >= 0 && legs[next].inside >= 0 && legs[next].inside < 4) state.signals[signal].arrivals[legs[next].inside]++;
}

void TrafficSimulation::detectCollisions() {
	std::vector<glm::vec2> positions(state.vehicles.size());
	glm::vec2 direction;
	for(int i = 0; i < (int)state.vehicles.size(); i++) network.samplePose(getLeg(state.vehicles[i]).group, state.vehicles[i].x, positions[i], direction);
	for(int i = 0; i < (int)positions.size(); i++) {
		for(int j = i + 1; j < (int)positions.size(); j++) {
			if(glm::length(positions[i] - positions[j]) >= collisiondistance) continue;
			std::pair<int, int> pair(std::min(state.vehicles[i].id, state.vehicles[j].id), std::max(state.vehicles[i].id, state.vehicles[j].id));
			if(!state.collisionpairs.insert(pair).second) continue;
			state.collisions++;
			int index = intersectionofcell[getLeg(state.vehicles[i]).cell];
			if(index >= 0) state.intersections[index].collisions++;
		}
	}
}

void TrafficSimulation::checkEnd() {
	bool stalled = false;
	for(const IntersectionStats& stats : state.intersections) stalled = stalled || state.time - stats.lastprogresstime >= deadlocktime;
	if(state.nexttrip >= (int)trips.size() && state.pending.empty() && state.vehicles.empty()) state.status = STATUS_FINISHED;
	else if(stalled) state.status = STATUS_DEADLOCK;
	else if(state.time >= timeout) state.status = STATUS_TIMEOUT;
}

int TrafficSimulation::findFirstEntry(int key) const {
	auto found = std::lower_bound(entries.begin(), entries.end(), key, [](const LaneEntry& entry, int value) {
		return entry.key < value;
	});
	if(found == entries.end() || found->key != key) return -1;
	return found - entries.begin();
}

float TrafficSimulation::getFreeSpace(int cell, int inside) const {
	float distance = 0.0f;
	int currentcell = cell;
	int currentinside = inside;
	for(int hop = 0; hop < 4; hop++) {
		int first = findFirstEntry(laneKey(currentcell, currentinside));
		if(first >= 0) return distance + entries[first].x - vehiclelength * 0.5f;
		int degree = network.getDegree(currentcell);
		if(degree == 1) return 1000.0f;
		if(degree != 2) return distance;
		int otherside = network.getOtherSide(currentcell, currentinside);
		int group = network.getGroup(currentcell, currentinside, otherside);
		if(group < 0) return distance;
		distance += network.getLaneGroup(group).length;
		int next = network.getNeighbor(currentcell, otherside);
		if(next < 0 || !network.isRoad(next) || network.isIntersection(next)) return distance;
		currentcell = next;
		currentinside = RoadNetwork::opposite(otherside);
	}
	return distance;
}

bool TrafficSimulation::isGreen(int signal, int side) const {
	const Signal& current = state.signals[signal];
	if(current.state != SignalObservation::STATE_GREEN) return false;
	return (getPhaseArms(signal, current.phase) & (1 << side)) != 0;
}

bool TrafficSimulation::needsStop(const Vehicle& vehicle) const {
	const std::vector<RouteLeg>& legs = routes[vehicle.route];
	if(vehicle.leg + 1 >= (int)legs.size()) return false;
	if(vehicle.grantedupto >= vehicle.leg + 1) return false;
	return network.isControlled(legs[vehicle.leg + 1].cell);
}

float TrafficSimulation::getStopGap(const Vehicle& vehicle) const {
	float lanelength = network.getLaneGroup(getLeg(vehicle).group).length;
	return lanelength - vehicle.x - vehiclelength * 0.5f - stopmargin;
}

float TrafficSimulation::computeIdm(float speed, float desiredspeed, float gap, float leadspeed) const {
	float a = maxacceleration;
	float b = comfortdeceleration;
	float deltaspeed = speed - leadspeed;
	float desiredgap = mingap + std::max(0.0f, speed * headway + speed * deltaspeed / (2.0f * std::sqrt(a * b)));
	float effectivegap = std::max(gap, 0.01f);
	float ratio = speed / std::max(desiredspeed, 0.01f);
	float interaction = desiredgap / effectivegap;
	float acceleration = a * (1.0f - ratio * ratio * ratio * ratio - interaction * interaction);
	return std::max(acceleration, -maxdeceleration);
}

int TrafficSimulation::countQueue(int cell, int side, bool halted) const {
	int queue = 0;
	int current = network.getNeighbor(cell, side);
	int towardside = RoadNetwork::opposite(side);
	for(int hop = 0; hop < metricqueuecells && current >= 0; hop++) {
		if(!network.isRoad(current) || network.isIntersection(current)) break;
		int degree = network.getDegree(current);
		int inside = RoadNetwork::SIDE_CENTER;
		int otherside = -1;
		if(degree == 2) {
			otherside = network.getOtherSide(current, towardside);
			inside = otherside;
		} else if(degree != 1) {
			break;
		}
		int key = laneKey(current, inside);
		int first = findFirstEntry(key);
		for(int i = first; first >= 0 && i < (int)entries.size() && entries[i].key == key; i++) {
			if((state.vehicles[entries[i].vehicle].speed < haltspeed) == halted) queue++;
		}
		if(degree != 2) break;
		current = network.getNeighbor(current, otherside);
		towardside = RoadNetwork::opposite(otherside);
	}
	return queue;
}
