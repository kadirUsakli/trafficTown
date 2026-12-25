/*
 * IntroCanvas.h
 *
 *  Created on: Dec 15, 2026
 *      Author: Hasan Cem Eren
 */

#ifndef INTROCANVAS_H_
#define INTROCANVAS_H_

#include "gBaseCanvas.h"
#include "gApp.h"
#include "Hud.h"
#include "ComparisonManager.h"
#include "Statistics.h"

class IntroCanvas : public gBaseCanvas {
public:
	IntroCanvas(gApp* root);
	virtual ~IntroCanvas();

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
	static constexpr int slidenum = 10;

	void showSlide(int slide);
	void runComparison();
	void finish();
	void updateJunction(int index, float deltatime);
	void headerDraw();
	void footerDraw();
	void compareJunctionsDraw();
	void junctionDraw(float cx, float cy, float scale, int index);
	void pieDraw(float cx, float cy, float radius, const std::vector<float>& shares, const std::vector<int>& colors, float pointer);
	void fixedDraw();
	void websterDraw();
	void qlearningDraw();
	void dqnDraw();
	void safetyDraw();
	void experimentDraw();
	void ttestDraw();
	void resultsDraw();
	void faqDraw();
	void lampDraw(float x, float y, float radius, int state);
	void roadIconDraw(float x, float y, float size, bool vertical);
	void carIconDraw(float x, float y, float size, int r, int g, int b);
	float legendDraw(float x, float y, int icon, const std::string& text);
	void legendRowDraw(float centerx, float y, const std::vector<int>& icons, const std::vector<std::string>& texts, float appear);
	float appear(float delay);
	std::string formatPercent(float value);

	gApp* root;
	Hud hud;
	gGUIFrame guiframe;
	int slide;
	float slidetime;
	float queues[2][4];
	bool nsgreen[2];
	float greentime[2];
	float greentotal[2][2];
	std::vector<ComparisonRow> rows;
	PairedTest fixedtest;
};

#endif /* INTROCANVAS_H_ */
