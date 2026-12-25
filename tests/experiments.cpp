/*
 * experiments.cpp
 *
 *  Created on: Nov 13, 2026
 *      Author: Abdulkadir Uşakli
 */

#include "ScenarioSet.h"
#include "TrainingManager.h"
#include "TrafficSimulation.h"
#include "FixedTimeController.h"
#include "WebsterController.h"
#include "QLearningController.h"
#include "DqnController.h"
#include "Statistics.h"
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

static const int controllernum = 4;
static const char* controllernames[controllernum] = {"Sabit zamanli 20/20 sn", "Webster", "Q-learning", "DQN"};

struct Measurement {
	std::vector<double> wait[controllernum];
	std::vector<double> travel[controllernum];
	std::vector<double> blocked[controllernum];
	int finished[controllernum] = {0, 0, 0, 0};
	int collisions[controllernum] = {0, 0, 0, 0};
};

static std::string readText(const std::string& path) {
	std::ifstream file(path);
	std::stringstream text;
	text << file.rdbuf();
	return text.str();
}

static void writeText(const std::string& path, const std::string& text) {
	std::ofstream file(path);
	file << text;
}

static Measurement measure(const ScenarioSpec& spec, const DemandProfileSet& profiles, QLearningController& qlearning, DqnController& dqn) {
	Measurement measurement;
	for(unsigned int seed = spec.firstseed; seed <= spec.lastseed; seed++) {
		RoadNetwork network;
		TrafficScenario scenario;
		ScenarioSet::build(spec, profiles, seed, network, scenario);
		FixedTimeController fixed;
		WebsterController webster;
		TrafficController* controllers[controllernum] = {&fixed, &webster, &qlearning, &dqn};
		for(int i = 0; i < controllernum; i++) {
			TrafficSimulation simulation;
			simulation.setup(network, scenario, controllers[i]);
			simulation.run();
			SimResults results = simulation.getResults();
			measurement.wait[i].push_back(results.meanwaittime);
			measurement.travel[i].push_back(results.meantraveltime);
			measurement.blocked[i].push_back(results.blockedtime);
			measurement.finished[i] += results.status == TrafficSimulation::STATUS_FINISHED;
			measurement.collisions[i] += results.collisions;
		}
	}
	return measurement;
}

// DQN eğitimi: bölümler sırayla koşar, her bölümün geçişleri bitince ağ öğrenir.
static void trainDqn(DqnController& dqn, const std::vector<ScenarioSpec>& specs, const DemandProfileSet& profiles) {
	unsigned int longest = 0;
	for(const ScenarioSpec& spec : specs) longest = std::max(longest, spec.lastseed - spec.firstseed);
	int episode = 0;
	for(unsigned int offset = 0; offset <= longest; offset++) {
		for(const ScenarioSpec& spec : specs) {
			if(spec.firstseed + offset > spec.lastseed) continue;
			RoadNetwork network;
			TrafficScenario scenario;
			if(!ScenarioSet::build(spec, profiles, spec.firstseed + offset, network, scenario)) continue;
			std::vector<DqnTransition> transitions;
			dqn.setRecorder(&transitions);
			dqn.seedRandom(++episode);
			TrafficSimulation simulation;
			if(!simulation.setup(network, scenario, &dqn)) continue;
			simulation.run();
			dqn.learn(transitions);
			dqn.decayEpsilon();
		}
	}
	dqn.setRecorder(nullptr);
	dqn.setLearning(false);
}

int main(int argc, char** argv) {
	std::string output = argc > 1 ? argv[1] : "tests/_build";
	bool neighborinfo = argc > 2 ? std::string(argv[2]) != "0" : true;
	float switchcost = argc > 3 ? std::stof(argv[3]) : 1.0f;
	bool savemodel = argc > 4 ? std::string(argv[4]) != "0" : true;
	DemandProfileSet profiles;
	profiles.loadFromJson(readText("assets/files/demand_profiles.json"));
	ScenarioSet set;
	std::string error;
	if(!set.loadFromJson(readText("assets/files/scenarios.json"), &error)) {
		std::printf("scenarios.json: %s\n", error.c_str());
		return 1;
	}
	DqnController dqn;
	QLearningController qlearning;
	qlearning.setNeighborInfo(neighborinfo);
	qlearning.setSwitchCost(switchcost);
	TrainingManager trainer;
	if(!trainer.train(qlearning, set.getSpecs(false), profiles, &error)) {
		std::printf("training: %s\n", error.c_str());
		return 1;
	}
	trainDqn(dqn, set.getSpecs(false), profiles);
	if(savemodel) {
		writeText("assets/files/qtable.json", qlearning.getTable().serialize());
		writeText("assets/files/dqn.json", dqn.serialize());
	}
	std::string curve = "episode,meanwait\n";
	std::vector<float> learningcurve = trainer.getLearningCurve();
	for(int i = 0; i < (int)learningcurve.size(); i++) curve += std::to_string(i + 1) + "," + std::to_string(learningcurve[i]) + "\n";
	writeText(output + "/learning_curve.csv", curve);
	std::vector<float> learned = trainer.getLearningCurve();
	double lastwait = 0.0;
	int lastnum = std::min(90, (int)learned.size());
	for(int i = (int)learned.size() - lastnum; i < (int)learned.size(); i++) lastwait += learned[i];
	std::printf("training: neighbour info %d, switch cost %.1f, %d episodes, %d states, epsilon %.3f, last %d episodes mean wait %.2f s\n\n", neighborinfo, switchcost, trainer.getEpisodeNum(), qlearning.getTable().getStateNum(), qlearning.getTable().getEpsilon(), lastnum, lastwait / std::max(1, lastnum));
	std::string csv = "scenario,controller,n,wait_mean,wait_sd,wait_ci,travel_mean,travel_sd,finished,collisions,t_vs_fixed,t_vs_webster,blocked_mean\n";
	for(const ScenarioSpec& spec : set.getSpecs(true)) {
		Measurement measurement = measure(spec, profiles, qlearning, dqn);
		std::printf("%s (%u tekrar)\n", spec.name.c_str(), spec.lastseed - spec.firstseed + 1);
		for(int i = 0; i < controllernum; i++) {
			Summary wait = Statistics::summarize(measurement.wait[i]);
			Summary travel = Statistics::summarize(measurement.travel[i]);
			Summary blocked = Statistics::summarize(measurement.blocked[i]);
			PairedTest versusfixed = Statistics::pairedTTest(measurement.wait[i], measurement.wait[0]);
			PairedTest versuswebster = Statistics::pairedTTest(measurement.wait[i], measurement.wait[1]);
			std::printf("  %-24s bekleme %6.2f (ss %5.2f, GA %4.2f)  yolculuk %6.2f (ss %5.2f)  biten %2d/%d  carpisma %d", controllernames[i], wait.mean, wait.sd, wait.ci, travel.mean, travel.sd, measurement.finished[i], wait.count, measurement.collisions[i]);
			if(i > 0) std::printf("  t(sabit) %6.2f%s", versusfixed.t, versusfixed.significant01 ? "**" : versusfixed.significant05 ? "*" : "");
			if(i > 1) std::printf("  t(Webster) %6.2f%s", versuswebster.t, versuswebster.significant01 ? "**" : versuswebster.significant05 ? "*" : "");
			std::printf("\n");
			char line[512];
			std::snprintf(line, sizeof(line), "%s,%s,%d,%.3f,%.3f,%.3f,%.3f,%.3f,%d,%d,%.3f,%.3f,%.3f\n", spec.name.c_str(), controllernames[i], wait.count, wait.mean, wait.sd, wait.ci, travel.mean, travel.sd, measurement.finished[i], measurement.collisions[i], i > 0 ? versusfixed.t : 0.0, i > 1 ? versuswebster.t : 0.0, blocked.mean);
			csv += line;
		}
	}
	writeText(output + "/results.csv", csv);
	return 0;
}
