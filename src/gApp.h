/*
 * gApp.h
 *
 *  Created on: May 6, 2020
 *      Author: Noyan Culum
 */

#ifndef GAPP_H_
#define GAPP_H_

#include "gBaseApp.h"
#include "gFont.h"
#include "IsoCamera.h"
#include "SceneRenderer.h"
#include "RoadNetwork.h"
#include "DemandProfile.h"
#include "TrafficScenario.h"
#include "FixedTimeController.h"
#include "WebsterController.h"
#include "QLearningController.h"
#include "DqnController.h"
#include "ScenarioSet.h"
#include "HistoryManager.h"
#include "gLocalization.h"
#include "ScreenEffects.h"
#include "Tutorial.h"
#include <map>

class gApp : public gBaseApp {
public:
	gApp();
	gApp(int argc, char **argv);
	~gApp();

	void setup() override;
	void update() override;

	static const int MOUSE_LEFT = 0, MOUSE_RIGHT = 1, MOUSE_MIDDLE = 2;

	enum {
		CONTROLLER_FIXED,
		CONTROLLER_WEBSTER,
		CONTROLLER_QLEARNING,
		CONTROLLER_DQN,
		CONTROLLER_NUM
	};

	enum {
		LANGUAGE_TURKISH,
		LANGUAGE_ENGLISH,
		LANGUAGE_NUM
	};

	gFont font, fontbold, fonttitle, fontlarge, fontbig, fonthuge;
	IsoCamera camera;
	SceneRenderer* scene;
	RoadNetwork network;
	DemandProfileSet profiles;
	ScenarioConfig scenarioconfig;
	ScenarioSet scenarios;
	HistoryManager history;
	int controllerindex;
	float metrespercell;
	ScreenEffects effects;
	Tutorial tutorial;

	TrafficController* getController();
	TrafficController* getController(int index);
	QLearningController& getQLearning();
	DqnController& getDqn();
	std::string getControllerLabel();
	std::string getControllerName(int index);
	std::string getProfileLabel(const DemandProfile& profile);
	std::string getProfileShortLabel(const DemandProfile& profile);
	void nextController();

	void createGrid(int size);
	void loadDemo(int demo);
	void networkChanged();
	void resetCamera();
	void drawScene();

	bool saveMap();
	bool loadMap();
	bool saveModel();
	bool saveDqn();
	bool loadRecord(const HistoryRecord& record);
	std::string getFilePath(const std::string& filename);

	std::string localizeWord(const std::string& key);
	void setLanguage(int language);
	int getLanguage() const;
	bool isTutorialSeen() const;
	void setTutorialSeen();

private:
	void loadAssets();
	void loadSettings();
	void saveSettings();
	std::string readFile(const std::string& filename);
	bool writeFile(const std::string& filename, const std::string& text);

	FixedTimeController fixedcontroller;
	WebsterController webstercontroller;
	QLearningController qcontroller;
	DqnController dqncontroller;
	gLocalization localization;
	std::map<std::string, std::string> words;
	int language;
	bool tutorialseen;
};

#endif /* GAPP_H_ */
