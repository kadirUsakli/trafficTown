/*
 * Statistics.h
 *
 *  Created on: Nov 12, 2026
 *      Author: Abdulkadir Uşakli
 */

#ifndef STATISTICS_H_
#define STATISTICS_H_

#include <vector>

struct Summary {
	int count = 0;
	double mean = 0.0;
	double sd = 0.0;
	double ci = 0.0;
};

struct PairedTest {
	double meandifference = 0.0;
	double t = 0.0;
	int freedom = 0;
	bool significant05 = false;
	bool significant01 = false;
};

class Statistics {
public:
	static Summary summarize(const std::vector<double>& values);
	static PairedTest pairedTTest(const std::vector<double>& first, const std::vector<double>& second);
	static double criticalT(int freedom, bool strict);
};

#endif /* STATISTICS_H_ */
