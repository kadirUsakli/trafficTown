/*
 * EditorCanvas.h
 *
 *  Created on: Nov 13, 2026
 *      Author: Semih Arda Pirlioğlu
 */

#ifndef EDITORCANVAS_H_
#define EDITORCANVAS_H_

#include "gBaseCanvas.h"
#include "gApp.h"
#include "Hud.h"
#include "EscMenu.h"

class EditorCanvas : public gBaseCanvas {
public:
	EditorCanvas(gApp* root);
	virtual ~EditorCanvas();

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

	void setMessage(const std::string& text);

private:
	enum {
		TOOL_ROAD,
		TOOL_SIGNAL,
		TOOL_ONEWAY,
		TOOL_ENDPOINT,
		TOOL_ERASE,
		TOOL_SCALE,
		TOOL_NUM
	};

	void toolbarSetup();
	void updateToolColors();
	void infoPanelDraw();
	void helpPanelDraw();
	void useSignalTool(int cell);
	void useOneWayTool(int cell);
	void useEndpointTool(int cell);
	void strokeTo(int cell);
	void useScaleTool(int x, int y);
	void loadBackground();
	void changeOpacity();
	void startSimulation();
	void startComparison();
	void doEscAction(int action);
	int pickCell(int x, int y);
	bool isOverUi(int x, int y);
	std::string getProblemText();
	gRect getToolbarRect();
	gRect getInfoRect();
	bool hasExtraLine();

	gApp* root;
	Hud hud;
	EscMenu escmenu;
	gGUIFrame guiframe;
	gGUISizer toolsizer;
	Button toolbuttons[TOOL_NUM];
	int tool;
	int hovercell;
	int strokecell;
	bool stroking;
	bool shiftdown;
	bool showhelp;
	int mousex, mousey;
	int scalepoints;
	glm::vec3 scalepoint[2];
};

#endif /* EDITORCANVAS_H_ */
