/*
 * TrainCanvas.h
 *
 *  Created on: Nov 21, 2026
 *      Author: Semih Arda Pirlioğlu
 */

#ifndef TRAINCANVAS_H_
#define TRAINCANVAS_H_

#include "gBaseCanvas.h"
#include "gApp.h"
#include "Hud.h"
#include "TrainingManager.h"

class TrainCanvas : public gBaseCanvas {
public:
	TrainCanvas(gApp* root);
	virtual ~TrainCanvas();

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
	void startTraining();
	void useModel();
	void infoDraw();
	void progressDraw(const gRect& rect);
	void curveDraw(const gRect& rect);
	void updateButtons();
	void switchModel();

	bool showhelp;
	gApp* root;
	Hud hud;
	gGUIFrame guiframe;
	gGUISizer buttonsizer;
	Button modelbutton;
	Button startbutton;
	Button cancelbutton;
	Button usebutton;
	Button backbutton;
	QLearningController trainee;
	DqnController dqntrainee;
	bool dqn;
	bool traineddqn;
	TrainingManager trainer;
	bool finished;
	bool modelused;
};

#endif /* TRAINCANVAS_H_ */
