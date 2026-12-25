/*
 * QTable.h
 *
 *  Created on: Oct 21, 2026
 *      Author: Abdulkadir Uşakli
 */

#ifndef QTABLE_H_
#define QTABLE_H_

#include "RandomGenerator.h"
#include <cstdint>
#include <map>
#include <string>
#include <vector>

struct QLearningConfig {
	float learningrate = 0.1f;
	float discount = 0.9f;
	float epsilon = 1.0f;
	float epsilonmin = 0.05f;
	float epsilondecay = 0.995f;
};

class QTable {
public:
	QTable(int actionnum = 2, const QLearningConfig& config = QLearningConfig());

	float getValue(uint64_t state, int action) const;
	float getMaxValue(uint64_t state) const;
	int getGreedyAction(uint64_t state) const;
	int selectAction(uint64_t state);
	float update(uint64_t state, int action, float reward, uint64_t nextstate, bool terminal = false);
	void decayEpsilon();
	void seedRandom(uint64_t seed);
	float getEpsilon() const;
	void setEpsilon(float epsilon);
	int getStateNum() const;

	std::string serialize() const;
	bool deserialize(const std::string& text);

private:
	int actionnum;
	QLearningConfig config;
	RandomGenerator random;
	std::map<uint64_t, std::vector<float>> values;
};

#endif /* QTABLE_H_ */
