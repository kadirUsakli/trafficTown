/*
 * EscMenu.cpp
 *
 *  Created on: Nov 13, 2026
 *      Author: Semih Arda Pirlioğlu
 */

#include "EscMenu.h"

EscMenu::EscMenu() {
	root = nullptr;
	frame = nullptr;
	canvassizer = nullptr;
	opened = false;
}

EscMenu::~EscMenu() {
}

void EscMenu::setup(gApp* root, gGUIFrame* frame, gGUISizer* canvassizer, bool editorenabled) {
	this->root = root;
	this->frame = frame;
	this->canvassizer = canvassizer;
	Hud::layoutColumn(*frame, sizer, {&resumebutton, &editorbutton, &savebutton, &menubutton, &exitbutton}, 0.28f, 1.0f, 320);
	resumebutton.setTitle(root->localizeWord("esc_resume"));
	editorbutton.setTitle(root->localizeWord("esc_editor"));
	editorbutton.setDisabled(!editorenabled);
	savebutton.setTitle(root->localizeWord("esc_save"));
	menubutton.setTitle(root->localizeWord("esc_mainmenu"));
	exitbutton.setTitle(root->localizeWord("menu_quit"));
	Hud::showSizer(*frame, *canvassizer);
}

void EscMenu::open() {
	opened = true;
	Hud::showSizer(*frame, sizer);
}

void EscMenu::close() {
	opened = false;
	Hud::showSizer(*frame, *canvassizer);
}

void EscMenu::toggle() {
	if(opened) close();
	else open();
}

bool EscMenu::isOpen() const {
	return opened;
}

int EscMenu::getAction(int guiObjectId) {
	if(!opened) return ACTION_NONE;
	if(guiObjectId == resumebutton.getId()) return ACTION_RESUME;
	if(guiObjectId == editorbutton.getId()) return ACTION_EDITOR;
	if(guiObjectId == savebutton.getId()) return ACTION_SAVE;
	if(guiObjectId == menubutton.getId()) return ACTION_MAINMENU;
	if(guiObjectId == exitbutton.getId()) return ACTION_EXIT;
	return ACTION_NONE;
}

void EscMenu::draw(Hud& hud) {
	if(!opened) return;
	hud.drawDim();
	hud.drawMenuPanel(root->localizeWord("esc_title"), 0.18f, 0.70f);
}
