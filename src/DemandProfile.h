/*
 * DemandProfile.h
 *
 *  Created on: Oct 21, 2026
 *      Author: Abdulkadir Uşakli
 */

#ifndef DEMANDPROFILE_H_
#define DEMANDPROFILE_H_

#include <string>
#include <vector>

float wrapDay(float seconds);
std::string formatClock(float seconds, bool showseconds = true);

struct DemandProfile {
	std::string name;
	std::string label;
	float rates[24] = {};

	float getRate(float secondofday) const;
	float getMaxRate(float starttime, float duration) const;
	float getExpectedCount(float starttime, float duration) const;
};

class DemandProfileSet {
public:
	bool loadFromJson(const std::string& text, std::string* error = nullptr);

	int getProfileNum() const;
	const DemandProfile& getProfile(int index) const;
	int findProfile(const std::string& name) const;

private:
	std::vector<DemandProfile> profiles;
};

#endif /* DEMANDPROFILE_H_ */
