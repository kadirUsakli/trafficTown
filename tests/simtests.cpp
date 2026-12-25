/*
 * simtests.cpp
 *
 *  Created on: Oct 21, 2026
 *      Author: Hasan Cem Eren
 */

#include "RoadNetwork.h"
#include "DemandProfile.h"
#include "TrafficScenario.h"
#include "TrafficSimulation.h"
#include "TrafficController.h"
#include "FixedTimeController.h"
#include "WebsterController.h"
#include "QTable.h"
#include "QLearningController.h"
#include "DqnController.h"
#include "ScenarioSet.h"
#include "TrainingManager.h"
#include "ComparisonManager.h"
#include "CsvWriter.h"
#include <chrono>
#include <thread>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <algorithm>
#include <map>
#include <sstream>
#include <string>
#include <vector>

static int passed = 0;
static int failed = 0;

static void check(bool condition, const char* name, const std::string& detail = "") {
	if(condition) passed++;
	else failed++;
	std::printf("[%s] %s%s%s\n", condition ? "PASS" : "FAIL", name, detail.empty() ? "" : " - ", detail.c_str());
}

static std::string fmt(const char* format, double a = 0, double b = 0, double c = 0, double d = 0) {
	char buffer[256];
	std::snprintf(buffer, sizeof(buffer), format, a, b, c, d);
	return buffer;
}

static void drawLine(RoadNetwork& network, int x0, int z0, int x1, int z1) {
	network.connectLine(network.getCellIndex(x0, z0), network.getCellIndex(x1, z1));
}

static RoadNetwork makeCross(int size) {
	RoadNetwork network;
	network.setup(size, size);
	int middle = size / 2;
	drawLine(network, 0, middle, size - 1, middle);
	drawLine(network, middle, 0, middle, size - 1);
	network.toggleSignal(network.getCellIndex(middle, middle));
	network.build();
	return network;
}

static RoadNetwork makeDemo() {
	RoadNetwork network;
	network.createDemo(RoadNetwork::DEMO_TOWN);
	return network;
}

static std::string readText(const char* path) {
	std::ifstream file(path);
	std::stringstream text;
	text << file.rdbuf();
	return text.str();
}

static DemandProfileSet loadProfiles() {
	DemandProfileSet profiles;
	std::ifstream file("assets/files/demand_profiles.json");
	if(file) {
		std::stringstream text;
		text << file.rdbuf();
		std::string error;
		if(!profiles.loadFromJson(text.str(), &error)) std::printf("profile json error: %s\n", error.c_str());
	}
	return profiles;
}

static TrafficScenario makeMorning(const RoadNetwork& network, const DemandProfileSet& profiles, unsigned int seed, float duration = 240.0f, float demandscale = 1.0f) {
	ScenarioConfig config;
	config.profile = profiles.getProfile(profiles.findProfile("sabah"));
	config.starttime = 8 * 3600.0f;
	config.duration = duration;
	config.demandscale = demandscale;
	config.seed = seed;
	TrafficScenario scenario;
	scenario.generate(network, config);
	return scenario;
}

static std::vector<Trip> makeAsymmetricTrips(const RoadNetwork& network, float nsrate, float ewrate, float duration, unsigned int seed) {
	int size = network.getWidth();
	int middle = size / 2;
	int north = network.getCellIndex(middle, 0);
	int south = network.getCellIndex(middle, size - 1);
	int west = network.getCellIndex(0, middle);
	int east = network.getCellIndex(size - 1, middle);
	RandomGenerator random;
	random.seed(seed);
	std::vector<Trip> trips;
	float totalrate = nsrate + ewrate;
	float time = 0.0f;
	while(true) {
		time += -std::log(1.0f - random.uniform()) / totalrate;
		if(time >= duration) break;
		Trip trip;
		trip.departtime = time;
		bool northsouth = random.uniform() * totalrate < nsrate;
		bool forward = random.uniform() < 0.5f;
		if(northsouth) {
			trip.origin = forward ? north : south;
			trip.destination = forward ? south : north;
		} else {
			trip.origin = forward ? west : east;
			trip.destination = forward ? east : west;
		}
		trip.speedfactor = random.uniform(0.85f, 1.15f);
		trips.push_back(trip);
	}
	return trips;
}

class RandomPhaseController : public TrafficController {
public:
	RandomPhaseController() {
		random.seed(99);
	}
	void reset() override {
		random.seed(99);
	}
	int decide(const SignalObservation& observation) override {
		return random.range(observation.phasenum + 2) - 1;
	}
private:
	RandomGenerator random;
};

static SimResults runSimulation(const RoadNetwork& network, const TrafficScenario& scenario, TrafficController* controller, double* seconds = nullptr) {
	TrafficSimulation simulation;
	simulation.setup(network, scenario, controller);
	auto start = std::chrono::steady_clock::now();
	simulation.run();
	if(seconds) *seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
	return simulation.getResults();
}

static void printResults(const SimResults& results) {
	std::printf("arrived %d / %d, mean travel %.1f s (sd %.1f), mean wait %.1f s (sd %.1f), queue mean %.2f max %d, collisions %d, conflicting greens %d\n", results.arrived, results.tripnum, results.meantraveltime, results.stdtraveltime, results.meanwaittime, results.stdwaittime, results.meanqueue, results.maxqueue, results.collisions, results.conflictinggreens);
	for(const IntersectionResult& result : results.intersections) {
		std::printf("(%2d,%2d)        %-8s %5.2f  %4d  %6d  %7.1f s  %d\n", result.x, result.z, result.signalized ? "signal" : "priority", result.meanqueue, result.maxqueue, result.passed, result.meanwait, result.collisions);
	}
}

static void testGridModel() {
	std::printf("\n== S1 grid and world data model ==\n");
	RoadNetwork network;
	network.setup(6, 6);
	drawLine(network, 0, 2, 5, 2);
	drawLine(network, 2, 0, 2, 5);
	network.build();
	int crossing = network.getCellIndex(2, 2);
	check(!network.isRoad(network.getCellIndex(0, 0)), "empty cell reads as empty");
	check(network.isRoad(network.getCellIndex(4, 2)) && !network.isIntersection(network.getCellIndex(4, 2)), "road cell reads as road");
	check(network.isIntersection(crossing), "4-way cell is detected as intersection from neighbour count");
	network.toggleSignal(crossing);
	network.build();
	check(network.isSignalized(crossing), "signal written and read back");
	int segmentcell = network.getCellIndex(4, 2);
	network.setOneWay(segmentcell, RoadNetwork::SIDE_EAST);
	network.build();
	check(network.getOneWay(network.getCellIndex(3, 2)) == RoadNetwork::SIDE_EAST && network.getOneWay(network.getCellIndex(4, 2)) == RoadNetwork::SIDE_EAST, "one-way direction propagates along the segment");
	check(network.getSignalNum() == 1 && network.getIntersectionNum() == 1, "counters", fmt("roads %.0f, one-way cells %.0f", network.getRoadCellNum(), network.getOneWayCellNum()));
	RoadNetwork copy;
	check(copy.deserialize(network.serialize()) && copy.serialize() == network.serialize(), "serialize / deserialize round trip");
	check(network.checkSignalPlacement(network.getCellIndex(4, 2)) == RoadNetwork::SIGNALRULE_ONEWAY, "light on one-way road is rejected with reason 'oneway'");
	check(network.checkSignalPlacement(network.getCellIndex(0, 2)) == RoadNetwork::SIGNALRULE_DEADEND, "light on dead end is rejected with reason 'deadend'");
}

static void testDeterminism(const DemandProfileSet& profiles) {
	std::printf("\n== S2 fixed-step loop and seeded RNG ==\n");
	RandomGenerator a, b;
	a.seed(42);
	b.seed(42);
	bool same = true;
	for(int i = 0; i < 1000; i++) same = same && a.next() == b.next();
	check(same, "two generators with the same seed produce the same 1000 numbers");
	RoadNetwork network = makeDemo();
	ScenarioConfig config;
	config.profile = profiles.getProfile(profiles.findProfile("duz"));
	config.seed = 7;
	TrafficScenario first, second, third;
	first.generate(network, config);
	second.generate(network, config);
	config.seed = 8;
	third.generate(network, config);
	bool sametrips = first.getTripNum() == second.getTripNum();
	for(int i = 0; sametrips && i < first.getTripNum(); i++) {
		sametrips = first.getTrips()[i].departtime == second.getTrips()[i].departtime && first.getTrips()[i].origin == second.getTrips()[i].origin && first.getTrips()[i].destination == second.getTrips()[i].destination;
	}
	check(sametrips, "same seed gives identical trip list", fmt("%.0f trips", first.getTripNum()));
	check(third.getTripNum() != first.getTripNum() || third.getTrips()[0].departtime != first.getTrips()[0].departtime, "different seed gives a different trip list");
	FixedTimeController controller1, controller2;
	SimResults run1 = runSimulation(network, first, &controller1);
	SimResults run2 = runSimulation(network, second, &controller2);
	check(run1.arrived == run2.arrived && run1.meantraveltime == run2.meantraveltime && run1.meanwaittime == run2.meanwaittime && run1.simtime == run2.simtime, "two runs with the same seed give bit-identical results", fmt("travel %.4f s vs %.4f s", run1.meantraveltime, run2.meantraveltime));
	TrafficSimulation simulation;
	simulation.setup(network, first, &controller1);
	simulation.step();
	check(std::fabs(simulation.getTime() - 1.0f) < 0.0001f, "one step advances exactly one simulated second", fmt("%.0f substeps per step", TrafficSimulation::substeps));
}

static void testRouting() {
	std::printf("\n== S3 road graph, routes and reachability ==\n");
	RoadNetwork network = makeDemo();
	check(network.getIntersectionNum() == 5, "demo intersections detected automatically", fmt("%.0f intersections, %.0f lane groups", network.getIntersectionNum(), network.getLaneGroupNum()));
	std::vector<RouteLeg> legs;
	const std::vector<int>& sources = network.getSources();
	bool found = network.findRoute(sources.front(), sources.back(), legs);
	check(found, "route found on demo map", fmt("%.0f legs", legs.size()));
	RoadNetwork split;
	split.setup(8, 8);
	drawLine(split, 0, 1, 3, 1);
	drawLine(split, 0, 5, 7, 5);
	split.build();
	bool splitroute = split.findRoute(split.getCellIndex(0, 1), split.getCellIndex(7, 5), legs);
	check(!splitroute && split.getProblem() == RoadNetwork::PROBLEM_DISCONNECTED, "unreachable target reported with reason 'disconnected'");
	RoadNetwork oneway;
	oneway.setup(8, 3);
	drawLine(oneway, 0, 1, 7, 1);
	oneway.setOneWay(oneway.getCellIndex(3, 1), RoadNetwork::SIDE_EAST);
	oneway.build();
	bool forward = oneway.findRoute(oneway.getCellIndex(0, 1), oneway.getCellIndex(7, 1), legs);
	bool backward = oneway.findRoute(oneway.getCellIndex(7, 1), oneway.getCellIndex(0, 1), legs);
	check(forward && !backward && oneway.getProblem() == RoadNetwork::PROBLEM_SOURCEBLOCKED, "one-way road: forward ok, backward reported with reason 'one-way'");
}

static void testVehiclesAndSafety(const DemandProfileSet& profiles) {
	std::printf("\n== S4 vehicle model, S5 signal model, S6 safety layer ==\n");
	RoadNetwork network = makeDemo();
	TrafficScenario scenario = makeMorning(network, profiles, 3);
	FixedTimeController fixed;
	TrafficSimulation simulation;
	simulation.setup(network, scenario, &fixed);
	float mingap = 1000.0f;
	while(simulation.isRunning()) {
		simulation.step();
		const SimState& state = simulation.getState();
		for(int i = 0; i < (int)state.vehicles.size(); i++) {
			for(int j = 0; j < (int)state.vehicles.size(); j++) {
				if(i == j) continue;
				const RouteLeg& a = simulation.getLeg(state.vehicles[i]);
				const RouteLeg& b = simulation.getLeg(state.vehicles[j]);
				if(a.group != b.group || state.vehicles[j].x < state.vehicles[i].x) continue;
				mingap = std::min(mingap, state.vehicles[j].x - state.vehicles[i].x - TrafficSimulation::vehiclelength);
			}
		}
	}
	SimResults results = simulation.getResults();
	check(results.status == TrafficSimulation::STATUS_FINISHED && results.arrived == results.tripnum, "all vehicles reach their target and are removed", fmt("%.0f / %.0f arrived in %.0f s", results.arrived, results.tripnum, results.simtime));
	check(results.collisions == 0 && mingap >= 0.0f, "IDM following never overlaps the leader", fmt("smallest bumper gap %.3f", mingap));
	RoadNetwork cross = makeCross(11);
	TrafficScenario crossscenario;
	crossscenario.setTrips(makeAsymmetricTrips(cross, 0.25f, 0.25f, 400.0f, 5));
	TrafficSimulation signalsim;
	FixedTimeController crossfixed(12.0f);
	signalsim.setup(cross, crossscenario, &crossfixed);
	int signal = 0;
	int previousstate = signalsim.getState().signals[signal].state;
	int previousphase = signalsim.getState().signals[signal].phase;
	int duration = 0;
	bool orderok = true;
	std::vector<int> greens, yellows, allreds;
	while(signalsim.isRunning()) {
		signalsim.step();
		const Signal& current = signalsim.getState().signals[signal];
		duration++;
		if(current.state != previousstate) {
			if(previousstate == SignalObservation::STATE_GREEN) {
				greens.push_back(duration);
				orderok = orderok && current.state == SignalObservation::STATE_YELLOW;
			} else if(previousstate == SignalObservation::STATE_YELLOW) {
				yellows.push_back(duration);
				orderok = orderok && current.state == SignalObservation::STATE_ALLRED;
			} else {
				allreds.push_back(duration);
				orderok = orderok && current.state == SignalObservation::STATE_GREEN && current.phase != previousphase;
				previousphase = current.phase;
			}
			previousstate = current.state;
			duration = 0;
		}
	}
	bool yellowok = true;
	for(int value : yellows) yellowok = yellowok && value == TrafficSimulation::yellowtime;
	bool allredok = true;
	for(int value : allreds) allredok = allredok && value == TrafficSimulation::allredtime;
	check(orderok && !greens.empty(), "lights cycle green -> yellow -> all-red -> next phase", fmt("%.0f full changes", greens.size()));
	check(yellowok && allredok, "yellow and all-red durations respected", fmt("yellow %.0f s, all-red %.0f s", TrafficSimulation::yellowtime, TrafficSimulation::allredtime));
	int arms0 = signalsim.getPhaseArms(signal, 0);
	int arms1 = signalsim.getPhaseArms(signal, 1);
	check(signalsim.getPhaseNum(signal) == 2 && arms0 + arms1 == 15 && (arms0 == 5 || arms0 == 10), "two phases: north-south and east-west");
	bool crossing = cross.isConflicting(RoadNetwork::SIDE_NORTH, RoadNetwork::SIDE_SOUTH, RoadNetwork::SIDE_EAST, RoadNetwork::SIDE_WEST);
	bool opposite = cross.isConflicting(RoadNetwork::SIDE_NORTH, RoadNetwork::SIDE_SOUTH, RoadNetwork::SIDE_SOUTH, RoadNetwork::SIDE_NORTH);
	check(crossing && !opposite, "conflict matrix: crossing movements conflict, opposite straight movements do not");
	RandomPhaseController adversary;
	TrafficSimulation attacked;
	attacked.setup(cross, crossscenario, &adversary);
	previousstate = attacked.getState().signals[0].state;
	duration = 0;
	int shortestgreen = 1000;
	while(attacked.isRunning()) {
		attacked.step();
		const Signal& current = attacked.getState().signals[0];
		duration++;
		if(current.state != previousstate) {
			if(previousstate == SignalObservation::STATE_GREEN) shortestgreen = std::min(shortestgreen, duration);
			previousstate = current.state;
			duration = 0;
		}
	}
	SimResults attackresults = attacked.getResults();
	check(attackresults.collisions == 0 && attackresults.conflictinggreens == 0, "random/invalid controller requests cannot cause collisions or conflicting greens", fmt("%.0f requests rejected, %.0f arrived of %.0f", attackresults.rejectedrequests, attackresults.arrived, attackresults.tripnum));
	check(shortestgreen >= TrafficSimulation::mingreen, "minimum green enforced against the controller", fmt("shortest green %.0f s (min %.0f s)", shortestgreen, TrafficSimulation::mingreen));
}

static void testDeadlock(const DemandProfileSet& profiles) {
	std::printf("\n== S7 deadlock and timeout ==\n");
	RoadNetwork network = makeDemo();
	FixedTimeController fixed;
	SimResults heavy = runSimulation(network, makeMorning(network, profiles, 3, 300.0f, 2.0f), &fixed);
	check(heavy.status == TrafficSimulation::STATUS_DEADLOCK && heavy.simtime < TrafficSimulation::timeout, "a locked run does not go on forever, it ends as 'not completed'", fmt("2x morning peak: stopped at %.0f s, %.0f/%.0f arrived, collisions %.0f", heavy.simtime, heavy.arrived, heavy.tripnum, heavy.collisions));
	ScenarioConfig emptyconfig;
	TrafficScenario empty;
	empty.generate(network, emptyconfig);
	TrafficSimulation emptysimulation;
	bool started = emptysimulation.setup(network, empty, &fixed);
	check(!started && emptysimulation.getStatus() == TrafficSimulation::STATUS_INVALID, "zero demand ends the run in a controlled way", fmt("%.0f trips", empty.getTripNum()));
	TrafficScenario flood = makeMorning(network, profiles, 3, 900.0f, 20.0f);
	SimResults floodresults = runSimulation(network, flood, &fixed);
	check(floodresults.status != TrafficSimulation::STATUS_RUNNING && flood.getTripNum() <= ScenarioConfig().maxvehicles, "excessive demand is capped and the run ends", fmt("%.0f trips, stopped at %.0f s", flood.getTripNum(), floodresults.simtime));
}

static void testHeadless(const DemandProfileSet& profiles) {
	std::printf("\n== S10 headless fast run ==\n");
	RoadNetwork network = makeDemo();
	FixedTimeController fixed;
	double seconds = 0.0;
	SimResults results = runSimulation(network, makeMorning(network, profiles, 1), &fixed, &seconds);
	double speedup = results.simtime / std::max(seconds, 0.000001);
	check(speedup > 100.0, "a run without drawing finishes far faster than the drawn run at 1x", fmt("%.0f s simulated in %.3f s wall time (%.0fx faster)", results.simtime, seconds, speedup));
}

static void testInterpolation(const DemandProfileSet& profiles) {
	std::printf("\n== E5 vehicle animation ==\n");
	RoadNetwork network = makeDemo();
	TrafficScenario scenario = makeMorning(network, profiles, 1);
	FixedTimeController fixed;
	TrafficSimulation simulation;
	simulation.setup(network, scenario, &fixed);
	std::map<int, glm::vec2> lastpositions;
	float maxgap = 0.0f;
	float maxjump = 0.0f;
	glm::vec2 position, direction;
	while(simulation.isRunning()) {
		simulation.step();
		std::map<int, glm::vec2> positions;
		for(const Vehicle& vehicle : simulation.getState().vehicles) {
			glm::vec2 previous(0.0f);
			for(int k = 0; k <= 10; k++) {
				simulation.getVehiclePose(vehicle, k / 10.0f, position, direction);
				if(k == 0 && lastpositions.count(vehicle.id)) maxgap = std::max(maxgap, glm::length(position - lastpositions[vehicle.id]));
				if(k > 0) maxjump = std::max(maxjump, glm::length(position - previous));
				previous = position;
			}
			positions[vehicle.id] = position;
		}
		lastpositions = positions;
	}
	check(maxgap < 0.001f && maxjump < 0.25f, "positions between steps are interpolated without jumps", fmt("largest gap between steps %.4f, largest move per 0.1 step %.3f", maxgap, maxjump));
}

static void testDemand(const DemandProfileSet& profiles) {
	std::printf("\n== C1 virtual clock and demand profiles ==\n");
	check(profiles.getProfileNum() == 4, "profiles loaded from assets/files/demand_profiles.json");
	std::string clocktext = formatClock(7 * 3600.0f + 59 * 60.0f + 75.0f);
	check(clocktext == "08:00:15", "virtual clock: 07:59:00 + 75 s", clocktext);
	RoadNetwork network = makeDemo();
	TrafficScenario peak = makeMorning(network, profiles, 11, 600.0f);
	ScenarioConfig config;
	config.profile = profiles.getProfile(profiles.findProfile("sabah"));
	config.duration = 600.0f;
	config.seed = 11;
	config.starttime = 3 * 3600.0f;
	TrafficScenario night;
	night.generate(network, config);
	check(peak.getTripNum() > 4 * night.getTripNum(), "morning peak spawns far more vehicles than night", fmt("08:00 -> %.0f vehicles, 03:00 -> %.0f vehicles in 10 min", peak.getTripNum(), night.getTripNum()));
}

static void testQTable() {
	std::printf("\n== C2 Q table and update rule ==\n");
	QLearningConfig config;
	config.learningrate = 0.5f;
	config.discount = 0.9f;
	config.epsilon = 0.0f;
	QTable table(2, config);
	table.update(2, 1, 10.0f, 3);
	check(std::fabs(table.getValue(2, 1) - 5.0f) < 0.0001f, "Q(s,a) += alpha * (r + gamma * max Q(s') - Q(s,a))", fmt("Q = %.2f", table.getValue(2, 1)));
	table.update(1, 0, 0.0f, 2);
	check(std::fabs(table.getValue(1, 0) - 2.25f) < 0.0001f, "bootstraps from the next state's best value", fmt("Q = %.2f", table.getValue(1, 0)));
	int greedy = 0;
	for(int i = 0; i < 1000; i++) greedy += table.selectAction(2) == 1;
	table.setEpsilon(1.0f);
	int explore = 0;
	for(int i = 0; i < 1000; i++) explore += table.selectAction(2) == 1;
	check(greedy == 1000 && explore > 400 && explore < 600, "epsilon changes action selection", fmt("epsilon 0: %.0f/1000 greedy, epsilon 1: %.0f/1000 picked action 1", greedy, explore));
	for(int i = 0; i < 2000; i++) table.decayEpsilon();
	check(std::fabs(table.getEpsilon() - config.epsilonmin) < 0.0001f, "epsilon decays down to its minimum", fmt("%.3f", table.getEpsilon()));
}

static void testControllers(const DemandProfileSet& profiles) {
	std::printf("\n== C3 fixed-time, C4 metrics, C5 Webster ==\n");
	RoadNetwork network = makeDemo();
	TrafficScenario scenario = makeMorning(network, profiles, 1);
	FixedTimeController fixed;
	fixed.setGreenTimes({25.0f, 15.0f});
	SimResults results = runSimulation(network, scenario, &fixed);
	check(results.status == TrafficSimulation::STATUS_FINISHED, "fixed-time controller with per-phase greens runs the demo map to the end", fmt("25/15 s, %.0f s simulated", results.simtime));
	check(results.intersections.size() == 5 && results.tripnum > 0, "metric table produced (per intersection and total)");
	printResults(results);
	RoadNetwork cross = makeCross(11);
	TrafficScenario asymmetric;
	asymmetric.setTrips(makeAsymmetricTrips(cross, 0.36f, 0.09f, 900.0f, 21));
	WebsterController webster;
	TrafficSimulation simulation;
	simulation.setup(cross, asymmetric, &webster);
	simulation.run();
	const WebsterPlan* plan = webster.getPlan(0);
	int nsphase = (simulation.getPhaseArms(0, 0) & 1) ? 0 : 1;
	int ewphase = 1 - nsphase;
	bool longer = plan && plan->greens[nsphase] > plan->greens[ewphase] + 3.0f;
	check(longer, "Webster gives the busy direction a longer green", plan ? fmt("N-S %.1f s vs E-W %.1f s, cycle %.1f s, Y = %.2f", plan->greens[nsphase], plan->greens[ewphase], plan->cycle, plan->totalratio) : "no plan");
	FixedTimeController equal(20.0f);
	SimResults fixedresults = runSimulation(cross, asymmetric, &equal);
	WebsterController webster2;
	SimResults websterresults = runSimulation(cross, asymmetric, &webster2);
	std::printf("     asymmetric 4-way (N-S 0.36 veh/s, E-W 0.09 veh/s, 15 min): fixed 20/20 s wait %.1f s travel %.1f s | Webster wait %.1f s travel %.1f s\n", fixedresults.meanwaittime, fixedresults.meantraveltime, websterresults.meanwaittime, websterresults.meantraveltime);
}

static SignalObservation makeObservation(int signal, int phasearm0, int phasearm1, int phase) {
	SignalObservation observation;
	observation.signal = signal;
	observation.phasenum = 2;
	observation.phasearms[0] = phasearm0;
	observation.phasearms[1] = phasearm1;
	observation.phase = phase;
	observation.queues[0] = 2;
	observation.queues[2] = 7;
	observation.queues[3] = 1;
	observation.phasetime = 12.0f;
	observation.headwait = 35.0f;
	return observation;
}

static void testStateEncoder() {
	std::printf("\n== C6 state encoder and reward ==\n");
	QLearningController encoder;
	SignalObservation first = makeObservation(0, 5, 10, 0);
	SignalObservation second = makeObservation(3, 10, 5, 1);
	SignalObservation busier = makeObservation(0, 5, 10, 0);
	busier.queues[1] = 4;
	int key = encoder.encodeState(first);
	check(key == encoder.encodeState(second) && key != encoder.encodeState(busier), "the same local state gives the same key at two different intersections", fmt("key %.0f, phase index 0 vs 1 with the same green axis", key));
	SignalObservation largest = makeObservation(0, 5, 10, 1);
	for(int side = 0; side < 4; side++) {
		largest.queues[side] = 9;
		largest.approaching[side] = 9;
		largest.exitspace[side] = 0.0f;
	}
	largest.phasetime = 99.0f;
	largest.headwait = 99.0f;
	check(encoder.encodeState(largest) == QLearningController::statenum - 1, "state space size is documented", fmt("4^4 queue levels x 2 axes x 4 phase times x 4 waits x 3 approaching x 2 blocked exit = %.0f states", QLearningController::statenum));
	check(QLearningController::getCost(busier) > QLearningController::getCost(first), "reward is the decrease of queue and waiting", fmt("cost %.1f -> %.1f", QLearningController::getCost(first), QLearningController::getCost(busier)));
}

static void testNeighborInfo(const DemandProfileSet& profiles) {
	std::printf("\n== C8 neighbour intersection information ==\n");
	QLearningController encoder;
	encoder.setNeighborInfo(false);
	SignalObservation quiet = makeObservation(0, 5, 10, 0);
	SignalObservation crowded = quiet;
	for(int side = 0; side < 4; side++) {
		crowded.approaching[side] = 5;
		crowded.exitspace[side] = 0.2f;
	}
	bool constant = encoder.encodeState(quiet) == encoder.encodeState(crowded) && encoder.encodeState(quiet) % QLearningController::neighborstatenum == 0;
	check(constant, "with the setting off the neighbour fields take a fixed value", fmt("key %.0f for both", encoder.encodeState(quiet)));
	RoadNetwork network;
	network.createDemo(RoadNetwork::DEMO_CORRIDOR);
	QLearningController watcher;
	watcher.setLearning(false);
	std::vector<Transition> transitions;
	watcher.setRecorder(&transitions);
	TrafficSimulation simulation;
	simulation.setup(network, makeMorning(network, profiles, 7), &watcher);
	simulation.run();
	int approachseen = 0;
	int blockedseen = 0;
	for(const Transition& transition : transitions) {
		int neighbor = transition.state % QLearningController::neighborstatenum;
		approachseen += neighbor / 2 > 0;
		blockedseen += neighbor % 2;
	}
	check(approachseen > 0 && blockedseen > 0, "with the setting on the neighbour fields change on a multi-intersection map", fmt("corridor: %.0f decisions, %.0f with approaching traffic, %.0f with a full exit", transitions.size(), approachseen, blockedseen));
}

static void testParallelTraining(const DemandProfileSet& profiles) {
	std::printf("\n== C10 multi-threaded training ==\n");
	ScenarioSet set;
	set.loadFromJson(readText("assets/files/scenarios.json"));
	std::vector<ScenarioSpec> training = set.getSpecs(false);
	for(ScenarioSpec& spec : training) spec.lastseed = spec.firstseed + 3;
	QLearningController single;
	QLearningController parallel;
	TrainingManager trainer;
	trainer.setThreadNum(1);
	auto start = std::chrono::steady_clock::now();
	trainer.train(single, training, profiles);
	double singleseconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
	trainer.setThreadNum(4);
	start = std::chrono::steady_clock::now();
	trainer.train(parallel, training, profiles);
	double parallelseconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
	check(trainer.getEpisodeNum() == (int)training.size() * 4 && parallel.getTable().getStateNum() > 0, "parallel training runs every episode and fills the table", fmt("%.0f episodes, %.0f states", trainer.getEpisodeNum(), parallel.getTable().getStateNum()));
	check(parallelseconds < singleseconds, "independent simulations run in parallel threads", fmt("1 thread %.2f s, 4 threads %.2f s", singleseconds, parallelseconds));
	QLearningController background;
	bool started = trainer.start(background, training, profiles);
	bool sawrunning = trainer.isRunning();
	while(trainer.isRunning()) std::this_thread::sleep_for(std::chrono::milliseconds(5));
	check(started && sawrunning && (int)trainer.getLearningCurve().size() == trainer.getTotalEpisodeNum(), "training runs in the background and reports progress and a learning curve", fmt("%.0f / %.0f episodes", trainer.getEpisodeNum(), trainer.getTotalEpisodeNum()));
	QLearningController cancelled;
	trainer.start(cancelled, set.getSpecs(false), profiles);
	trainer.cancel();
	while(trainer.isRunning()) std::this_thread::sleep_for(std::chrono::milliseconds(5));
	check(trainer.getEpisodeNum() < trainer.getTotalEpisodeNum(), "training can be cancelled", fmt("stopped after %.0f of %.0f episodes", trainer.getEpisodeNum(), trainer.getTotalEpisodeNum()));
}

static void testQLearningController(const DemandProfileSet& profiles) {
	std::printf("\n== C7 Q-learning controller ==\n");
	RoadNetwork network = makeDemo();
	QLearningController trained;
	for(int seed = 101; seed <= 105; seed++) runSimulation(network, makeMorning(network, profiles, seed), &trained);
	QLearningController loaded;
	bool ok = loaded.getTable().deserialize(trained.getTable().serialize());
	trained.setLearning(false);
	loaded.setLearning(false);
	TrafficScenario scenario = makeMorning(network, profiles, 1);
	SimResults a = runSimulation(network, scenario, &trained);
	SimResults b = runSimulation(network, scenario, &loaded);
	bool same = a.meanwaittime == b.meanwaittime && a.meantraveltime == b.meantraveltime && a.simtime == b.simtime;
	check(ok && same && loaded.getTable().serialize() == trained.getTable().serialize(), "a saved and loaded model picks the same actions in the same states", fmt("%.0f states learned, both runs wait %.2f s", loaded.getTable().getStateNum(), b.meanwaittime));
	check(a.collisions == 0 && a.conflictinggreens == 0, "Q-learning runs under the same safety layer", fmt("%.0f requests rejected", a.rejectedrequests));
}

static void testNetworkValidation() {
	std::printf("\n== E6 road network validation ==\n");
	RoadNetwork network = makeDemo();
	check(network.getProblem() == RoadNetwork::PROBLEM_NONE, "demo map is valid");
	RoadNetwork empty;
	empty.setup(8, 8);
	check(empty.getProblem() == RoadNetwork::PROBLEM_NOENDPOINTS, "empty grid is rejected: no start or target");
	int island = network.getCellIndex(14, 1);
	network.placeRoad(island);
	network.build();
	check(network.getProblem() == RoadNetwork::PROBLEM_DISCONNECTED && network.getProblemCell() == island, "a separate road piece is rejected and marked", fmt("cell (%.0f, %.0f)", network.getCellX(island), network.getCellZ(island)));
	RoadNetwork corner = makeDemo();
	corner.placeRoad(corner.getCellIndex(0, 0));
	corner.build();
	check(corner.getProblemCell() == corner.getCellIndex(0, 0), "the marked cell is the separate piece, not the main network", "piece at (0, 0) comes first in scan order");
	RoadNetwork oneway;
	oneway.setup(8, 3);
	drawLine(oneway, 0, 1, 7, 1);
	oneway.setOneWay(oneway.getCellIndex(3, 1), RoadNetwork::SIDE_EAST);
	oneway.build();
	check(oneway.getProblem() == RoadNetwork::PROBLEM_SOURCEBLOCKED && oneway.getProblemCell() == oneway.getCellIndex(7, 1), "a start that reaches no target is rejected and marked", "one-way road");
}

static bool sameResults(const SimResults& a, const SimResults& b) {
	return a.status == b.status && a.simtime == b.simtime && a.arrived == b.arrived && a.meantraveltime == b.meantraveltime && a.meanwaittime == b.meanwaittime && a.maxqueue == b.maxqueue;
}

static void testRewind(const DemandProfileSet& profiles) {
	std::printf("\n== S8 rewind ==\n");
	RoadNetwork network = makeDemo();
	TrafficScenario scenario = makeMorning(network, profiles, 4);
	WebsterController webster;
	SimResults straight = runSimulation(network, scenario, &webster);
	TrafficSimulation simulation;
	simulation.setup(network, scenario, &webster);
	while(simulation.isRunning() && simulation.getTime() < 150.0f) simulation.step();
	auto start = std::chrono::steady_clock::now();
	simulation.rewind(60.0f);
	double seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
	float rewound = simulation.getTime();
	simulation.run();
	check(rewound == 90.0f, "rewind goes back the requested time", fmt("150 s -> %.0f s in %.1f ms", rewound, seconds * 1000.0));
	check(sameResults(straight, simulation.getResults()), "a rewound run gives the same result as a run that was not rewound", fmt("wait %.4f s vs %.4f s, %.0f arrived", straight.meanwaittime, simulation.getResults().meanwaittime, straight.arrived));
}

static void testDemoMaps(const DemandProfileSet& profiles) {
	std::printf("\n== D4 demo maps ==\n");
	const int expectedsignals[RoadNetwork::DEMO_NUM] = {4, 1, 3, 9, 4};
	for(int demo = 0; demo < RoadNetwork::DEMO_NUM; demo++) {
		RoadNetwork network;
		network.createDemo(demo);
		FixedTimeController fixed;
		SimResults results = runSimulation(network, makeMorning(network, profiles, 1), &fixed);
		bool valid = network.getProblem() == RoadNetwork::PROBLEM_NONE && network.getSignalNum() == expectedsignals[demo];
		check(valid && results.arrived > 0, "demo map loads and runs", fmt("%.0f x %.0f, %.0f signals, %.0f arrived", network.getWidth(), network.getHeight(), network.getSignalNum(), results.arrived) + " (" + RoadNetwork::getDemoName(demo) + ")");
	}
}

static void testScenarioSets(const DemandProfileSet& profiles) {
	std::printf("\n== C9 training and test scenarios ==\n");
	ScenarioSet set;
	std::string error;
	bool loaded = set.loadFromJson(readText("assets/files/scenarios.json"), &error);
	std::vector<ScenarioSpec> training = set.getSpecs(false);
	std::vector<ScenarioSpec> testing = set.getSpecs(true);
	check(loaded && !training.empty() && !testing.empty(), "scenario sets loaded from scenarios.json", fmt("%.0f training, %.0f test scenarios", training.size(), testing.size()) + error);
	bool overlap = false;
	for(const ScenarioSpec& a : training) {
		for(const ScenarioSpec& b : testing) overlap = overlap || (a.demo == b.demo && a.profile == b.profile && a.starttime == b.starttime && a.firstseed <= b.lastseed && b.firstseed <= a.lastseed);
	}
	check(!overlap, "training and test seeds never overlap");
	QLearningController qlearning;
	TrainingManager trainer;
	bool accepted = trainer.train(qlearning, {testing[0]}, profiles, &error);
	check(!accepted && trainer.getEpisodeNum() == 0 && qlearning.getTable().getStateNum() == 0, "a test scenario given to training is rejected", error);
	ScenarioSpec small = training[0];
	small.lastseed = small.firstseed + 4;
	accepted = trainer.train(qlearning, {small}, profiles, &error);
	check(accepted && trainer.getEpisodeNum() == 5 && qlearning.getTable().getStateNum() > 0, "a training scenario is accepted and teaches the table", fmt("%.0f episodes, %.0f states", trainer.getEpisodeNum(), qlearning.getTable().getStateNum()));
}

static void testDqn(const DemandProfileSet& profiles) {
	std::printf("\n== O3 DQN ==\n");
	RoadNetwork network;
	network.createDemo(RoadNetwork::DEMO_CROSSING);
	ScenarioConfig config;
	config.profile = profiles.getProfile(profiles.findProfile("sabah"));
	config.duration = 240.0f;
	config.seed = 1;
	TrafficScenario scenario;
	scenario.generate(network, config);
	DqnController trained;
	trained.deserialize(readText("assets/files/dqn.json"));
	trained.setLearning(false);
	DqnController loaded;
	bool loadedok = loaded.deserialize(trained.serialize());
	loaded.setLearning(false);
	SimResults results[2];
	DqnController* controllers[2] = {&trained, &loaded};
	for(int i = 0; i < 2; i++) {
		TrafficSimulation simulation;
		simulation.setup(network, scenario, controllers[i]);
		simulation.run();
		results[i] = simulation.getResults();
	}
	check(loadedok && results[0].meanwaittime == results[1].meanwaittime, "saved and loaded DQN picks the same actions", fmt("wait %.1f s both times", results[0].meanwaittime));
	check(results[0].collisions == 0 && results[0].conflictinggreens == 0, "DQN runs through the same controller interface and the safety layer keeps counters at zero");
	check(DqnController().deserialize("{bozuk") == false, "corrupt DQN file is rejected");
}

static void testComparison(const DemandProfileSet& profiles) {
	std::printf("\n== D1 comparison mode ==\n");
	RoadNetwork network;
	network.createDemo(RoadNetwork::DEMO_CORRIDOR);
	ScenarioConfig config;
	config.profile = profiles.getProfile(profiles.findProfile("sabah"));
	config.duration = 240.0f;
	config.seed = 1;
	FixedTimeController fixed;
	FixedTimeController samefixed;
	WebsterController webster;
	QLearningController qlearning;
	qlearning.getTable().deserialize(readText("assets/files/qtable.json"));
	qlearning.setLearning(false);
	std::vector<ComparisonRow> rows = ComparisonManager::compare(network, config, {&fixed, &webster, &qlearning, &samefixed}, {"Sabit", "Webster", "Q-learning", "Sabit (tekrar)"}, 5);
	bool complete = rows.size() == 4 && rows[0].wait.count == 5 && rows[1].wait.count == 5 && rows[2].wait.count == 5;
	check(complete, "three controllers run headless on the same map and seeds and a metric table comes out", fmt("5 runs each: fixed %.1f s, Webster %.1f s, Q-learning %.1f s wait", rows[0].wait.mean, rows[1].wait.mean, rows[2].wait.mean));
	check(rows[0].waits == rows[3].waits, "every controller gets the same spawn and route sequence", "the same controller twice gives identical results");
}

static void testCsv() {
	std::printf("\n== O1 CSV export ==\n");
	CsvWriter csv;
	csv.addRow({"Kontrolcü", "Ort. bekleme (sn)"});
	csv.addRow({"Webster; kural", CsvWriter::number(19.25, 2)});
	std::string text = csv.getText();
	bool bom = text.compare(0, 3, "\xEF\xBB\xBF") == 0;
	bool turkish = text.find("Kontrolcü;Ort. bekleme (sn)\r\n") != std::string::npos && text.find("\"Webster; kural\";19,25") != std::string::npos;
	check(bom && turkish, "CSV uses UTF-8, ';' and decimal comma so Excel (Turkish) opens it in columns", "\"Webster; kural\";19,25");
}

static void testCrossings(const DemandProfileSet& profiles) {
	std::printf("\n== S9 T junction and pedestrian crossing ==\n");
	RoadNetwork network;
	network.createDemo(RoadNetwork::DEMO_CROSSING);
	int junction = network.getCellIndex(6, 3);
	int crossingnum = 0;
	for(int cell = 0; cell < network.getCellNum(); cell++) crossingnum += network.isCrossing(cell);
	check(network.getDegree(junction) == 3 && network.isSignalized(junction) && crossingnum == 3, "the demo map has a signalised T junction and three pedestrian crossings");
	RoadNetwork rules;
	rules.createDemo(RoadNetwork::DEMO_CROSSING);
	int nearjunction = rules.checkSignalPlacement(rules.getCellIndex(5, 3));
	int straight = rules.toggleSignal(rules.getCellIndex(4, 3));
	check(nearjunction == RoadNetwork::SIGNALRULE_NEARJUNCTION && straight == RoadNetwork::SIGNALRULE_CROSSING && rules.isCrossing(rules.getCellIndex(4, 3)), "a crossing light goes on a straight two-way road, not right next to a junction");
	FixedTimeController fixed;
	WebsterController webster;
	QLearningController qlearning;
	qlearning.setLearning(false);
	TrafficController* controllers[3] = {&fixed, &webster, &qlearning};
	const char* names[3] = {"fixed", "Webster", "Q-learning"};
	for(int i = 0; i < 3; i++) {
		TrafficSimulation simulation;
		simulation.setup(network, makeMorning(network, profiles, 2, 300.0f), controllers[i]);
		int phases = simulation.getPhaseNum(simulation.getSignalIndex(junction));
		simulation.run();
		SimResults results = simulation.getResults();
		bool safe = results.collisions == 0 && results.conflictinggreens == 0 && results.pedestrianconflicts == 0;
		check(safe && phases == 2 && results.arrived == results.tripnum && results.pedestriansserved > 0, "vehicles cross the T junction and the crossings without collisions", std::string(names[i]) + fmt(": %.0f/%.0f arrived, %.0f pedestrians crossed, mean pedestrian wait %.1f s", results.arrived, results.tripnum, results.pedestriansserved, results.meanpedestrianwait) + fmt(", collisions %.0f, conflicting greens %.0f, vehicles on a crossing during walk %.0f, phases %.0f", results.collisions, results.conflictinggreens, results.pedestrianconflicts, phases));
	}
}

static void testHeatMap(const DemandProfileSet& profiles) {
	std::printf("\n== O2 heat map data ==\n");
	RoadNetwork network = makeDemo();
	FixedTimeController fixed;
	TrafficSimulation simulation;
	simulation.setup(network, makeMorning(network, profiles, 1), &fixed);
	simulation.run();
	const std::vector<float>& cellwait = simulation.getState().cellwait;
	int busiest = std::max_element(cellwait.begin(), cellwait.end()) - cellwait.begin();
	bool besidesignal = false;
	for(int side = 0; side < 4; side++) besidesignal = besidesignal || network.isSignalized(network.getNeighbor(busiest, side));
	double total = 0.0;
	for(float wait : cellwait) total += wait;
	check(total > 0.0 && besidesignal, "waiting time is collected per cell and peaks in front of a signal", fmt("busiest cell (%.0f, %.0f): %.0f s of %.0f s total", network.getCellX(busiest), network.getCellZ(busiest), cellwait[busiest], total));
}

static void compareOnDemo(const DemandProfileSet& profiles) {
	std::printf("\n== comparison on the demo map (informative) ==\n");
	RoadNetwork network = makeDemo();
	QLearningController qlearning;
	int episodes = 200;
	for(int seed = 101; seed < 101 + episodes; seed++) runSimulation(network, makeMorning(network, profiles, seed), &qlearning);
	qlearning.setLearning(false);
	const char* names[3] = {"fixed 20/20 s", "Webster", "Q-learning"};
	double wait[3] = {0.0, 0.0, 0.0};
	double travel[3] = {0.0, 0.0, 0.0};
	int collisions[3] = {0, 0, 0};
	int finished[3] = {0, 0, 0};
	int runs = 10;
	for(int seed = 1; seed <= runs; seed++) {
		TrafficScenario scenario = makeMorning(network, profiles, seed);
		FixedTimeController fixed;
		WebsterController webster;
		TrafficController* controllers[3] = {&fixed, &webster, &qlearning};
		for(int i = 0; i < 3; i++) {
			SimResults results = runSimulation(network, scenario, controllers[i]);
			wait[i] += results.meanwaittime;
			travel[i] += results.meantraveltime;
			collisions[i] += results.collisions;
			finished[i] += results.status == TrafficSimulation::STATUS_FINISHED;
		}
	}
	std::printf("     morning 08:00, 4 min, seeds 1-%d (Q-learning trained on %d other seeds, %d states, epsilon %.3f):\n", runs, episodes, qlearning.getTable().getStateNum(), qlearning.getTable().getEpsilon());
	for(int i = 0; i < 3; i++) std::printf("     %-14s wait %.1f s  travel %.1f s  collisions %d  finished %d/%d\n", names[i], wait[i] / runs, travel[i] / runs, collisions[i], finished[i], runs);
}

int main() {
	DemandProfileSet profiles = loadProfiles();
	testGridModel();
	testDeterminism(profiles);
	testRouting();
	testVehiclesAndSafety(profiles);
	testDeadlock(profiles);
	testHeadless(profiles);
	testInterpolation(profiles);
	testDemand(profiles);
	testQTable();
	testControllers(profiles);
	testStateEncoder();
	testQLearningController(profiles);
	testNetworkValidation();
	testRewind(profiles);
	testDemoMaps(profiles);
	testScenarioSets(profiles);
	testNeighborInfo(profiles);
	testParallelTraining(profiles);
	testComparison(profiles);
	testCsv();
	testCrossings(profiles);
	testHeatMap(profiles);
	testDqn(profiles);
	compareOnDemo(profiles);
	std::printf("\n%d passed, %d failed\n", passed, failed);
	return failed == 0 ? 0 : 1;
}
