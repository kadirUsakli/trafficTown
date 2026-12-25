/*
 * TrainingManager.h
 *
 *  Created on: Nov 12, 2026
 *      Author: Abdulkadir Uşakli
 */

#ifndef TRAININGMANAGER_H_
#define TRAININGMANAGER_H_

#include "ScenarioSet.h"
#include "QLearningController.h"
#include "DqnController.h"
#include <atomic>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

class TrainingManager {
public:
	TrainingManager();
	virtual ~TrainingManager();

	bool train(QLearningController& controller, const std::vector<ScenarioSpec>& specs, const DemandProfileSet& profiles, std::string* error = nullptr);
	bool start(QLearningController& controller, const std::vector<ScenarioSpec>& specs, const DemandProfileSet& profiles, std::string* error = nullptr);
	bool startDqn(DqnController& controller, const std::vector<ScenarioSpec>& specs, const DemandProfileSet& profiles, std::string* error = nullptr);
	void cancel();
	void setThreadNum(int threadnum);

	bool isRunning() const;
	bool isCancelled() const;
	int getThreadNum() const;
	int getEpisodeNum() const;
	int getTotalEpisodeNum() const;
	std::vector<float> getLearningCurve() const;

private:
	struct Episode {
		ScenarioSpec spec;
		unsigned int seed;
	};

	bool runTraining(QLearningController& controller, const std::vector<ScenarioSpec>& specs, const DemandProfileSet& profiles, std::string* error);
	void runDqnTraining(DqnController& controller, const std::vector<Episode>& episodes, const DemandProfileSet& profiles);
	bool makeEpisodes(const std::vector<ScenarioSpec>& specs, std::vector<Episode>& episodes, std::string* error);
	static void runEpisode(const Episode& episode, const DemandProfileSet& profiles, QLearningController policy, std::vector<Transition>* transitions, float* meanwait);

	int threadnum;
	std::thread worker;
	std::atomic<bool> running;
	std::atomic<bool> cancelled;
	std::atomic<int> episodenum;
	std::atomic<int> totalepisodenum;
	mutable std::mutex curvemutex;
	std::vector<float> learningcurve;
};

#endif /* TRAININGMANAGER_H_ */
