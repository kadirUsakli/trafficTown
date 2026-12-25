/*
 * DqnController.cpp
 *
 *  Created on: Nov 27, 2026
 *      Author: Abdulkadir Uşakli
 */

#include "DqnController.h"
#include "QLearningController.h"
#include "json.hpp"
#include <algorithm>
#include <cmath>

DqnController::DqnController() {
	learning = true;
	epsilon = 1.0f;
	learningrate = 0.01f;
	discount = 0.9f;
	switchcost = 1.0f;
	recorder = nullptr;
	random.seed(1);
	initNetwork();
}

DqnController::~DqnController() {
}

void DqnController::initNetwork() {
	network.w1.resize(hiddennum * featurenum);
	network.b1.assign(hiddennum, 0.0f);
	network.w2.resize(2 * hiddennum);
	network.b2.assign(2, 0.0f);
	for(float& weight : network.w1) weight = random.uniform(-0.3f, 0.3f);
	for(float& weight : network.w2) weight = random.uniform(-0.3f, 0.3f);
	target = network;
}

void DqnController::reset() {
	lastdecisions.clear();
}

int DqnController::decide(const SignalObservation& observation) {
	if(observation.phasetime < observation.mingreen) return observation.phase;
	std::array<float, featurenum> state = encodeState(observation);
	float cost = QLearningController::getCost(observation);
	auto last = lastdecisions.find(observation.signal);
	if(last != lastdecisions.end() && recorder) {
		float reward = last->second.cost - cost - (last->second.action == 1 ? switchcost : 0.0f);
		recorder->push_back({last->second.state, last->second.action, reward, state});
	}
	bool exploring = learning || recorder;
	int action = (exploring && random.uniform() < epsilon) ? random.range(2) : getGreedyAction(state);
	lastdecisions[observation.signal] = {state, action, cost};
	return action == 1 ? observation.getNextPhase() : observation.phase;
}

void DqnController::setLearning(bool learning) {
	this->learning = learning;
}

void DqnController::setRecorder(std::vector<DqnTransition>* recorder) {
	this->recorder = recorder;
}

void DqnController::seedRandom(uint64_t seed) {
	random.seed(seed);
}

void DqnController::decayEpsilon() {
	epsilon = std::max(0.05f, epsilon * 0.995f);
}

float DqnController::getEpsilon() const {
	return epsilon;
}

void DqnController::setEpsilon(float epsilon) {
	this->epsilon = std::min(std::max(epsilon, 0.0f), 1.0f);
}

void DqnController::forward(const Network& net, const std::array<float, featurenum>& input, float* hidden, float* output) {
	for(int h = 0; h < hiddennum; h++) {
		float sum = net.b1[h];
		for(int i = 0; i < featurenum; i++) sum += net.w1[h * featurenum + i] * input[i];
		hidden[h] = std::max(0.0f, sum);
	}
	for(int a = 0; a < 2; a++) {
		float sum = net.b2[a];
		for(int h = 0; h < hiddennum; h++) sum += net.w2[a * hiddennum + h] * hidden[h];
		output[a] = sum;
	}
}

int DqnController::getGreedyAction(const std::array<float, featurenum>& state) const {
	float hidden[hiddennum];
	float output[2];
	forward(network, state, hidden, output);
	return output[1] > output[0] ? 1 : 0;
}

void DqnController::learn(const std::vector<DqnTransition>& transitions) {
	target = network;
	float hidden[hiddennum], nexthidden[hiddennum], output[2], nextoutput[2];
	for(const DqnTransition& transition : transitions) {
		forward(target, transition.nextstate, nexthidden, nextoutput);
		float goal = transition.reward + discount * std::max(nextoutput[0], nextoutput[1]);
		forward(network, transition.state, hidden, output);
		float error = std::min(std::max(output[transition.action] - goal, -5.0f), 5.0f);
		int a = transition.action;
		for(int h = 0; h < hiddennum; h++) {
			float hiddenerror = hidden[h] > 0.0f ? error * network.w2[a * hiddennum + h] : 0.0f;
			network.w2[a * hiddennum + h] -= learningrate * error * hidden[h];
			for(int i = 0; i < featurenum; i++) network.w1[h * featurenum + i] -= learningrate * hiddenerror * transition.state[i];
			network.b1[h] -= learningrate * hiddenerror;
		}
		network.b2[a] -= learningrate * error;
	}
}

std::string DqnController::serialize() const {
	nlohmann::json root;
	root["epsilon"] = epsilon;
	root["w1"] = network.w1;
	root["b1"] = network.b1;
	root["w2"] = network.w2;
	root["b2"] = network.b2;
	return root.dump();
}

bool DqnController::deserialize(const std::string& text) {
	try {
		nlohmann::json root = nlohmann::json::parse(text);
		Network loaded;
		loaded.w1 = root.at("w1").get<std::vector<float>>();
		loaded.b1 = root.at("b1").get<std::vector<float>>();
		loaded.w2 = root.at("w2").get<std::vector<float>>();
		loaded.b2 = root.at("b2").get<std::vector<float>>();
		if((int)loaded.w1.size() != hiddennum * featurenum || (int)loaded.b1.size() != hiddennum) return false;
		if((int)loaded.w2.size() != 2 * hiddennum || loaded.b2.size() != 2) return false;
		network = loaded;
		target = loaded;
		setEpsilon(root.at("epsilon").get<float>());
	} catch(const std::exception&) {
		return false;
	}
	return true;
}

std::array<float, DqnController::featurenum> DqnController::encodeState(const SignalObservation& observation) {
	std::array<float, featurenum> state;
	for(int side = 0; side < 4; side++) state[side] = std::min(observation.queues[side] / 8.0f, 1.0f);
	bool northsouthgreen = observation.isArmInPhase(0, observation.phase) || observation.isArmInPhase(2, observation.phase);
	state[4] = northsouthgreen ? 1.0f : 0.0f;
	state[5] = std::min(observation.phasetime / 40.0f, 1.0f);
	state[6] = std::min(observation.headwait / 60.0f, 1.0f);
	int waitingsides = northsouthgreen ? 1 : 0;
	state[7] = std::min((observation.approaching[waitingsides] + observation.approaching[waitingsides + 2]) / 6.0f, 1.0f);
	state[8] = 0.0f;
	for(int side = 0; side < 4; side++) {
		if(observation.exitspace[side] >= 0.0f && observation.exitspace[side] < 1.1f) state[8] = 1.0f;
	}
	float total = 0.0f;
	for(int side = 0; side < 4; side++) total += observation.queues[side];
	state[9] = std::min(total / 16.0f, 1.0f);
	state[10] = std::min(std::abs(observation.queues[0] + observation.queues[2] - observation.queues[1] - observation.queues[3]) / 8.0f, 1.0f);
	state[11] = 1.0f;
	return state;
}
