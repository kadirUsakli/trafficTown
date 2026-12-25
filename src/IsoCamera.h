/*
 * IsoCamera.h
 *
 *  Created on: Oct 7, 2026
 *      Author: Semih Arda Pirlioğlu
 */

#ifndef ISOCAMERA_H_
#define ISOCAMERA_H_

#include "gCamera.h"

class IsoCamera : public gCamera {
public:
	IsoCamera();
	virtual ~IsoCamera();

	void begin();
	void update(float deltatime);

	void setTarget(const glm::vec3& target);
	void setBounds(float halfwidth, float halfdepth);
	void rotateStep(int direction);
	void setZoom(float halfheight);
	void zoomBy(float factor);
	void panScreen(float dx, float dy, float screenheight);
	void beginDrag(int x, int y);
	void dragTo(int x, int y, float screenheight);
	void endDrag();
	bool keyPan(int key, bool pressed);
	bool isDragging() const;

	glm::vec3 getEyePosition() const;
	glm::mat4 getViewMatrix() const;
	glm::mat4 getProjectionMatrix(float aspect) const;
	bool screenToPlane(float screenx, float screeny, float screenwidth, float screenheight, float planey, glm::vec3& hit) const;

private:
	glm::vec3 target;
	float yaw;
	float targetyaw;
	float pitch;
	float distance;
	float zoom;
	float targetzoom;
	float minzoom;
	float maxzoom;
	float boundx;
	float boundz;
	bool dragging;
	int keypanx, keypany;
	int dragx;
	int dragy;
};

#endif /* ISOCAMERA_H_ */
