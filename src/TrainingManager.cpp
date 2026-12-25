/*
 * TrainingManager.cpp
 *
 *  Created on: Nov 12, 2026
 *      Author: Abdulkadir Uşakli
 */

#include "TrainingManager.h"
#include "TrafficSimulation.h"
#include <algorithm>

TrainingManager::TrainingManager() {
	threadnum = std::max(1u, std::thread::hardware_concurrency());
	running = false;
	cancelled = false;
	episodenum = 0;
	totalepisodenum = 0;
}

TrainingManager::~TrainingManager() {
	cancel();
	if(worker.joinable()) worker.join();
}

bool TrainingManager::train(QLearningController& controller, const std::vector<ScenarioSpec>& specs, const DemandProfileSet& profiles, std::string* error) {
	cancelled = false;
	return runTraining(controller, specs, profiles, error);
}

bool TrainingManager::runTraining(QLearningController& controller, const std::vector<ScenarioSpec>& specs, const DemandProfileSet& profiles, std::string* error) {
	std::vector<Episode> episodes;
	if(!makeEpisodes(specs, episodes, error)) return false;
	{
		std::lock_guard<std::mutex> lock(curvemutex);
		learningcurve.clear();
	}
	episodenum = 0;
	totalepisodenum = episodes.size();
	for(int first = 0; first < (int)episodes.size() && !cancelled; first += threadnum) {
		int batch = std::min(threadnum, (int)episodes.size() - first);
		std::vector<std::vector<Transition>> transitions(batch);
		std::vector<float> waits(batch, 0.0f);
		std::vector<std::thread> threads;
		for(int i = 0; i < batch; i++) {
			QLearningController policy = controller;
			policy.setLearning(false);
			policy.getTable().seedRandom(first + i + 1);
			threads.emplace_back(runEpisode, episodes[first + i], std::cref(profiles), policy, &transitions[i], &waits[i]);
		}
		for(std::thread& thread : threads) thread.join();
		for(int i = 0; i < batch; i++) {
			for(const Transition& transition : transitions[i]) controller.getTable().update(transition.state, transition.action, transition.reward, transition.nextstate);
			controller.getTable().decayEpsilon();
			std::lock_guard<std::mutex> lock(curvemutex);
			learningcurve.push_back(waits[i]);
			episodenum++;
		}
	}
	controller.setLearning(false);
	return true;
}

bool TrainingManager::start(QLearningController& controller, const std::vector<ScenarioSpec>& specs, const DemandProfileSet& profiles, std::string* error) {
	if(running) return false;
	std::vector<Episode> episodes;
	if(!makeEpisodes(specs, episodes, error)) return false;
	if(worker.joinable()) worker.join();
	running = true;
	cancelled = false;
	totalepisodenum = episodes.size();
	episodenum = 0;
	worker = std::thread([this, &controller, specs, &profiles]() {
		runTraining(controller, specs, profiles, nullptr);
		running = false;
	});
	return true;
}

bool TrainingManager::startDqn(DqnController& controller, const std::vector<ScenarioSpec>& specs, const DemandProfileSet& profiles, std::string* error) {
	// DQN tek ag uzerinde ogrendigi icin bolumler sirayla kosar (Q-learning gibi paralel degil)
	if(running) return false;
	std::vector<Episode> episodes;
	if(!makeEpisodes(specs, episodes, error)) return false;
	if(worker.joinable()) worker.join();
	running = true;
	cancelled = false;
	totalepisodenum = episodes.size();
	episodenum = 0;
	{
		std::lock_guard<std::mutex> lock(curvemutex);
		learningcurve.clear();
	}
	worker = std::thread([this, &controller, episodes, &profiles]() {
		runDqnTraining(controller, episodes, profiles);
		running = false;
	});
	return true;
}

void TrainingManager::runDqnTraining(DqnController& controller, const std::vector<Episode>& episodes, const DemandProfileSet& profiles) {
	controller.setLearning(true);
	for(int i = 0; i < (int)episodes.size() && !cancelled; i++) {
		RoadNetwork network;
		TrafficScenario scenario;
		if(!ScenarioSet::build(episodes[i].spec, profiles, episodes[i].seed, network, scenario)) continue;
		std::vector<DqnTransition> transitions;
		controller.setRecorder(&transitions);
		controller.seedRandom(i + 1);
		TrafficSimulation simulation;
		if(!simulation.setup(network, scenario, &controller)) continue;
		simulation.run();
		controller.learn(transitions);
		controller.decayEpsilon();
		std::lock_guard<std::mutex> lock(curvemutex);
		learningcurve.push_back(simulation.getResults().meanwaittime);
		episodenum++;
	}
	controller.setRecorder(nullptr);
	controller.setLearning(false);
}

void TrainingManager::cancel() {
	cancelled = true;
}

void TrainingManager::setThreadNum(int threadnum) {
	this->threadnum = std::max(1, threadnum);
}

bool TrainingManager::isRunning() const {
	return running;
}

bool TrainingManager::isCancelled() const {
	return cancelled;
}

int TrainingManager::getThreadNum() const {
	return threadnum;
}

int TrainingManager::getEpisodeNum() const {
	return episodenum;
}

int TrainingManager::getTotalEpisodeNum() const {
	return totalepisodenum;
}

std::vector<float> TrainingManager::getLearningCurve() const {
	std::lock_guard<std::mutex> lock(curvemutex);
	return learningcurve;
}

bool TrainingManager::makeEpisodes(const std::vector<ScenarioSpec>& specs, std::vector<Episode>& episodes, std::string* error) {
	unsigned int longest = 0;
	for(const ScenarioSpec& spec : specs) {
		if(spec.test) {
			if(error) *error = "test senaryosu eğitimde kullanılamaz: " + spec.name;
			return false;
		}
		longest = std::max(longest, spec.lastseed - spec.firstseed);
	}
	for(unsigned int offset = 0; offset <= longest; offset++) {
		for(const ScenarioSpec& spec : specs) {
			if(spec.firstseed + offset <= spec.lastseed) episodes.push_back({spec, spec.firstseed + offset});
		}
	}
	return true;
}

void TrainingManager::runEpisode(const Episode& episode, const DemandProfileSet& profiles, QLearningController policy, std::vector<Transition>* transitions, float* meanwait) {
	RoadNetwork network;
	TrafficScenario scenario;
	if(!ScenarioSet::build(episode.spec, profiles, episode.seed, network, scenario)) return;
	policy.setRecorder(transitions);
	TrafficSimulation simulation;
	if(!simulation.setup(network, scenario, &policy)) return;
	simulation.run();
	*meanwait = simulation.getResults().meanwaittime;
}
