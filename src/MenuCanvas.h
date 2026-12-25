/*
 * MenuCanvas.h
 *
 *  Created on: Nov 13, 2026
 *      Author: Semih Arda Pirlioğlu
 */

#ifndef MENUCANVAS_H_
#define MENUCANVAS_H_

#include "gBaseCanvas.h"
#include "gApp.h"
#include "Hud.h"

class MenuCanvas : public gBaseCanvas {
public:
	MenuCanvas(gApp* root);
	virtual ~MenuCanvas();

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
	void mainMenuSetup();
	void demoMenuSetup();
	void logoDraw();
	void showDemoMenu(bool show);
	void openDemo(int demo);
	gRect getPanelRect();

	gApp* root;
	Hud hud;
	gGUIFrame guiframe;
	gGUISizer mainsizer;
	gGUISizer demosizer;
	Button newbutton;
	Button demobutton;
	Button historybutton;
	Button trainbutton;
	Button tutorialbutton;
	Button languagebutton;
	Button quitbutton;
	Button demobuttons[RoadNetwork::DEMO_NUM];
	Button backbutton;
	bool demomenu;
};

#endif /* MENUCANVAS_H_ */
