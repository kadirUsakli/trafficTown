/*
 * SimulationCanvas.cpp
 *
 *  Created on: Nov 13, 2026
 *      Author: Semih Arda Pirlioğlu
 */

#include "SimulationCanvas.h"
#include "MenuCanvas.h"
#include "EditorCanvas.h"
#include "CompareCanvas.h"
#include "CsvWriter.h"
#include "gGUIEvents.h"

static const char* statusnames[] = {"status_empty", "status_running", "status_finished", "status_timeout", "status_deadlock", "status_invalid"};
static const int maxstepsperframe = 400;
static const int maxsignalrows = 9;
static const int maxresultrows = 6;
static const int helplinenum = 12;

SimulationCanvas::SimulationCanvas(gApp* root) : gBaseCanvas(root), hud(root) {
	this->root = root;
	paused = false;
	showresults = true;
	heatmap = false;
	saved = false;
	showhelp = false;
	speedindex = 2;
	accumulator = 0.0;
}

SimulationCanvas::~SimulationCanvas() {
}

void SimulationCanvas::setup() {
	appmanager->setCurrentGUIFrame(&guiframe);
	playbackSetup();
	escmenu.setup(root, &guiframe, &playbacksizer, true);
	scenario.generate(root->network, root->scenarioconfig);
	startRun();
}

void SimulationCanvas::update() {
	float deltatime = std::min((float)appmanager->getElapsedTime(), 0.1f);
	root->camera.update(deltatime);
	hud.update(deltatime);
	if(!paused && !escmenu.isOpen()) advance(deltatime);
	results = simulation.getResults();
	if(simulation.isFinished() && !saved) saveRecord();
	float alpha = (float)std::min(accumulator / TrafficSimulation::timestep, 1.0);
	root->scene->updateDynamic(root->network, &simulation, alpha, -1);
	int target = root->tutorial.getTarget(Tutorial::SCREEN_SIMULATION);
	pausebutton.setPulse(target == Tutorial::TARGET_PAUSE);
	fasterbutton.setPulse(target == Tutorial::TARGET_FASTER);
	rewindbutton.setPulse(target == Tutorial::TARGET_REWIND);
	endbutton.setPulse(target == Tutorial::TARGET_FINISH);
	if(heatmap) root->scene->addHeatMap(root->network, simulation.getState().cellwait);
	if(simulation.isFinished()) root->tutorial.notify(Tutorial::EVENT_SIMULATION_FINISHED);
}

void SimulationCanvas::draw() {
	clearColor(240, 232, 216);
	root->drawScene();
	enableAlphaBlending();
	hud.drawVignette();
	hud.drawTitlePanel(root->localizeWord("sim_title") + " - " + root->getControllerLabel());
	infoPanelDraw();
	if(!(simulation.isFinished() && showresults)) signalPanelDraw();
	hud.drawStatusBar(root->localizeWord("sim_status"));
	if(simulation.isFinished() && showresults) resultsPanelDraw();
	escmenu.draw(hud);
	hud.drawMessage();
	root->tutorial.setArea(Tutorial::AREA_INFO, getInfoRect());
	root->tutorial.setArea(Tutorial::AREA_SIGNALS, getSignalRect());
	root->tutorial.setArea(Tutorial::AREA_PLAYBACK, Hud::makeRect(getWidth() * 0.06f, getHeight() * 0.835f - 4.0f, getWidth() * 0.88f, getHeight() * 0.065f));
	root->tutorial.setArea(Tutorial::AREA_RESULTS, simulation.isFinished() && showresults ? getResultsRect() : gRect());
	if(showhelp && !escmenu.isOpen()) hud.drawHelp("help_sim", helplinenum);
	else if(!escmenu.isOpen()) root->tutorial.draw(hud, Tutorial::SCREEN_SIMULATION);
	hud.drawFadeIn();
	setColor(255, 255, 255);
	disableAlphaBlending();
}

void SimulationCanvas::playbackSetup() {
	Hud::layoutRow(guiframe, playbacksizer, {&rewindbutton, &pausebutton, &stepbutton, &slowerbutton, &fasterbutton, &endbutton}, 0.835f, 150);
	rewindbutton.setTitle(root->localizeWord("sim_rewind"));
	pausebutton.setTitle(root->localizeWord("sim_pause"));
	stepbutton.setTitle(root->localizeWord("sim_step"));
	slowerbutton.setTitle(root->localizeWord("sim_slower"));
	fasterbutton.setTitle(root->localizeWord("sim_faster"));
	endbutton.setTitle(root->localizeWord("sim_end"));
}

void SimulationCanvas::startRun() {
	if(!simulation.setup(root->network, scenario, root->getController())) hud.setMessage(root->localizeWord("msg_no_route"));
	else hud.setMessage(gToStr(simulation.getValidTripNum()) + " " + root->localizeWord("msg_trips_started") + ": " + root->getControllerLabel());
	resetSignals();
	root->tutorial.notify(Tutorial::EVENT_SIMULATION_STARTED);
	accumulator = 0.0;
	saved = false;
	showresults = true;
}

void SimulationCanvas::advance(float deltatime) {
	if(!simulation.isRunning()) return;
	accumulator += deltatime * speeds[speedindex];
	int steps = 0;
	while(accumulator >= TrafficSimulation::timestep && steps < maxstepsperframe && simulation.isRunning()) {
		simulation.step();
		trackSignals();
		accumulator -= TrafficSimulation::timestep;
		steps++;
	}
	if(steps >= maxstepsperframe || !simulation.isRunning()) accumulator = 0.0;
}

void SimulationCanvas::togglePause() {
	paused = !paused;
	pausebutton.setTitle(root->localizeWord(paused ? "sim_play" : "sim_pause"));
	if(paused) root->tutorial.notify(Tutorial::EVENT_PAUSED);
}

void SimulationCanvas::stepOnce() {
	if(!paused) togglePause();
	simulation.step();
	trackSignals();
	accumulator = 0.0;
}

void SimulationCanvas::rewind() {
	simulation.rewind(rewindseconds);
	resetSignals();
	accumulator = 0.0;
	root->tutorial.notify(Tutorial::EVENT_REWOUND);
	hud.setMessage(root->localizeWord("msg_rewound") + ": " + formatClock(root->scenarioconfig.starttime + simulation.getTime()));
}

void SimulationCanvas::changeSpeed(int direction) {
	speedindex = std::max(0, std::min(speedindex + direction, speednum - 1));
	hud.setMessage(root->localizeWord("label_speed") + ": " + Hud::formatFloat(speeds[speedindex], speeds[speedindex] < 1.0f ? 2 : 0) + "x");
	root->tutorial.notify(Tutorial::EVENT_SPEED_CHANGED);
}

void SimulationCanvas::skipToEnd() {
	simulation.run();
	accumulator = 0.0;
}

void SimulationCanvas::saveRecord() {
	saved = true;
	if(!root->history.save(root->network, root->scenarioconfig, root->controllerindex, simulation.getResults())) hud.setMessage(root->localizeWord("msg_history_failed") + ": " + root->history.getError());
}

void SimulationCanvas::exportCsv() {
	CsvWriter csv;
	csv.addRow({root->localizeWord("label_controller"), root->getControllerLabel()});
	csv.addRow({root->localizeWord("label_profile"), root->getProfileLabel(root->scenarioconfig.profile)});
	csv.addRow({root->localizeWord("label_starttime"), formatClock(root->scenarioconfig.starttime, false)});
	csv.addRow({root->localizeWord("label_seed"), gToStr(root->scenarioconfig.seed)});
	csv.addRow({root->localizeWord("csv_status"), root->localizeWord(statusnames[results.status])});
	csv.addRow({root->localizeWord("csv_simtime"), CsvWriter::number(results.simtime, 0)});
	csv.addRow({root->localizeWord("csv_arrived"), gToStr(results.arrived) + " / " + gToStr(results.tripnum)});
	csv.addRow({root->localizeWord("csv_meantravel"), CsvWriter::number(results.meantraveltime, 2)});
	csv.addRow({root->localizeWord("csv_meanwait"), CsvWriter::number(results.meanwaittime, 2)});
	csv.addRow({root->localizeWord("csv_meanqueue"), CsvWriter::number(results.meanqueue, 2)});
	csv.addRow({root->localizeWord("csv_maxqueue"), gToStr(results.maxqueue)});
	csv.addRow({root->localizeWord("label_collisions"), gToStr(results.collisions)});
	csv.addRow({root->localizeWord("label_conflicts"), gToStr(results.conflictinggreens)});
	csv.addRow({root->localizeWord("csv_pedestrians"), gToStr(results.pedestriansserved)});
	csv.addRow({root->localizeWord("csv_pedestrianwait"), CsvWriter::number(results.meanpedestrianwait, 2)});
	csv.addRow({});
	csv.addRow({root->localizeWord("csv_x"), root->localizeWord("csv_z"), root->localizeWord("col_type"), root->localizeWord("col_meanqueue"), root->localizeWord("col_maxqueue"), root->localizeWord("col_passed"), root->localizeWord("csv_meanwait"), root->localizeWord("label_collisions")});
	for(const IntersectionResult& row : results.intersections) {
		csv.addRow({gToStr(row.x), gToStr(row.z), root->localizeWord(row.signalized ? "type_signalized" : "type_unsignalized"), CsvWriter::number(row.meanqueue, 2), gToStr(row.maxqueue), gToStr(row.passed), CsvWriter::number(row.meanwait, 2), gToStr(row.collisions)});
	}
	std::string filename = root->localizeWord("csv_resultfile") + "_" + gGetTimestampString("%Y%m%d_%H%M%S") + ".csv";
	hud.setMessage(csv.save(root->getFilePath(filename)) ? root->localizeWord("msg_saved") + ": files/" + filename : root->localizeWord("msg_csv_failed"));
}

void SimulationCanvas::doEscAction(int action) {
	if(action == EscMenu::ACTION_RESUME) escmenu.close();
	else if(action == EscMenu::ACTION_EDITOR) appmanager->setCurrentCanvas(new EditorCanvas(root));
	else if(action == EscMenu::ACTION_SAVE) {
		hud.setMessage(root->localizeWord(root->saveMap() ? "msg_map_saved" : "msg_map_save_failed"));
		escmenu.close();
	} else if(action == EscMenu::ACTION_MAINMENU) appmanager->setCurrentCanvas(new MenuCanvas(root));
	else if(action == EscMenu::ACTION_EXIT) appmanager->stop();
}

void SimulationCanvas::infoPanelDraw() {
	const SimState& state = simulation.getState();
	gRect rect = getInfoRect();
	hud.drawPanel(rect);
	float x = rect.left() + 16;
	float width = rect.getWidth() - 32;
	float y = rect.top() + 34;
	hud.drawHeading(root->localizeWord("sim_heading"), x, y);
	if(simulation.isFinished()) hud.drawChip(getStatusText(), rect.right() - 16, y, 59, 125, 196, true);
	else if(paused) hud.drawChip(getStatusText(), rect.right() - 16, y, 196, 112, 52, true);
	else hud.drawChip(getStatusText(), rect.right() - 16, y, 92, 150, 84, true);
	y += 18;
	std::string speed = Hud::formatFloat(speeds[speedindex], speeds[speedindex] < 1.0f ? 2 : 0) + "x";
	hud.drawTiles(x, y, width, {root->localizeWord("sim_clock"), root->localizeWord("label_speed"), root->localizeWord("sim_arrived")},
			{formatClock(root->scenarioconfig.starttime + state.time), speed, gToStr(results.arrived) + "/" + gToStr(results.tripnum)});
	y += Hud::tileheight + 8;
	hud.drawTiles(x, y, width, {root->localizeWord("tile_wait"), root->localizeWord("sim_queuenow"), root->localizeWord("sim_onroad")},
			{Hud::formatFloat(results.meanwaittime, 1) + " " + root->localizeWord("unit_sec"), gToStr(state.currentqueue), gToStr(state.vehicles.size())});
	y += Hud::tileheight + 30;
	bool unsafe = results.collisions + results.conflictinggreens > 0;
	std::string safety = root->localizeWord("label_collisions") + " " + gToStr(results.collisions) + "   " + root->localizeWord("label_conflicts") + " " + gToStr(results.conflictinggreens);
	if(unsafe) hud.drawChip(safety, x, y, 200, 70, 56);
	else hud.drawChip(safety, x, y, 92, 150, 84);
	if(hasCrossings()) {
		y += 28;
		std::string text = root->localizeWord("label_pedestrians") + ": " + gToStr(results.pedestriansserved) + " " + root->localizeWord("sim_crossed") + "   " + root->localizeWord("sim_meanwait") + " " + Hud::formatFloat(results.meanpedestrianwait, 1) + " " + root->localizeWord("unit_sec");
		hud.drawLabel(root->font, Hud::fitText(root->font, text, width), x, y);
	}
}

bool SimulationCanvas::hasCrossings() {
	for(int signal = 0; signal < simulation.getSignalNum(); signal++) {
		if(simulation.isCrossingSignal(signal)) return true;
	}
	return false;
}

gRect SimulationCanvas::getInfoRect() {
	return hud.getInfoRect(52.0f + Hud::tileheight * 2 + 8.0f + 30.0f + 20.0f + (hasCrossings() ? 28.0f : 0.0f));
}

void SimulationCanvas::resultsPanelDraw() {
	gRect rect = getResultsRect();
	hud.drawPanel(rect);
	float x = rect.left() + 24;
	float width = rect.getWidth() - 48;
	float y = rect.top() + 44;
	std::string title = root->localizeWord("sim_title") + ": " + root->localizeWord(statusnames[results.status]);
	hud.drawLabel(root->fonttitle, title, rect.left() + (rect.getWidth() - root->fonttitle.getStringWidth(title)) * 0.5f, y);
	y += 26;
	std::string subtitle = root->getControllerLabel() + "   " + root->localizeWord("res_totaltime") + " " + formatClock(results.simtime);
	hud.drawLabel(root->font, subtitle, rect.left() + (rect.getWidth() - root->font.getStringWidth(subtitle)) * 0.5f, y, 140, 104, 72);
	y += 16;
	hud.drawTiles(x, y, width, {root->localizeWord("sim_meanwait"), root->localizeWord("sim_meantravel"), root->localizeWord("sim_arrived"), root->localizeWord("label_collisions")},
			{Hud::formatFloat(results.meanwaittime, 1) + " " + root->localizeWord("unit_sec"), Hud::formatFloat(results.meantraveltime, 1) + " " + root->localizeWord("unit_sec"), gToStr(results.arrived) + "/" + gToStr(results.tripnum), gToStr(results.collisions)});
	y += Hud::tileheight + 34;
	const std::vector<float> weights = {1.2f, 1.0f, 1.0f, 1.0f, 1.0f};
	hud.drawRow(root->font, {root->localizeWord("col_intersection"), root->localizeWord("col_meanqueue"), root->localizeWord("col_maxqueue"), root->localizeWord("col_passed"), root->localizeWord("col_meanwait")}, weights, x + 10, width - 20, y, 140, 104, 72);
	y += 24;
	int shown = 0;
	for(const IntersectionResult& row : results.intersections) {
		if(shown >= maxresultrows) break;
		if(shown++ % 2 == 0) {
			renderer->setColor(245, 236, 220);
			gDrawRoundedRectangle(x, y - 17, width, 24, 6, true);
		}
		hud.drawRow(root->font, {"(" + gToStr(row.x) + ", " + gToStr(row.z) + ")", Hud::formatFloat(row.meanqueue, 2), gToStr(row.maxqueue), gToStr(row.passed), Hud::formatFloat(row.meanwait, 1) + " " + root->localizeWord("unit_sec")}, weights, x + 10, width - 20, y);
		y += 24;
	}
	int hidden = (int)results.intersections.size() - maxresultrows;
	if(hidden > 0) hud.drawCentered(root->font, "+" + gToStr(hidden) + " " + root->localizeWord("res_more"), rect.left() + rect.getWidth() * 0.5f, y + 2, 140, 104, 72);
	std::string hint = root->localizeWord("res_hint");
	hud.drawRichText(root->font, hint, rect.left() + (rect.getWidth() - hud.getRichWidth(root->font, hint)) * 0.5f, rect.bottom() - 18, true, 140, 104, 72);
}

std::string SimulationCanvas::getStatusText() {
	if(!simulation.isRunning()) return root->localizeWord(statusnames[simulation.getStatus()]);
	return root->localizeWord(paused ? "status_paused" : "status_running");
}

gRect SimulationCanvas::getResultsRect() {
	float width = 700.0f;
	int rows = std::min(maxresultrows, (int)results.intersections.size());
	int extra = (int)results.intersections.size() > maxresultrows ? 1 : 0;
	float height = 86.0f + Hud::tileheight + 34.0f + 24.0f + (rows + extra) * 24.0f + 44.0f;
	return Hud::makeRect((getWidth() - width) * 0.5f, (getHeight() - height) * 0.5f - 20.0f, width, height);
}

void SimulationCanvas::onGuiEvent(int guiObjectId, int eventType, std::string value1, std::string value2) {
	if(eventType != G_GUIEVENT_BUTTONRELEASED) return;
	if(escmenu.isOpen()) {
		doEscAction(escmenu.getAction(guiObjectId));
		return;
	}
	if(guiObjectId == rewindbutton.getId()) rewind();
	else if(guiObjectId == pausebutton.getId()) togglePause();
	else if(guiObjectId == stepbutton.getId()) stepOnce();
	else if(guiObjectId == slowerbutton.getId()) changeSpeed(-1);
	else if(guiObjectId == fasterbutton.getId()) changeSpeed(1);
	else if(guiObjectId == endbutton.getId()) skipToEnd();
}

void SimulationCanvas::resetSignals() {
	int signalnum = simulation.getSignalNum();
	greenstate.assign(signalnum, SignalObservation::STATE_GREEN);
	greentime.assign(signalnum, 0.0f);
	lastgreen.assign(signalnum, 0.0f);
}

void SimulationCanvas::trackSignals() {
	// Bir yesil bittiginde (sariya gecince) ne kadar surdugunu sakla: uyarlanan kontrolculerde bu deger yogunluga gore degisir
	for(int signal = 0; signal < (int)lastgreen.size(); signal++) {
		SignalObservation observation = simulation.observe(signal);
		if(greenstate[signal] == SignalObservation::STATE_GREEN && observation.state != SignalObservation::STATE_GREEN) lastgreen[signal] = greentime[signal];
		greenstate[signal] = observation.state;
		greentime[signal] = observation.phasetime;
	}
}

std::string SimulationCanvas::getPhaseText(int signal, int phase) {
	if(simulation.isCrossingSignal(signal)) return root->localizeWord(phase == 0 ? "sig_vehicles" : "sig_pedestrians");
	std::string letters = root->localizeWord("sig_sides");
	int arms = simulation.getPhaseArms(signal, phase);
	std::string text;
	for(int side = 0; side < 4; side++) {
		if(!(arms & (1 << side))) continue;
		if(!text.empty()) text += "-";
		text += letters.substr(side, 1);
	}
	return text;
}

gRect SimulationCanvas::getSignalRect() {
	int rows = std::min(maxsignalrows, simulation.getSignalNum());
	return Hud::makeRect(16.0f, 104.0f, 440.0f, 78.0f + std::max(rows, 1) * 24.0f + 30.0f);
}

void SimulationCanvas::signalPanelDraw() {
	gRect rect = getSignalRect();
	hud.drawPanel(rect);
	float x = rect.left() + 16;
	float y = rect.top() + 32;
	hud.drawHeading(root->localizeWord("sig_heading"), x, y);
	y += 24;
	const std::vector<float> weights = {1.1f, 1.0f, 0.8f, 1.1f, 0.9f};
	float width = rect.getWidth() - 32;
	hud.drawRow(root->font, {root->localizeWord("col_intersection"), root->localizeWord("sig_green"), root->localizeWord("sig_now"), root->localizeWord("sig_last"), root->localizeWord("sig_queue")}, weights, x, width, y, 140, 104, 72);
	y += 26;
	const int lamps[3][3] = {{70, 180, 80}, {235, 175, 40}, {220, 64, 52}};
	int signalnum = std::min(maxsignalrows, simulation.getSignalNum());
	if(signalnum == 0) hud.drawLabel(root->font, root->localizeWord("sig_none"), x, y);
	float columnwidth = width * 1.0f / 4.9f;
	float greenx = x + width * 1.1f / 4.9f;
	for(int signal = 0; signal < signalnum; signal++) {
		SignalObservation observation = simulation.observe(signal);
		int cell = simulation.getState().signals[signal].cell;
		int queue = 0;
		for(int side = 0; side < 4; side++) queue += observation.queues[side];
		if(signal % 2 == 0) {
			renderer->setColor(245, 236, 220);
			gDrawRoundedRectangle(x - 8, y - 17, width + 16, 24, 6, true);
		}
		std::string phase = getPhaseText(signal, observation.phase);
		std::string last = signal < (int)lastgreen.size() && lastgreen[signal] > 0.0f ? Hud::formatFloat(lastgreen[signal], 0) + " " + root->localizeWord("unit_sec") : "-";
		hud.drawRow(root->font, {"(" + gToStr(root->network.getCellX(cell)) + ", " + gToStr(root->network.getCellZ(cell)) + ")", "", Hud::formatFloat(observation.phasetime, 0) + " " + root->localizeWord("unit_sec"), "", gToStr(queue)}, weights, x, width, y);
		const int* lamp = lamps[std::min(std::max(observation.state, 0), 2)];
		float phasewidth = root->fontbold.getStringWidth(phase) + 16;
		float phasex = greenx + (columnwidth - phasewidth) * 0.5f;
		renderer->setColor(lamp[0], lamp[1], lamp[2]);
		gDrawCircle(phasex + 5, y - 5, 5, true);
		hud.drawLabel(root->fontbold, phase, phasex + 16, y);
		hud.drawCentered(root->fontbold, last, x + width * 2.9f / 4.9f + width * 1.1f / 4.9f * 0.5f, y, 59, 125, 196);
		y += 24;
	}
	hud.drawCentered(root->font, Hud::fitText(root->font, root->localizeWord("sig_note"), rect.getWidth() - 32), rect.left() + rect.getWidth() * 0.5f, rect.bottom() - 16, 140, 104, 72);
}

void SimulationCanvas::keyPressed(int key) {
	if(key == G_KEY_ESC && showhelp) {
		showhelp = false;
		return;
	}
	if(key == G_KEY_ESC) {
		escmenu.toggle();
		return;
	}
	if(escmenu.isOpen() || root->tutorial.keyPressed(key, Tutorial::SCREEN_SIMULATION)) return;
	if(root->camera.keyPan(key, true)) return;
	if(key == G_KEY_H) {
		showhelp = !showhelp;
		if(showhelp) root->tutorial.notify(Tutorial::EVENT_HELP_OPENED);
	}
	else if(key == G_KEY_SPACE) togglePause();
	else if(key == G_KEY_T) stepOnce();
	else if(key == G_KEY_R) rewind();
	else if(key == G_KEY_X) changeSpeed(1);
	else if(key == G_KEY_Z) changeSpeed(-1);
	else if(key == G_KEY_F) skipToEnd();
	else if(key == G_KEY_P) showresults = !showresults;
	else if(key == G_KEY_Y) root->camera.zoomBy(0.88f);
	else if(key == G_KEY_U) root->camera.zoomBy(1.0f / 0.88f);
	else if(key == G_KEY_M) {
		heatmap = !heatmap;
		if(heatmap) root->tutorial.notify(Tutorial::EVENT_HEATMAP);
	}
	else if(key == G_KEY_V && simulation.isFinished()) exportCsv();
	else if(key == G_KEY_K) {
		appmanager->setCurrentCanvas(new CompareCanvas(root));
		root->tutorial.notify(Tutorial::EVENT_COMPARISON_OPENED);
	} else if(key == G_KEY_ENTER || key == G_KEY_NP_ENTER) startRun();
	else if(key == G_KEY_Q) root->camera.rotateStep(-1);
	else if(key == G_KEY_E) root->camera.rotateStep(1);
	else if(key == G_KEY_C) {
		root->nextController();
		startRun();
	}
}

void SimulationCanvas::keyReleased(int key) {
	root->camera.keyPan(key, false);
}

void SimulationCanvas::charPressed(unsigned int codepoint) {
}

void SimulationCanvas::mouseMoved(int x, int y) {
}

void SimulationCanvas::mouseDragged(int x, int y, int button) {
	root->camera.dragTo(x, y, getHeight());
}

void SimulationCanvas::mousePressed(int x, int y, int button) {
	if(escmenu.isOpen() || root->tutorial.mousePressed(x, y)) return;
	root->camera.beginDrag(x, y);
}

void SimulationCanvas::mouseReleased(int x, int y, int button) {
	root->camera.endDrag();
}

void SimulationCanvas::mouseScrolled(int x, int y) {
	if(y > 0) root->camera.zoomBy(0.88f);
	else if(y < 0) root->camera.zoomBy(1.0f / 0.88f);
}

void SimulationCanvas::mouseEntered() {
}

void SimulationCanvas::mouseExited() {
}

void SimulationCanvas::windowResized(int w, int h) {
}

void SimulationCanvas::showNotify() {
}

void SimulationCanvas::hideNotify() {
}
