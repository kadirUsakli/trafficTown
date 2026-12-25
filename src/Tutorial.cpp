/*
 * Tutorial.cpp
 *
 *  Created on: Dec 15, 2026
 *      Author: Hasan Cem Eren
 */

#include "Tutorial.h"
#include "gApp.h"
#include "Hud.h"
#include "gRenderObject.h"
#include "gKeyCode.h"
#include <cmath>
#include <cstdlib>

// Anahtar, ekran, vurgulanan alan, panel yeri, adim bitince haritayi geri al, gorevler
const Tutorial::Step Tutorial::steps[] = {
	{"tut_welcome", SCREEN_MENU, AREA_NONE, DOCK_LEFT, false, {EVENT_NONE}, {TARGET_NONE}},
	{"tut_demo", SCREEN_MENU, AREA_MENU, DOCK_LEFT, false, {EVENT_DEMO_OPENED}, {TARGET_DEMOS}},
	{"tut_camera", SCREEN_EDITOR, AREA_NONE, DOCK_BOTTOM, false, {EVENT_CAMERA_PAN, EVENT_CAMERA_ZOOM, EVENT_CAMERA_ROTATE}, {TARGET_NONE}},
	{"tut_help", SCREEN_EDITOR, AREA_NONE, DOCK_BOTTOM, false, {EVENT_HELP_OPENED}, {TARGET_NONE}},
	{"tut_build", SCREEN_EDITOR, AREA_TOOLBAR, DOCK_BOTTOM, true, {EVENT_ROAD_DRAWN, EVENT_ROAD_ERASED}, {TARGET_TOOL_ROAD, TARGET_TOOL_ERASE}},
	{"tut_light", SCREEN_EDITOR, AREA_TOOLBAR, DOCK_BOTTOM, false, {EVENT_SIGNAL_ADDED}, {TARGET_TOOL_SIGNAL}},
	{"tut_flow", SCREEN_EDITOR, AREA_TOOLBAR, DOCK_BOTTOM, true, {EVENT_ONEWAY, EVENT_ENDPOINT}, {TARGET_TOOL_ONEWAY, TARGET_TOOL_ENDPOINT}},
	{"tut_scale", SCREEN_EDITOR, AREA_TOOLBAR, DOCK_BOTTOM, false, {EVENT_SCALE_SET}, {TARGET_TOOL_SCALE}},
	{"tut_controller", SCREEN_EDITOR, AREA_INFO, DOCK_BOTTOM, false, {EVENT_QLEARNING_SELECTED}, {TARGET_NONE}},
	{"tut_start", SCREEN_EDITOR, AREA_NONE, DOCK_BOTTOM, false, {EVENT_SIMULATION_STARTED}, {TARGET_NONE}},
	{"tut_signals", SCREEN_SIMULATION, AREA_SIGNALS, DOCK_BOTTOM, false, {EVENT_NONE}, {TARGET_NONE}},
	{"tut_playback", SCREEN_SIMULATION, AREA_PLAYBACK, DOCK_BOTTOM, false, {EVENT_PAUSED, EVENT_SPEED_CHANGED, EVENT_REWOUND}, {TARGET_PAUSE, TARGET_FASTER, TARGET_REWIND}},
	{"tut_heatmap", SCREEN_SIMULATION, AREA_NONE, DOCK_BOTTOM, false, {EVENT_HEATMAP}, {TARGET_NONE}},
	{"tut_safety", SCREEN_SIMULATION, AREA_INFO, DOCK_BOTTOM, false, {EVENT_NONE}, {TARGET_NONE}},
	{"tut_finish", SCREEN_SIMULATION, AREA_PLAYBACK, DOCK_BOTTOM, false, {EVENT_SIMULATION_FINISHED}, {TARGET_FINISH}},
	{"tut_results", SCREEN_SIMULATION, AREA_RESULTS, DOCK_LEFT, false, {EVENT_NONE}, {TARGET_NONE}},
	{"tut_compare", SCREEN_SIMULATION, AREA_NONE, DOCK_LEFT, false, {EVENT_COMPARISON_OPENED}, {TARGET_NONE}},
	{"tut_table", SCREEN_COMPARE, AREA_TABLE, DOCK_BOTTOM, false, {EVENT_NONE}, {TARGET_NONE}},
	{"tut_end", SCREEN_ANY, AREA_NONE, DOCK_BOTTOM, false, {EVENT_NONE}}
};
const int Tutorial::stepnum = sizeof(steps) / sizeof(steps[0]);

static const float bottomwidth = 620.0f;
static const float sidewidth = 400.0f;
static const float lineheight = 24.0f;
static const float taskheight = 34.0f;
static const float completedelay = 1.1f;

Tutorial::Tutorial() {
	root = nullptr;
	active = false;
	current = 0;
	steptimer = 0.0f;
	completetimer = 0.0f;
	time = 0.0f;
	for(int i = 0; i < maxtasks; i++) {
		done[i] = false;
		tasktimer[i] = 0.0f;
		taskx[i] = tasky[i] = 0.0f;
	}
}

Tutorial::~Tutorial() {
}

void Tutorial::setup(gApp* root) {
	this->root = root;
}

void Tutorial::update(float deltatime) {
	time += deltatime;
	steptimer += deltatime;
	for(int i = 0; i < maxtasks; i++) tasktimer[i] += deltatime;
	for(Particle& particle : particles) {
		particle.x += particle.vx * deltatime;
		particle.y += particle.vy * deltatime;
		particle.vy += 420.0f * deltatime;
		particle.life -= deltatime;
	}
	for(int i = (int)particles.size() - 1; i >= 0; i--) {
		if(particles[i].life <= 0.0f) particles.erase(particles.begin() + i);
	}
	if(active && completetimer > 0.0f) {
		completetimer -= deltatime;
		if(completetimer <= 0.0f) next();
	}
}

void Tutorial::start() {
	active = true;
	particles.clear();
	pending.clear();
	enterStep(0);
}

void Tutorial::stop() {
	active = false;
	root->setTutorialSeen();
}

bool Tutorial::isActive() const {
	return active;
}

void Tutorial::enterStep(int step) {
	current = step;
	steptimer = 0.0f;
	completetimer = 0.0f;
	for(int i = 0; i < maxtasks; i++) {
		done[i] = false;
		tasktimer[i] = 0.0f;
	}
	if(current < stepnum && steps[current].restore) snapshot = root->network.serialize();
}

void Tutorial::next() {
	// Deneme amacli degisiklikler (silinen yol, tek yon...) agi bozmasin diye harita geri alinir
	if(steps[current].restore && !snapshot.empty() && root->network.deserialize(snapshot)) root->networkChanged();
	snapshot.clear();
	if(current + 1 >= stepnum) {
		stop();
		return;
	}
	enterStep(current + 1);
	std::vector<int> events = pending;
	pending.clear();
	for(int event : events) notify(event);
}

void Tutorial::previous() {
	if(current > 0) enterStep(current - 1);
}

int Tutorial::getTaskNum() const {
	int count = 0;
	while(count < maxtasks && steps[current].events[count] != EVENT_NONE) count++;
	return count;
}

bool Tutorial::isInfoStep() const {
	return getTaskNum() == 0;
}

void Tutorial::notify(int event) {
	if(!active || event == EVENT_NONE) return;
	if(completetimer > 0.0f) {
		// Kutlama surerken yapilan is kaybolmasin: sonraki adima aktarilir
		pending.push_back(event);
		return;
	}
	int tasknum = getTaskNum();
	bool alldone = true;
	for(int i = 0; i < tasknum; i++) {
		if(steps[current].events[i] == event && !done[i]) {
			done[i] = true;
			tasktimer[i] = 0.0f;
			burst(taskx[i], tasky[i], 18);
		}
		alldone = alldone && done[i];
	}
	if(tasknum > 0 && alldone) {
		completetimer = completedelay;
		burst(panelrect.left() + panelrect.getWidth() * 0.5f, panelrect.top() + 10.0f, 40);
	}
}

void Tutorial::burst(float x, float y, int count) {
	const int colors[4][3] = {{92, 170, 84}, {247, 190, 60}, {214, 122, 58}, {90, 160, 220}};
	for(int i = 0; i < count; i++) {
		Particle particle;
		float angle = (std::rand() % 360) * 3.14159f / 180.0f;
		float speed = 120.0f + std::rand() % 220;
		particle.x = x;
		particle.y = y;
		particle.vx = std::cos(angle) * speed;
		particle.vy = std::sin(angle) * speed - 180.0f;
		particle.life = 0.7f + (std::rand() % 50) / 100.0f;
		particle.size = 3.0f + std::rand() % 4;
		const int* color = colors[i % 4];
		particle.r = color[0];
		particle.g = color[1];
		particle.b = color[2];
		particles.push_back(particle);
	}
}

void Tutorial::setArea(int area, const gRect& rect) {
	areas[area] = rect;
}

void Tutorial::draw(Hud& hud, int screen) {
	if(!active) {
		particlesDraw();
		return;
	}
	const Step& step = steps[current];
	bool here = step.screen == screen || step.screen == SCREEN_ANY;
	bool hasarea = here && step.area != AREA_NONE && areas[step.area].getWidth() > 0.0f;
	if(!here) {
		// Adim baska ekrandaysa buyuk panel cizilmez (gecis sirasinda ust uste binmesin)
		if(completetimer <= 0.0f) {
			std::string text = root->localizeWord("tut_header") + ": " + root->localizeWord(std::string(step.key) + "_title");
			float width = root->fontbold.getStringWidth(text) + 40.0f;
			panelrect = Hud::makeRect((renderer->getWidth() - width) * 0.5f, renderer->getHeight() - 104.0f, width, 34.0f);
			renderer->setColor(214, 122, 58, 230);
			gDrawRoundedRectangle(panelrect.left(), panelrect.top(), width, 34.0f, 17, true);
			hud.drawCenteredIn(root->fontbold, text, panelrect.left() + width * 0.5f, panelrect.top() + 17.0f, 255, 250, 240);
		}
		particlesDraw();
		return;
	}
	if(hasarea) root->effects.drawSpotlight(areas[step.area], isInfoStep() ? 0.45f : 0.2f);
	else if(here && isInfoStep()) root->effects.drawDim(0.3f);

	std::string key = step.key;
	std::string title = root->localizeWord(key + "_title");
	std::string tip = root->localizeWord(key + "_tip");
	if(tip == key + "_tip") tip = "";
	float width = step.dock == DOCK_BOTTOM ? bottomwidth : sidewidth;
	float textwidth = width - 48.0f;
	std::vector<std::string> lines = wrapText(root->fontlarge, root->localizeWord(key + "_text"), textwidth);
	std::vector<std::string> tiplines = wrapText(root->font, tip, textwidth - 28.0f);
	std::vector<std::string> titles = wrapText(root->fonttitle, completetimer > 0.0f ? root->localizeWord("tut_done") : title, textwidth - 44.0f);
	int tasknum = getTaskNum();
	float height = 70.0f + titles.size() * 28.0f + lines.size() * lineheight + tasknum * taskheight + (tasknum > 0 ? 8.0f : 0.0f) + tiplines.size() * 20.0f + (tiplines.empty() ? 0.0f : 10.0f) + 58.0f;
	float slide = std::max(0.0f, 1.0f - steptimer * 4.0f);
	float screenwidth = renderer->getWidth();
	if(step.dock == DOCK_LEFT) panelrect = Hud::makeRect(16.0f - slide * 40.0f, 104.0f, width, height);
	else if(step.dock == DOCK_RIGHT) panelrect = Hud::makeRect(screenwidth - 16.0f - width + slide * 40.0f, 16.0f, width, height);
	else panelrect = Hud::makeRect((screenwidth - width) * 0.5f, renderer->getHeight() * 0.835f - height - 14.0f + slide * 40.0f, width, height);

	if(completetimer > 0.0f) root->effects.drawSpotlight(panelrect, 0.0f);
	hud.drawPanel(panelrect);
	float x = panelrect.left() + 24.0f;
	float y = panelrect.top() + 18.0f;
	std::string counter = gToStr(current + 1) + " / " + gToStr(stepnum);
	float counterwidth = root->font.getStringWidth(counter);
	progressDraw(x, y, panelrect.getWidth() - 60.0f - counterwidth);
	hud.drawLabel(root->font, counter, panelrect.right() - 24.0f - counterwidth, y + 8.0f, 150, 120, 90);

	// Baslik: numarali daire + baslik + adim sayaci
	y += 40.0f;
	bool complete = completetimer > 0.0f;
	if(complete) renderer->setColor(92, 150, 84);
	else renderer->setColor(214, 122, 58);
	gDrawCircle(x + 15.0f, y - 10.0f, 16.0f, true);
	hud.drawCenteredIn(root->fontbold, gToStr(current + 1), x + 15.0f, y - 10.0f, 255, 250, 240);
	for(int i = 0; i < (int)titles.size(); i++) {
		hud.drawLabel(root->fonttitle, titles[i], x + 44.0f, y, complete ? 92 : 74, complete ? 140 : 52, complete ? 84 : 34);
		y += 28.0f;
	}
	y += 6.0f;
	for(const std::string& line : lines) {
		hud.drawLabel(root->fontlarge, line, x, y);
		y += lineheight;
	}
	if(tasknum > 0) y += 8.0f;
	for(int i = 0; i < tasknum; i++) {
		taskDraw(hud, i, x, y);
		y += taskheight;
	}
	if(!tiplines.empty()) {
		y += 6.0f;
		renderer->setColor(90, 160, 220);
		gDrawCircle(x + 9.0f, y - 5.0f, 9.0f, true);
		hud.drawCenteredIn(root->fontbold, "i", x + 9.0f, y - 5.0f, 255, 255, 255);
		for(const std::string& line : tiplines) {
			hud.drawRichText(root->font, line, x + 28.0f, y, true, 110, 96, 84);
			y += 20.0f;
		}
	}
	std::string keys = root->localizeWord(isInfoStep() ? "tut_keys" : "tut_keys_task");
	if(current + 1 < stepnum && x + hud.getRichWidth(root->font, keys) + 12.0f < getSkipRect().left()) hud.drawRichText(root->font, keys, x, panelrect.bottom() - 28.0f, true, 150, 120, 90);
	if(isInfoStep()) buttonDraw(hud, getNextRect(), root->localizeWord(current + 1 == stepnum ? "tut_finishbutton" : "tut_next"), true);
	if(current + 1 < stepnum) buttonDraw(hud, getSkipRect(), root->localizeWord("tut_skip"), false);
	if(hasarea && !isInfoStep()) pointerDraw(areas[step.area]);
	particlesDraw();
}

void Tutorial::progressDraw(float x, float y, float width) {
	const float gap = 4.0f;
	float segment = (width - gap * (stepnum - 1)) / stepnum;
	for(int i = 0; i < stepnum; i++) {
		if(i < current) renderer->setColor(214, 122, 58);
		else if(i == current) renderer->setColor(247, 190, 60, (int)(160 + 95 * std::sin(time * 5.0f)));
		else renderer->setColor(230, 216, 194);
		gDrawRoundedRectangle(x + i * (segment + gap), y, segment, 6.0f, 3, true);
	}
}

void Tutorial::taskDraw(Hud& hud, int task, float x, float y) {
	taskx[task] = x + 11.0f;
	tasky[task] = y - 6.0f;
	bool finished = done[task];
	// Gorev bitince kutu kisa bir sure buyuyup yerine oturur
	float pop = finished ? 1.0f + 0.35f * std::max(0.0f, 1.0f - tasktimer[task] * 4.0f) : 1.0f;
	float size = 22.0f * pop;
	float boxx = x + 11.0f - size * 0.5f;
	float boxy = y - 6.0f - size * 0.5f;
	if(finished) {
		renderer->setColor(92, 160, 84);
		gDrawRoundedRectangle(boxx, boxy, size, size, 6, true);
		renderer->setColor(255, 255, 255);
		gDrawLine(boxx + size * 0.25f, boxy + size * 0.52f, boxx + size * 0.43f, boxy + size * 0.70f, 3.0f);
		gDrawLine(boxx + size * 0.43f, boxy + size * 0.70f, boxx + size * 0.76f, boxy + size * 0.30f, 3.0f);
	} else {
		renderer->setColor(255, 250, 240);
		gDrawRoundedRectangle(boxx, boxy, size, size, 6, true);
		renderer->setColor(214, 122, 58, (int)(150 + 100 * std::sin(time * 4.0f + task)));
		gDrawRoundedRectangle(boxx, boxy, size, size, 6, false);
	}
	std::string text = root->localizeWord(std::string(steps[current].key) + "_task" + gToStr(task + 1));
	if(finished) hud.drawRichText(root->fontlarge, text, x + 34.0f, y, true, 92, 140, 84);
	else hud.drawRichText(root->fontlarge, text, x + 34.0f, y);
}

void Tutorial::pointerDraw(const gRect& area) {
	// Vurgulanan alana dogru ziplayan ok
	float bounce = std::fabs(std::sin(time * 5.0f)) * 12.0f;
	renderer->setColor(214, 122, 58);
	if(area.right() < panelrect.left() && area.getWidth() < renderer->getWidth() * 0.3f) {
		float px = area.right() + 14.0f + bounce;
		float py = area.top() + area.getHeight() * 0.5f;
		gDrawTriangle(px, py, px + 26.0f, py - 16.0f, px + 26.0f, py + 16.0f, true);
	} else if(area.bottom() < panelrect.top()) {
		float px = area.left() + area.getWidth() * 0.5f;
		float py = area.bottom() + 14.0f + bounce;
		gDrawTriangle(px, py, px - 16.0f, py + 26.0f, px + 16.0f, py + 26.0f, true);
	} else {
		float px = area.left() + area.getWidth() * 0.5f;
		float py = area.top() - 14.0f - bounce;
		gDrawTriangle(px, py, px - 16.0f, py - 26.0f, px + 16.0f, py - 26.0f, true);
	}
}

void Tutorial::particlesDraw() {
	for(const Particle& particle : particles) {
		renderer->setColor(particle.r, particle.g, particle.b, (int)(255 * std::min(1.0f, particle.life * 2.0f)));
		gDrawCircle(particle.x, particle.y, particle.size, true);
	}
}

void Tutorial::buttonDraw(Hud& hud, const gRect& rect, const std::string& text, bool primary) {
	if(primary) {
		renderer->setColor(170, 92, 40);
		gDrawRoundedRectangle(rect.left(), rect.top() + 3, rect.getWidth(), rect.getHeight(), 12, true);
		renderer->setColor(214, 122, 58);
	} else renderer->setColor(242, 230, 210);
	gDrawRoundedRectangle(rect.left(), rect.top(), rect.getWidth(), rect.getHeight(), 12, true);
	gFont& font = root->fontbold;
	float centery = rect.top() + rect.getHeight() * 0.5f;
	if(primary) hud.drawCenteredIn(font, text, rect.left() + rect.getWidth() * 0.5f, centery, 255, 250, 240);
	else hud.drawCenteredIn(font, text, rect.left() + rect.getWidth() * 0.5f, centery, 110, 82, 56);
}

gRect Tutorial::getNextRect() {
	return Hud::makeRect(panelrect.right() - 24.0f - 120.0f, panelrect.bottom() - 52.0f, 120.0f, 36.0f);
}

gRect Tutorial::getSkipRect() {
	float right = isInfoStep() ? getNextRect().left() - 10.0f : panelrect.right() - 24.0f;
	float width = std::max(120.0f, root->fontbold.getStringWidth(root->localizeWord("tut_skip")) + 32.0f);
	return Hud::makeRect(right - width, panelrect.bottom() - 52.0f, width, 36.0f);
}

int Tutorial::getTarget(int screen) const {
	if(!active || completetimer > 0.0f || steps[current].screen != screen) return TARGET_NONE;
	for(int i = 0; i < getTaskNum(); i++) {
		if(!done[i]) return steps[current].targets[i];
	}
	return TARGET_NONE;
}

bool Tutorial::mousePressed(int x, int y) {
	if(!active || !panelrect.contains(x, y)) return false;
	if(isInfoStep() && getNextRect().contains(x, y)) next();
	else if(current + 1 < stepnum && getSkipRect().contains(x, y)) stop();
	return true;
}

bool Tutorial::keyPressed(int key, int screen) {
	if(!active) return false;
	if(key == G_KEY_G && current > 0 && (steps[current - 1].screen == screen || steps[current - 1].screen == SCREEN_ANY)) {
		previous();
		return true;
	}
	if(!isInfoStep() || key != G_KEY_SPACE) return false;
	if(steps[current].screen != screen && steps[current].screen != SCREEN_ANY) return false;
	next();
	return true;
}

std::vector<std::string> Tutorial::wrapText(gFont& font, const std::string& text, float width) {
	std::vector<std::string> lines;
	std::string line;
	if(text.empty()) return lines;
	for(const std::string& word : gSplitString(text, " ")) {
		std::string candidate = line.empty() ? word : line + " " + word;
		if(!line.empty() && font.getStringWidth(candidate) > width) {
			lines.push_back(line);
			line = word;
		} else line = candidate;
	}
	if(!line.empty()) lines.push_back(line);
	return lines;
}
