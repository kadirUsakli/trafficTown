/*
 * ScreenEffects.cpp
 *
 *  Created on: Dec 15, 2026
 *      Author: Hasan Cem Eren
 */

#include "ScreenEffects.h"
#include "gRenderObject.h"

ScreenEffects::ScreenEffects() {
	loaded = false;
	time = 0.0f;
	fbowidth = 0;
	fboheight = 0;
	scenebound = false;
}

ScreenEffects::~ScreenEffects() {
}

void ScreenEffects::setup() {
	shader.loadProgram(getVertSrc(), getFragSrc());
	sceneshader.loadProgram(getVertSrc(), getHeader() + getSceneSrc());
	ambientshader.loadProgram(getVertSrc(), getHeader() + getAmbientSrc());
	loaded = true;
}

void ScreenEffects::drawQuad() {
	renderer->bindQuadVAO();
	renderer->drawFullscreenQuad();
	renderer->unbindVAO();
}

void ScreenEffects::beginScene() {
	// Sahne once ekran boyutundaki bir gFbo'ya cizilir, endScene() onu sonradan isleyerek ekrana basar
	if(!loaded) return;
	int width = renderer->getWidth();
	int height = renderer->getHeight();
	if(width != fbowidth || height != fboheight) {
		scenefbo.allocate(width, height, false);
		fbowidth = width;
		fboheight = height;
	}
	scenefbo.bind();
	renderer->clearScreen(true, true);
	scenebound = true;
}

void ScreenEffects::endScene() {
	if(!scenebound) return;
	scenebound = false;
	scenefbo.unbind();
	renderer->disableDepthTest();
	sceneshader.use();
	sceneshader.setInt("screenTexture", 0);
	sceneshader.setVec2("screensize", fbowidth, fboheight);
	sceneshader.setFloat("time", time);
	renderer->activateTexture(0);
	scenefbo.getTexture().bind();
	drawQuad();
	scenefbo.getTexture().unbind();
}

void ScreenEffects::drawAmbient(float opacity) {
	if(!loaded) return;
	bool blending = renderer->isAlphaBlendingEnabled();
	if(!blending) renderer->enableAlphaBlending();
	ambientshader.use();
	ambientshader.setVec2("screensize", renderer->getWidth(), renderer->getHeight());
	ambientshader.setFloat("time", time);
	ambientshader.setFloat("opacity", opacity);
	drawQuad();
	if(!blending) renderer->disableAlphaBlending();
}

void ScreenEffects::update(float deltatime) {
	time += deltatime;
}

void ScreenEffects::drawVignette() {
	drawOverlay(gRect(), 0.0f, 0.0f, 1.0f, 0.0f);
}

void ScreenEffects::drawSpotlight(const gRect& rect, float dim) {
	drawOverlay(rect, dim, 1.0f, 0.0f, 0.0f);
}

void ScreenEffects::drawDim(float dim) {
	drawOverlay(gRect(), dim, 0.0f, 0.0f, 0.0f);
}

void ScreenEffects::drawFade(float fade) {
	if(fade <= 0.0f) return;
	drawOverlay(gRect(), 0.0f, 0.0f, 0.0f, fade);
}

void ScreenEffects::drawOverlay(const gRect& rect, float dim, float glow, float vignette, float fade) {
	if(!loaded) return;
	bool blending = renderer->isAlphaBlendingEnabled();
	if(!blending) renderer->enableAlphaBlending();
	shader.use();
	shader.setVec2("screensize", renderer->getWidth(), renderer->getHeight());
	shader.setVec4("spot", rect.left(), rect.top(), rect.getWidth(), rect.getHeight());
	shader.setFloat("time", time);
	shader.setFloat("dim", dim);
	shader.setFloat("glow", glow);
	shader.setFloat("vignette", vignette);
	shader.setFloat("fade", fade);
	drawQuad();
	if(!blending) renderer->disableAlphaBlending();
}

std::string ScreenEffects::getVertSrc() {
	return
		"#if VULKAN\n"
		"#version 450\n"
		"#endif\n"
		"#if GLES\n"
		"#version 300 es\n"
		"precision highp float;\n"
		"#endif\n"
		"#if GLCORE\n"
		"#version 330 core\n"
		"#endif\n"
		"layout (location = 0) in vec2 aPos;\n"
		"layout (location = 1) in vec2 aTexCoords;\n"
		"#if VULKAN\n"
		"layout (location = 0) out vec2 TexCoords;\n"
		"#else\n"
		"out vec2 TexCoords;\n"
		"#endif\n"
		"void main() {\n"
		"	gl_Position = vec4(aPos.x, aPos.y, 0.0, 1.0);\n"
		"	TexCoords = aTexCoords;\n"
		"}\n";
}

std::string ScreenEffects::getFragSrc() {
	return
		"#if VULKAN\n"
		"#version 450\n"
		"#endif\n"
		"#if GLES\n"
		"#version 300 es\n"
		"precision highp float;\n"
		"#endif\n"
		"#if GLCORE\n"
		"#version 330 core\n"
		"#endif\n"
		"#if VULKAN\n"
		"layout (location = 0) out vec4 FragColor;\n"
		"layout (location = 0) in vec2 TexCoords;\n"
		"#else\n"
		"out vec4 FragColor;\n"
		"in vec2 TexCoords;\n"
		"#endif\n"
		"uniform vec2 screensize;\n"
		"uniform vec4 spot;\n"
		"uniform float time;\n"
		"uniform float dim;\n"
		"uniform float glow;\n"
		"uniform float vignette;\n"
		"uniform float fade;\n"
		// Yuvarlak koseli dikdortgene isaretli uzaklik: icerde negatif, disarda pozitif
		"float boxDistance(vec2 point, vec2 center, vec2 halfsize, float radius) {\n"
		"	vec2 q = abs(point - center) - halfsize + radius;\n"
		"	return length(max(q, 0.0)) + min(max(q.x, q.y), 0.0) - radius;\n"
		"}\n"
		"void main() {\n"
		"	vec2 pixel = vec2(TexCoords.x, 1.0 - TexCoords.y) * screensize;\n"
		"	vec2 centered = (TexCoords - 0.5) * vec2(screensize.x / screensize.y, 1.0);\n"
		"	vec3 shade = vec3(0.16, 0.10, 0.05);\n"
		"	float alpha = smoothstep(0.45, 1.05, length(centered)) * 0.55 * vignette;\n"
		"	vec3 color = shade;\n"
		"	if(spot.z > 0.0) {\n"
		"		float distance = boxDistance(pixel, spot.xy + spot.zw * 0.5, spot.zw * 0.5 + 10.0, 16.0);\n"
		"		alpha = max(alpha, smoothstep(0.0, 18.0, distance) * dim);\n"
		"		float pulse = 0.55 + 0.45 * sin(time * 4.0);\n"
		"		float ring = exp(-abs(distance) / (5.0 + 5.0 * pulse)) * glow * (0.5 + 0.5 * pulse);\n"
		"		float sweep = pow(max(0.0, sin((pixel.x + pixel.y) * 0.012 - time * 2.5)), 24.0) * step(abs(distance), 3.0) * glow;\n"
		"		ring = clamp(ring + sweep, 0.0, 1.0);\n"
		"		color = mix(color, vec3(1.0, 0.80, 0.32), ring / max(alpha + ring, 0.001));\n"
		"		alpha = max(alpha, ring);\n"
		"	} else {\n"
		"		alpha = max(alpha, dim);\n"
		"	}\n"
		"	vec4 result = vec4(color, alpha);\n"
		"	FragColor = mix(result, vec4(0.94, 0.91, 0.85, 1.0), clamp(fade, 0.0, 1.0));\n"
		"}\n";
}

std::string ScreenEffects::getHeader() {
	return
		"#if VULKAN\n"
		"#version 450\n"
		"#endif\n"
		"#if GLES\n"
		"#version 300 es\n"
		"precision highp float;\n"
		"#endif\n"
		"#if GLCORE\n"
		"#version 330 core\n"
		"#endif\n"
		"#if VULKAN\n"
		"layout (location = 0) out vec4 FragColor;\n"
		"layout (location = 0) in vec2 TexCoords;\n"
		"#else\n"
		"out vec4 FragColor;\n"
		"in vec2 TexCoords;\n"
		"#endif\n"
		"uniform vec2 screensize;\n"
		"uniform float time;\n"
		"float hash(vec2 p) { return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453); }\n"
		"float noise(vec2 p) {\n"
		"	vec2 i = floor(p); vec2 f = fract(p); vec2 u = f * f * (3.0 - 2.0 * f);\n"
		"	return mix(mix(hash(i), hash(i + vec2(1.0, 0.0)), u.x), mix(hash(i + vec2(0.0, 1.0)), hash(i + vec2(1.0, 1.0)), u.x), u.y);\n"
		"}\n"
		"float fbm(vec2 p) { float v = 0.0; float a = 0.5; for(int i = 0; i < 5; i++) { v += a * noise(p); p *= 2.03; a *= 0.5; } return v; }\n";
}

std::string ScreenEffects::getSceneSrc() {
	// Minyatur (tilt-shift) alan derinligi + kenar yumusatma + isima + renk ayari + film greni
	return
		"uniform sampler2D screenTexture;\n"
		"vec3 sampleColor(vec2 uv) { return texture(screenTexture, uv).rgb; }\n"
		"float luma(vec3 c) { return dot(c, vec3(0.299, 0.587, 0.114)); }\n"
		"void main() {\n"
		"	vec2 uv = TexCoords;\n"
		"	vec2 texel = 1.0 / screensize;\n"
		// Kenar yumusatma: komsu parlakliklara gore kenar boyunca ortalama (FXAA benzeri)
		"	vec3 center = sampleColor(uv);\n"
		"	float ln = luma(sampleColor(uv + vec2(0.0, texel.y)));\n"
		"	float ls = luma(sampleColor(uv - vec2(0.0, texel.y)));\n"
		"	float le = luma(sampleColor(uv + vec2(texel.x, 0.0)));\n"
		"	float lw = luma(sampleColor(uv - vec2(texel.x, 0.0)));\n"
		"	float lc = luma(center);\n"
		"	float range = max(max(max(ln, ls), max(le, lw)), lc) - min(min(min(ln, ls), min(le, lw)), lc);\n"
		"	vec3 color = center;\n"
		"	if(range > 0.06) {\n"
		"		vec2 dir = normalize(vec2(-((ln + ls) - (le + lw)), (le + lw) - (ln + ls)) + 1e-4) * texel;\n"
		"		color = 0.5 * (sampleColor(uv + dir * 0.6) + sampleColor(uv - dir * 0.6)) * 0.6 + center * 0.4;\n"
		"	}\n"
		// Tilt-shift: ekranin ortasindaki serit net, ust ve alt kenarlara dogru giderek bulaniklasir
		"	float focus = smoothstep(0.18, 0.48, abs(uv.y - 0.5));\n"
		"	float radius = focus * 4.5;\n"
		"	if(radius > 0.05) {\n"
		"		vec3 sum = color; float weight = 1.0;\n"
		"		for(int i = 0; i < 16; i++) {\n"
		"			float angle = float(i) * 2.39996;\n"
		"			float r = sqrt(float(i) + 0.5) / 4.0;\n"
		"			vec2 offset = vec2(cos(angle), sin(angle)) * r * radius * texel * 2.2;\n"
		"			sum += sampleColor(uv + offset); weight += 1.0;\n"
		"		}\n"
		"		color = sum / weight;\n"
		"	}\n"
		// Isima: parlak alanlar etrafa hafifce tasar
		"	vec3 glow = vec3(0.0);\n"
		"	for(int i = 0; i < 8; i++) {\n"
		"		float angle = float(i) * 0.785398;\n"
		"		vec3 s = sampleColor(uv + vec2(cos(angle), sin(angle)) * texel * 7.0);\n"
		"		glow += max(s - 0.78, 0.0);\n"
		"	}\n"
		"	color += glow * 0.18;\n"
		// Renk ayari: hafif sicak ton, doygunluk ve yumusak kontrast
		"	float l = luma(color);\n"
		"	color = mix(vec3(l), color, 1.12);\n"
		"	color *= vec3(1.03, 1.0, 0.96);\n"
		"	color = mix(color, color * color * (3.0 - 2.0 * color), 0.25);\n"
		"	color += (hash(uv * screensize + fract(time) * 91.0) - 0.5) * 0.018;\n"
		"	FragColor = vec4(clamp(color, 0.0, 1.0), 1.0);\n"
		"}\n";
}

std::string ScreenEffects::getAmbientSrc() {
	// Canli arka plan: yavas akan sicak renk gecisi, yumusak isik huzmesi ve
	// trafik isigi renklerinde suzulen bulanik isik toplari (bokeh)
	return
		"uniform float opacity;\n"
		"void main() {\n"
		"	vec2 uv = TexCoords;\n"
		"	float aspect = screensize.x / screensize.y;\n"
		"	vec2 p = (uv - 0.5) * vec2(aspect, 1.0);\n"
		"	float drift = fbm(p * 0.9 + vec2(time * 0.03, time * 0.02));\n"
		"	vec3 top = vec3(0.985, 0.955, 0.905);\n"
		"	vec3 bottom = vec3(0.960, 0.875, 0.770);\n"
		"	vec3 color = mix(bottom, top, smoothstep(-0.1, 1.1, uv.y + (drift - 0.5) * 0.25));\n"
		"	vec3 lights[3] = vec3[3](vec3(0.94, 0.42, 0.34), vec3(0.98, 0.78, 0.36), vec3(0.42, 0.78, 0.50));\n"
		"	for(int i = 0; i < 7; i++) {\n"
		"		float fi = float(i);\n"
		"		vec2 center = vec2(sin(time * (0.05 + fi * 0.011) + fi * 2.4) * aspect * 0.42, cos(time * (0.04 + fi * 0.009) + fi * 1.7) * 0.40);\n"
		"		float size = 0.10 + 0.07 * fract(fi * 0.618);\n"
		"		float d = length(p - center) / size;\n"
		"		float orb = exp(-d * d * 1.6) * 0.20 + smoothstep(1.0, 0.92, d) * smoothstep(0.0, 0.9, d) * 0.04;\n"
		"		color = mix(color, lights[i - (i / 3) * 3], orb);\n"
		"	}\n"
		"	float band = exp(-pow((uv.x + uv.y * 0.6 - fract(time * 0.04) * 2.4 + 0.4) * 3.0, 2.0)) * 0.05;\n"
		"	color += vec3(1.0, 0.95, 0.85) * band;\n"
		"	color *= 1.0 - 0.28 * pow(length((uv - 0.5) * vec2(1.0, 1.2)) * 1.3, 2.4);\n"
		"	color += (hash(floor(uv * screensize) + floor(time * 24.0)) - 0.5) * 0.010;\n"
		"	FragColor = vec4(color, opacity);\n"
		"}\n";
}
