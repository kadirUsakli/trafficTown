/*
 * CompareCanvas.h
 *
 *  Created on: Nov 20, 2026
 *      Author: Hasan Cem Eren
 */

#ifndef COMPARECANVAS_H_
#define COMPARECANVAS_H_

#include "gBaseCanvas.h"
#include "gApp.h"
#include "Hud.h"
#include "ComparisonManager.h"

class CompareCanvas : public gBaseCanvas {
public:
	CompareCanvas(gApp* root);
	virtual ~CompareCanvas();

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
	static constexpr int runnum = 10;

	void runComparison();
	void saveCsv();
	void tableDraw();
	void differenceDraw(int first, int second, float x, float y);

	gRect getTableRect();
	bool showhelp;
	gApp* root;
	Hud hud;
	gGUIFrame guiframe;
	gGUISizer buttonsizer;
	Button runbutton;
	Button csvbutton;
	Button simulatebutton;
	Button editorbutton;
	std::vector<ComparisonRow> rows;
	double seconds;
};

#endif /* COMPARECANVAS_H_ */
