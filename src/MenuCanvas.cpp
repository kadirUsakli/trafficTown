/*
 * MenuCanvas.cpp
 *
 *  Created on: Nov 13, 2026
 *      Author: Semih Arda Pirlioğlu
 */

#include "MenuCanvas.h"
#include "NewSimCanvas.h"
#include "EditorCanvas.h"
#include "HistoryCanvas.h"
#include "TrainCanvas.h"
#include "LanguageCanvas.h"
#include "IntroCanvas.h"
#include "gGUIEvents.h"

static const char* demotitles[RoadNetwork::DEMO_NUM] = {"demo_town", "demo_single", "demo_corridor", "demo_grid", "demo_crossing"};

MenuCanvas::MenuCanvas(gApp* root) : gBaseCanvas(root), hud(root) {
	this->root = root;
	demomenu = false;
}

MenuCanvas::~MenuCanvas() {
}

void MenuCanvas::setup() {
	appmanager->setCurrentGUIFrame(&guiframe);
	mainMenuSetup();
	demoMenuSetup();
	showDemoMenu(false);
}

void MenuCanvas::update() {
	float deltatime = std::min((float)appmanager->getElapsedTime(), 0.1f);
	root->camera.update(deltatime);
	hud.update(deltatime);
	root->scene->updateDynamic(root->network, nullptr, 1.0f, -1);
	bool demotarget = root->tutorial.getTarget(Tutorial::SCREEN_MENU) == Tutorial::TARGET_DEMOS;
	demobutton.setPulse(demotarget && !demomenu);
	demobuttons[RoadNetwork::DEMO_GRID].setPulse(demotarget && demomenu);
}

void MenuCanvas::draw() {
	clearColor(240, 232, 216);
	root->drawScene();
	enableAlphaBlending();
	root->effects.drawAmbient(0.3f);
	hud.drawVignette();
	if(demomenu) hud.drawMenuPanel(root->localizeWord("menu_demos"), 0.18f, 0.76f);
	else logoDraw();
	root->tutorial.setArea(Tutorial::AREA_MENU, getPanelRect());
	root->tutorial.draw(hud, Tutorial::SCREEN_MENU);
	hud.drawFadeIn();
	setColor(255, 255, 255);
	disableAlphaBlending();
}

void MenuCanvas::mainMenuSetup() {
	Hud::layoutColumn(guiframe, mainsizer, {&newbutton, &demobutton, &historybutton, &trainbutton, &tutorialbutton, &languagebutton, &quitbutton}, 0.41f, 1.0f, 320);
	newbutton.setTitle(root->localizeWord("menu_new"));
	demobutton.setTitle(root->localizeWord("menu_demos"));
	historybutton.setTitle(root->localizeWord("menu_history"));
	trainbutton.setTitle(root->localizeWord("menu_train"));
	tutorialbutton.setTitle(root->localizeWord("menu_tutorial"));
	languagebutton.setTitle(root->localizeWord("menu_language"));
	quitbutton.setTitle(root->localizeWord("menu_quit"));
}

void MenuCanvas::demoMenuSetup() {
	std::vector<Button*> buttons;
	for(int demo = 0; demo < RoadNetwork::DEMO_NUM; demo++) {
		demobuttons[demo].setTitle(root->localizeWord(demotitles[demo]));
		buttons.push_back(&demobuttons[demo]);
	}
	backbutton.setTitle(root->localizeWord("button_back"));
	buttons.push_back(&backbutton);
	Hud::layoutColumn(guiframe, demosizer, buttons, 0.28f, 1.0f, 340);
}

void MenuCanvas::logoDraw() {
	hud.drawMenuPanel(root->localizeWord("app_title"), 0.06f, 0.92f);
	float centerx = getWidth() * 0.5f;
	float lighttop = getHeight() * 0.06f + 56;
	setColor(60, 60, 60);
	gDrawRoundedRectangle(centerx - 22, lighttop, 44, 108, 10, true);
	const int lights[3][3] = {{235, 64, 52}, {250, 190, 40}, {70, 200, 90}};
	for(int i = 0; i < 3; i++) {
		setColor(lights[i][0], lights[i][1], lights[i][2]);
		gDrawCircle(centerx, lighttop + 20 + i * 34, 13, true);
	}
	std::string subtitle = root->localizeWord("menu_subtitle");
	hud.drawLabel(root->font, subtitle, centerx - root->font.getStringWidth(subtitle) * 0.5f, getHeight() * 0.37f, 140, 104, 72);
}

void MenuCanvas::showDemoMenu(bool show) {
	demomenu = show;
	Hud::showSizer(guiframe, show ? demosizer : mainsizer);
}

void MenuCanvas::openDemo(int demo) {
	root->loadDemo(demo);
	EditorCanvas* editor = new EditorCanvas(root);
	editor->setMessage(root->localizeWord(demotitles[demo]) + root->localizeWord("msg_demo_loaded"));
	appmanager->setCurrentCanvas(editor);
	root->tutorial.notify(Tutorial::EVENT_DEMO_OPENED);
}

gRect MenuCanvas::getPanelRect() {
	float top = demomenu ? 0.18f : 0.06f;
	float bottom = demomenu ? 0.76f : 0.92f;
	return Hud::makeRect((getWidth() - 420.0f) * 0.5f, getHeight() * top, 420.0f, getHeight() * (bottom - top));
}

void MenuCanvas::onGuiEvent(int guiObjectId, int eventType, std::string value1, std::string value2) {
	if(eventType != G_GUIEVENT_BUTTONRELEASED) return;
	if(guiObjectId == newbutton.getId()) appmanager->setCurrentCanvas(new NewSimCanvas(root));
	else if(guiObjectId == demobutton.getId()) showDemoMenu(true);
	else if(guiObjectId == historybutton.getId()) appmanager->setCurrentCanvas(new HistoryCanvas(root));
	else if(guiObjectId == trainbutton.getId()) appmanager->setCurrentCanvas(new TrainCanvas(root));
	else if(guiObjectId == tutorialbutton.getId()) appmanager->setCurrentCanvas(new IntroCanvas(root));
	else if(guiObjectId == languagebutton.getId()) appmanager->setCurrentCanvas(new LanguageCanvas(root));
	else if(guiObjectId == backbutton.getId()) showDemoMenu(false);
	else if(guiObjectId == quitbutton.getId()) appmanager->stop();
	for(int demo = 0; demo < RoadNetwork::DEMO_NUM; demo++) {
		if(guiObjectId == demobuttons[demo].getId()) openDemo(demo);
	}
}

void MenuCanvas::keyPressed(int key) {
	if(root->tutorial.keyPressed(key, Tutorial::SCREEN_MENU)) return;
	if(key == G_KEY_ESC && demomenu) showDemoMenu(false);
}

void MenuCanvas::keyReleased(int key) {
}

void MenuCanvas::charPressed(unsigned int codepoint) {
}

void MenuCanvas::mouseMoved(int x, int y) {
}

void MenuCanvas::mouseDragged(int x, int y, int button) {
}

void MenuCanvas::mousePressed(int x, int y, int button) {
	root->tutorial.mousePressed(x, y);
}

void MenuCanvas::mouseReleased(int x, int y, int button) {
}

void MenuCanvas::mouseScrolled(int x, int y) {
}

void MenuCanvas::mouseEntered() {
}

void MenuCanvas::mouseExited() {
}

void MenuCanvas::windowResized(int w, int h) {
}

void MenuCanvas::showNotify() {
}

void MenuCanvas::hideNotify() {
}
