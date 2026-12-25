/*
 * SimulationCanvas.h
 *
 *  Created on: Nov 13, 2026
 *      Author: Semih Arda Pirlioğlu
 */

#ifndef SIMULATIONCANVAS_H_
#define SIMULATIONCANVAS_H_

#include "gBaseCanvas.h"
#include "gApp.h"
#include "Hud.h"
#include "EscMenu.h"
#include "TrafficSimulation.h"

class SimulationCanvas : public gBaseCanvas {
public:
	SimulationCanvas(gApp* root);
	virtual ~SimulationCanvas();

	void setup() override;
	void update() override;
	void draw() override;

	void keyPressed(int key) override;
	void keyReleased(int key) override;
	void charPressed(unsigned int codepoint) override;
	void mouseMoved(int x, int y) override;
	void mouseDragged(int x, int y, int button) override;
	void mousePressed(int x, int y, int button) override;
	void mouseReleased(int x, int y, int button) override;
	void mouseScrolled(int x, int y) override;
	void mouseEntered() override;
	void mouseExited() override;
	void windowResized(int w, int h) override;
	void onGuiEvent(int guiObjectId, int eventType, std::string value1 = "", std::string value2 = "") override;

	void showNotify() override;
	void hideNotify() override;

private:
	static const int speednum = 8;
	const float speeds[speednum] = {0.25f, 0.5f, 1.0f, 2.0f, 4.0f, 8.0f, 16.0f, 32.0f};
	const float rewindseconds = 10.0f;

	void playbackSetup();
	void startRun();
	void advance(float deltatime);
	void togglePause();
	void stepOnce();
	void rewind();
	void changeSpeed(int direction);
	void skipToEnd();
	void doEscAction(int action);
	void saveRecord();
	void exportCsv();
	void infoPanelDraw();
	void signalPanelDraw();
	void trackSignals();
	void resetSignals();
	std::string getPhaseText(int signal, int phase);
	gRect getSignalRect();
	gRect getInfoRect();
	bool hasCrossings();
	void resultsPanelDraw();
	std::string getStatusText();
	gRect getResultsRect();

	gApp* root;
	Hud hud;
	EscMenu escmenu;
	gGUIFrame guiframe;
	gGUISizer playbacksizer;
	Button rewindbutton;
	Button pausebutton;
	Button stepbutton;
	Button slowerbutton;
	Button fasterbutton;
	Button endbutton;
	TrafficScenario scenario;
	TrafficSimulation simulation;
	SimResults results;
	bool paused;
	bool showresults;
	bool heatmap;
	bool saved;
	bool showhelp;
	std::vector<int> greenstate;
	std::vector<float> greentime;
	std::vector<float> lastgreen;
	int speedindex;
	double accumulator;
};

#endif /* SIMULATIONCANVAS_H_ */
