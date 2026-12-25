/*
 * ScenarioSet.cpp
 *
 *  Created on: Nov 12, 2026
 *      Author: Abdulkadir Uşakli
 */

#include "ScenarioSet.h"
#include "json.hpp"

ScenarioSet::ScenarioSet() {
}

ScenarioSet::~ScenarioSet() {
}

bool ScenarioSet::loadFromJson(const std::string& text, std::string* error) {
	try {
		nlohmann::json root = nlohmann::json::parse(text);
		std::vector<ScenarioSpec> loaded;
		for(const nlohmann::json& item : root.at("scenarios")) {
			ScenarioSpec spec;
			spec.name = item.at("name");
			spec.demo = RoadNetwork::findDemo(item.at("map"));
			if(spec.demo < 0) throw std::runtime_error(spec.name + ": unknown map");
			spec.profile = item.at("profile");
			spec.starttime = item.at("starthour").get<float>() * 3600.0f;
			spec.duration = item.at("duration");
			spec.firstseed = item.at("seeds").at(0);
			spec.lastseed = item.at("seeds").at(1);
			spec.test = item.at("set") == "test";
			loaded.push_back(spec);
		}
		specs = loaded;
	} catch(const std::exception& e) {
		if(error) *error = e.what();
		return false;
	}
	return true;
}

int ScenarioSet::getSpecNum() const {
	return specs.size();
}

const ScenarioSpec& ScenarioSet::getSpec(int index) const {
	return specs[index];
}

std::vector<ScenarioSpec> ScenarioSet::getSpecs(bool test) const {
	std::vector<ScenarioSpec> selected;
	for(const ScenarioSpec& spec : specs) {
		if(spec.test == test) selected.push_back(spec);
	}
	return selected;
}

bool ScenarioSet::build(const ScenarioSpec& spec, const DemandProfileSet& profiles, unsigned int seed, RoadNetwork& network, TrafficScenario& scenario) {
	int profile = profiles.findProfile(spec.profile);
	if(profile < 0) return false;
	network.createDemo(spec.demo);
	ScenarioConfig config;
	config.seed = seed;
	config.profile = profiles.getProfile(profile);
	config.starttime = spec.starttime;
	config.duration = spec.duration;
	return scenario.generate(network, config);
}
