/*
 * ScreenEffects.h
 *
 *  Created on: Dec 15, 2026
 *      Author: Hasan Cem Eren
 */

#ifndef SCREENEFFECTS_H_
#define SCREENEFFECTS_H_

#include "gShader.h"
#include "gRect.h"
#include "gFbo.h"
#include <string>

// Ekranin tamamina cizilen tek bir shader: kenar karartmasi (vinyet),
// rehberde vurgulanan alani acik birakip etrafini karartan spot isigi,
// spotun cevresinde nabiz gibi atan parlama ve ekran gecislerindeki yumusak belirme.
class ScreenEffects {
public:
	ScreenEffects();
	virtual ~ScreenEffects();

	void setup();
	void update(float deltatime);

	void drawVignette();
	void drawSpotlight(const gRect& rect, float dim);
	void drawDim(float dim);
	void drawFade(float fade);
	void beginScene();
	void endScene();
	void drawAmbient(float opacity);

private:
	void drawOverlay(const gRect& rect, float dim, float glow, float vignette, float fade);
	std::string getVertSrc();
	std::string getFragSrc();
	std::string getHeader();
	std::string getSceneSrc();
	std::string getAmbientSrc();
	void drawQuad();

	gShader shader;
	gShader sceneshader;
	gShader ambientshader;
	gFbo scenefbo;
	int fbowidth, fboheight;
	bool scenebound;
	bool loaded;
	float time;
};

#endif /* SCREENEFFECTS_H_ */
