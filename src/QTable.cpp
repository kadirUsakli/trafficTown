/*
 * QTable.cpp
 *
 *  Created on: Oct 21, 2026
 *      Author: Abdulkadir Uşakli
 */

#include "QTable.h"
#include "json.hpp"
#include <algorithm>

QTable::QTable(int actionnum, const QLearningConfig& config) {
	this->actionnum = std::max(1, actionnum);
	this->config = config;
	random.seed(1);
}

float QTable::getValue(uint64_t state, int action) const {
	auto found = values.find(state);
	if(found == values.end() || action < 0 || action >= actionnum) return 0.0f;
	return found->second[action];
}

float QTable::getMaxValue(uint64_t state) const {
	auto found = values.find(state);
	if(found == values.end()) return 0.0f;
	return *std::max_element(found->second.begin(), found->second.end());
}

int QTable::getGreedyAction(uint64_t state) const {
	auto found = values.find(state);
	if(found == values.end()) return 0;
	return std::max_element(found->second.begin(), found->second.end()) - found->second.begin();
}

int QTable::selectAction(uint64_t state) {
	if(random.uniform() < config.epsilon) return random.range(actionnum);
	return getGreedyAction(state);
}

float QTable::update(uint64_t state, int action, float reward, uint64_t nextstate, bool terminal) {
	if(action < 0 || action >= actionnum) return 0.0f;
	std::vector<float>& row = values.emplace(state, std::vector<float>(actionnum, 0.0f)).first->second;
	float target = reward + (terminal ? 0.0f : config.discount * getMaxValue(nextstate));
	float delta = target - row[action];
	row[action] += config.learningrate * delta;
	return delta;
}

void QTable::decayEpsilon() {
	config.epsilon = std::max(config.epsilonmin, config.epsilon * config.epsilondecay);
}

void QTable::seedRandom(uint64_t seed) {
	random.seed(seed);
}

float QTable::getEpsilon() const {
	return config.epsilon;
}

void QTable::setEpsilon(float epsilon) {
	config.epsilon = std::min(std::max(epsilon, 0.0f), 1.0f);
}

int QTable::getStateNum() const {
	return values.size();
}

std::string QTable::serialize() const {
	nlohmann::json root;
	root["epsilon"] = config.epsilon;
	root["values"] = values;
	return root.dump();
}

bool QTable::deserialize(const std::string& text) {
	try {
		nlohmann::json root = nlohmann::json::parse(text);
		std::map<uint64_t, std::vector<float>> loaded = root.at("values").get<std::map<uint64_t, std::vector<float>>>();
		for(const auto& row : loaded) {
			if((int)row.second.size() != actionnum) return false;
		}
		values = loaded;
		setEpsilon(root.at("epsilon").get<float>());
	} catch(const std::exception&) {
		return false;
	}
	return true;
}
