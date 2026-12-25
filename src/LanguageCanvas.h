/*
 * LanguageCanvas.h
 *
 *  Created on: Dec 15, 2026
 *      Author: Hasan Cem Eren
 */

#ifndef LANGUAGECANVAS_H_
#define LANGUAGECANVAS_H_

#include "gBaseCanvas.h"
#include "gApp.h"
#include "Hud.h"

class LanguageCanvas : public gBaseCanvas {
public:
	LanguageCanvas(gApp* root);
	virtual ~LanguageCanvas();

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
	void choose(int language);
	void lightDraw(float x, float y);

	gApp* root;
	Hud hud;
	gGUIFrame guiframe;
	gGUISizer sizer;
	Button turkishbutton;
	Button englishbutton;
	float time;
};

#endif /* LANGUAGECANVAS_H_ */
