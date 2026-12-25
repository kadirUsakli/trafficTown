/*
 * FixedTimeController.h
 *
 *  Created on: Oct 7, 2026
 *      Author: Abdulkadir Uşakli
 */

#ifndef FIXEDTIMECONTROLLER_H_
#define FIXEDTIMECONTROLLER_H_

#include "TrafficController.h"
#include <vector>

class FixedTimeController : public TrafficController {
public:
	FixedTimeController(float greentime = 20.0f);
	virtual ~FixedTimeController();

	int decide(const SignalObservation& observation) override;

	void setGreenTimes(const std::vector<float>& greentimes);
	float getGreenTime(int phase) const;

private:
	std::vector<float> greentimes;
};

#endif /* FIXEDTIMECONTROLLER_H_ */
