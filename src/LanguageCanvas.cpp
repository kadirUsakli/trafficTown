/*
 * LanguageCanvas.cpp
 *
 *  Created on: Dec 15, 2026
 *      Author: Hasan Cem Eren
 */

#include "LanguageCanvas.h"
#include "MenuCanvas.h"
#include "IntroCanvas.h"
#include "gGUIEvents.h"

LanguageCanvas::LanguageCanvas(gApp* root) : gBaseCanvas(root), hud(root) {
	this->root = root;
	time = 0.0f;
}

LanguageCanvas::~LanguageCanvas() {
}

void LanguageCanvas::setup() {
	appmanager->setCurrentGUIFrame(&guiframe);
	Hud::layoutColumn(guiframe, sizer, {&turkishbutton, &englishbutton}, 0.50f, 1.0f, 320);
	turkishbutton.setTitle("Türkçe");
	englishbutton.setTitle("English");
	Button* chosen = root->getLanguage() == gApp::LANGUAGE_ENGLISH ? &englishbutton : &turkishbutton;
	chosen->setStyle(Button::STYLE_SELECTED);
}

void LanguageCanvas::update() {
	float deltatime = std::min((float)appmanager->getElapsedTime(), 0.1f);
	time += deltatime;
	root->camera.update(deltatime);
	hud.update(deltatime);
	root->scene->updateDynamic(root->network, nullptr, 1.0f, -1);
}

void LanguageCanvas::draw() {
	clearColor(240, 232, 216);
	root->drawScene();
	enableAlphaBlending();
	root->effects.drawAmbient(0.6f);
	hud.drawVignette();
	float top = getHeight() * 0.14f;
	hud.drawMenuPanel("Trafik Kasabası  /  Traffic Town", 0.14f, 0.72f, 460.0f);
	lightDraw(getWidth() * 0.5f, top + 100);
	std::string subtitle = "Dil seçin  /  Choose your language";
	hud.drawLabel(root->font, subtitle, (getWidth() - root->font.getStringWidth(subtitle)) * 0.5f, getHeight() * 0.46f, 140, 104, 72);
	std::string hint = "Enter: " + std::string(root->getLanguage() == gApp::LANGUAGE_ENGLISH ? "English" : "Türkçe");
	hud.drawLabel(root->font, hint, (getWidth() - root->font.getStringWidth(hint)) * 0.5f, getHeight() * 0.72f - 18, 150, 120, 90);
	hud.drawFadeIn();
	setColor(255, 255, 255);
	disableAlphaBlending();
}

void LanguageCanvas::lightDraw(float x, float y) {
	// Yatay trafik isigi: kirmizi -> yesil -> sari dongusu
	const int lights[3][3] = {{235, 64, 52}, {250, 190, 40}, {70, 200, 90}};
	const int order[3] = {0, 2, 1};
	int lit = order[(int)(time / 1.2f) % 3];
	setColor(60, 60, 60);
	gDrawRoundedRectangle(x - 66, y - 22, 132, 44, 12, true);
	for(int i = 0; i < 3; i++) {
		float lampx = x - 40 + i * 40;
		if(i == lit) {
			renderer->setColor(lights[i][0], lights[i][1], lights[i][2], 70);
			gDrawCircle(lampx, y, 22, true);
			setColor(lights[i][0], lights[i][1], lights[i][2]);
		} else setColor(lights[i][0] / 3, lights[i][1] / 3, lights[i][2] / 3);
		gDrawCircle(lampx, y, 13, true);
	}
}

void LanguageCanvas::choose(int language) {
	root->setLanguage(language);
	if(!root->isTutorialSeen()) appmanager->setCurrentCanvas(new IntroCanvas(root));
	else appmanager->setCurrentCanvas(new MenuCanvas(root));
}

void LanguageCanvas::onGuiEvent(int guiObjectId, int eventType, std::string value1, std::string value2) {
	if(eventType != G_GUIEVENT_BUTTONRELEASED) return;
	if(guiObjectId == turkishbutton.getId()) choose(gApp::LANGUAGE_TURKISH);
	else if(guiObjectId == englishbutton.getId()) choose(gApp::LANGUAGE_ENGLISH);
}

void LanguageCanvas::keyPressed(int key) {
	if(key == G_KEY_ENTER || key == G_KEY_NP_ENTER) choose(root->getLanguage());
}

void LanguageCanvas::keyReleased(int key) {
}

void LanguageCanvas::charPressed(unsigned int codepoint) {
}

void LanguageCanvas::mouseMoved(int x, int y) {
}

void LanguageCanvas::mouseDragged(int x, int y, int button) {
}

void LanguageCanvas::mousePressed(int x, int y, int button) {
}

void LanguageCanvas::mouseReleased(int x, int y, int button) {
}

void LanguageCanvas::mouseScrolled(int x, int y) {
}

void LanguageCanvas::mouseEntered() {
}

void LanguageCanvas::mouseExited() {
}

void LanguageCanvas::windowResized(int w, int h) {
}

void LanguageCanvas::showNotify() {
}

void LanguageCanvas::hideNotify() {
}
