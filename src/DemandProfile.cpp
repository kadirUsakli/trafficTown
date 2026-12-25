/*
 * DemandProfile.cpp
 *
 *  Created on: Oct 21, 2026
 *      Author: Abdulkadir Uşakli
 */

#include "DemandProfile.h"
#include "json.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

static const DemandProfile emptyprofile;

float wrapDay(float seconds) {
	float wrapped = std::fmod(seconds, 86400.0f);
	if(wrapped < 0.0f) wrapped += 86400.0f;
	return wrapped;
}

std::string formatClock(float seconds, bool showseconds) {
	int total = (int)std::floor(wrapDay(seconds));
	char buffer[16];
	if(showseconds) std::snprintf(buffer, sizeof(buffer), "%02d:%02d:%02d", total / 3600, (total / 60) % 60, total % 60);
	else std::snprintf(buffer, sizeof(buffer), "%02d:%02d", total / 3600, (total / 60) % 60);
	return buffer;
}

float DemandProfile::getRate(float secondofday) const {
	float hours = wrapDay(secondofday) / 3600.0f;
	int hour = (int)hours % 24;
	float fraction = hours - std::floor(hours);
	float perminute = rates[hour] + (rates[(hour + 1) % 24] - rates[hour]) * fraction;
	return std::max(0.0f, perminute) / 60.0f;
}

float DemandProfile::getMaxRate(float starttime, float duration) const {
	float maxrate = std::max(getRate(starttime), getRate(starttime + duration));
	int firsthour = (int)std::ceil(starttime / 3600.0f);
	for(int hour = firsthour; hour * 3600.0f <= starttime + duration; hour++) maxrate = std::max(maxrate, getRate(hour * 3600.0f));
	return maxrate;
}

float DemandProfile::getExpectedCount(float starttime, float duration) const {
	double total = 0.0;
	for(float t = 0.0f; t < duration; t += 10.0f) {
		float span = std::min(10.0f, duration - t);
		total += getRate(starttime + t + span * 0.5f) * span;
	}
	return total;
}

bool DemandProfileSet::loadFromJson(const std::string& text, std::string* error) {
	try {
		nlohmann::json root = nlohmann::json::parse(text);
		std::vector<DemandProfile> loaded;
		for(const nlohmann::json& item : root.at("profiles")) {
			DemandProfile profile;
			profile.name = item.at("name");
			profile.label = item.value("label", profile.name);
			const nlohmann::json& rates = item.at("rates");
			if(rates.size() != 24) throw std::runtime_error(profile.name + " needs 24 hourly rates");
			for(int hour = 0; hour < 24; hour++) profile.rates[hour] = std::max(0.0f, rates[hour].get<float>());
			loaded.push_back(profile);
		}
		profiles = loaded;
	} catch(const std::exception& e) {
		if(error) *error = e.what();
		return false;
	}
	return true;
}

int DemandProfileSet::getProfileNum() const {
	return profiles.size();
}

const DemandProfile& DemandProfileSet::getProfile(int index) const {
	if(index < 0 || index >= (int)profiles.size()) return emptyprofile;
	return profiles[index];
}

int DemandProfileSet::findProfile(const std::string& name) const {
	for(int i = 0; i < (int)profiles.size(); i++) if(profiles[i].name == name) return i;
	return -1;
}
