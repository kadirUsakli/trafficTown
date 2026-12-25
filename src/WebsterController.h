/*
 * WebsterController.h
 *
 *  Created on: Oct 21, 2026
 *      Author: Abdulkadir Uşakli
 */

#ifndef WEBSTERCONTROLLER_H_
#define WEBSTERCONTROLLER_H_

#include "TrafficController.h"
#include <map>

struct WebsterPlan {
	bool hasflows = false;
	float lastupdate = 0.0f;
	int lastarrivals[4] = {0, 0, 0, 0};
	float flows[4] = {0.0f, 0.0f, 0.0f, 0.0f};
	float greens[SignalObservation::maxphasenum] = {0.0f, 0.0f, 0.0f, 0.0f};
	float flowratios[SignalObservation::maxphasenum] = {0.0f, 0.0f, 0.0f, 0.0f};
	float cycle = 0.0f;
	float totalratio = 0.0f;
	float losttime = 0.0f;
	int updates = 0;
};

class WebsterController : public TrafficController {
public:
	WebsterController();
	virtual ~WebsterController();

	void reset() override;
	int decide(const SignalObservation& observation) override;

	const WebsterPlan* getPlan(int signal) const;

private:
	void updatePlan(WebsterPlan& plan, const SignalObservation& observation);

	std::map<int, WebsterPlan> plans;
};

#endif /* WEBSTERCONTROLLER_H_ */
