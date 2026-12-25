/*
 * Button.h
 *
 *  Created on: Dec 15, 2026
 *      Author: Hasan Cem Eren
 */

#ifndef BUTTON_H_
#define BUTTON_H_

#include "gGUIButton.h"
#include "gFont.h"

// gGUIButton'in yalnizca cizimini degistirir: yuvarlak koseli, golgeli, renkli
// ve yazisi yatay/dikey ortali dugme. Tiklama ve olaylar motorun dugmesindeki gibidir.
class Button : public gGUIButton {
public:
	enum {
		STYLE_NORMAL,
		STYLE_PRIMARY,
		STYLE_SELECTED
	};

	Button();
	virtual ~Button();

	void draw() override;
	void setStyle(int style);
	void setPulse(bool pulse);

	static void setFont(gFont* font);

private:
	static gFont* font;
	int style;
	bool pulse;
};

#endif /* BUTTON_H_ */
