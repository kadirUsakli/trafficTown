/*
 * TrainCanvas.cpp
 *
 *  Created on: Nov 21, 2026
 *      Author: Semih Arda Pirlioğlu
 */

#include "TrainCanvas.h"
#include "MenuCanvas.h"
#include "gGUIEvents.h"

static const int curveaverage = 30;

TrainCanvas::TrainCanvas(gApp* root) : gBaseCanvas(root), hud(root) {
	this->root = root;
	finished = false;
	modelused = false;
	showhelp = false;
	dqn = false;
	traineddqn = false;
}

TrainCanvas::~TrainCanvas() {
}

void TrainCanvas::setup() {
	appmanager->setCurrentGUIFrame(&guiframe);
	Hud::layoutRow(guiframe, buttonsizer, {&modelbutton, &startbutton, &cancelbutton, &usebutton, &backbutton}, 0.835f, 260);
	startbutton.setStyle(Button::STYLE_PRIMARY);
	startbutton.setTitle(root->localizeWord("train_start"));
	cancelbutton.setTitle(root->localizeWord("train_cancel"));
	usebutton.setTitle(root->localizeWord("train_use"));
	backbutton.setTitle(root->localizeWord("button_mainmenu"));
	updateButtons();
}

void TrainCanvas::switchModel() {
	if(trainer.isRunning()) return;
	dqn = !dqn;
	updateButtons();
}

void TrainCanvas::update() {
	float deltatime = std::min((float)appmanager->getElapsedTime(), 0.1f);
	root->camera.update(deltatime);
	hud.update(deltatime);
	root->scene->updateDynamic(root->network, nullptr, 1.0f, -1);
	if(!finished && trainer.getTotalEpisodeNum() > 0 && !trainer.isRunning()) {
		finished = true;
		hud.setMessage(root->localizeWord(trainer.isCancelled() ? "msg_train_cancelled" : "msg_train_done"));
		updateButtons();
	}
}

void TrainCanvas::draw() {
	clearColor(240, 232, 216);
	root->drawScene();
	enableAlphaBlending();
	hud.drawVignette();
	hud.drawTitlePanel(root->localizeWord("train_title"));
	infoDraw();
	hud.drawStatusBar(root->localizeWord("train_status"));
	hud.drawMessage();
	if(showhelp) hud.drawHelp("help_train", 5);
	hud.drawFadeIn();
	setColor(255, 255, 255);
	disableAlphaBlending();
}

void TrainCanvas::startTraining() {
	if(trainer.isRunning()) return;
	std::string error;
	bool started;
	traineddqn = dqn;
	if(dqn) {
		dqntrainee = DqnController();
		started = trainer.startDqn(dqntrainee, root->scenarios.getSpecs(false), root->profiles, &error);
	} else {
		trainee = QLearningController();
		started = trainer.start(trainee, root->scenarios.getSpecs(false), root->profiles, &error);
	}
	if(!started) {
		hud.setMessage(root->localizeWord("msg_train_failed") + ": " + error);
		return;
	}
	finished = false;
	modelused = false;
	hud.setMessage(root->localizeWord("msg_train_started") + ": " + gToStr(trainer.getTotalEpisodeNum()) + " " + root->localizeWord("train_episodes") + ", " + gToStr(trainer.getThreadNum()) + " " + root->localizeWord("train_threads"));
	updateButtons();
}

void TrainCanvas::useModel() {
	if(!finished || trainer.getEpisodeNum() == 0) return;
	bool saved;
	if(traineddqn) {
		root->getDqn() = dqntrainee;
		saved = root->saveDqn();
	} else {
		root->getQLearning().getTable() = trainee.getTable();
		root->getQLearning().setNeighborInfo(trainee.usesNeighborInfo());
		saved = root->saveModel();
	}
	modelused = true;
	hud.setMessage(root->localizeWord(saved ? "msg_model_saved" : "msg_model_notsaved"));
	updateButtons();
}

void TrainCanvas::infoDraw() {
	gRect rect = Hud::makeRect((getWidth() - 820.0f) * 0.5f, 110.0f, 820.0f, 420.0f);
	hud.drawPanel(rect);
	float x = rect.left() + 24;
	float y = rect.top() + 32;
	hud.drawHeading(root->localizeWord("train_heading") + ": " + (dqn ? "DQN" : "Q-learning"), x, y);
	std::string status = trainer.isRunning() ? "train_running" : (finished ? (trainer.isCancelled() ? "train_cancelled" : "train_finished") : "train_notstarted");
	hud.drawChip(root->localizeWord(status), rect.right() - 24, y, trainer.isRunning() ? 92 : 140, trainer.isRunning() ? 150 : 104, trainer.isRunning() ? 84 : 72, true);
	y += 14;
	std::vector<float> curve = trainer.getLearningCurve();
	float average = 0.0f;
	int count = std::min(curveaverage, (int)curve.size());
	for(int i = (int)curve.size() - count; i < (int)curve.size(); i++) average += curve[i];
	std::string mean = count > 0 ? Hud::formatFloat(average / count, 1) + " " + root->localizeWord("unit_sec") : "-";
	hud.drawTiles(x, y, rect.getWidth() - 48, {root->localizeWord("train_set"), root->localizeWord("train_testset"), root->localizeWord("train_episode"), root->localizeWord("train_lastavg")},
			{gToStr(root->scenarios.getSpecs(false).size()), gToStr(root->scenarios.getSpecs(true).size()), gToStr(trainer.getEpisodeNum()) + " / " + gToStr(trainer.getTotalEpisodeNum()), mean});
	y += Hud::tileheight + 24;
	std::string model = dqn ? root->localizeWord("train_dqnmodel") : root->localizeWord("train_model") + ": " + gToStr(root->getQLearning().getTable().getStateNum()) + " " + root->localizeWord("unit_states");
	if(modelused) model += " (" + root->localizeWord("train_new") + ")";
	hud.drawLabel(root->font, model, x, y, 140, 104, 72);
	std::string rule = root->localizeWord("train_rulebased");
	hud.drawLabel(root->font, rule, rect.right() - 24 - root->font.getStringWidth(rule), y, 140, 104, 72);
	y += 14;
	progressDraw(Hud::makeRect(x, y, rect.getWidth() - 48, 14));
	curveDraw(Hud::makeRect(x, y + 28, rect.getWidth() - 48, rect.bottom() - y - 44));
}

void TrainCanvas::progressDraw(const gRect& rect) {
	setColor(226, 214, 194);
	gDrawRectangle(rect.left(), rect.top(), rect.getWidth(), rect.getHeight(), true);
	float progress = trainer.getTotalEpisodeNum() > 0 ? (float)trainer.getEpisodeNum() / trainer.getTotalEpisodeNum() : 0.0f;
	setColor(92, 150, 84);
	gDrawRectangle(rect.left(), rect.top(), rect.getWidth() * progress, rect.getHeight(), true);
}

void TrainCanvas::curveDraw(const gRect& rect) {
	setColor(250, 246, 238);
	gDrawRectangle(rect.left(), rect.top(), rect.getWidth(), rect.getHeight(), true);
	std::vector<float> curve = trainer.getLearningCurve();
	hud.drawLabel(root->font, root->localizeWord("train_curve") + " (" + gToStr(curveaverage) + ")", rect.left() + 8, rect.top() + 18, 140, 104, 72);
	if(curve.size() < 2) return;
	std::vector<float> averages;
	float maxvalue = 1.0f;
	for(int i = 0; i < (int)curve.size(); i++) {
		int first = std::max(0, i - curveaverage + 1);
		float sum = 0.0f;
		for(int j = first; j <= i; j++) sum += curve[j];
		averages.push_back(sum / (i - first + 1));
		maxvalue = std::max(maxvalue, averages.back());
	}
	float top = rect.top() + 28;
	float height = rect.bottom() - top - 6;
	int total = std::max(trainer.getTotalEpisodeNum(), (int)averages.size());
	setColor(59, 125, 196);
	for(int i = 1; i < (int)averages.size(); i++) {
		float x1 = rect.left() + rect.getWidth() * (i - 1) / total;
		float x2 = rect.left() + rect.getWidth() * i / total;
		gDrawLine(x1, top + height * (1.0f - averages[i - 1] / maxvalue), x2, top + height * (1.0f - averages[i] / maxvalue), 2.0f);
	}
	hud.drawLabel(root->font, Hud::formatFloat(maxvalue, 0) + " " + root->localizeWord("unit_sec"), rect.right() - 60, top + 12, 140, 104, 72);
}

void TrainCanvas::updateButtons() {
	modelbutton.setTitle(root->localizeWord("train_modelbutton") + ": " + (dqn ? "DQN" : "Q-learning"));
	modelbutton.setDisabled(trainer.isRunning());
	startbutton.setDisabled(trainer.isRunning());
	cancelbutton.setDisabled(!trainer.isRunning());
	usebutton.setDisabled(!finished || modelused || trainer.getEpisodeNum() == 0);
}

void TrainCanvas::onGuiEvent(int guiObjectId, int eventType, std::string value1, std::string value2) {
	if(eventType != G_GUIEVENT_BUTTONRELEASED) return;
	if(guiObjectId == modelbutton.getId()) switchModel();
	else if(guiObjectId == startbutton.getId()) startTraining();
	else if(guiObjectId == cancelbutton.getId()) {
		trainer.cancel();
		hud.setMessage(root->localizeWord("msg_train_cancelling"));
	} else if(guiObjectId == usebutton.getId()) useModel();
	else if(guiObjectId == backbutton.getId()) appmanager->setCurrentCanvas(new MenuCanvas(root));
}

void TrainCanvas::keyPressed(int key) {
	if(key == G_KEY_ESC && showhelp) showhelp = false;
	else if(key == G_KEY_ESC) appmanager->setCurrentCanvas(new MenuCanvas(root));
	else if(key == G_KEY_H) showhelp = !showhelp;
	else if(key == G_KEY_ENTER || key == G_KEY_NP_ENTER) startTraining();
}

void TrainCanvas::keyReleased(int key) {
}

void TrainCanvas::charPressed(unsigned int codepoint) {
}

void TrainCanvas::mouseMoved(int x, int y) {
}

void TrainCanvas::mouseDragged(int x, int y, int button) {
}

void TrainCanvas::mousePressed(int x, int y, int button) {
}

void TrainCanvas::mouseReleased(int x, int y, int button) {
}

void TrainCanvas::mouseScrolled(int x, int y) {
}

void TrainCanvas::mouseEntered() {
}

void TrainCanvas::mouseExited() {
}

void TrainCanvas::windowResized(int w, int h) {
}

void TrainCanvas::showNotify() {
}

void TrainCanvas::hideNotify() {
}
