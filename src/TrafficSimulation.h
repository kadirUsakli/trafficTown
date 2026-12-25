/*
 * TrafficSimulation.h
 *
 *  Created on: Oct 7, 2026
 *      Author: Hasan Cem Eren
 */

#ifndef TRAFFICSIMULATION_H_
#define TRAFFICSIMULATION_H_

#include "RoadNetwork.h"
#include "TrafficScenario.h"
#include "TrafficController.h"
#include <set>
#include <vector>

struct Vehicle {
	int id = 0;
	int trip = -1;
	int route = -1;
	int leg = 0;
	float x = 0.0f;
	float speed = 0.0f;
	float desiredspeed = 1.0f;
	int grantedupto = -1;
	float requesttime = -1.0f;
	float waittime = 0.0f;
	bool exitblocked = false;
	int prevleg = -1;
	float prevx = 0.0f;
};

struct Signal {
	int cell = -1;
	int phase = 0;
	int target = 0;
	int state = 0;
	int timer = 0;
	int arrivals[4] = {0, 0, 0, 0};
	bool crossing = false;
	float nextpedestrian = 0.0f;
	std::vector<float> pedestrians;
};

struct TripRecord {
	float traveltime = 0.0f;
	float waittime = 0.0f;
};

struct IntersectionStats {
	int cell = -1;
	bool signalized = false;
	double queuesum = 0.0;
	int maxqueue = 0;
	int passed = 0;
	double waitsum = 0.0;
	int collisions = 0;
	float lastprogresstime = 0.0f;
};

struct SimState {
	long long stepcount = 0;
	long long substepcount = 0;
	float time = 0.0f;
	int status = 0;
	int nexttrip = 0;
	int nextvehicleid = 0;
	std::vector<Vehicle> vehicles;
	std::vector<int> pending;
	std::vector<Signal> signals;
	std::vector<TripRecord> records;
	std::vector<IntersectionStats> intersections;
	double queuesum = 0.0;
	int currentqueue = 0;
	int maxqueue = 0;
	int collisions = 0;
	int conflictinggreens = 0;
	int rejectedrequests = 0;
	int forcedswitches = 0;
	int spillbackblocks = 0;
	std::set<std::pair<int, int>> collisionpairs;
	RandomGenerator pedestrianrandom;
	int pedestriansserved = 0;
	double pedestrianwaitsum = 0.0;
	int pedestrianconflicts = 0;
	std::vector<float> cellwait;
	double blockedtime = 0.0;
};

struct IntersectionResult {
	int x = 0;
	int z = 0;
	bool signalized = false;
	float meanqueue = 0.0f;
	int maxqueue = 0;
	int passed = 0;
	float meanwait = 0.0f;
	int collisions = 0;
};

struct SimResults {
	int status = 0;
	float simtime = 0.0f;
	int tripnum = 0;
	int arrived = 0;
	float meantraveltime = 0.0f;
	float stdtraveltime = 0.0f;
	float citraveltime = 0.0f;
	float meanwaittime = 0.0f;
	float stdwaittime = 0.0f;
	float ciwaittime = 0.0f;
	float meanqueue = 0.0f;
	int maxqueue = 0;
	int collisions = 0;
	int conflictinggreens = 0;
	int rejectedrequests = 0;
	int forcedswitches = 0;
	int spillbackblocks = 0;
	int pedestriansserved = 0;
	float meanpedestrianwait = 0.0f;
	int pedestrianconflicts = 0;
	float blockedtime = 0.0f;
	std::vector<IntersectionResult> intersections;
};

class TrafficSimulation {
public:
	enum {
		STATUS_EMPTY,
		STATUS_RUNNING,
		STATUS_FINISHED,
		STATUS_TIMEOUT,
		STATUS_DEADLOCK,
		STATUS_INVALID
	};

	enum {
		LAMP_RED,
		LAMP_YELLOW,
		LAMP_GREEN,
		LAMP_NONE
	};

	static constexpr float timestep = 1.0f;
	static constexpr int substeps = 10;
	static constexpr float vehiclelength = 0.44f;
	static constexpr float mingap = 0.1f;
	static constexpr float hardgap = 0.02f;
	static constexpr float headway = 0.8f;
	static constexpr float maxacceleration = 1.2f;
	static constexpr float comfortdeceleration = 2.0f;
	static constexpr float maxdeceleration = 6.0f;
	static constexpr float desiredspeed = 1.4f;
	static constexpr float haltspeed = 0.1f;
	static constexpr float stopmargin = 0.03f;
	static constexpr float lookahead = 3.0f;
	static constexpr float collisiondistance = 0.2f;
	static constexpr int mingreen = 5;
	static constexpr int maxgreen = 60;
	static constexpr int yellowtime = 3;
	static constexpr int allredtime = 1;
	static constexpr int metricqueuecells = 12;
	static constexpr float timeout = 3600.0f;
	static constexpr float deadlocktime = 90.0f;
	static constexpr float stalltime = 5.0f;
	static constexpr float pedestrianrate = 1.0f / 40.0f;
	static constexpr int crossinggreen = 20;
	static constexpr int pedestriangreen = 8;

	TrafficSimulation();
	virtual ~TrafficSimulation();

	bool setup(const RoadNetwork& network, const TrafficScenario& scenario, TrafficController* controller);
	bool reset();
	void step();
	void run();
	void rewind(float seconds);

	int getStatus() const;
	bool isRunning() const;
	bool isFinished() const;
	float getTime() const;

	const SimState& getState() const;
	const std::vector<Trip>& getTrips() const;
	int getValidTripNum() const;

	int getSignalNum() const;
	int getSignalIndex(int cell) const;
	int getPhaseNum(int signal) const;
	int getPhaseArms(int signal, int phase) const;
	int getLampState(int signal, int side) const;
	SignalObservation observe(int signal) const;
	bool isCrossingSignal(int signal) const;
	bool isPedestrianGreen(int signal) const;
	int getWaitingPedestrians(int signal) const;
	float getPedestrianProgress(int signal) const;

	const RouteLeg& getLeg(const Vehicle& vehicle) const;
	void getVehiclePose(const Vehicle& vehicle, float alpha, glm::vec2& position, glm::vec2& direction) const;
	SimResults getResults() const;

private:
	struct LaneEntry {
		int key;
		float x;
		int vehicle;
	};

	struct Occupant {
		int vehicle;
		int inside;
		int outside;
	};

	int laneKey(int cell, int inside) const;
	void substep(float dt);
	void releaseTrips();
	void buildLaneIndex();
	void insertVehicles();
	bool canInsert(int route) const;
	void sampleQueues();
	void accumulateWaits(float dt);
	void updateSignals();
	int filterRequest(int signal, int request);
	int getCrossingRequest(int signal) const;
	void updatePedestrians();
	void buildOccupancy();
	void grantEntries();
	bool tryGrant(int vehicleindex);
	void computeAccelerations();
	void moveVehicles(float dt);
	void enterLeg(Vehicle& vehicle, int previousleg);
	void detectCollisions();
	void checkEnd();
	int findFirstEntry(int key) const;
	float getFreeSpace(int cell, int inside) const;
	bool isGreen(int signal, int side) const;
	bool needsStop(const Vehicle& vehicle) const;
	float getStopGap(const Vehicle& vehicle) const;
	float computeIdm(float speed, float desiredspeed, float gap, float leadspeed) const;
	int countQueue(int cell, int side, bool halted = true) const;

	RoadNetwork network;
	std::vector<Trip> trips;
	std::vector<std::vector<RouteLeg>> routes;
	std::vector<std::vector<int>> nextintersectionlegs;
	std::vector<int> triproutes;
	int validtripnum;
	TrafficController* controller;
	SimState state;
	std::vector<int> signalofcell;
	std::vector<int> intersectionofcell;
	std::vector<std::vector<int>> phasearms;
	std::vector<LaneEntry> entries;
	std::vector<int> entryof;
	std::vector<std::vector<Occupant>> occupancy;
	std::vector<float> accelerations;
	std::vector<float> leadgaps;
};

#endif /* TRAFFICSIMULATION_H_ */
