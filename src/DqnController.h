/*
 * DqnController.h
 *
 *  Created on: Nov 27, 2026
 *      Author: Abdulkadir Uşakli
 */

#ifndef DQNCONTROLLER_H_
#define DQNCONTROLLER_H_

#include "TrafficController.h"
#include "RandomGenerator.h"
#include <array>
#include <map>
#include <string>
#include <vector>

// Derin Q-ağı: tablo yerine küçük bir sinir ağı Q(s, a) değerini tahmin eder.
// Eylemler QLearningController ile aynıdır: 0 = fazı koru, 1 = sonraki faza geç.
struct DqnTransition {
	static constexpr int featurenum = 12;
	std::array<float, featurenum> state;
	int action;
	float reward;
	std::array<float, featurenum> nextstate;
};

class DqnController : public TrafficController {
public:
	static constexpr int featurenum = DqnTransition::featurenum;
	static constexpr int hiddennum = 16;

	DqnController();
	virtual ~DqnController();

	void reset() override;
	int decide(const SignalObservation& observation) override;

	void setLearning(bool learning);
	void setRecorder(std::vector<DqnTransition>* recorder);
	void seedRandom(uint64_t seed);
	void decayEpsilon();
	float getEpsilon() const;
	void setEpsilon(float epsilon);

	// Kaydedilen geçişlerle ağı eğitir; hedef ağ eğitim başında güncellenir.
	void learn(const std::vector<DqnTransition>& transitions);

	std::string serialize() const;
	bool deserialize(const std::string& text);

	static std::array<float, featurenum> encodeState(const SignalObservation& observation);

private:
	struct Network {
		std::vector<float> w1, b1, w2, b2;
	};
	struct Decision {
		std::array<float, featurenum> state;
		int action;
		float cost;
	};

	void initNetwork();
	static void forward(const Network& net, const std::array<float, featurenum>& input, float* hidden, float* output);
	int getGreedyAction(const std::array<float, featurenum>& state) const;

	Network network;
	Network target;
	bool learning;
	float epsilon;
	float learningrate;
	float discount;
	float switchcost;
	RandomGenerator random;
	std::vector<DqnTransition>* recorder;
	std::map<int, Decision> lastdecisions;
};

#endif /* DQNCONTROLLER_H_ */
