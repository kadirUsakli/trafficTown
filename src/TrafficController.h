/*
 * TrafficController.h
 *
 *  Created on: Oct 7, 2026
 *      Author: Abdulkadir Uşakli
 */

#ifndef TRAFFICCONTROLLER_H_
#define TRAFFICCONTROLLER_H_

struct SignalObservation {
	static constexpr int STATE_GREEN = 0;
	static constexpr int STATE_YELLOW = 1;
	static constexpr int STATE_ALLRED = 2;
	static constexpr int maxphasenum = 4;

	int signal = -1;
	int phase = 0;
	int phasenum = 0;
	int phasearms[maxphasenum] = {0, 0, 0, 0};
	int state = STATE_GREEN;
	float phasetime = 0.0f;
	float time = 0.0f;
	float mingreen = 0.0f;
	float maxgreen = 0.0f;
	float changetime = 0.0f;
	int arrivals[4] = {0, 0, 0, 0};
	int queues[4] = {0, 0, 0, 0};
	int approaching[4] = {0, 0, 0, 0};
	float exitspace[4] = {-1.0f, -1.0f, -1.0f, -1.0f};
	float headwait = 0.0f;

	int getNextPhase() const;
	bool isArmInPhase(int side, int phaseindex) const;
};

class TrafficController {
public:
	TrafficController();
	virtual ~TrafficController();

	virtual void reset();
	virtual int decide(const SignalObservation& observation) = 0;
};

#endif /* TRAFFICCONTROLLER_H_ */
