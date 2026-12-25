/*
 * NewSimCanvas.cpp
 *
 *  Created on: Nov 13, 2026
 *      Author: Semih Arda Pirlioğlu
 */

#include "NewSimCanvas.h"
#include "MenuCanvas.h"
#include "EditorCanvas.h"
#include "gGUIEvents.h"

NewSimCanvas::NewSimCanvas(gApp* root) : gBaseCanvas(root), hud(root) {
	this->root = root;
	gridindex = 2;
	profileindex = std::max(0, root->profiles.findProfile("sabah"));
	durationindex = 1;
	starttime = 8.0f * 3600.0f;
	seed = 1;
	showhelp = false;
}

NewSimCanvas::~NewSimCanvas() {
}

void NewSimCanvas::setup() {
	appmanager->setCurrentGUIFrame(&guiframe);
	Hud::layoutColumn(guiframe, sizer, {&gridbutton, &profilebutton, &timebutton, &durationbutton, &seedbutton, &createbutton, &backbutton}, 0.2f, 1.0f, 320);
	createbutton.setTitle(root->localizeWord("new_create"));
	backbutton.setTitle(root->localizeWord("button_back"));
	updateTitles();
}

void NewSimCanvas::update() {
	float deltatime = std::min((float)appmanager->getElapsedTime(), 0.1f);
	root->camera.update(deltatime);
	hud.update(deltatime);
}

void NewSimCanvas::draw() {
	clearColor(240, 232, 216);
	root->drawScene();
	enableAlphaBlending();
	hud.drawVignette();
	hud.drawMenuPanel(root->localizeWord("menu_new"), 0.10f, 0.78f);
	if(showhelp) hud.drawHelp("help_new", 4);
	hud.drawFadeIn();
	setColor(255, 255, 255);
	disableAlphaBlending();
}

void NewSimCanvas::updateTitles() {
	int size = gridsizes[gridindex];
	gridbutton.setTitle(root->localizeWord("new_grid") + ": " + gToStr(size) + " x " + gToStr(size));
	profilebutton.setTitle(root->localizeWord("label_profile") + ": " + root->getProfileLabel(root->profiles.getProfile(profileindex)));
	timebutton.setTitle(root->localizeWord("label_starttime") + ": " + formatClock(starttime, false));
	durationbutton.setTitle(root->localizeWord("label_duration") + ": " + gToStr((int)(durations[durationindex] / 60.0f)) + " " + root->localizeWord("unit_min"));
	seedbutton.setTitle(root->localizeWord("label_seed") + ": " + gToStr(seed));
}

void NewSimCanvas::createGrid() {
	root->scenarioconfig.profile = root->profiles.getProfile(profileindex);
	root->scenarioconfig.starttime = starttime;
	root->scenarioconfig.duration = durations[durationindex];
	root->scenarioconfig.seed = seed;
	root->createGrid(gridsizes[gridindex]);
	EditorCanvas* editor = new EditorCanvas(root);
	editor->setMessage(root->localizeWord("msg_grid_ready"));
	appmanager->setCurrentCanvas(editor);
}

void NewSimCanvas::onGuiEvent(int guiObjectId, int eventType, std::string value1, std::string value2) {
	if(eventType != G_GUIEVENT_BUTTONRELEASED) return;
	if(guiObjectId == gridbutton.getId()) gridindex = (gridindex + 1) % gridsizenum;
	else if(guiObjectId == profilebutton.getId()) profileindex = (profileindex + 1) % std::max(1, root->profiles.getProfileNum());
	else if(guiObjectId == timebutton.getId()) starttime = wrapDay(starttime + 3600.0f);
	else if(guiObjectId == durationbutton.getId()) durationindex = (durationindex + 1) % durationnum;
	else if(guiObjectId == seedbutton.getId()) seed = seed % 10 + 1;
	else if(guiObjectId == createbutton.getId()) createGrid();
	else if(guiObjectId == backbutton.getId()) appmanager->setCurrentCanvas(new MenuCanvas(root));
	updateTitles();
}

void NewSimCanvas::keyPressed(int key) {
	if(key == G_KEY_ESC && showhelp) showhelp = false;
	else if(key == G_KEY_ESC) appmanager->setCurrentCanvas(new MenuCanvas(root));
	else if(key == G_KEY_H) showhelp = !showhelp;
}

void NewSimCanvas::keyReleased(int key) {
}

void NewSimCanvas::charPressed(unsigned int codepoint) {
}

void NewSimCanvas::mouseMoved(int x, int y) {
}

void NewSimCanvas::mouseDragged(int x, int y, int button) {
}

void NewSimCanvas::mousePressed(int x, int y, int button) {
}

void NewSimCanvas::mouseReleased(int x, int y, int button) {
}

void NewSimCanvas::mouseScrolled(int x, int y) {
}

void NewSimCanvas::mouseEntered() {
}

void NewSimCanvas::mouseExited() {
}

void NewSimCanvas::windowResized(int w, int h) {
}

void NewSimCanvas::showNotify() {
}

void NewSimCanvas::hideNotify() {
}
