/*
 * NewSimCanvas.h
 *
 *  Created on: Nov 13, 2026
 *      Author: Semih Arda Pirlioğlu
 */

#ifndef NEWSIMCANVAS_H_
#define NEWSIMCANVAS_H_

#include "gBaseCanvas.h"
#include "gApp.h"
#include "Hud.h"

class NewSimCanvas : public gBaseCanvas {
public:
	NewSimCanvas(gApp* root);
	virtual ~NewSimCanvas();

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
	static const int gridsizenum = 5;
	static const int durationnum = 4;
	const int gridsizes[gridsizenum] = {8, 12, 16, 20, 24};
	const float durations[durationnum] = {120.0f, 240.0f, 480.0f, 900.0f};

	void updateTitles();
	void createGrid();

	bool showhelp;
	gApp* root;
	Hud hud;
	gGUIFrame guiframe;
	gGUISizer sizer;
	Button gridbutton;
	Button profilebutton;
	Button timebutton;
	Button durationbutton;
	Button seedbutton;
	Button createbutton;
	Button backbutton;
	int gridindex;
	int profileindex;
	int durationindex;
	float starttime;
	unsigned int seed;
};

#endif /* NEWSIMCANVAS_H_ */
