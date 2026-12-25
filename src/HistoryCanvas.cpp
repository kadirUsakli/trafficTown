/*
 * HistoryCanvas.cpp
 *
 *  Created on: Nov 21, 2026
 *      Author: Semih Arda Pirlioğlu
 */

#include "HistoryCanvas.h"
#include "MenuCanvas.h"
#include "SimulationCanvas.h"
#include "gGUIEvents.h"

HistoryCanvas::HistoryCanvas(gApp* root) : gBaseCanvas(root), hud(root) {
	this->root = root;
	showhelp = false;
}

HistoryCanvas::~HistoryCanvas() {
}

void HistoryCanvas::setup() {
	appmanager->setCurrentGUIFrame(&guiframe);
	records = root->history.getRecent(rownum);
	std::vector<Button*> buttons;
	for(int i = 0; i < (int)records.size(); i++) {
		rowbuttons[i].setTitle(getRowTitle(records[i]));
		buttons.push_back(&rowbuttons[i]);
	}
	backbutton.setTitle(root->localizeWord("button_mainmenu"));
	buttons.push_back(&backbutton);
	Hud::layoutColumn(guiframe, sizer, buttons, 0.17f, 1.0f, 780);
	if(!root->history.isReady()) hud.setMessage(root->localizeWord("msg_history_unavailable") + ": " + root->history.getError());
	else if(records.empty()) hud.setMessage(root->localizeWord("msg_history_empty"));
}

void HistoryCanvas::update() {
	float deltatime = std::min((float)appmanager->getElapsedTime(), 0.1f);
	root->camera.update(deltatime);
	hud.update(deltatime);
	root->scene->updateDynamic(root->network, nullptr, 1.0f, -1);
}

void HistoryCanvas::draw() {
	clearColor(240, 232, 216);
	root->drawScene();
	enableAlphaBlending();
	hud.drawVignette();
	hud.drawMenuPanel(root->localizeWord("menu_history"), 0.04f, 0.95f, 840.0f);
	std::string hint = root->localizeWord("history_hint");
	hud.drawLabel(root->font, hint, (getWidth() - root->font.getStringWidth(hint)) * 0.5f, getHeight() * 0.04f + 76, 140, 104, 72);
	hud.drawMessage();
	if(showhelp) hud.drawHelp("help_history", 3);
	hud.drawFadeIn();
	setColor(255, 255, 255);
	disableAlphaBlending();
}

std::string HistoryCanvas::getRowTitle(const HistoryRecord& record) {
	RoadNetwork network;
	network.deserialize(record.map);
	std::string size = gToStr(network.getWidth()) + "x" + gToStr(network.getHeight());
	std::string wait = Hud::formatFloat(record.meanwait, 1) + " " + root->localizeWord("unit_sec");
	return "#" + gToStr(record.id) + "    " + record.created.substr(5, 11) + "    " + size + "    " + getProfileText(record.profile) + "    " + root->getControllerName(record.controller) + "    " + wait + "    " + gToStr(record.arrived) + "/" + gToStr(record.tripnum);
}

void HistoryCanvas::replay(int index) {
	if(!root->loadRecord(records[index])) {
		hud.setMessage(root->localizeWord("msg_record_failed"));
		return;
	}
	appmanager->setCurrentCanvas(new SimulationCanvas(root));
}

void HistoryCanvas::onGuiEvent(int guiObjectId, int eventType, std::string value1, std::string value2) {
	if(eventType != G_GUIEVENT_BUTTONRELEASED) return;
	if(guiObjectId == backbutton.getId()) appmanager->setCurrentCanvas(new MenuCanvas(root));
	for(int i = 0; i < (int)records.size(); i++) {
		if(guiObjectId == rowbuttons[i].getId()) replay(i);
	}
}

std::string HistoryCanvas::getProfileText(const std::string& name) {
	int profile = root->profiles.findProfile(name);
	return profile < 0 ? name : root->getProfileShortLabel(root->profiles.getProfile(profile));
}

void HistoryCanvas::keyPressed(int key) {
	if(key == G_KEY_ESC && showhelp) showhelp = false;
	else if(key == G_KEY_ESC) appmanager->setCurrentCanvas(new MenuCanvas(root));
	else if(key == G_KEY_H) showhelp = !showhelp;
}

void HistoryCanvas::keyReleased(int key) {
}

void HistoryCanvas::charPressed(unsigned int codepoint) {
}

void HistoryCanvas::mouseMoved(int x, int y) {
}

void HistoryCanvas::mouseDragged(int x, int y, int button) {
}

void HistoryCanvas::mousePressed(int x, int y, int button) {
}

void HistoryCanvas::mouseReleased(int x, int y, int button) {
}

void HistoryCanvas::mouseScrolled(int x, int y) {
}

void HistoryCanvas::mouseEntered() {
}

void HistoryCanvas::mouseExited() {
}

void HistoryCanvas::windowResized(int w, int h) {
}

void HistoryCanvas::showNotify() {
}

void HistoryCanvas::hideNotify() {
}
