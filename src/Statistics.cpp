/*
 * Statistics.cpp
 *
 *  Created on: Nov 12, 2026
 *      Author: Abdulkadir Uşakli
 */

#include "Statistics.h"
#include <cmath>

static const int tablesize = 30;
static const double t05[tablesize] = {12.706, 4.303, 3.182, 2.776, 2.571, 2.447, 2.365, 2.306, 2.262, 2.228, 2.201, 2.179, 2.160, 2.145, 2.131, 2.120, 2.110, 2.101, 2.093, 2.086, 2.080, 2.074, 2.069, 2.064, 2.060, 2.056, 2.052, 2.048, 2.045, 2.042};
static const double t01[tablesize] = {63.657, 9.925, 5.841, 4.604, 4.032, 3.707, 3.499, 3.355, 3.250, 3.169, 3.106, 3.055, 3.012, 2.977, 2.947, 2.921, 2.898, 2.878, 2.861, 2.845, 2.831, 2.819, 2.807, 2.797, 2.787, 2.779, 2.771, 2.763, 2.756, 2.750};

Summary Statistics::summarize(const std::vector<double>& values) {
	Summary summary;
	summary.count = values.size();
	if(summary.count == 0) return summary;
	for(double value : values) summary.mean += value;
	summary.mean /= summary.count;
	if(summary.count < 2) return summary;
	double variance = 0.0;
	for(double value : values) variance += (value - summary.mean) * (value - summary.mean);
	summary.sd = std::sqrt(variance / (summary.count - 1));
	summary.ci = criticalT(summary.count - 1, false) * summary.sd / std::sqrt((double)summary.count);
	return summary;
}

PairedTest Statistics::pairedTTest(const std::vector<double>& first, const std::vector<double>& second) {
	PairedTest test;
	if(first.size() != second.size() || first.size() < 2) return test;
	std::vector<double> differences;
	for(int i = 0; i < (int)first.size(); i++) differences.push_back(first[i] - second[i]);
	Summary summary = summarize(differences);
	test.meandifference = summary.mean;
	test.freedom = summary.count - 1;
	if(summary.sd <= 0.0) return test;
	test.t = summary.mean / (summary.sd / std::sqrt((double)summary.count));
	test.significant05 = std::fabs(test.t) > criticalT(test.freedom, false);
	test.significant01 = std::fabs(test.t) > criticalT(test.freedom, true);
	return test;
}

double Statistics::criticalT(int freedom, bool strict) {
	if(freedom < 1) return 0.0;
	if(freedom > tablesize) return strict ? 2.704 : 2.021;
	return strict ? t01[freedom - 1] : t05[freedom - 1];
}
