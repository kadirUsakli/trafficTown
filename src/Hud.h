/*
 * Hud.h
 *
 *  Created on: Nov 13, 2026
 *      Author: Semih Arda Pirlioğlu
 */

#ifndef HUD_H_
#define HUD_H_

#include "gApp.h"
#include "gRect.h"
#include "gGUIFrame.h"
#include "gGUISizer.h"
#include "Button.h"
#include <string>
#include <vector>

class Hud {
public:
	Hud(gApp* root);
	virtual ~Hud();

	void update(float deltatime);

	void drawPanel(const gRect& rect);
	void drawLabel(gFont& font, const std::string& text, float x, float y, int r = 74, int g = 52, int b = 34);
	void drawCentered(gFont& font, const std::string& text, float centerx, float y, int r = 74, int g = 52, int b = 34);
	void drawCenteredIn(gFont& font, const std::string& text, float centerx, float centery, int r = 74, int g = 52, int b = 34);
	float drawKeycap(const std::string& key, float x, float y);
	float drawRichText(gFont& font, const std::string& text, float x, float y, bool visible = true, int r = 74, int g = 52, int b = 34);
	float getRichWidth(gFont& font, const std::string& text);
	void drawRow(gFont& font, const std::vector<std::string>& cells, const std::vector<float>& weights, float x, float width, float y, int r = 74, int g = 52, int b = 34);
	void drawHeading(const std::string& text, float x, float y);
	void drawTitlePanel(const std::string& subtitle);
	void drawMenuPanel(const std::string& title, float top, float bottom, float width = 420.0f);
	void drawStatusBar(const std::string& text);
	void drawDim();
	void drawMessage();
	void setMessage(const std::string& text);
	void drawHelp(const std::string& prefix, int linenum);
	void drawTile(const gRect& rect, const std::string& label, const std::string& value, bool good = true);
	float drawChip(const std::string& text, float x, float y, int r, int g, int b, bool alignright = false);
	void drawTiles(float x, float y, float width, const std::vector<std::string>& labels, const std::vector<std::string>& values);
	void drawVignette();
	void drawFadeIn();

	gRect getTitleRect();
	gRect getStatusRect();
	gRect getInfoRect(float height);

	static const float tileheight;

	static gRect makeRect(float x, float y, float w, float h);
	static gRect getColumnRect(float top, int count, float columnwidth, int buttonwidth);
	static std::string formatFloat(float value, int decimals);
	static std::string fitText(gFont& font, const std::string& text, float width);
	static float getTextOffset(gFont& font);
	static void showSizer(gGUIFrame& frame, gGUISizer& sizer);
	static void layoutColumn(gGUIFrame& frame, gGUISizer& sizer, const std::vector<Button*>& buttons, float top, float columnwidth, int buttonwidth);
	static void layoutRow(gGUIFrame& frame, gGUISizer& sizer, const std::vector<Button*>& buttons, float top, int buttonwidth);

private:
	gApp* root;
	std::string message;
	float messagetimer;
	float age;
};

#endif /* HUD_H_ */
