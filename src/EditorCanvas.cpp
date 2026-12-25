/*
 * EditorCanvas.cpp
 *
 *  Created on: Nov 13, 2026
 *      Author: Semih Arda Pirlioğlu
 */

#include "EditorCanvas.h"
#include "MenuCanvas.h"
#include "SimulationCanvas.h"
#include "CompareCanvas.h"
#include "gGUIEvents.h"

static const char* toolnames[] = {"tool_road", "tool_signal", "tool_oneway", "tool_endpoint", "tool_erase", "tool_scale"};
static const char* rolenames[] = {"role_none", "role_both", "role_source", "role_sink"};
static const char* sidenames[] = {"side_north", "side_east", "side_south", "side_west"};
static const char* signalrules[] = {"rule_ok", "rule_road", "rule_disconnected", "rule_deadend", "rule_oneway", "rule_bend", "rule_crossing", "rule_singleentry", "rule_adjacent"};
static const char* problemtexts[] = {"problem_none", "problem_endpoints", "problem_disconnected", "problem_noroute", "problem_nosource"};
static const int helplinenum = 15;
static const float toolbartop = 0.13f;
static const float toolbarcolumn = 0.13f;
static const int toolbarbutton = 150;

EditorCanvas::EditorCanvas(gApp* root) : gBaseCanvas(root), hud(root) {
	this->root = root;
	tool = TOOL_ROAD;
	hovercell = -1;
	strokecell = -1;
	stroking = false;
	shiftdown = false;
	showhelp = false;
	mousex = 0;
	mousey = 0;
	scalepoints = 0;
}

EditorCanvas::~EditorCanvas() {
}

void EditorCanvas::setup() {
	appmanager->setCurrentGUIFrame(&guiframe);
	toolbarSetup();
	escmenu.setup(root, &guiframe, &toolsizer, false);
}

void EditorCanvas::update() {
	float deltatime = std::min((float)appmanager->getElapsedTime(), 0.1f);
	root->camera.update(deltatime);
	hud.update(deltatime);
	int hover = (!escmenu.isOpen() && !isOverUi(mousex, mousey)) ? hovercell : -1;
	root->scene->updateDynamic(root->network, nullptr, 1.0f, hover);
	int target = root->tutorial.getTarget(Tutorial::SCREEN_EDITOR);
	for(int i = 0; i < TOOL_NUM; i++) toolbuttons[i].setPulse(target == Tutorial::TARGET_TOOL_ROAD + i);
	for(int i = 0; i < scalepoints; i++) root->scene->addMarker(root->network, scalepoint[i]);
}

void EditorCanvas::draw() {
	clearColor(240, 232, 216);
	root->drawScene();
	enableAlphaBlending();
	hud.drawVignette();
	hud.drawTitlePanel(root->localizeWord("editor_title"));
	hud.drawPanel(getToolbarRect());
	infoPanelDraw();
	hud.drawStatusBar(root->localizeWord("editor_status"));
	escmenu.draw(hud);
	hud.drawMessage();
	root->tutorial.setArea(Tutorial::AREA_TOOLBAR, getToolbarRect());
	root->tutorial.setArea(Tutorial::AREA_INFO, getInfoRect());
	if(showhelp) helpPanelDraw();
	else if(!escmenu.isOpen()) root->tutorial.draw(hud, Tutorial::SCREEN_EDITOR);
	hud.drawFadeIn();
	setColor(255, 255, 255);
	disableAlphaBlending();
}

void EditorCanvas::setMessage(const std::string& text) {
	hud.setMessage(text);
}

void EditorCanvas::toolbarSetup() {
	std::vector<Button*> buttons;
	for(int i = 0; i < TOOL_NUM; i++) {
		toolbuttons[i].setTitle(gToStr(i + 1) + "  " + root->localizeWord(toolnames[i]));
		buttons.push_back(&toolbuttons[i]);
	}
	Hud::layoutColumn(guiframe, toolsizer, buttons, toolbartop, toolbarcolumn, toolbarbutton);
	updateToolColors();
}

void EditorCanvas::updateToolColors() {
	for(int i = 0; i < TOOL_NUM; i++) toolbuttons[i].setStyle(i == tool ? Button::STYLE_SELECTED : Button::STYLE_NORMAL);
}

void EditorCanvas::infoPanelDraw() {
	const RoadNetwork& network = root->network;
	const ScenarioConfig& config = root->scenarioconfig;
	bool ready = network.getProblem() == RoadNetwork::PROBLEM_NONE;
	gRect rect = getInfoRect();
	hud.drawPanel(rect);
	float x = rect.left() + 16;
	float width = rect.getWidth() - 32;
	float y = rect.top() + 34;
	hud.drawHeading(root->localizeWord("editor_network"), x, y);
	if(ready) hud.drawChip(root->localizeWord("editor_ready"), rect.right() - 16, y, 92, 150, 84, true);
	else hud.drawChip(root->localizeWord("editor_notready"), rect.right() - 16, y, 200, 70, 56, true);
	y += 18;
	hud.drawTiles(x, y, width, {root->localizeWord("tile_junctions"), root->localizeWord("tile_lights"), root->localizeWord("tile_origins"), root->localizeWord("tile_goals")},
			{gToStr(network.getIntersectionNum()), gToStr(network.getSignalNum()), gToStr(network.getSources().size()), gToStr(network.getSinks().size())});
	y += Hud::tileheight + 24;
	if(!ready) {
		hud.drawLabel(root->font, Hud::fitText(root->font, getProblemText(), width), x, y, 200, 60, 50);
		y += 28;
	}
	hud.drawLabel(root->fontbold, root->localizeWord("label_controller"), x, y, 140, 104, 72);
	hud.drawLabel(root->fontbold, Hud::fitText(root->fontbold, root->getControllerLabel(), width - 110), x + 110, y);
	y += 28;
	hud.drawLabel(root->fontbold, root->localizeWord("editor_scenario"), x, y, 140, 104, 72);
	std::string scenario = root->getProfileShortLabel(config.profile) + "  " + formatClock(config.starttime, false) + "  " + gToStr((int)(config.duration / 60.0f)) + " " + root->localizeWord("unit_min");
	hud.drawLabel(root->font, Hud::fitText(root->font, scenario, width - 110), x + 110, y);
	if(hasExtraLine()) {
		y += 28;
		std::string extra;
		if(root->metrespercell > 0.0f) extra = root->localizeWord("tool_scale") + ": 1 " + root->localizeWord("unit_cell") + " = " + Hud::formatFloat(root->metrespercell, 1) + " m   ";
		if(root->scene->hasBackground()) extra += root->localizeWord("editor_background") + ": %" + gToStr((int)(root->scene->getBackgroundOpacity() * 100.0f));
		hud.drawLabel(root->font, Hud::fitText(root->font, extra, width), x, y, 140, 104, 72);
	}
}

bool EditorCanvas::hasExtraLine() {
	return root->metrespercell > 0.0f || root->scene->hasBackground();
}

gRect EditorCanvas::getInfoRect() {
	bool ready = root->network.getProblem() == RoadNetwork::PROBLEM_NONE;
	return hud.getInfoRect(52.0f + Hud::tileheight + 24.0f + 28.0f + 20.0f + (ready ? 0.0f : 28.0f) + (hasExtraLine() ? 28.0f : 0.0f));
}

void EditorCanvas::helpPanelDraw() {
	hud.drawHelp("help_editor", helplinenum);
}

void EditorCanvas::useSignalTool(int cell) {
	bool hadsignal = root->network.isSignalized(cell);
	bool hadcrossing = root->network.isCrossing(cell);
	int rule = root->network.toggleSignal(cell);
	if(rule != RoadNetwork::SIGNALRULE_INTERSECTION && rule != RoadNetwork::SIGNALRULE_CROSSING) {
		hud.setMessage(root->localizeWord(signalrules[rule]));
		return;
	}
	root->networkChanged();
	if(hadsignal) hud.setMessage(root->localizeWord("msg_signal_removed"));
	else if(hadcrossing) hud.setMessage(root->localizeWord("msg_crossing_removed"));
	else {
		hud.setMessage(root->localizeWord(rule == RoadNetwork::SIGNALRULE_CROSSING ? "msg_crossing_added" : "msg_signal_added"));
		root->tutorial.notify(Tutorial::EVENT_SIGNAL_ADDED);
	}
}

void EditorCanvas::useScaleTool(int x, int y) {
	glm::vec3 hit;
	if(!root->camera.screenToPlane(x, y, getWidth(), getHeight(), 0.0f, hit)) return;
	if(scalepoints == 2) scalepoints = 0;
	scalepoint[scalepoints++] = hit;
	if(scalepoints < 2) {
		hud.setMessage(root->localizeWord("msg_scale_second"));
		return;
	}
	float cells = glm::length(scalepoint[1] - scalepoint[0]);
	if(cells < 0.01f) return;
	if(root->metrespercell <= 0.0f) {
		float metres = gToFloat(gShowInputBox(root->localizeWord("tool_scale"), root->localizeWord("msg_scale_input"), "100"));
		if(metres <= 0.0f) {
			hud.setMessage(root->localizeWord("msg_scale_notset"));
			return;
		}
		root->metrespercell = metres / cells;
		root->tutorial.notify(Tutorial::EVENT_SCALE_SET);
		hud.setMessage(root->localizeWord("msg_scale_set") + ": 1 " + root->localizeWord("unit_cell") + " = " + Hud::formatFloat(root->metrespercell, 1) + " m");
		return;
	}
	root->tutorial.notify(Tutorial::EVENT_SCALE_SET);
	hud.setMessage(root->localizeWord("msg_scale_measured") + ": " + Hud::formatFloat(cells * root->metrespercell, 1) + " m (" + Hud::formatFloat(cells, 2) + " " + root->localizeWord("unit_cell") + ")   R: " + root->localizeWord("msg_scale_reset_hint"));
}

void EditorCanvas::loadBackground() {
	std::string path = gShowOpenFileDialog(root->localizeWord("msg_choose_image"), gGetImagesDir(), {"*.png", "*.jpg", "*.jpeg"}, root->localizeWord("msg_image_files"));
	if(path.empty()) return;
	if(!root->scene->loadBackground(path)) {
		hud.setMessage(root->localizeWord("msg_image_failed"));
		return;
	}
	root->networkChanged();
	hud.setMessage(root->localizeWord("msg_background_loaded"));
}

void EditorCanvas::changeOpacity() {
	// O tusu saydamligi %20 adimlarla dolastirir: %40 -> %60 -> %80 -> %100 -> %20 ...
	float opacity = root->scene->getBackgroundOpacity() + 0.2f;
	if(opacity > 1.01f) opacity = 0.2f;
	root->scene->setBackgroundOpacity(opacity);
	hud.setMessage(root->localizeWord("msg_opacity") + ": %" + gToStr((int)(root->scene->getBackgroundOpacity() * 100.0f + 0.5f)));
}

void EditorCanvas::useOneWayTool(int cell) {
	int exit = root->network.cycleOneWay(cell);
	if(exit == -2) {
		hud.setMessage(root->localizeWord(root->network.isRoad(cell) ? "msg_oneway_segment" : "msg_oneway_road"));
		return;
	}
	root->networkChanged();
	root->tutorial.notify(Tutorial::EVENT_ONEWAY);
	if(exit < 0) hud.setMessage(root->localizeWord("msg_twoway"));
	else hud.setMessage(root->localizeWord("msg_oneway_set") + ": " + root->localizeWord(sidenames[exit]));
}

void EditorCanvas::useEndpointTool(int cell) {
	int role = root->network.cycleEndpointRole(cell);
	if(role < 0) {
		hud.setMessage(root->localizeWord("msg_endpoint_road"));
		return;
	}
	root->networkChanged();
	hud.setMessage(root->localizeWord("tool_endpoint") + ": " + root->localizeWord(rolenames[role]));
	root->tutorial.notify(Tutorial::EVENT_ENDPOINT);
}

void EditorCanvas::strokeTo(int cell) {
	if(cell < 0) return;
	if(tool == TOOL_ERASE) root->network.erase(cell);
	else root->network.connectLine(strokecell >= 0 ? strokecell : cell, cell);
	strokecell = cell;
	root->networkChanged();
	root->tutorial.notify(tool == TOOL_ROAD ? Tutorial::EVENT_ROAD_DRAWN : Tutorial::EVENT_ROAD_ERASED);
}

void EditorCanvas::startSimulation() {
	if(root->network.getProblem() != RoadNetwork::PROBLEM_NONE) {
		hud.setMessage(root->localizeWord("msg_sim_failed") + ": " + getProblemText());
		return;
	}
	TrafficScenario scenario;
	if(!scenario.generate(root->network, root->scenarioconfig) || scenario.getTripNum() == 0) {
		hud.setMessage(root->localizeWord("msg_no_trips"));
		return;
	}
	appmanager->setCurrentCanvas(new SimulationCanvas(root));
}

void EditorCanvas::startComparison() {
	if(root->network.getProblem() != RoadNetwork::PROBLEM_NONE) {
		hud.setMessage(root->localizeWord("msg_compare_failed") + ": " + getProblemText());
		return;
	}
	appmanager->setCurrentCanvas(new CompareCanvas(root));
}

void EditorCanvas::doEscAction(int action) {
	if(action == EscMenu::ACTION_RESUME) escmenu.close();
	else if(action == EscMenu::ACTION_SAVE) {
		hud.setMessage(root->localizeWord(root->saveMap() ? "msg_map_saved" : "msg_map_save_failed"));
		escmenu.close();
	} else if(action == EscMenu::ACTION_MAINMENU) appmanager->setCurrentCanvas(new MenuCanvas(root));
	else if(action == EscMenu::ACTION_EXIT) appmanager->stop();
}

int EditorCanvas::pickCell(int x, int y) {
	glm::vec3 hit;
	if(!root->camera.screenToPlane(x, y, getWidth(), getHeight(), 0.0f, hit)) return -1;
	int cellx = (int)std::floor(hit.x + root->network.getWidth() * 0.5f);
	int cellz = (int)std::floor(hit.z + root->network.getHeight() * 0.5f);
	return root->network.getCellIndex(cellx, cellz);
}

bool EditorCanvas::isOverUi(int x, int y) {
	return hud.getTitleRect().contains(x, y) || getInfoRect().contains(x, y) || hud.getStatusRect().contains(x, y) || getToolbarRect().contains(x, y);
}

std::string EditorCanvas::getProblemText() {
	int cell = root->network.getProblemCell();
	std::string text = root->localizeWord(problemtexts[root->network.getProblem()]);
	if(cell >= 0) text += " (" + gToStr(root->network.getCellX(cell)) + ", " + gToStr(root->network.getCellZ(cell)) + ")";
	return text;
}

gRect EditorCanvas::getToolbarRect() {
	return Hud::getColumnRect(toolbartop, TOOL_NUM, toolbarcolumn, toolbarbutton);
}

void EditorCanvas::onGuiEvent(int guiObjectId, int eventType, std::string value1, std::string value2) {
	if(eventType != G_GUIEVENT_BUTTONRELEASED) return;
	if(escmenu.isOpen()) {
		doEscAction(escmenu.getAction(guiObjectId));
		return;
	}
	for(int i = 0; i < TOOL_NUM; i++) {
		if(guiObjectId == toolbuttons[i].getId()) tool = i;
	}
	updateToolColors();
}

void EditorCanvas::keyPressed(int key) {
	if(key == G_KEY_ESC && showhelp) showhelp = false;
	else if(key == G_KEY_ESC) {
		escmenu.toggle();
		stroking = false;
		return;
	}
	if(key == G_KEY_LEFT_SHIFT || key == G_KEY_RIGHT_SHIFT) shiftdown = true;
	if(escmenu.isOpen() || root->tutorial.keyPressed(key, Tutorial::SCREEN_EDITOR)) return;
	if(root->camera.keyPan(key, true)) {
		root->tutorial.notify(Tutorial::EVENT_CAMERA_PAN);
		return;
	}
	if(key >= G_KEY_1 && key < G_KEY_1 + TOOL_NUM) {
		tool = key - G_KEY_1;
		updateToolColors();
	} else if(key == G_KEY_Q || key == G_KEY_E) {
		root->camera.rotateStep(key == G_KEY_Q ? -1 : 1);
		root->tutorial.notify(Tutorial::EVENT_CAMERA_ROTATE);
	} else if(key == G_KEY_H) {
		showhelp = !showhelp;
		if(showhelp) root->tutorial.notify(Tutorial::EVENT_HELP_OPENED);
	}
	else if(key == G_KEY_ENTER || key == G_KEY_NP_ENTER) startSimulation();
	else if(key == G_KEY_K) startComparison();
	else if(key == G_KEY_C) {
		root->nextController();
		hud.setMessage(root->localizeWord("label_controller") + ": " + root->getControllerLabel());
		if(root->controllerindex == gApp::CONTROLLER_QLEARNING) root->tutorial.notify(Tutorial::EVENT_QLEARNING_SELECTED);
	} else if(key == G_KEY_Y || key == G_KEY_U) {
		root->camera.zoomBy(key == G_KEY_Y ? 0.88f : 1.0f / 0.88f);
		root->tutorial.notify(Tutorial::EVENT_CAMERA_ZOOM);
	} else if(key == G_KEY_V) {
		hud.setMessage(root->localizeWord(root->saveMap() ? "msg_map_saved" : "msg_map_save_failed"));
	} else if(key == G_KEY_L) {
		hud.setMessage(root->localizeWord(root->loadMap() ? "msg_map_loaded" : "msg_map_notfound"));
	} else if(key == G_KEY_B) loadBackground();
	else if(key == G_KEY_N) {
		root->scene->clearBackground();
		hud.setMessage(root->localizeWord("msg_background_removed"));
	} else if(key == G_KEY_O) changeOpacity();
	else if(key == G_KEY_R) {
		root->metrespercell = 0.0f;
		scalepoints = 0;
		hud.setMessage(root->localizeWord("msg_scale_reset"));
	} else if(key == G_KEY_X) {
		root->network.clear();
		root->networkChanged();
		hud.setMessage(root->localizeWord("msg_cleared"));
	}
}

void EditorCanvas::keyReleased(int key) {
	root->camera.keyPan(key, false);
	if(key == G_KEY_LEFT_SHIFT || key == G_KEY_RIGHT_SHIFT) shiftdown = false;
}

void EditorCanvas::charPressed(unsigned int codepoint) {
}

void EditorCanvas::mouseMoved(int x, int y) {
	mousex = x;
	mousey = y;
	hovercell = pickCell(x, y);
}

void EditorCanvas::mouseDragged(int x, int y, int button) {
	mousex = x;
	mousey = y;
	root->camera.dragTo(x, y, getHeight());
	hovercell = pickCell(x, y);
	if(stroking && hovercell != strokecell) strokeTo(hovercell);
}

void EditorCanvas::mousePressed(int x, int y, int button) {
	if(escmenu.isOpen() || root->tutorial.mousePressed(x, y)) return;
	if(button == gApp::MOUSE_RIGHT || button == gApp::MOUSE_MIDDLE || (button == gApp::MOUSE_LEFT && shiftdown)) {
		root->camera.beginDrag(x, y);
		root->tutorial.notify(Tutorial::EVENT_CAMERA_PAN);
		return;
	}
	if(button != gApp::MOUSE_LEFT || isOverUi(x, y)) return;
	if(tool == TOOL_SCALE) {
		useScaleTool(x, y);
		return;
	}
	int cell = pickCell(x, y);
	if(cell < 0) return;
	if(tool == TOOL_ROAD || tool == TOOL_ERASE) {
		stroking = true;
		strokecell = -1;
		strokeTo(cell);
	} else if(tool == TOOL_SIGNAL) useSignalTool(cell);
	else if(tool == TOOL_ONEWAY) useOneWayTool(cell);
	else if(tool == TOOL_ENDPOINT) useEndpointTool(cell);
}

void EditorCanvas::mouseReleased(int x, int y, int button) {
	root->camera.endDrag();
	if(button == gApp::MOUSE_LEFT) stroking = false;
}

void EditorCanvas::mouseScrolled(int x, int y) {
	if(y > 0) root->camera.zoomBy(0.88f);
	else if(y < 0) root->camera.zoomBy(1.0f / 0.88f);
	root->tutorial.notify(Tutorial::EVENT_CAMERA_ZOOM);
}

void EditorCanvas::mouseEntered() {
}

void EditorCanvas::mouseExited() {
	hovercell = -1;
}

void EditorCanvas::windowResized(int w, int h) {
}

void EditorCanvas::showNotify() {
}

void EditorCanvas::hideNotify() {
}
