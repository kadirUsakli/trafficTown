/*
 * HistoryCanvas.h
 *
 *  Created on: Nov 21, 2026
 *      Author: Semih Arda Pirlioğlu
 */

#ifndef HISTORYCANVAS_H_
#define HISTORYCANVAS_H_

#include "gBaseCanvas.h"
#include "gApp.h"
#include "Hud.h"

class HistoryCanvas : public gBaseCanvas {
public:
	HistoryCanvas(gApp* root);
	virtual ~HistoryCanvas();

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
	static const int rownum = 10;

	std::string getRowTitle(const HistoryRecord& record);
	void replay(int index);

	std::string getProfileText(const std::string& name);
	bool showhelp;
	gApp* root;
	Hud hud;
	gGUIFrame guiframe;
	gGUISizer sizer;
	Button rowbuttons[rownum];
	Button backbutton;
	std::vector<HistoryRecord> records;
};

#endif /* HISTORYCANVAS_H_ */
