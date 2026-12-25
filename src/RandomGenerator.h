/*
 * RandomGenerator.h
 *
 *  Created on: Oct 21, 2026
 *      Author: Hasan Cem Eren
 */

#ifndef RANDOMGENERATOR_H_
#define RANDOMGENERATOR_H_

#include <cstdint>

struct RandomGenerator {
	uint64_t state = 0x9E3779B97F4A7C15ull;

	void seed(uint64_t value) {
		state = value * 0x9E3779B97F4A7C15ull + 0x632BE59BD9B4E019ull;
		next();
	}

	uint64_t next() {
		state += 0x9E3779B97F4A7C15ull;
		uint64_t z = state;
		z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
		z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
		return z ^ (z >> 31);
	}

	float uniform() {
		return (float)((next() >> 40) * (1.0 / 16777216.0));
	}

	float uniform(float minvalue, float maxvalue) {
		return minvalue + (maxvalue - minvalue) * uniform();
	}

	int range(int count) {
		if(count <= 0) return 0;
		return (int)(next() % (uint64_t)count);
	}
};

#endif /* RANDOMGENERATOR_H_ */
