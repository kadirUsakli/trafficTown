/*
 * Button.cpp
 *
 *  Created on: Dec 15, 2026
 *      Author: Hasan Cem Eren
 */

#include "Button.h"
#include "gRenderObject.h"
#include "Hud.h"
#include <chrono>
#include <cmath>

gFont* Button::font = nullptr;

static const int stylecolors[3][3] = {{255, 248, 236}, {214, 122, 58}, {247, 205, 120}};
static const int textcolors[3][3] = {{86, 60, 38}, {255, 250, 242}, {86, 52, 20}};

Button::Button() {
	style = STYLE_NORMAL;
	pulse = false;
}

void Button::setPulse(bool pulse) {
	this->pulse = pulse;
}

Button::~Button() {
}

void Button::setFont(gFont* font) {
	Button::font = font;
}

void Button::setStyle(int style) {
	this->style = style;
}

void Button::draw() {
	gColor oldcolor = *renderer->getColor();
	float x = getButtonDrawLeft();
	float y = getButtonDrawTop() + (ispressed ? 2 : 0);
	float w = buttonw;
	float h = buttonh;
	if(pulse) {
		// Rehberin gosterdigi dugme: nefes alir gibi buyuyup kuculur ve parlar
		float time = std::chrono::duration<float>(std::chrono::steady_clock::now().time_since_epoch()).count();
		float wave = 0.5f + 0.5f * std::sin(time * 6.0f);
		float grow = 1.0f + 0.08f * wave;
		x -= w * (grow - 1.0f) * 0.5f;
		y -= h * (grow - 1.0f) * 0.5f;
		w *= grow;
		h *= grow;
		for(int ring = 3; ring >= 1; ring--) {
			renderer->setColor(247, 170, 60, (int)(50 * wave / ring + 20));
			gDrawRoundedRectangle(x - ring * 4, y - ring * 4, w + ring * 8, h + ring * 8, 12 + ring * 4, true);
		}
	}
	const int* fill = stylecolors[pulse ? STYLE_SELECTED : style];
	float light = isdisabled ? 0.0f : (ispressed ? -0.08f : (ishover ? 0.06f : 0.0f));
	int r = std::min(255, (int)(fill[0] * (1.0f + light)));
	int g = std::min(255, (int)(fill[1] * (1.0f + light)));
	int b = std::min(255, (int)(fill[2] * (1.0f + light)));
	if(isdisabled) r = g = b = 214;
	if(!ispressed) {
		renderer->setColor(120, 88, 56, 70);
		gDrawRoundedRectangle(x + 1, y + 3, w, h, 12, true);
	}
	renderer->setColor(r, g, b);
	gDrawRoundedRectangle(x, y, w, h, 12, true);
	if(style == STYLE_NORMAL || isdisabled) {
		renderer->setColor(206, 172, 128);
		gDrawRoundedRectangle(x, y, w, h, 12, false);
	}
	if(ishover && !isdisabled) {
		renderer->setColor(214, 122, 58);
		gDrawRoundedRectangle(x + 1, y + 1, w - 2, h - 2, 11, false);
	}
	gFont* textfont = font ? font : getFont();
	const int* text = textcolors[style];
	if(isdisabled) renderer->setColor(150, 140, 130);
	else renderer->setColor(text[0], text[1], text[2]);
	float textwidth = textfont->getStringWidth(title);
	float textheight = textfont->getStringHeight("H");
	textfont->drawText(title, x + (w - textwidth) * 0.5f - Hud::getTextOffset(*textfont), y + (h + textheight) * 0.5f - 1.0f);
	renderer->setColor(oldcolor);
}
