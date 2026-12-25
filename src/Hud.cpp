/*
 * Hud.cpp
 *
 *  Created on: Nov 13, 2026
 *      Author: Semih Arda Pirlioğlu
 */

#include "Hud.h"
#include "gRenderObject.h"
#include <cstdio>

static const float buttonline = 0.068f;
static const int buttonheight = 46;
const float Hud::tileheight = 62.0f;

Hud::Hud(gApp* root) {
	this->root = root;
	messagetimer = 0.0f;
	age = 0.0f;
}

Hud::~Hud() {
}

void Hud::update(float deltatime) {
	if(messagetimer > 0.0f) messagetimer -= deltatime;
	age += deltatime;
}

void Hud::drawPanel(const gRect& rect) {
	renderer->setColor(120, 88, 56, 50);
	gDrawRoundedRectangle(rect.left() + 2, rect.top() + 5, rect.getWidth(), rect.getHeight(), 14, true);
	renderer->setColor(252, 246, 234, 242);
	gDrawRoundedRectangle(rect.left(), rect.top(), rect.getWidth(), rect.getHeight(), 14, true);
	renderer->setColor(206, 172, 128, 255);
	gDrawRoundedRectangle(rect.left(), rect.top(), rect.getWidth(), rect.getHeight(), 14, false);
}

void Hud::drawLabel(gFont& font, const std::string& text, float x, float y, int r, int g, int b) {
	renderer->setColor(r, g, b);
	font.drawText(text, x - getTextOffset(font), y);
}

float Hud::getTextOffset(gFont& font) {
	// gFont glifleri, doku kenar boslugu yuzunden verilen x'in birkac piksel sagina cizer
	// (olculdu: yaklasik 4,5 px). Ortalama ve hizalama icin bu fark geri alinir.
	return 4.5f;
}

void Hud::drawCentered(gFont& font, const std::string& text, float centerx, float y, int r, int g, int b) {
	drawLabel(font, text, centerx - font.getStringWidth(text) * 0.5f, y, r, g, b);
}

void Hud::drawCenteredIn(gFont& font, const std::string& text, float centerx, float centery, int r, int g, int b) {
	// Yatayda genislige, dikeyde buyuk harf yuksekligine gore tam ortalar
	// "1" rakaminin murekkebi kendi genisliginin solunda kalir; tek basina yazildiginda hafifce saga alinir
	float nudge = text == "1" ? font.getSize() * 0.08f : 0.0f;
	drawLabel(font, text, centerx - font.getStringWidth(text) * 0.5f + nudge, centery + font.getStringHeight("H") * 0.5f - 1.0f, r, g, b);
}

void Hud::drawTile(const gRect& rect, const std::string& label, const std::string& value, bool good) {
	renderer->setColor(242, 230, 210);
	gDrawRoundedRectangle(rect.left(), rect.top(), rect.getWidth(), rect.getHeight(), 10, true);
	float centerx = rect.left() + rect.getWidth() * 0.5f;
	drawCenteredIn(root->font, fitText(root->font, label, rect.getWidth() - 12), centerx, rect.top() + 18, 140, 104, 72);
	gFont& valuefont = root->fontbig.getStringWidth(value) <= rect.getWidth() - 12 ? root->fontbig : root->fontbold;
	drawCenteredIn(valuefont, fitText(valuefont, value, rect.getWidth() - 12), centerx, rect.top() + 42, good ? 74 : 200, good ? 52 : 60, good ? 34 : 50);
}

void Hud::drawTiles(float x, float y, float width, const std::vector<std::string>& labels, const std::vector<std::string>& values) {
	const float gap = 10.0f;
	float tilewidth = (width - gap * (labels.size() - 1)) / labels.size();
	for(int i = 0; i < (int)labels.size(); i++) drawTile(makeRect(x + i * (tilewidth + gap), y, tilewidth, tileheight), labels[i], values[i]);
}

float Hud::drawChip(const std::string& text, float x, float y, int r, int g, int b, bool alignright) {
	float width = root->fontbold.getStringWidth(text) + 28;
	if(alignright) x -= width;
	renderer->setColor(r, g, b);
	gDrawRoundedRectangle(x, y - 19, width, 28, 14, true);
	drawCenteredIn(root->fontbold, text, x + width * 0.5f, y - 5, 255, 250, 240);
	return width;
}

float Hud::drawKeycap(const std::string& key, float x, float y) {
	float width = std::max(28.0f, root->fontbold.getStringWidth(key) + 18);
	renderer->setColor(186, 150, 108);
	gDrawRoundedRectangle(x, y - 18, width, 26, 7, true);
	renderer->setColor(255, 250, 240);
	gDrawRoundedRectangle(x, y - 20, width, 26, 7, true);
	renderer->setColor(196, 160, 116);
	gDrawRoundedRectangle(x, y - 20, width, 26, 7, false);
	drawCenteredIn(root->fontbold, key, x + width * 0.5f, y - 7, 86, 60, 38);
	return width;
}

float Hud::getRichWidth(gFont& font, const std::string& text) {
	return drawRichText(font, text, 0.0f, 0.0f, false);
}

float Hud::drawRichText(gFont& font, const std::string& text, float x, float y, bool visible, int r, int g, int b) {
	// [Tus] bicimindeki parcalar tus kapagi olarak cizilir, gerisi duz yazi
	float start = x;
	size_t position = 0;
	while(position < text.size()) {
		size_t open = text.find('[', position);
		std::string plain = text.substr(position, open == std::string::npos ? std::string::npos : open - position);
		if(!plain.empty()) {
			if(visible) drawLabel(font, plain, x, y, r, g, b);
			x += font.getStringWidth(plain);
		}
		if(open == std::string::npos) break;
		size_t close = text.find(']', open);
		if(close == std::string::npos) break;
		std::string key = text.substr(open + 1, close - open - 1);
		float width = std::max(28.0f, root->fontbold.getStringWidth(key) + 18);
		if(visible) drawKeycap(key, x + 2, y);
		x += width + 4;
		position = close + 1;
	}
	return x - start;
}

void Hud::drawRow(gFont& font, const std::vector<std::string>& cells, const std::vector<float>& weights, float x, float width, float y, int r, int g, int b) {
	// Ilk hucre sola, digerleri kendi sutununun ortasina hizalanir
	float total = 0.0f;
	for(float weight : weights) total += weight;
	for(int i = 0; i < (int)cells.size() && i < (int)weights.size(); i++) {
		float cellwidth = width * weights[i] / total;
		std::string text = fitText(font, cells[i], cellwidth - 8);
		if(i == 0) drawLabel(font, text, x, y, r, g, b);
		else drawCentered(font, text, x + cellwidth * 0.5f, y, r, g, b);
		x += cellwidth;
	}
}

void Hud::drawHeading(const std::string& text, float x, float y) {
	drawLabel(root->fontbold, text, x, y, 196, 112, 52);
}

void Hud::drawTitlePanel(const std::string& subtitle) {
	gRect rect = getTitleRect();
	drawPanel(rect);
	drawLabel(root->fonttitle, root->localizeWord("app_title"), rect.left() + 20, rect.top() + 34);
	drawLabel(root->font, fitText(root->font, subtitle, rect.getWidth() - 40), rect.left() + 20, rect.top() + 58, 140, 104, 72);
}

void Hud::drawMenuPanel(const std::string& title, float top, float bottom, float width) {
	int screenwidth = renderer->getWidth();
	int screenheight = renderer->getHeight();
	drawPanel(makeRect((screenwidth - width) * 0.5f, screenheight * top, width, screenheight * (bottom - top)));
	drawCentered(root->fonttitle, title, screenwidth * 0.5f, screenheight * top + 44);
}

void Hud::drawStatusBar(const std::string& text) {
	// "Tus: aciklama" parcalari tus kapagi + yazi olarak ortalanir
	gRect rect = getStatusRect();
	drawPanel(rect);
	std::vector<std::string> parts = gSplitString(text, "   ");
	std::string rich;
	for(const std::string& part : parts) {
		size_t colon = part.find(": ");
		if(part.empty()) continue;
		if(!rich.empty()) rich += "      ";
		rich += colon == std::string::npos ? part : "[" + part.substr(0, colon) + "] " + part.substr(colon + 2);
	}
	float width = getRichWidth(root->font, rich);
	drawRichText(root->font, rich, rect.left() + (rect.getWidth() - width) * 0.5f, rect.top() + 25, true, 96, 70, 46);
}

void Hud::drawDim() {
	renderer->setColor(0, 0, 0, 120);
	gDrawRectangle(0, 0, renderer->getWidth(), renderer->getHeight(), true);
}

void Hud::drawMessage() {
	if(messagetimer <= 0.0f || message.empty()) return;
	float alpha = std::min(messagetimer, 1.0f);
	float slide = std::max(0.0f, (3.5f - messagetimer) < 0.2f ? 1.0f - (3.5f - messagetimer) / 0.2f : 0.0f);
	float width = root->fontbold.getStringWidth(message) + 48;
	gRect rect = makeRect((renderer->getWidth() - width) * 0.5f, 22.0f - slide * 20.0f, width, 40);
	renderer->setColor(74, 52, 34, (int)(225 * alpha));
	gDrawRoundedRectangle(rect.left(), rect.top(), rect.getWidth(), rect.getHeight(), 20, true);
	renderer->setColor(255, 244, 226, (int)(255 * alpha));
	root->fontbold.drawText(message, rect.left() + 24 - getTextOffset(root->fontbold), rect.top() + 26);
}

void Hud::setMessage(const std::string& text) {
	message = text;
	messagetimer = 3.5f;
}

void Hud::drawHelp(const std::string& prefix, int linenum) {
	// Her satir "tus::aciklama" biciminde; tuslar solda kapak olarak hizalanir
	std::vector<std::string> keys, texts;
	float keywidth = 0.0f;
	float textwidth = 0.0f;
	for(int i = 1; i <= linenum; i++) {
		std::string line = root->localizeWord(prefix + "_" + gToStr(i));
		size_t split = line.find("::");
		keys.push_back(split == std::string::npos ? "" : line.substr(0, split));
		texts.push_back(split == std::string::npos ? line : line.substr(split + 2));
		keywidth = std::max(keywidth, getRichWidth(root->font, keys.back()));
		textwidth = std::max(textwidth, getRichWidth(root->fontlarge, texts.back()));
	}
	float width = std::max(420.0f, 48.0f + keywidth + 24.0f + textwidth);
	float height = 92.0f + linenum * 34.0f;
	gRect rect = makeRect((renderer->getWidth() - width) * 0.5f, (renderer->getHeight() - height) * 0.5f, width, height);
	root->effects.drawSpotlight(rect, 0.5f);
	drawPanel(rect);
	float y = rect.top() + 40;
	drawLabel(root->fonttitle, root->localizeWord("help_title"), rect.left() + 24, y);
	std::string close = root->localizeWord("help_close");
	drawRichText(root->font, close, rect.right() - 24 - getRichWidth(root->font, close), y - 2, true, 150, 120, 90);
	y += 44;
	for(int i = 0; i < linenum; i++) {
		if(i % 2 == 0) {
			renderer->setColor(245, 236, 220);
			gDrawRoundedRectangle(rect.left() + 12, y - 23, rect.getWidth() - 24, 34, 8, true);
		}
		drawRichText(root->font, keys[i], rect.left() + 24 + keywidth - getRichWidth(root->font, keys[i]), y, true);
		drawRichText(root->fontlarge, texts[i], rect.left() + 24 + keywidth + 24, y);
		y += 34;
	}
}

void Hud::drawVignette() {
	root->effects.drawVignette();
}

void Hud::drawFadeIn() {
	root->effects.drawFade(1.0f - std::min(age / 0.35f, 1.0f));
}

gRect Hud::getTitleRect() {
	return makeRect(16.0f, 16.0f, 380.0f, 74.0f);
}

gRect Hud::getStatusRect() {
	return makeRect(16.0f, renderer->getHeight() - 54.0f, renderer->getWidth() - 32.0f, 40.0f);
}

gRect Hud::getInfoRect(float height) {
	return makeRect(renderer->getWidth() - 16.0f - 440.0f, 16.0f, 440.0f, height);
}

gRect Hud::getColumnRect(float top, int count, float columnwidth, int buttonwidth) {
	// layoutColumn ile dizilen dugmelerin cevresini kapsayan dikdortgen (paneller icin)
	float line = renderer->getHeight() * buttonline;
	float centerx = renderer->getWidth() * columnwidth * 0.5f;
	float first = renderer->getHeight() * top + (line - buttonheight) * 0.5f;
	const float padding = 14.0f;
	return makeRect(centerx - buttonwidth * 0.5f - padding, first - padding, buttonwidth + padding * 2, (count - 1) * line + buttonheight + padding * 2);
}

gRect Hud::makeRect(float x, float y, float w, float h) {
	return gRect(x, y, x + w, y + h);
}

std::string Hud::fitText(gFont& font, const std::string& text, float width) {
	if(font.getStringWidth(text) <= width) return text;
	std::string fitted = text;
	while(!fitted.empty() && font.getStringWidth(fitted + "...") > width) {
		// Son UTF-8 karakteri butun olarak sil (Turkce harfler iki bayttir)
		size_t last = fitted.size() - 1;
		while(last > 0 && ((unsigned char)fitted[last] & 0xC0) == 0x80) last--;
		fitted.erase(last);
	}
	return fitted + "...";
}

std::string Hud::formatFloat(float value, int decimals) {
	char buffer[32];
	std::snprintf(buffer, sizeof(buffer), "%.*f", decimals, value);
	return buffer;
}

void Hud::showSizer(gGUIFrame& frame, gGUISizer& sizer) {
	frame.setSizer(&sizer);
	sizer.enableBackgroundFill(false);
}

void Hud::layoutColumn(gGUIFrame& frame, gGUISizer& sizer, const std::vector<Button*>& buttons, float top, float columnwidth, int buttonwidth) {
	showSizer(frame, sizer);
	sizer.setSize(buttons.size() + 2, 2);
	std::vector<float> lines(buttons.size() + 2, buttonline);
	lines.front() = top;
	lines.back() = 1.0f - top - buttons.size() * buttonline;
	float columns[2] = {columnwidth, 1.0f - columnwidth};
	sizer.setLineProportions(lines.data());
	sizer.setColumnProportions(columns);
	for(int i = 0; i < (int)buttons.size(); i++) {
		buttons[i]->setSize(buttonwidth, buttonheight);
		buttons[i]->setContentCentered(true);
		sizer.setControl(i + 1, 0, buttons[i]);
	}
}

void Hud::layoutRow(gGUIFrame& frame, gGUISizer& sizer, const std::vector<Button*>& buttons, float top, int buttonwidth) {
	showSizer(frame, sizer);
	sizer.setSize(3, buttons.size() + 2);
	float lines[3] = {top, buttonline, 1.0f - top - buttonline};
	float buttoncolumn = 1.0f / (buttons.size() + 1);
	std::vector<float> columns(buttons.size() + 2, buttoncolumn);
	columns.front() = buttoncolumn * 0.5f;
	columns.back() = buttoncolumn * 0.5f;
	sizer.setLineProportions(lines);
	sizer.setColumnProportions(columns.data());
	for(int i = 0; i < (int)buttons.size(); i++) {
		buttons[i]->setSize(buttonwidth, buttonheight - 2);
		buttons[i]->setContentCentered(true);
		sizer.setControl(1, i + 1, buttons[i]);
	}
}
