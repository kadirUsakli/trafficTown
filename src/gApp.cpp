/*
 * gApp.cpp
 *
 *  Created on: May 6, 2020
 *      Author: Noyan Culum
 */

#include "gApp.h"
#include "gFile.h"
#include "LanguageCanvas.h"

gApp::gApp() {
	controllerindex = CONTROLLER_FIXED;
	metrespercell = 0.0f;
	scene = nullptr;
	language = LANGUAGE_TURKISH;
	tutorialseen = false;
}

gApp::gApp(int argc, char **argv) : gBaseApp(argc, argv) {
	controllerindex = CONTROLLER_FIXED;
	metrespercell = 0.0f;
	scene = nullptr;
	language = LANGUAGE_TURKISH;
	tutorialseen = false;
}

gApp::~gApp() {
	delete scene;
}

void gApp::setup() {
	loadAssets();
	loadSettings();
	loadDemo(RoadNetwork::DEMO_TOWN);
	appmanager->setCurrentCanvas(new LanguageCanvas(this));
}

void gApp::update() {
	float deltatime = std::min((float)appmanager->getElapsedTime(), 0.1f);
	effects.update(deltatime);
	tutorial.update(deltatime);
}

void gApp::loadAssets() {
	font.loadFont("FreeSans.ttf", 14);
	fontbold.loadFont("FreeSansBold.ttf", 15);
	fonttitle.loadFont("FreeSansBold.ttf", 22);
	fontlarge.loadFont("FreeSans.ttf", 16);
	fontbig.loadFont("FreeSansBold.ttf", 24);
	fonthuge.loadFont("FreeSansBold.ttf", 38);
	Button::setFont(&fontbold);
	std::string error;
	if(!profiles.loadFromJson(readFile("demand_profiles.json"), &error)) gLoge("gApp") << "demand_profiles.json: " << error;
	if(!qcontroller.getTable().deserialize(readFile("qtable.json"))) gLogw("gApp") << "qtable.json could not be loaded, Q-learning starts empty";
	qcontroller.setLearning(false);
	if(!dqncontroller.deserialize(readFile("dqn.json"))) gLogw("gApp") << "dqn.json could not be loaded, DQN starts untrained";
	dqncontroller.setLearning(false);
	if(!scenarios.loadFromJson(readFile("scenarios.json"), &error)) gLoge("gApp") << "scenarios.json: " << error;
	if(!history.open("history.db")) gLogw("gApp") << history.getError();
	if(!localization.loadDatabase("localization.db", "WORDS")) gLoge("gApp") << "localization.db could not be loaded";
	scene = new SceneRenderer();
	scene->setup(&camera);
	effects.setup();
	tutorial.setup(this);
}

void gApp::loadSettings() {
	std::vector<std::string> lines = gSplitString(readFile("settings.txt"), "\n");
	for(const std::string& line : lines) {
		std::vector<std::string> parts = gSplitString(line, "=");
		if(parts.size() != 2) continue;
		if(parts[0] == "language") language = std::max(0, std::min(gToInt(parts[1]), LANGUAGE_NUM - 1));
		else if(parts[0] == "tutorial") tutorialseen = gToInt(parts[1]) == 1;
	}
	localization.setCurrentLanguage(language);
}

void gApp::saveSettings() {
	if(!writeFile("settings.txt", "language=" + gToStr(language) + "\ntutorial=" + gToStr(tutorialseen ? 1 : 0) + "\n")) gLogw("gApp") << "settings.txt could not be written";
}

std::string gApp::localizeWord(const std::string& key) {
	auto found = words.find(key);
	if(found != words.end()) return found->second;
	std::string word = localization.localizeWord(key);
	words[key] = word;
	return word;
}

void gApp::setLanguage(int language) {
	this->language = language;
	localization.setCurrentLanguage(language);
	words.clear();
	saveSettings();
}

int gApp::getLanguage() const {
	return language;
}

bool gApp::isTutorialSeen() const {
	return tutorialseen;
}

void gApp::setTutorialSeen() {
	if(tutorialseen) return;
	tutorialseen = true;
	saveSettings();
}

TrafficController* gApp::getController() {
	return getController(controllerindex);
}

TrafficController* gApp::getController(int index) {
	if(index == CONTROLLER_WEBSTER) return &webstercontroller;
	if(index == CONTROLLER_QLEARNING) return &qcontroller;
	if(index == CONTROLLER_DQN) return &dqncontroller;
	return &fixedcontroller;
}

QLearningController& gApp::getQLearning() {
	return qcontroller;
}

DqnController& gApp::getDqn() {
	return dqncontroller;
}

std::string gApp::getControllerName(int index) {
	if(index == CONTROLLER_WEBSTER) return "Webster";
	if(index == CONTROLLER_QLEARNING) return "Q-learning";
	if(index == CONTROLLER_DQN) return "DQN";
	return localizeWord("controller_fixed");
}

std::string gApp::getControllerLabel() {
	if(controllerindex == CONTROLLER_WEBSTER) return "Webster (" + localizeWord("controller_rulebased") + ")";
	if(controllerindex == CONTROLLER_DQN) return "DQN (" + localizeWord("controller_deepq") + ")";
	if(controllerindex == CONTROLLER_QLEARNING) return "Q-learning (" + gToStr(qcontroller.getTable().getStateNum()) + " " + localizeWord("unit_states") + ")";
	return localizeWord("controller_fixed") + " (" + gToStr((int)fixedcontroller.getGreenTime(0)) + " " + localizeWord("unit_sec") + ")";
}

std::string gApp::getProfileLabel(const DemandProfile& profile) {
	std::string key = "profile_" + profile.name;
	std::string label = localizeWord(key);
	return label == key ? profile.label : label;
}

std::string gApp::getProfileShortLabel(const DemandProfile& profile) {
	std::string key = "profileshort_" + profile.name;
	std::string label = localizeWord(key);
	return label == key ? getProfileLabel(profile) : label;
}

void gApp::nextController() {
	controllerindex = (controllerindex + 1) % CONTROLLER_NUM;
}

void gApp::createGrid(int size) {
	network.setup(size, size);
	resetCamera();
	networkChanged();
}

void gApp::loadDemo(int demo) {
	network.createDemo(demo);
	int profile = profiles.findProfile(demo == RoadNetwork::DEMO_CROSSING ? "duz" : "sabah");
	scenarioconfig.profile = profiles.getProfile(profile);
	scenarioconfig.starttime = 8.0f * 3600.0f;
	scenarioconfig.duration = 300.0f;
	scenarioconfig.seed = 1;
	resetCamera();
	networkChanged();
}

void gApp::networkChanged() {
	network.build();
	scene->rebuildNetwork(network);
}

void gApp::drawScene() {
	effects.beginScene();
	scene->draw();
	effects.endScene();
}

void gApp::resetCamera() {
	camera.setBounds(network.getWidth() * 0.5f, network.getHeight() * 0.5f);
	camera.setTarget(glm::vec3(0.0f));
	camera.setZoom(std::max(network.getWidth(), network.getHeight()) * 0.55f);
}

bool gApp::saveMap() {
	return writeFile("roadmap.json", network.serialize());
}

bool gApp::loadMap() {
	if(!network.deserialize(readFile("roadmap.json"))) return false;
	resetCamera();
	networkChanged();
	return true;
}

bool gApp::saveDqn() {
	return writeFile("dqn.json", dqncontroller.serialize());
}

bool gApp::saveModel() {
	return writeFile("qtable.json", qcontroller.getTable().serialize());
}

bool gApp::loadRecord(const HistoryRecord& record) {
	if(!network.deserialize(record.map)) return false;
	int profile = profiles.findProfile(record.profile);
	if(profile < 0) return false;
	scenarioconfig.profile = profiles.getProfile(profile);
	scenarioconfig.seed = record.seed;
	scenarioconfig.starttime = record.starttime;
	scenarioconfig.duration = record.duration;
	controllerindex = record.controller;
	resetCamera();
	networkChanged();
	return true;
}

std::string gApp::getFilePath(const std::string& filename) {
	return gGetFilesDir() + filename;
}

std::string gApp::readFile(const std::string& filename) {
	gFile file;
	if(!gFile::doesFileExistInAssets(filename) || !file.loadFile(filename, gFile::FILEMODE_READONLY, false)) return "";
	std::string text = file.getText();
	file.close();
	return text;
}

bool gApp::writeFile(const std::string& filename, const std::string& text) {
	gFile file;
	if(!file.loadFile(filename, gFile::FILEMODE_WRITEONLY, false)) return false;
	file.write(text);
	file.close();
	return true;
}
