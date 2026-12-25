/*
 * Tutorial.h
 *
 *  Created on: Dec 15, 2026
 *      Author: Hasan Cem Eren
 */

#ifndef TUTORIAL_H_
#define TUTORIAL_H_

#include "gRect.h"
#include <string>
#include <vector>

class gApp;
class Hud;
class gFont;

// Ilk acilista baslayan, oyunlardaki gibi yaparak ogreten rehber.
// Her adimda en fazla uc gorev vardir; ekranlar yapilan isi notify() ile bildirir,
// gorev isaretlenir ve kucuk bir kutlama efekti oynar. Gorevsiz adimlar "Ileri" ile gecilir.
class Tutorial {
public:
	enum {
		SCREEN_MENU,
		SCREEN_EDITOR,
		SCREEN_SIMULATION,
		SCREEN_COMPARE,
		SCREEN_ANY
	};

	enum {
		EVENT_NONE,
		EVENT_DEMO_OPENED,
		EVENT_CAMERA_PAN,
		EVENT_CAMERA_ZOOM,
		EVENT_CAMERA_ROTATE,
		EVENT_HELP_OPENED,
		EVENT_ROAD_DRAWN,
		EVENT_ROAD_ERASED,
		EVENT_SIGNAL_ADDED,
		EVENT_ONEWAY,
		EVENT_ENDPOINT,
		EVENT_SCALE_SET,
		EVENT_QLEARNING_SELECTED,
		EVENT_SIMULATION_STARTED,
		EVENT_PAUSED,
		EVENT_SPEED_CHANGED,
		EVENT_REWOUND,
		EVENT_HEATMAP,
		EVENT_SIMULATION_FINISHED,
		EVENT_COMPARISON_OPENED
	};

	enum {
		AREA_NONE,
		AREA_MENU,
		AREA_TOOLBAR,
		AREA_INFO,
		AREA_SIGNALS,
		AREA_PLAYBACK,
		AREA_RESULTS,
		AREA_TABLE,
		AREA_NUM
	};

	// Rehberin o an buyuyup kuculerek gosterdigi dugme
	enum {
		TARGET_NONE,
		TARGET_TOOL_ROAD,
		TARGET_TOOL_SIGNAL,
		TARGET_TOOL_ONEWAY,
		TARGET_TOOL_ENDPOINT,
		TARGET_TOOL_ERASE,
		TARGET_TOOL_SCALE,
		TARGET_DEMOS,
		TARGET_PAUSE,
		TARGET_FASTER,
		TARGET_REWIND,
		TARGET_FINISH
	};

	enum {
		DOCK_BOTTOM,
		DOCK_LEFT,
		DOCK_RIGHT
	};

	Tutorial();
	virtual ~Tutorial();

	void setup(gApp* root);
	void update(float deltatime);
	void start();
	void stop();
	bool isActive() const;

	void notify(int event);
	void setArea(int area, const gRect& rect);
	void draw(Hud& hud, int screen);
	bool mousePressed(int x, int y);
	bool keyPressed(int key, int screen);
	int getTarget(int screen) const;

private:
	static const int maxtasks = 3;

	struct Step {
		const char* key;
		int screen;
		int area;
		int dock;
		bool restore;
		int events[maxtasks];
		int targets[maxtasks];
	};

	struct Particle {
		float x, y, vx, vy, life, size;
		int r, g, b;
	};

	void enterStep(int step);
	void next();
	void previous();
	void burst(float x, float y, int count);
	int getTaskNum() const;
	bool isInfoStep() const;
	void progressDraw(float x, float y, float width);
	void taskDraw(Hud& hud, int task, float x, float y);
	void pointerDraw(const gRect& area);
	void buttonDraw(Hud& hud, const gRect& rect, const std::string& text, bool primary);
	void particlesDraw();
	gRect getNextRect();
	gRect getSkipRect();
	std::vector<std::string> wrapText(gFont& font, const std::string& text, float width);

	static const Step steps[];
	static const int stepnum;

	gApp* root;
	gRect areas[AREA_NUM];
	gRect panelrect;
	bool active;
	int current;
	bool done[maxtasks];
	float tasktimer[maxtasks];
	float taskx[maxtasks], tasky[maxtasks];
	float steptimer;
	float completetimer;
	float time;
	std::string snapshot;
	std::vector<Particle> particles;
	std::vector<int> pending;
};

#endif /* TUTORIAL_H_ */
