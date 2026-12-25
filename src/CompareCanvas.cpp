/*
 * CompareCanvas.cpp
 *
 *  Created on: Nov 20, 2026
 *      Author: Hasan Cem Eren
 */

#include "CompareCanvas.h"
#include "EditorCanvas.h"
#include "SimulationCanvas.h"
#include "gGUIEvents.h"
#include <chrono>
#include <cmath>

CompareCanvas::CompareCanvas(gApp* root) : gBaseCanvas(root), hud(root) {
	this->root = root;
	seconds = 0.0;
	showhelp = false;
}

CompareCanvas::~CompareCanvas() {
}

void CompareCanvas::setup() {
	appmanager->setCurrentGUIFrame(&guiframe);
	Hud::layoutRow(guiframe, buttonsizer, {&runbutton, &csvbutton, &simulatebutton, &editorbutton}, 0.835f, 210);
	runbutton.setTitle(root->localizeWord("cmp_rerun"));
	csvbutton.setTitle(root->localizeWord("cmp_csv"));
	simulatebutton.setTitle(root->localizeWord("cmp_simulate"));
	editorbutton.setTitle(root->localizeWord("esc_editor"));
	runComparison();
}

void CompareCanvas::update() {
	float deltatime = std::min((float)appmanager->getElapsedTime(), 0.1f);
	root->camera.update(deltatime);
	hud.update(deltatime);
	root->scene->updateDynamic(root->network, nullptr, 1.0f, -1);
}

void CompareCanvas::draw() {
	clearColor(240, 232, 216);
	root->drawScene();
	enableAlphaBlending();
	hud.drawVignette();
	hud.drawTitlePanel(root->localizeWord("cmp_title"));
	tableDraw();
	hud.drawStatusBar(root->localizeWord("cmp_status"));
	hud.drawMessage();
	root->tutorial.setArea(Tutorial::AREA_TABLE, getTableRect());
	if(showhelp) hud.drawHelp("help_compare", 5);
	else root->tutorial.draw(hud, Tutorial::SCREEN_COMPARE);
	hud.drawFadeIn();
	setColor(255, 255, 255);
	disableAlphaBlending();
}

void CompareCanvas::runComparison() {
	std::vector<TrafficController*> controllers;
	std::vector<std::string> names;
	for(int i = 0; i < gApp::CONTROLLER_NUM; i++) {
		controllers.push_back(root->getController(i));
		names.push_back(root->getControllerName(i));
	}
	auto start = std::chrono::steady_clock::now();
	rows = ComparisonManager::compare(root->network, root->scenarioconfig, controllers, names, runnum);
	seconds = std::chrono::duration<double>(std::chrono::steady_clock::now() - start).count();
	hud.setMessage(gToStr(runnum) + " " + root->localizeWord("cmp_seeds") + " x " + gToStr(gApp::CONTROLLER_NUM) + " " + root->localizeWord("cmp_controllers") + ": " + Hud::formatFloat(seconds, 1) + " " + root->localizeWord("unit_sec"));
}

void CompareCanvas::saveCsv() {
	std::string filename = root->localizeWord("csv_comparefile") + "_" + gGetTimestampString("%Y%m%d_%H%M%S") + ".csv";
	bool saved = ComparisonManager::toCsv(rows).save(root->getFilePath(filename));
	hud.setMessage(saved ? root->localizeWord("msg_saved") + ": files/" + filename : root->localizeWord("msg_csv_failed"));
}

void CompareCanvas::tableDraw() {
	gRect rect = getTableRect();
	hud.drawPanel(rect);
	float x = rect.left() + 24;
	float y = rect.top() + 36;
	const float line = 28.0f;
	const ScenarioConfig& config = root->scenarioconfig;
	hud.drawHeading(root->localizeWord("cmp_heading"), x, y);
	std::string details = gToStr(runnum) + " " + root->localizeWord("cmp_runs") + "   " + root->localizeWord("label_seed") + " " + gToStr(config.seed) + "-" + gToStr(config.seed + runnum - 1) + "   " + root->getProfileShortLabel(config.profile);
	hud.drawLabel(root->font, details, rect.right() - 24 - root->font.getStringWidth(details), y, 140, 104, 72);
	y += line + 4;
	const std::vector<float> weights = {1.3f, 1.6f, 1.1f, 1.0f, 0.9f, 0.7f};
	float width = rect.getWidth() - 48;
	hud.drawRow(root->font, {root->localizeWord("label_controller"), root->localizeWord("cmp_meanwait"), root->localizeWord("sim_meantravel"), root->localizeWord("cmp_finished"), root->localizeWord("label_collisions"), ""}, weights, x, width, y, 140, 104, 72);
	y += line;
	int best = 0;
	for(int i = 1; i < (int)rows.size(); i++) {
		if(rows[i].wait.mean < rows[best].wait.mean) best = i;
	}
	for(int i = 0; i < (int)rows.size(); i++) {
		const ComparisonRow& row = rows[i];
		if(i == best) renderer->setColor(214, 236, 200);
		else if(i % 2 == 0) renderer->setColor(245, 236, 220);
		else renderer->setColor(252, 246, 234);
		gDrawRoundedRectangle(x - 10, y - 19, width + 20, 28, 8, true);
		std::vector<std::string> values = {row.name, Hud::formatFloat(row.wait.mean, 1) + " " + root->localizeWord("unit_sec") + "  (+/- " + Hud::formatFloat(row.wait.ci, 1) + ")", Hud::formatFloat(row.travel.mean, 1) + " " + root->localizeWord("unit_sec"), gToStr(row.finished) + " / " + gToStr(row.wait.count), gToStr(row.collisions), ""};
		hud.drawRow(i == best ? root->fontbold : root->font, values, weights, x, width, y);
		if(i == best) hud.drawChip(root->localizeWord("cmp_best"), x + width, y + 1, 92, 150, 84, true);
		y += line + 4;
	}
	y += 14;
	if(rows.size() < 3) return;
	differenceDraw(gApp::CONTROLLER_QLEARNING, gApp::CONTROLLER_FIXED, x, y);
	differenceDraw(gApp::CONTROLLER_QLEARNING, gApp::CONTROLLER_WEBSTER, x, y + line);
}

void CompareCanvas::differenceDraw(int first, int second, float x, float y) {
	const ComparisonRow& a = rows[first];
	const ComparisonRow& b = rows[second];
	if(b.wait.mean <= 0.0) return;
	float change = (a.wait.mean - b.wait.mean) / b.wait.mean * 100.0f;
	PairedTest test = Statistics::pairedTTest(a.waits, b.waits);
	bool better = change <= 0.0f;
	std::string amount = "%" + Hud::formatFloat(std::fabs(change), 1) + " " + root->localizeWord(better ? "cmp_less" : "cmp_more");
	std::string significance = test.significant01 ? root->localizeWord("cmp_sig01") : (test.significant05 ? root->localizeWord("cmp_sig05") : root->localizeWord("cmp_notsig"));
	hud.drawLabel(root->fontbold, a.name + " vs " + b.name, x, y);
	float chipx = x + 320.0f;
	if(better) chipx += hud.drawChip(amount, chipx, y, 92, 150, 84) + 12;
	else chipx += hud.drawChip(amount, chipx, y, 200, 70, 56) + 12;
	hud.drawLabel(root->font, "t = " + Hud::formatFloat(test.t, 2) + ", " + significance, chipx, y, 140, 104, 72);
}

gRect CompareCanvas::getTableRect() {
	return Hud::makeRect((getWidth() - 960.0f) * 0.5f, 110.0f, 960.0f, 320.0f);
}

void CompareCanvas::onGuiEvent(int guiObjectId, int eventType, std::string value1, std::string value2) {
	if(eventType != G_GUIEVENT_BUTTONRELEASED) return;
	if(guiObjectId == runbutton.getId()) runComparison();
	else if(guiObjectId == csvbutton.getId()) saveCsv();
	else if(guiObjectId == simulatebutton.getId()) appmanager->setCurrentCanvas(new SimulationCanvas(root));
	else if(guiObjectId == editorbutton.getId()) appmanager->setCurrentCanvas(new EditorCanvas(root));
}

void CompareCanvas::keyPressed(int key) {
	if(root->tutorial.keyPressed(key, Tutorial::SCREEN_COMPARE)) return;
	if(key == G_KEY_H) showhelp = !showhelp;
	else if(key == G_KEY_ESC && showhelp) showhelp = false;
	else if(key == G_KEY_ESC) appmanager->setCurrentCanvas(new EditorCanvas(root));
	else if(key == G_KEY_ENTER || key == G_KEY_NP_ENTER) runComparison();
}

void CompareCanvas::keyReleased(int key) {
}

void CompareCanvas::charPressed(unsigned int codepoint) {
}

void CompareCanvas::mouseMoved(int x, int y) {
}

void CompareCanvas::mouseDragged(int x, int y, int button) {
}

void CompareCanvas::mousePressed(int x, int y, int button) {
	root->tutorial.mousePressed(x, y);
}

void CompareCanvas::mouseReleased(int x, int y, int button) {
}

void CompareCanvas::mouseScrolled(int x, int y) {
}

void CompareCanvas::mouseEntered() {
}

void CompareCanvas::mouseExited() {
}

void CompareCanvas::windowResized(int w, int h) {
}

void CompareCanvas::showNotify() {
}

void CompareCanvas::hideNotify() {
}
