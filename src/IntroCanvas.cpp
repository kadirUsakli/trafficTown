/*
 * IntroCanvas.cpp
 *
 *  Created on: Dec 15, 2026
 *      Author: Hasan Cem Eren
 */

#include "IntroCanvas.h"
#include "MenuCanvas.h"
#include "gGUIEvents.h"
#include <cmath>

// Rehberden once acilan tanitim. Slaytlar yalnizca kullanici ilerletince gecer. Her slaytta bir baslik ve tek cumle vardir;
// anlatimi animasyonlar yapar. Deney, t-testi ve sonuc slaytlarindaki degerler
// ekran acilirken 3 x 3 izgarada 10 tohumla gercekten kosularak hesaplanir.
static const float pi = 3.14159265f;
static const int palette[4][3] = {{92, 170, 96}, {80, 150, 210}, {247, 190, 60}, {226, 84, 64}};
static const int carcolors[5][3] = {{220, 84, 64}, {70, 130, 200}, {246, 190, 60}, {90, 170, 100}, {160, 100, 190}};

IntroCanvas::IntroCanvas(gApp* root) : gBaseCanvas(root), hud(root) {
	this->root = root;
	slide = 0;
	slidetime = 0.0f;
	for(int index = 0; index < 2; index++) {
		nsgreen[index] = true;
		greentime[index] = 0.0f;
		greentotal[index][0] = greentotal[index][1] = 0.0f;
		for(int side = 0; side < 4; side++) queues[index][side] = 0.0f;
	}
}

IntroCanvas::~IntroCanvas() {
}

void IntroCanvas::setup() {
	appmanager->setCurrentGUIFrame(&guiframe);
	runComparison();
	showSlide(0);
}

void IntroCanvas::runComparison() {
	RoadNetwork network;
	network.createDemo(RoadNetwork::DEMO_GRID);
	network.build();
	ScenarioConfig config;
	config.profile = root->profiles.getProfile(std::max(0, root->profiles.findProfile("sabah")));
	config.starttime = 8.0f * 3600.0f;
	config.duration = 300.0f;
	config.seed = 1;
	std::vector<TrafficController*> controllers;
	std::vector<std::string> names;
	for(int i = 0; i < gApp::CONTROLLER_NUM; i++) {
		controllers.push_back(root->getController(i));
		names.push_back(root->getControllerName(i));
	}
	rows = ComparisonManager::compare(network, config, controllers, names, 10);
	if((int)rows.size() >= gApp::CONTROLLER_NUM) fixedtest = Statistics::pairedTTest(rows[gApp::CONTROLLER_QLEARNING].waits, rows[gApp::CONTROLLER_FIXED].waits);
}

std::string IntroCanvas::formatPercent(float value) {
	std::string text = Hud::formatFloat(value, 0);
	return root->getLanguage() == gApp::LANGUAGE_TURKISH ? "%" + text : text + "%";
}

void IntroCanvas::showSlide(int slide) {
	this->slide = std::max(0, std::min(slide, slidenum - 1));
	slidetime = 0.0f;
	const float start[4] = {3.0f, 1.0f, 3.0f, 1.0f};
	for(int index = 0; index < 2; index++) {
		nsgreen[index] = true;
		greentime[index] = 0.0f;
		greentotal[index][0] = greentotal[index][1] = 0.0f;
		for(int side = 0; side < 4; side++) queues[index][side] = start[side];
	}
}

void IntroCanvas::finish() {
	root->tutorial.start();
	appmanager->setCurrentCanvas(new MenuCanvas(root));
}

void IntroCanvas::update() {
	float deltatime = std::min((float)appmanager->getElapsedTime(), 0.1f);
	hud.update(deltatime);
	slidetime += deltatime;
	if(slide == 0) {
		updateJunction(0, deltatime);
		updateJunction(1, deltatime);
	}
}

void IntroCanvas::updateJunction(int index, float deltatime) {
	// 0: sabit isik (3 sn'de bir degisir), 1: uyarlanan isik (kuyruga gore karar verir).
	// Kuzey-guney yogun, dogu-bati sakin.
	const float arrival[4] = {1.0f, 0.3f, 1.0f, 0.3f};
	for(int side = 0; side < 4; side++) queues[index][side] += arrival[side] * deltatime;
	greentime[index] += deltatime;
	greentotal[index][nsgreen[index] ? 0 : 1] += deltatime;
	for(int side = 0; side < 4; side++) {
		bool green = (side % 2 == 0) == nsgreen[index];
		if(green && greentime[index] > 0.5f) queues[index][side] = std::max(0.0f, queues[index][side] - 1.7f * deltatime);
		queues[index][side] = std::min(queues[index][side], 8.0f);
	}
	bool change;
	if(index == 0) change = greentime[index] > 3.0f;
	else {
		float served = nsgreen[index] ? queues[index][0] + queues[index][2] : queues[index][1] + queues[index][3];
		float waiting = nsgreen[index] ? queues[index][1] + queues[index][3] : queues[index][0] + queues[index][2];
		change = greentime[index] > 1.0f && (served < 0.6f || (waiting > served * 2.5f && greentime[index] > 2.0f));
	}
	if(change) {
		nsgreen[index] = !nsgreen[index];
		greentime[index] = 0.0f;
	}
}

float IntroCanvas::appear(float delay) {
	float t = std::max(0.0f, std::min((slidetime - delay) / 0.6f, 1.0f));
	return 1.0f - (1.0f - t) * (1.0f - t) * (1.0f - t);
}

void IntroCanvas::draw() {
	clearColor(240, 232, 216);
	enableAlphaBlending();
	root->effects.drawAmbient(1.0f);
	if(slide == 0) compareJunctionsDraw();
	else if(slide == 1) fixedDraw();
	else if(slide == 2) websterDraw();
	else if(slide == 3) qlearningDraw();
	else if(slide == 4) dqnDraw();
	else if(slide == 5) safetyDraw();
	else if(slide == 6) experimentDraw();
	else if(slide == 7) ttestDraw();
	else if(slide == 8) resultsDraw();
	else faqDraw();
	headerDraw();
	footerDraw();
	hud.drawFadeIn();
	setColor(255, 255, 255);
	disableAlphaBlending();
}

void IntroCanvas::headerDraw() {
	std::string key = "intro_" + gToStr(slide + 1);
	float cx = getWidth() * 0.5f;
	float title = appear(0.0f);
	float text = appear(0.25f);
	hud.drawCenteredIn(root->fonthuge, root->localizeWord(key + "_title"), cx, 70.0f - (1.0f - title) * 30.0f, 74, 52, 34);
	hud.drawCenteredIn(root->fontlarge, root->localizeWord(key + "_text"), cx, 116.0f + (1.0f - text) * 20.0f, 110, 82, 56);
}

void IntroCanvas::footerDraw() {
	float width = getWidth() * 0.4f;
	float x = (getWidth() - width) * 0.5f;
	float y = getHeight() - 64.0f;
	const float gap = 6.0f;
	float segment = (width - gap * (slidenum - 1)) / slidenum;
	for(int i = 0; i < slidenum; i++) {
		renderer->setColor(226, 210, 186);
		gDrawRoundedRectangle(x + i * (segment + gap), y, segment, 6, 3, true);
		float fill = i <= slide ? 1.0f : 0.0f;
		renderer->setColor(214, 122, 58);
		if(fill > 0.0f) gDrawRoundedRectangle(x + i * (segment + gap), y, segment * fill, 6, 3, true);
	}
	std::string keys = root->localizeWord("intro_keys");
	hud.drawRichText(root->font, keys, (getWidth() - hud.getRichWidth(root->font, keys)) * 0.5f, y + 36, true, 110, 82, 56);
}

void IntroCanvas::lampDraw(float x, float y, float radius, int state) {
	// state: 0 yesil, 1 sari, 2 kirmizi
	const int colors[3][3] = {{80, 200, 100}, {247, 190, 60}, {230, 70, 60}};
	renderer->setColor(40, 40, 44);
	gDrawCircle(x, y, radius * 1.45f, true);
	renderer->setColor(colors[state][0], colors[state][1], colors[state][2], 70);
	gDrawCircle(x, y, radius * 2.0f, true);
	renderer->setColor(colors[state][0], colors[state][1], colors[state][2]);
	gDrawCircle(x, y, radius, true);
}

void IntroCanvas::pieDraw(float cx, float cy, float radius, const std::vector<float>& shares, const std::vector<int>& colors, float pointer) {
	// Faz saati: her dilim bir fazin cevrimdeki payi; ibre zamanla doner
	float total = 0.0f;
	for(float share : shares) total += share;
	float angle = -pi * 0.5f;
	for(int i = 0; i < (int)shares.size(); i++) {
		float span = 2.0f * pi * shares[i] / std::max(total, 0.001f);
		int steps = std::max(2, (int)(span * 20.0f));
		const int* color = palette[colors[i]];
		renderer->setColor(color[0], color[1], color[2]);
		for(int step = 0; step < steps; step++) {
			float a0 = angle + span * step / steps;
			float a1 = angle + span * (step + 1) / steps;
			gDrawTriangle(cx, cy, cx + std::cos(a0) * radius, cy + std::sin(a0) * radius, cx + std::cos(a1) * radius, cy + std::sin(a1) * radius, true);
		}
		angle += span;
	}
	renderer->setColor(255, 250, 242);
	gDrawCircle(cx, cy, radius * 0.18f, true);
	if(pointer >= 0.0f) {
		float a = -pi * 0.5f + pointer * 2.0f * pi;
		renderer->setColor(74, 52, 34);
		gDrawLine(cx, cy, cx + std::cos(a) * radius * 1.08f, cy + std::sin(a) * radius * 1.08f, 5.0f);
		gDrawCircle(cx, cy, 9, true);
	}
}

void IntroCanvas::roadIconDraw(float x, float y, float size, bool vertical) {
	// Yol simgesi: yesil zemin = dikey yol, mavi zemin = yatay yol; iki yonlu ok
	const int* color = palette[vertical ? 0 : 1];
	renderer->setColor(color[0], color[1], color[2]);
	gDrawRoundedRectangle(x, y, size, size, size * 0.25f, true);
	renderer->setColor(78, 80, 90);
	float road = size * 0.34f;
	if(vertical) gDrawRectangle(x + (size - road) * 0.5f, y + 3, road, size - 6, true);
	else gDrawRectangle(x + 3, y + (size - road) * 0.5f, size - 6, road, true);
	renderer->setColor(255, 255, 255);
	float c = size * 0.5f, a = size * 0.16f;
	if(vertical) {
		gDrawTriangle(x + c, y + 4, x + c - a, y + 4 + a, x + c + a, y + 4 + a, true);
		gDrawTriangle(x + c, y + size - 4, x + c - a, y + size - 4 - a, x + c + a, y + size - 4 - a, true);
	} else {
		gDrawTriangle(x + 4, y + c, x + 4 + a, y + c - a, x + 4 + a, y + c + a, true);
		gDrawTriangle(x + size - 4, y + c, x + size - 4 - a, y + c - a, x + size - 4 - a, y + c + a, true);
	}
}

void IntroCanvas::carIconDraw(float x, float y, float size, int r, int g, int b) {
	renderer->setColor(r, g, b);
	gDrawRoundedRectangle(x, y + size * 0.25f, size, size * 0.5f, size * 0.15f, true);
	gDrawRoundedRectangle(x + size * 0.2f, y + size * 0.05f, size * 0.6f, size * 0.3f, size * 0.12f, true);
	renderer->setColor(40, 40, 44);
	gDrawCircle(x + size * 0.25f, y + size * 0.78f, size * 0.12f, true);
	gDrawCircle(x + size * 0.75f, y + size * 0.78f, size * 0.12f, true);
}

float IntroCanvas::legendDraw(float x, float y, int icon, const std::string& text) {
	// icon: 0 dikey yol, 1 yatay yol, 2 sari, 3 kirmizi, 4 bekleyen arac, 5 yesil, 6 kirmizi, 7 turuncu nokta, 8 yesil nokta, 9 mor kare
	const float size = 26.0f;
	if(icon <= 1) roadIconDraw(x, y - size * 0.5f, size, icon == 0);
	else if(icon == 4) carIconDraw(x, y - size * 0.5f, size, 226, 84, 64);
	else {
		const int colors[8][3] = {{247, 190, 60}, {226, 84, 64}, {0, 0, 0}, {92, 170, 96}, {226, 84, 64}, {214, 122, 58}, {92, 170, 96}, {150, 100, 190}};
		const int* color = colors[icon - 2];
		renderer->setColor(color[0], color[1], color[2]);
		if(icon == 7 || icon == 8) gDrawCircle(x + size * 0.5f, y, size * 0.4f, true);
		else if(icon == 9) gDrawRoundedRectangle(x + 3, y - size * 0.4f, size * 0.8f, size * 0.8f, 5, true);
		else gDrawRoundedRectangle(x, y - size * 0.3f, size, size * 0.6f, size * 0.3f, true);
	}
	hud.drawCenteredIn(root->fontlarge, text, x + size + 10 + root->fontlarge.getStringWidth(text) * 0.5f, y, 74, 52, 34);
	return size + 10 + root->fontlarge.getStringWidth(text) + 30;
}

void IntroCanvas::legendRowDraw(float centerx, float y, const std::vector<int>& icons, const std::vector<std::string>& texts, float appear) {
	if(appear <= 0.0f) return;
	float width = 0.0f;
	for(const std::string& text : texts) width += 26.0f + 10 + root->fontlarge.getStringWidth(text) + 30;
	width -= 30;
	renderer->setColor(255, 250, 242, (int)(225 * appear));
	gDrawRoundedRectangle(centerx - width * 0.5f - 22, y - 26, width + 44, 52, 26, true);
	float x = centerx - width * 0.5f;
	for(int i = 0; i < (int)icons.size(); i++) x += legendDraw(x, y, icons[i], texts[i]);
}

void IntroCanvas::compareJunctionsDraw() {
	// Ayni trafik, iki isik: solda sabit, sagda uyarlanan. Altta yesil payi (pasta) ve bekleyen arac sayaci.
	for(int index = 0; index < 2; index++) {
		float show = appear(0.2f + index * 0.3f);
		float cx = getWidth() * (index == 0 ? 0.28f : 0.72f);
		float cy = getHeight() * 0.44f + (1.0f - show) * 40.0f;
		junctionDraw(cx, cy, 0.85f, index);
		if(index == 0) hud.drawChip(root->localizeWord("intro_fixed"), cx - 200, cy - 190, 140, 120, 100);
		else hud.drawChip(root->localizeWord("intro_adaptive"), cx - 200, cy - 190, 92, 150, 84);
		float waiting = 0.0f;
		for(int side = 0; side < 4; side++) waiting += queues[index][side];
		float countery = cy + 236;
		float counterx = cx + 100;
		bool bad = waiting > 8.0f;
		renderer->setColor(bad ? 226 : 92, bad ? 84 : 160, bad ? 64 : 84);
		gDrawRoundedRectangle(counterx - 80, countery - 34, 160, 68, 18, true);
		carIconDraw(counterx - 64, countery - 16, 32, 255, 255, 255);
		hud.drawCenteredIn(root->fonthuge, gToStr((int)std::round(waiting)), counterx + 24, countery, 255, 255, 255);
		std::vector<float> shares = {std::max(greentotal[index][0], 0.01f), std::max(greentotal[index][1], 0.01f)};
		pieDraw(cx - 100, countery, 40, shares, {0, 1}, -1.0f);
	}
	legendRowDraw(getWidth() * 0.5f, getHeight() - 130, {0, 1, 4}, {root->localizeWord("intro_vgreen"), root->localizeWord("intro_hgreen"), root->localizeWord("intro_waiting")}, appear(1.0f));
}

void IntroCanvas::junctionDraw(float cx, float cy, float scale, int index) {
	const float road = 90.0f * scale;
	const float arm = 200.0f * scale;
	renderer->setColor(150, 190, 110, 110);
	gDrawRoundedRectangle(cx - arm - 16, cy - arm - 16, (arm + 16) * 2, (arm + 16) * 2, 28, true);
	renderer->setColor(palette[1][0], palette[1][1], palette[1][2]);
	gDrawRectangle(cx - arm, cy - road * 0.5f - 5, arm * 2, road + 10, true);
	renderer->setColor(palette[0][0], palette[0][1], palette[0][2]);
	gDrawRectangle(cx - road * 0.5f - 5, cy - arm, road + 10, arm * 2, true);
	renderer->setColor(78, 80, 90);
	gDrawRectangle(cx - arm, cy - road * 0.5f, arm * 2, road, true);
	gDrawRectangle(cx - road * 0.5f, cy - arm, road, arm * 2, true);
	renderer->setColor(240, 236, 220, 150);
	for(int i = 0; i < 4; i++) {
		float d = road * 0.5f + 14 + i * 34 * scale;
		gDrawRectangle(cx - 2, cy - d - 16 * scale, 4, 16 * scale, true);
		gDrawRectangle(cx - 2, cy + d, 4, 16 * scale, true);
		gDrawRectangle(cx - d - 16 * scale, cy - 2, 16 * scale, 4, true);
		gDrawRectangle(cx + d, cy - 2, 16 * scale, 4, true);
	}
	const float length = 26.0f * scale;
	const float width = 18.0f * scale;
	for(int side = 0; side < 4; side++) {
		int count = (int)std::ceil(queues[index][side] - 0.05f);
		for(int i = 0; i < count; i++) {
			float along = road * 0.5f + 12 * scale + i * (length + 6 * scale);
			if(along + length > arm) break;
			const int* color = carcolors[(i + side * 2) % 5];
			renderer->setColor(color[0], color[1], color[2]);
			if(side == 0) gDrawRoundedRectangle(cx - road * 0.36f, cy - along - length, width, length, 4, true);
			else if(side == 2) gDrawRoundedRectangle(cx + road * 0.16f, cy + along, width, length, 4, true);
			else if(side == 1) gDrawRoundedRectangle(cx + along, cy - road * 0.36f, length, width, 4, true);
			else gDrawRoundedRectangle(cx - along - length, cy + road * 0.16f, length, width, 4, true);
		}
	}
	float offset = road * 0.5f + 22 * scale;
	for(int side = 0; side < 4; side++) {
		bool green = (side % 2 == 0) == nsgreen[index];
		int state = green ? (index == 0 && greentime[index] > 2.5f ? 1 : 0) : 2;
		float lx = (side == 1 || side == 2) ? cx + offset : cx - offset;
		float ly = (side == 0 || side == 1) ? cy - offset : cy + offset;
		lampDraw(lx, ly, 9 * scale, state);
	}
}

void IntroCanvas::fixedDraw() {
	// Faz saati: dikey ve yatay yola esit dilim; ibre donerken yandaki isiklar dilime gore yanar
	float cx = getWidth() * 0.38f;
	float cy = getHeight() * 0.50f;
	float show = appear(0.2f);
	float phase = std::fmod(slidetime / 6.0f, 1.0f);
	std::vector<float> shares = {20, 3, 1, 20, 3, 1};
	std::vector<int> colors = {0, 2, 3, 1, 2, 3};
	float radius = 200 * show;
	pieDraw(cx, cy, radius, shares, colors, show > 0.95f ? phase : -1.0f);
	if(show > 0.95f) {
		// Dilimlerin uzerinde saniyeleri
		const float middles[2] = {10.0f / 48.0f, 34.0f / 48.0f};
		for(int i = 0; i < 2; i++) {
			float a = -pi * 0.5f + middles[i] * 2.0f * pi;
			hud.drawCenteredIn(root->fontbig, "20 " + root->localizeWord("unit_sec"), cx + std::cos(a) * radius * 0.62f, cy + std::sin(a) * radius * 0.62f, 255, 255, 255);
		}
	}
	float cycle = phase * 48.0f;
	int verticalstate = cycle < 20 ? 0 : (cycle < 23 ? 1 : 2);
	int horizontalstate = cycle >= 24 && cycle < 44 ? 0 : (cycle >= 44 && cycle < 47 ? 1 : 2);
	float lightx = cx + 300;
	const char* names[2] = {"intro_vroad", "intro_hroad"};
	const int states[2] = {verticalstate, horizontalstate};
	for(int i = 0; i < 2; i++) {
		float y = cy - 70 + i * 140;
		float visible = appear(0.6f + i * 0.2f);
		renderer->setColor(255, 250, 242, (int)(230 * visible));
		gDrawRoundedRectangle(lightx - 40, y - 50, 300, 100, 20, true);
		roadIconDraw(lightx - 20, y - 22, 44, i == 0);
		lampDraw(lightx + 64, y, 20 * visible, states[i]);
		hud.drawCenteredIn(root->fontbig, root->localizeWord(names[i]), lightx + 170, y);
	}
	legendRowDraw(getWidth() * 0.5f, getHeight() - 130, {0, 1, 2, 3}, {root->localizeWord("intro_vgreen"), root->localizeWord("intro_hgreen"), root->localizeWord("intro_yellow"), root->localizeWord("intro_allred")}, appear(1.0f));
}

void IntroCanvas::websterDraw() {
	// Soldaki yollardan gecen araclar sayilir; sagdaki faz saati sayilara gore yeniden bolunur
	float laneleft = getWidth() * 0.12f;
	float laneright = getWidth() * 0.46f;
	const float lanes[2] = {getHeight() * 0.38f, getHeight() * 0.60f};
	const int density[2] = {9, 3};
	hud.drawCenteredIn(root->fontbold, root->localizeWord("intro_passed"), laneright + 85, getHeight() * 0.28f, 110, 82, 56);
	for(int lane = 0; lane < 2; lane++) {
		float y = lanes[lane];
		float visible = appear(0.2f + lane * 0.2f);
		renderer->setColor(78, 80, 90, (int)(255 * visible));
		gDrawRoundedRectangle(laneleft, y - 28, laneright - laneleft, 56, 14, true);
		roadIconDraw(laneleft - 66, y - 24, 48, lane == 0);
		for(int car = 0; car < density[lane]; car++) {
			float travel = std::fmod(slidetime * 0.22f + car / (float)density[lane], 1.0f);
			float x = laneleft + 20 + travel * (laneright - laneleft - 60);
			const int* color = carcolors[(car + lane) % 5];
			renderer->setColor(color[0], color[1], color[2], (int)(255 * visible));
			gDrawRoundedRectangle(x, y - 11, 34, 22, 6, true);
		}
		int count = (int)std::floor(std::max(0.0f, slidetime - 0.6f) * density[lane] * 0.22f);
		float counterx = laneright + 30;
		renderer->setColor(255, 250, 242, (int)(235 * visible));
		gDrawRoundedRectangle(counterx, y - 30, 110, 60, 16, true);
		carIconDraw(counterx + 12, y - 13, 26, 110, 82, 56);
		hud.drawCenteredIn(root->fontbig, gToStr(count), counterx + 75, y, 74, 52, 34);
	}
	float morph = std::max(0.0f, std::min((slidetime - 2.5f) / 2.5f, 1.0f));
	float share = 0.5f + 0.2f * morph;
	std::vector<float> shares = {share * 0.85f, 0.075f, (1.0f - share) * 0.85f, 0.075f};
	float piex = getWidth() * 0.78f;
	float piey = getHeight() * 0.48f;
	float radius = 170 * appear(0.5f);
	pieDraw(piex, piey, radius, shares, {0, 3, 1, 3}, -1.0f);
	if(radius > 160) {
		float a1 = -pi * 0.5f + share * 0.85f * pi;
		float a2 = -pi * 0.5f + (share * 0.85f + 0.075f) * 2.0f * pi + (1.0f - share) * 0.85f * pi;
		hud.drawCenteredIn(root->fontbig, formatPercent(share * 100.0f), piex + std::cos(a1) * radius * 0.6f, piey + std::sin(a1) * radius * 0.6f, 255, 255, 255);
		hud.drawCenteredIn(root->fontbig, formatPercent((1.0f - share) * 100.0f), piex + std::cos(a2) * radius * 0.6f, piey + std::sin(a2) * radius * 0.6f, 255, 255, 255);
	}
	if(morph > 0.0f && morph < 1.0f) {
		float arrowx = getWidth() * 0.62f + std::sin(slidetime * 6.0f) * 6.0f;
		renderer->setColor(214, 122, 58);
		gDrawTriangle(arrowx, piey - 18, arrowx + 30, piey, arrowx, piey + 18, true);
	}
	legendRowDraw(getWidth() * 0.5f, getHeight() - 130, {0, 1, 3}, {root->localizeWord("intro_vgreen"), root->localizeWord("intro_hgreen"), root->localizeWord("intro_lost")}, appear(1.0f));
}

void IntroCanvas::qlearningDraw() {
	// Ajan dort farkli durumda "koru" ya da "degistir" dener; iyi sonuc yesil arti, kotu sonuc kirmizi eksi.
	// Her deneme hafizadaki cubugu buyutur ya da kucultur; zamanla hep dogru secim yapilir ve bekleme egrisi duser.
	float cx = getWidth() * 0.44f;
	float top = getHeight() * 0.30f;
	const int best[4] = {0, 1, 0, 1};
	const float stateqn[4] = {6, 1, 4, 0};
	const float stateqe[4] = {1, 5, 0, 3};
	float values[4][2] = {{0, 0}, {0, 0}, {0, 0}, {0, 0}};
	int trial = (int)(slidetime / 0.7f);
	int lastrow = -1, lastchoice = -1;
	bool lastgood = false;
	for(int k = 0; k <= trial; k++) {
		int row = k % 4;
		int choice = k < 8 ? (k / 4 + row) % 2 : (values[row][0] >= values[row][1] ? 0 : 1);
		bool good = choice == best[row];
		values[row][choice] += good ? 1.0f : -0.6f;
		lastrow = row;
		lastchoice = choice;
		lastgood = good;
	}
	float trialphase = std::fmod(slidetime / 0.7f, 1.0f);
	const char* names[2] = {"intro_keep", "intro_switch"};
	float headers = appear(0.0f);
	hud.drawCenteredIn(root->fontbold, root->localizeWord("intro_junction"), cx - 345, top - 72, 110, 82, 56);
	hud.drawCenteredIn(root->fontbold, root->localizeWord("intro_keepgreen"), cx - 230 + 110, top - 72, 110, 82, 56);
	hud.drawCenteredIn(root->fontbold, root->localizeWord("intro_switchgreen"), cx + 100 + 110, top - 72, 110, 82, 56);
	(void)headers;
	for(int row = 0; row < 4; row++) {
		float y = top + row * 112;
		float visible = appear(0.1f + row * 0.15f);
		bool active = row == lastrow;
		renderer->setColor(255, 250, 242, (int)((active ? 250 : 200) * visible));
		gDrawRoundedRectangle(cx - 430, y - 48, 860, 96, 20, true);
		if(active) {
			renderer->setColor(247, 190, 60, (int)(200 * (1.0f - trialphase)));
			gDrawRoundedRectangle(cx - 434, y - 52, 868, 104, 22, false);
		}
		// Durum: mini kavsak, kirmizi cubuklar kuyruklar
		renderer->setColor(78, 80, 90);
		gDrawRectangle(cx - 400, y - 6, 110, 12, true);
		gDrawRectangle(cx - 351, y - 40, 12, 80, true);
		renderer->setColor(226, 84, 64);
		gDrawRectangle(cx - 351, y - 40, 12, stateqn[row] * 5, true);
		gDrawRectangle(cx - 290 - stateqe[row] * 9, y - 6, stateqe[row] * 9, 12, true);
		for(int choice = 0; choice < 2; choice++) {
			float x = cx - 230 + choice * 330;
			bool picked = active && choice == lastchoice;
			if(picked) hud.drawChip(root->localizeWord(names[choice]), x, y - 10, 214, 122, 58);
			else hud.drawChip(root->localizeWord(names[choice]), x, y - 10, 190, 170, 150);
			float value = values[row][choice];
			float barwidth = std::min(std::fabs(value) * 60.0f, 220.0f);
			renderer->setColor(value >= 0 ? 92 : 226, value >= 0 ? 170 : 84, value >= 0 ? 96 : 64);
			gDrawRoundedRectangle(x, y + 20, barwidth, 12, 6, true);
			if(picked && trialphase < 0.8f) {
				float rise = trialphase * 40.0f;
				int alpha = (int)(255 * (1.0f - trialphase / 0.8f));
				renderer->setColor(lastgood ? 92 : 226, lastgood ? 170 : 84, lastgood ? 96 : 64, alpha);
				gDrawCircle(x + 220, y - 16 - rise, 20, true);
				renderer->setColor(255, 255, 255, alpha);
				gDrawRectangle(x + 210, y - 18 - rise, 20, 4, true);
				if(lastgood) gDrawRectangle(x + 218, y - 26 - rise, 4, 20, true);
			}
		}
	}
	// Bekleme egrisi: deneme arttikca duser
	float graphx = cx + 470, graphy = top - 40, graphw = 220, graphh = 430;
	renderer->setColor(255, 250, 242, 220);
	gDrawRoundedRectangle(graphx - 20, graphy - 20, graphw + 40, graphh + 40, 20, true);
	renderer->setColor(190, 170, 150);
	gDrawLine(graphx, graphy + graphh, graphx + graphw, graphy + graphh, 2.0f);
	gDrawLine(graphx, graphy, graphx, graphy + graphh, 2.0f);
	renderer->setColor(214, 122, 58);
	float previousx = graphx, previousy = graphy + 30;
	int points = std::min(trial + 1, 24);
	for(int i = 1; i < points; i++) {
		float px = graphx + graphw * i / 23.0f;
		float py = graphy + 30 + (graphh - 70) * (1.0f - std::exp(-i * 0.25f)) + std::sin(i * 2.7f) * 10.0f;
		gDrawLine(previousx, previousy, px, py, 4.0f);
		previousx = px;
		previousy = py;
	}
	gDrawCircle(previousx, previousy, 7, true);
	hud.drawCenteredIn(root->fontbold, root->localizeWord("intro_waitcurve"), graphx + graphw * 0.5f, graphy - 4, 110, 82, 56);
	hud.drawCenteredIn(root->font, root->localizeWord("intro_trials"), graphx + graphw * 0.5f, graphy + graphh + 6, 110, 82, 56);
	legendRowDraw(getWidth() * 0.5f, getHeight() - 130, {4, 5, 6}, {root->localizeWord("intro_queue"), root->localizeWord("intro_worked"), root->localizeWord("intro_failed")}, appear(1.0f));
}

void IntroCanvas::dqnDraw() {
	float cx = getWidth() * 0.5f;
	float cy = getHeight() * 0.53f;
	const int counts[3] = {12, 16, 2};
	const float spacing[3] = {38.0f, 30.0f, 170.0f};
	const float layerx[3] = {cx - 330, cx, cx + 330};
	auto nodeY = [&](int layer, int index) { return cy + (index - (counts[layer] - 1) * 0.5f) * spacing[layer]; };
	float show = appear(0.2f);
	for(int layer = 0; layer < 2; layer++) {
		for(int a = 0; a < counts[layer]; a++) {
			for(int b = 0; b < counts[layer + 1]; b++) {
				int seed = (a * 31 + b * 17 + layer * 7) % 9;
				renderer->setColor(150, 120, 90, (int)((18 + seed * 4) * show));
				gDrawLine(layerx[layer], nodeY(layer, a), layerx[layer + 1], nodeY(layer + 1, b), 1.0f);
			}
		}
	}
	for(int pulse = 0; pulse < 18; pulse++) {
		int layer = pulse % 2;
		float phase = std::fmod(slidetime * 0.8f + pulse * 0.113f, 1.0f);
		int a = (pulse * 5) % counts[layer];
		int b = (pulse * 7) % counts[layer + 1];
		float x = layerx[layer] + (layerx[layer + 1] - layerx[layer]) * phase;
		float y = nodeY(layer, a) + (nodeY(layer + 1, b) - nodeY(layer, a)) * phase;
		renderer->setColor(247, 170, 60, (int)(230 * show));
		gDrawCircle(x, y, 5, true);
	}
	// Girdiler: kavsaktaki olcumler (kuyruk cubuklari) aga akar
	for(int i = 0; i < counts[0]; i++) {
		float level = 0.5f + 0.5f * std::sin(slidetime * 1.3f + i * 0.9f);
		float y = nodeY(0, i);
		renderer->setColor(226, 210, 186, (int)(255 * show));
		gDrawRoundedRectangle(layerx[0] - 130, y - 7, 90, 14, 7, true);
		renderer->setColor(226, 84, 64, (int)(255 * show));
		gDrawRoundedRectangle(layerx[0] - 130, y - 7, 90 * level, 14, 7, true);
		renderer->setColor(80, 150, 210);
		gDrawCircle(layerx[0], y, 11 * show, true);
	}
	for(int i = 0; i < counts[1]; i++) {
		float glow = 0.5f + 0.5f * std::sin(slidetime * 3.0f + i);
		renderer->setColor(214, 122, 58, (int)(150 + 105 * glow));
		gDrawCircle(layerx[1], nodeY(1, i), 11 * appear(0.4f), true);
	}
	bool keep = std::fmod(slidetime, 3.0f) < 1.5f;
	const char* outputs[2] = {"intro_keep", "intro_switch"};
	for(int i = 0; i < 2; i++) {
		bool chosen = (i == 0) == keep;
		float y = nodeY(2, i);
		if(chosen) renderer->setColor(92, 170, 96);
		else renderer->setColor(190, 170, 150);
		gDrawCircle(layerx[2], y, (chosen ? 34 : 26) * appear(0.6f), true);
		if(chosen) hud.drawChip(root->localizeWord(outputs[i]), layerx[2] + 50, y + 5, 92, 150, 84);
		else hud.drawChip(root->localizeWord(outputs[i]), layerx[2] + 50, y + 5, 190, 170, 150);
	}
}

void IntroCanvas::safetyDraw() {
	// Kontrolcunun istekleri kalkandan gecer; tehlikeli olanlar reddedilip geri seker.
	// Altta: kesisen iki yone ayni anda yesil istendiginde kalkan birini durdurur.
	float cx = getWidth() * 0.5f;
	float cy = getHeight() * 0.42f;
	float controllerx = cx - 380, shieldx = cx, lightx = cx + 380;
	float show = appear(0.0f);
	renderer->setColor(80, 150, 210, (int)(255 * show));
	gDrawRoundedRectangle(controllerx - 90, cy - 60, 180, 120, 22, true);
	hud.drawCenteredIn(root->fontbold, root->localizeWord("label_controller"), controllerx, cy, 255, 255, 255);
	float glow = 0.5f + 0.5f * std::sin(slidetime * 3.0f);
	renderer->setColor(92, 160, 84, (int)(60 + 60 * glow));
	gDrawCircle(shieldx, cy, 112, true);
	renderer->setColor(92, 160, 84);
	gDrawCircle(shieldx, cy, 86, true);
	renderer->setColor(255, 255, 255);
	gDrawRectangle(shieldx - 30, cy - 44, 60, 30, true);
	gDrawTriangle(shieldx - 30, cy - 16, shieldx + 30, cy - 16, shieldx, cy + 44, true);
	renderer->setColor(40, 40, 44);
	gDrawRoundedRectangle(lightx - 36, cy - 96, 72, 192, 18, true);
	int lit = ((int)(slidetime / 1.6f)) % 3;
	for(int i = 0; i < 3; i++) {
		if(i == lit) lampDraw(lightx, cy - 58 + i * 58, 20, 2 - i);
		else {
			renderer->setColor(70, 70, 76);
			gDrawCircle(lightx, cy - 58 + i * 58, 20, true);
		}
	}
	for(int request = 0; request < 3; request++) {
		float position = slidetime / 1.6f + request / 3.0f;
		float phase = std::fmod(position, 1.0f);
		bool rejected = (((int)position) + request) % 2 == 0;
		float x, y = cy;
		if(phase < 0.5f) x = controllerx + 90 + (shieldx - 112 - controllerx - 90) * (phase / 0.5f);
		else if(rejected) x = shieldx - 112 - (shieldx - 112 - controllerx - 90) * ((phase - 0.5f) / 0.5f);
		else x = shieldx + 112 + (lightx - 36 - shieldx - 112) * ((phase - 0.5f) / 0.5f);
		if(phase >= 0.5f && rejected) renderer->setColor(226, 84, 64);
		else if(phase >= 0.5f) renderer->setColor(80, 190, 100);
		else renderer->setColor(247, 190, 60);
		gDrawCircle(x, y, 13, true);
		if(phase >= 0.5f && rejected) {
			renderer->setColor(255, 255, 255);
			gDrawLine(x - 6, y - 6, x + 6, y + 6, 3.0f);
			gDrawLine(x - 6, y + 6, x + 6, y - 6, 3.0f);
		}
	}
	// Kesisen iki yon: yatay gecer, dikey kalkan tarafindan durdurulur
	float bottom = getHeight() * 0.76f;
	float crossing = appear(1.0f);
	renderer->setColor(80, 190, 100, (int)(255 * crossing));
	gDrawRectangle(cx - 170, bottom - 6, 320 * crossing, 12, true);
	gDrawTriangle(cx - 170 + 320 * crossing, bottom - 18, cx - 170 + 320 * crossing + 26, bottom, cx - 170 + 320 * crossing, bottom + 18, true);
	float stop = bottom - 130 + 70 * crossing;
	renderer->setColor(226, 84, 64, (int)(255 * crossing));
	gDrawRectangle(cx - 6, bottom - 130, 12, stop - (bottom - 130), true);
	gDrawCircle(cx, stop + 14, 20, true);
	renderer->setColor(255, 255, 255);
	gDrawLine(cx - 8, stop + 6, cx + 8, stop + 22, 3.0f);
	gDrawLine(cx - 8, stop + 22, cx + 8, stop + 6, 3.0f);
	hud.drawChip(root->localizeWord("intro_safety_counter"), cx + 230, bottom + 8, 92, 150, 84);
	if(crossing > 0.9f) {
		hud.drawCenteredIn(root->fontbold, root->localizeWord("intro_passes"), cx - 10, bottom + 34, 92, 150, 84);
		hud.drawLabel(root->fontbold, root->localizeWord("intro_blocked"), cx + 34, stop + 20, 200, 70, 56);
	}
	hud.drawCenteredIn(root->fontbold, root->localizeWord("intro_requests"), (controllerx + 90 + shieldx - 112) * 0.5f, cy - 40, 110, 82, 56);
	legendRowDraw(getWidth() * 0.5f, getHeight() - 130, {2, 5, 6}, {root->localizeWord("intro_request"), root->localizeWord("intro_approved"), root->localizeWord("intro_rejected")}, appear(0.8f));
}

void IntroCanvas::experimentDraw() {
	// Her tohum ayni trafik desenini dort kontrolcuye de dagitir, sonra ortalamalar yarisir
	if((int)rows.size() < 4) return;
	float x = getWidth() * 0.14f;
	float y = getHeight() * 0.22f;
	const float cell = 44.0f;
	const int pattern[10][3] = {{1, 3, 4}, {0, 2, 4}, {1, 2, 3}, {0, 1, 4}, {2, 3, 4}, {0, 3, 4}, {1, 2, 4}, {0, 1, 2}, {0, 2, 3}, {1, 3, 4}};
	for(int seed = 0; seed < 10; seed++) {
		float show = appear(seed * 0.08f);
		float sx = x + 220 + seed * (cell + 12);
		renderer->setColor(255, 250, 242, (int)(240 * show));
		gDrawRoundedRectangle(sx, y, cell, cell, 10, true);
		for(int dot = 0; dot < 3; dot++) {
			int position = pattern[seed][dot];
			renderer->setColor(214, 122, 58, (int)(255 * show));
			gDrawCircle(sx + 8 + (position % 3) * 14, y + 10 + (position / 3) * 24, 5, true);
		}
	}
	hud.drawLabel(root->fontbold, root->localizeWord("intro_traffics"), x, y + 28, 110, 82, 56);
	int best = 0;
	for(int row = 0; row < 4; row++) {
		if(rows[row].wait.mean < rows[best].wait.mean) best = row;
	}
	for(int row = 0; row < 4; row++) {
		float rowy = y + 76 + row * 56;
		hud.drawLabel(root->fontbold, rows[row].name, x, rowy + 28);
		for(int seed = 0; seed < 10; seed++) {
			float fill = std::max(0.0f, std::min(1.0f, (slidetime - 0.8f - row * 0.2f) * 5.0f - seed * 0.5f));
			float sx = x + 220 + seed * (cell + 12);
			renderer->setColor(255, 250, 242, 160);
			gDrawRoundedRectangle(sx, rowy, cell, cell, 10, true);
			for(int dot = 0; dot < 3 && fill > 0.0f; dot++) {
				int position = pattern[seed][dot];
				renderer->setColor(palette[row][0], palette[row][1], palette[row][2], (int)(255 * fill));
				gDrawCircle(sx + 8 + (position % 3) * 14, rowy + 10 + (position / 3) * 24, 5, true);
			}
		}
	}
	float charty = y + 340;
	hud.drawLabel(root->fontbold, root->localizeWord("intro_meanwait"), x, charty - 16, 110, 82, 56);
	float largest = 1.0f;
	for(int row = 0; row < 4; row++) largest = std::max(largest, (float)(rows[row].wait.mean + rows[row].wait.ci));
	float scale = 520.0f / largest;
	for(int row = 0; row < 4; row++) {
		float grow = appear(3.0f + row * 0.2f);
		float bary = charty + row * 46;
		float mean = rows[row].wait.mean;
		float interval = rows[row].wait.ci;
		hud.drawLabel(root->font, rows[row].name, x, bary + 22, 110, 82, 56);
		if(row == best) renderer->setColor(92, 160, 84);
		else renderer->setColor(214, 122, 58);
		gDrawRoundedRectangle(x + 220, bary, mean * scale * grow, 30, 8, true);
		if(grow > 0.9f) {
			// Guven araligi: ortalamanin olasi yeri cizgi uzerinde gidip gelir
			float end = x + 220 + mean * scale;
			float wobble = std::sin(slidetime * 4.0f + row) * interval * scale * 0.8f;
			renderer->setColor(74, 52, 34);
			gDrawLine(end - interval * scale, bary + 15, end + interval * scale, bary + 15, 2.0f);
			gDrawCircle(end + wobble, bary + 15, 5, true);
			hud.drawLabel(root->fontbold, Hud::formatFloat(mean, 1) + " " + root->localizeWord("unit_sec"), end + interval * scale + 14, bary + 22);
		}
	}
}

void IntroCanvas::ttestDraw() {
	// Her tohumda sabit (turuncu) ile Q-learning (yesil) arasindaki fark bir bloga donusur ve
	// sifir cevresindeki "sans bolgesi"nin disinda ust uste yigilir.
	if((int)rows.size() < 4) return;
	const std::vector<double>& fixed = rows[gApp::CONTROLLER_FIXED].waits;
	const std::vector<double>& learned = rows[gApp::CONTROLLER_QLEARNING].waits;
	int count = (int)std::min(fixed.size(), learned.size());
	float x = getWidth() * 0.10f;
	float base = getHeight() * 0.66f;
	double largest = 1.0;
	for(double value : fixed) largest = std::max(largest, value);
	float scale = 280.0f / largest;
	for(int seed = 0; seed < count; seed++) {
		float show = appear(seed * 0.1f);
		float px = x + seed * 54;
		float fy = base - fixed[seed] * scale * show;
		float ly = base - learned[seed] * scale * show;
		renderer->setColor(150, 120, 90, (int)(200 * show));
		gDrawLine(px, fy, px, ly, 4.0f);
		renderer->setColor(214, 122, 58, (int)(255 * show));
		gDrawCircle(px, fy, 10, true);
		renderer->setColor(92, 170, 96, (int)(255 * show));
		gDrawCircle(px, ly, 10, true);
	}
	float axisx = getWidth() * 0.50f;
	float axisw = getWidth() * 0.42f;
	float axisy = base + 40;
	float zero = axisx + axisw * 0.82f;
	renderer->setColor(150, 140, 130, 90);
	for(int i = 0; i <= 40; i++) {
		float u = -3.0f + 6.0f * i / 40.0f;
		float h = 160.0f * std::exp(-u * u * 0.5f);
		gDrawRectangle(zero + u * 30 - 4, axisy - h, 8, h, true);
	}
	renderer->setColor(74, 52, 34);
	gDrawLine(axisx, axisy, axisx + axisw, axisy, 3.0f);
	gDrawLine(zero, axisy - 180, zero, axisy + 10, 2.0f);
	hud.drawCenteredIn(root->fontbold, "0", zero, axisy + 24, 74, 52, 34);
	double mindiff = 0.0;
	for(int seed = 0; seed < count; seed++) mindiff = std::min(mindiff, learned[seed] - fixed[seed]);
	float diffscale = (zero - axisx - 60) / std::max(1.0, -mindiff);
	int stack[64] = {0};
	for(int seed = 0; seed < count; seed++) {
		float start = 1.2f + seed * 0.25f;
		float travel = std::max(0.0f, std::min((slidetime - start) / 0.7f, 1.0f));
		if(travel <= 0.0f) continue;
		double difference = learned[seed] - fixed[seed];
		int bucket = std::max(0, std::min(63, (int)((zero + difference * diffscale - axisx) / 26)));
		float targetx = axisx + bucket * 26 + 13;
		float targety = axisy - 14 - stack[bucket] * 26;
		stack[bucket]++;
		float sx = x + seed * 54;
		float sy = base - fixed[seed] * scale;
		float ease = 1.0f - (1.0f - travel) * (1.0f - travel);
		float bx = sx + (targetx - sx) * ease;
		float by = sy + (targety - sy) * ease - std::sin(travel * pi) * 80.0f;
		renderer->setColor(150, 100, 190);
		gDrawRoundedRectangle(bx - 11, by - 11, 22, 22, 5, true);
	}
	hud.drawCenteredIn(root->fontbold, root->localizeWord("intro_luck"), zero, axisy - 200, 130, 120, 110);
	hud.drawCenteredIn(root->fontbold, root->localizeWord("intro_eachtraffic"), x + 4.5f * 54, base + 34, 110, 82, 56);
	renderer->setColor(214, 122, 58);
	gDrawTriangle(axisx + 6, axisy + 30, axisx + 26, axisy + 20, axisx + 26, axisy + 40, true);
	hud.drawLabel(root->font, root->localizeWord("intro_lesswait"), axisx + 36, axisy + 36, 110, 82, 56);
	legendRowDraw(getWidth() * 0.5f, getHeight() - 130, {7, 8, 9}, {root->localizeWord("controller_fixed"), "Q-learning", root->localizeWord("intro_difference")}, appear(0.5f));
	float stamp = appear(4.2f);
	if(stamp > 0.0f) {
		std::string text = root->localizeWord(fixedtest.significant01 ? "cmp_sig01" : (fixedtest.significant05 ? "cmp_sig05" : "cmp_notsig"));
		hud.drawChip(text, axisx + 20, axisy - 220 - (1.0f - stamp) * 30, 214, 122, 58);
	}
}

void IntroCanvas::resultsDraw() {
	if((int)rows.size() < 4) return;
	float base = getHeight() * 0.78f;
	float x = getWidth() * 0.06f;
	float largest = 1.0f;
	int best = 0;
	for(int i = 0; i < 4; i++) {
		largest = std::max(largest, (float)rows[i].wait.mean);
		if(rows[i].wait.mean < rows[best].wait.mean) best = i;
	}
	const int colors[4][3] = {{200, 110, 80}, {214, 150, 70}, {120, 170, 90}, {80, 160, 120}};
	float scale = 360.0f / largest;
	hud.drawLabel(root->fontbold, root->localizeWord("intro_meanwait"), x, base - 470, 110, 82, 56);
	for(int i = 0; i < 4; i++) {
		float grow = appear(0.3f + i * 0.35f);
		float barx = x + i * 190;
		float height = rows[i].wait.mean * scale * grow;
		renderer->setColor(colors[i][0], colors[i][1], colors[i][2]);
		gDrawRoundedRectangle(barx, base - height, 130, height, 12, true);
		renderer->setColor(255, 255, 255, 50);
		gDrawRoundedRectangle(barx + 10, base - height + 10, 22, std::max(height - 20.0f, 0.0f), 7, true);
		if(grow > 0.95f) hud.drawCenteredIn(root->fontbig, Hud::formatFloat(rows[i].wait.mean, 1) + " " + root->localizeWord("unit_sec"), barx + 65, base - height - 22);
		hud.drawCenteredIn(root->fontbold, rows[i].name, barx + 65, base + 26, 110, 82, 56);
		if(i == best && grow > 0.95f) {
			// Kazananin madalyasi ziplar
			float bounce = std::fabs(std::sin(slidetime * 3.0f)) * 8.0f;
			renderer->setColor(247, 190, 60);
			gDrawCircle(barx + 65, base - height - 80 - bounce, 26, true);
			renderer->setColor(214, 150, 40);
			gDrawCircle(barx + 65, base - height - 80 - bounce, 18, true);
			hud.drawCenteredIn(root->fontbig, "1", barx + 65, base - height - 80 - bounce, 255, 255, 255);
		}
	}
	// Q-learning'in sabit zamanli ve Webster'a gore kazanci: cubuklar arasinda inen basamak oklar
	float gains = appear(2.4f);
	if(gains > 0.0f) {
		float fixedgain = (1.0f - rows[gApp::CONTROLLER_QLEARNING].wait.mean / rows[gApp::CONTROLLER_FIXED].wait.mean) * 100.0f;
		float webstergain = (1.0f - rows[gApp::CONTROLLER_QLEARNING].wait.mean / rows[gApp::CONTROLLER_WEBSTER].wait.mean) * 100.0f;
		float qcenter = x + gApp::CONTROLLER_QLEARNING * 190 + 65;
		float fixedtop = base - rows[gApp::CONTROLLER_FIXED].wait.mean * scale - 60;
		float webstertop = base - rows[gApp::CONTROLLER_WEBSTER].wait.mean * scale - 60;
		renderer->setColor(92, 150, 84, (int)(255 * gains));
		gDrawLine(x + 130, fixedtop, qcenter, fixedtop, 3.0f);
		gDrawLine(x + 190 + 130, webstertop, qcenter, webstertop, 3.0f);
		hud.drawChip("-" + formatPercent(fixedgain), qcenter + 12, fixedtop + 9, 92, 150, 84);
		hud.drawChip("-" + formatPercent(webstergain), qcenter + 12, webstertop + 9, 92, 150, 84);
	}
	// Neden boyle cikti: kisa aciklama
	float why = appear(1.5f);
	if(why <= 0.0f) return;
	float cardx = getWidth() * 0.58f + (1.0f - why) * 60.0f;
	float cardwidth = getWidth() * 0.36f;
	// Metindeki {n:...} parcalari n numarali renkte ve kalin yazilir (kontrolcu adlari, onemli sonuclar)
	struct Word {
		std::string text;
		int color;
	};
	std::vector<Word> words;
	std::string text = root->localizeWord("intro_9_why");
	int color = -1;
	std::string current;
	for(size_t i = 0; i < text.size(); i++) {
		if(text[i] == '{' && i + 2 < text.size() && text[i + 2] == ':') {
			if(!current.empty()) words.push_back({current, color});
			current.clear();
			color = text[i + 1] - '0';
			i += 2;
		} else if(text[i] == '}') {
			if(!current.empty()) words.push_back({current, color});
			current.clear();
			color = -1;
		} else if(text[i] == ' ') {
			if(!current.empty()) words.push_back({current, color});
			current.clear();
		} else current += text[i];
	}
	if(!current.empty()) words.push_back({current, color});
	const int wordcolors[5][3] = {{200, 96, 64}, {196, 132, 40}, {70, 140, 70}, {50, 130, 110}, {214, 106, 48}};
	std::vector<std::vector<Word>> lines(1);
	float linewidth = 0.0f;
	float space = root->fontlarge.getStringWidth(" ");
	for(const Word& word : words) {
		gFont& font = word.color >= 0 ? root->fontbold : root->fontlarge;
		float width = font.getStringWidth(word.text);
		if(linewidth > 0.0f && linewidth + space + width > cardwidth - 56) {
			lines.push_back({});
			linewidth = 0.0f;
		}
		linewidth += (linewidth > 0.0f ? space : 0.0f) + width;
		lines.back().push_back(word);
	}
	float cardheight = 40.0f + lines.size() * 26.0f;
	float cardy = getHeight() * 0.50f - cardheight * 0.5f;
	renderer->setColor(120, 88, 56, (int)(40 * why));
	gDrawRoundedRectangle(cardx + 2, cardy + 5, cardwidth, cardheight, 20, true);
	renderer->setColor(255, 250, 242, (int)(240 * why));
	gDrawRoundedRectangle(cardx, cardy, cardwidth, cardheight, 20, true);
	renderer->setColor(214, 122, 58, (int)(255 * why));
	gDrawRoundedRectangle(cardx, cardy, 8, cardheight, 4, true);
	float liney = cardy + 34;
	for(const std::vector<Word>& linewords : lines) {
		float x = cardx + 28;
		for(const Word& word : linewords) {
			gFont& font = word.color >= 0 ? root->fontbold : root->fontlarge;
			if(word.color >= 0) hud.drawLabel(font, word.text, x, liney, wordcolors[word.color][0], wordcolors[word.color][1], wordcolors[word.color][2]);
			else hud.drawLabel(font, word.text, x, liney);
			x += font.getStringWidth(word.text) + space;
		}
		liney += 26;
	}
}

void IntroCanvas::faqDraw() {
	// Dort soru karti: renkli simge + soru + tek kisa cevap
	float width = getWidth() * 0.37f;
	const int icons[4][3] = {{80, 150, 210}, {214, 122, 58}, {92, 160, 84}, {160, 110, 190}};
	for(int i = 0; i < 4; i++) {
		float show = appear(0.3f + i * 0.4f);
		if(show <= 0.0f) continue;
		float cardx = getWidth() * (i % 2 == 0 ? 0.11f : 0.52f) + (1.0f - show) * 60.0f;
		float cardy = getHeight() * (i < 2 ? 0.27f : 0.52f);
		std::string text = root->localizeWord("intro_10_faq" + gToStr(i + 1));
		size_t split = text.find("::");
		std::string question = text.substr(0, split);
		std::string answer = split == std::string::npos ? "" : text.substr(split + 2);
		renderer->setColor(120, 88, 56, (int)(40 * show));
		gDrawRoundedRectangle(cardx + 2, cardy + 5, width, 150, 20, true);
		renderer->setColor(255, 250, 242, (int)(240 * show));
		gDrawRoundedRectangle(cardx, cardy, width, 150, 20, true);
		renderer->setColor(icons[i][0], icons[i][1], icons[i][2], (int)(255 * show));
		gDrawCircle(cardx + 60, cardy + 75, 36, true);
		hud.drawCenteredIn(root->fonthuge, "?", cardx + 60, cardy + 75, 255, 255, 255);
		hud.drawLabel(root->fontbig, Hud::fitText(root->fontbig, question, width - 136), cardx + 116, cardy + 64);
		hud.drawLabel(root->fontlarge, Hud::fitText(root->fontlarge, answer, width - 136), cardx + 116, cardy + 100, 110, 82, 56);
	}
}

void IntroCanvas::keyPressed(int key) {
	if(key == G_KEY_ESC) finish();
	else if(key == G_KEY_SPACE || key == G_KEY_ENTER) {
		if(slide + 1 >= slidenum) finish();
		else showSlide(slide + 1);
	} else if(key == G_KEY_G) showSlide(slide - 1);
}

void IntroCanvas::onGuiEvent(int guiObjectId, int eventType, std::string value1, std::string value2) {
}

void IntroCanvas::keyReleased(int key) {
}

void IntroCanvas::charPressed(unsigned int codepoint) {
}

void IntroCanvas::mouseMoved(int x, int y) {
}

void IntroCanvas::mouseDragged(int x, int y, int button) {
}

void IntroCanvas::mousePressed(int x, int y, int button) {
	if(button == gApp::MOUSE_LEFT) {
		if(slide + 1 >= slidenum) finish();
		else showSlide(slide + 1);
	}
}

void IntroCanvas::mouseReleased(int x, int y, int button) {
}

void IntroCanvas::mouseScrolled(int x, int y) {
}

void IntroCanvas::mouseEntered() {
}

void IntroCanvas::mouseExited() {
}

void IntroCanvas::windowResized(int w, int h) {
}

void IntroCanvas::showNotify() {
}

void IntroCanvas::hideNotify() {
}
