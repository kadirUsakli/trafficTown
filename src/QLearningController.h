/*
 * QLearningController.h
 *
 *  Created on: Oct 28, 2026
 *      Author: Abdulkadir Uşakli
 */

#ifndef QLEARNINGCONTROLLER_H_
#define QLEARNINGCONTROLLER_H_

#include "TrafficController.h"
#include "QTable.h"
#include <map>
#include <vector>

struct Transition {
	uint64_t state;
	int action;
	float reward;
	uint64_t nextstate;
};

class QLearningController : public TrafficController {
public:
	static constexpr int localstatenum = 4 * 4 * 4 * 4 * 2 * 4 * 4;
	static constexpr int neighborstatenum = 3 * 2;
	static constexpr int statenum = localstatenum * neighborstatenum;

	QLearningController();
	virtual ~QLearningController();

	void reset() override;
	int decide(const SignalObservation& observation) override;

	void setLearning(bool learning);
	void setNeighborInfo(bool enabled);
	void setSwitchCost(float cost);
	bool usesNeighborInfo() const;
	void setRecorder(std::vector<Transition>* recorder);
	QTable& getTable();

	int encodeState(const SignalObservation& observation) const;
	static float getCost(const SignalObservation& observation);

private:
	struct Decision {
		int state;
		int action;
		float cost;
	};

	QTable table;
	bool learning;
	bool neighborinfo;
	float switchcost;
	std::vector<Transition>* recorder;
	std::map<int, Decision> lastdecisions;
};

#endif /* QLEARNINGCONTROLLER_H_ */
