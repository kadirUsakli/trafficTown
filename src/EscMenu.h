/*
 * EscMenu.h
 *
 *  Created on: Nov 13, 2026
 *      Author: Semih Arda Pirlioğlu
 */

#ifndef ESCMENU_H_
#define ESCMENU_H_

#include "Hud.h"

class EscMenu {
public:
	enum {
		ACTION_NONE,
		ACTION_RESUME,
		ACTION_EDITOR,
		ACTION_SAVE,
		ACTION_MAINMENU,
		ACTION_EXIT
	};

	EscMenu();
	virtual ~EscMenu();

	void setup(gApp* root, gGUIFrame* frame, gGUISizer* canvassizer, bool editorenabled);
	void open();
	void close();
	void toggle();
	bool isOpen() const;
	int getAction(int guiObjectId);
	void draw(Hud& hud);

private:
	gApp* root;
	gGUIFrame* frame;
	gGUISizer* canvassizer;
	gGUISizer sizer;
	Button resumebutton;
	Button editorbutton;
	Button savebutton;
	Button menubutton;
	Button exitbutton;
	bool opened;
};

#endif /* ESCMENU_H_ */
