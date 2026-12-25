/*
 * IsoCamera.cpp
 *
 *  Created on: Oct 7, 2026
 *      Author: Semih Arda Pirlioğlu
 */

#include "IsoCamera.h"
#include "gRenderObject.h"
#include "gKeyCode.h"

static const float keypanspeed = 700.0f;

IsoCamera::IsoCamera() {
	target = glm::vec3(0.0f);
	yaw = glm::radians(45.0f);
	targetyaw = yaw;
	pitch = glm::radians(35.264f);
	distance = 60.0f;
	zoom = 8.5f;
	targetzoom = zoom;
	minzoom = 2.5f;
	maxzoom = 22.0f;
	boundx = 8.0f;
	keypanx = 0;
	keypany = 0;
	boundz = 8.0f;
	dragging = false;
	dragx = 0;
	dragy = 0;
	setNearClip(0.5f);
	setFarClip(200.0f);
}

IsoCamera::~IsoCamera() {
}

void IsoCamera::begin() {
	float aspect = renderer->getHeight() > 0 ? (float)renderer->getWidth() / (float)renderer->getHeight() : 1.0f;
	renderer->backupMatrices();
	renderer->setProjectionMatrix(getProjectionMatrix(aspect));
	renderer->setViewMatrix(getViewMatrix());
	renderer->setCameraPosition(getEyePosition());
	renderer->setCamera(this);
	renderer->updateScene();
}

void IsoCamera::update(float deltatime) {
	float blend = glm::clamp(deltatime * 10.0f, 0.0f, 1.0f);
	yaw += (targetyaw - yaw) * blend;
	zoom += (targetzoom - zoom) * blend;
	if(std::fabs(targetyaw - yaw) < 0.0005f) yaw = targetyaw;
	if(std::fabs(targetzoom - zoom) < 0.0005f) zoom = targetzoom;
	if(keypanx != 0 || keypany != 0) panScreen(keypanx * keypanspeed * deltatime, keypany * keypanspeed * deltatime, renderer->getHeight());
}

bool IsoCamera::keyPan(int key, bool pressed) {
	// W A S D basili tutuldukca harita kayar (fare olmadan, touchpad ile de rahat kullanim icin)
	int amount = pressed ? 1 : 0;
	if(key == G_KEY_W) keypany = amount;
	else if(key == G_KEY_S) keypany = -amount;
	else if(key == G_KEY_A) keypanx = amount;
	else if(key == G_KEY_D) keypanx = -amount;
	else return false;
	return true;
}

void IsoCamera::setTarget(const glm::vec3& target) {
	this->target = glm::vec3(glm::clamp(target.x, -boundx, boundx), target.y, glm::clamp(target.z, -boundz, boundz));
}

void IsoCamera::setBounds(float halfwidth, float halfdepth) {
	boundx = halfwidth;
	boundz = halfdepth;
	setTarget(target);
}

void IsoCamera::rotateStep(int direction) {
	targetyaw += glm::radians(90.0f) * direction;
}

void IsoCamera::setZoom(float halfheight) {
	targetzoom = glm::clamp(halfheight, minzoom, maxzoom);
}

void IsoCamera::zoomBy(float factor) {
	setZoom(targetzoom * factor);
}

void IsoCamera::panScreen(float dx, float dy, float screenheight) {
	if(screenheight <= 0.0f) return;
	float unitsperpixel = 2.0f * zoom / screenheight;
	glm::vec3 eye = getEyePosition();
	glm::vec3 front = glm::normalize(target - eye);
	glm::vec3 right = glm::normalize(glm::cross(front, glm::vec3(0.0f, 1.0f, 0.0f)));
	glm::vec3 groundforward = glm::normalize(glm::vec3(front.x, 0.0f, front.z));
	glm::vec3 moved = target - right * dx * unitsperpixel + groundforward * dy * unitsperpixel / std::sin(pitch);
	setTarget(moved);
}

void IsoCamera::beginDrag(int x, int y) {
	dragging = true;
	dragx = x;
	dragy = y;
}

void IsoCamera::dragTo(int x, int y, float screenheight) {
	if(!dragging) return;
	panScreen(x - dragx, y - dragy, screenheight);
	dragx = x;
	dragy = y;
}

void IsoCamera::endDrag() {
	dragging = false;
}

bool IsoCamera::isDragging() const {
	return dragging;
}

glm::vec3 IsoCamera::getEyePosition() const {
	glm::vec3 offset(std::cos(pitch) * std::sin(yaw), std::sin(pitch), std::cos(pitch) * std::cos(yaw));
	return target + offset * distance;
}

glm::mat4 IsoCamera::getViewMatrix() const {
	return glm::lookAt(getEyePosition(), target, glm::vec3(0.0f, 1.0f, 0.0f));
}

glm::mat4 IsoCamera::getProjectionMatrix(float aspect) const {
	return glm::ortho(-zoom * aspect, zoom * aspect, -zoom, zoom, nearclip, farclip);
}

bool IsoCamera::screenToPlane(float screenx, float screeny, float screenwidth, float screenheight, float planey, glm::vec3& hit) const {
	if(screenwidth <= 0.0f || screenheight <= 0.0f) return false;
	glm::mat4 inverse = glm::inverse(getProjectionMatrix(screenwidth / screenheight) * getViewMatrix());
	float nx = 2.0f * screenx / screenwidth - 1.0f;
	float ny = 1.0f - 2.0f * screeny / screenheight;
	glm::vec4 nearpoint = inverse * glm::vec4(nx, ny, -1.0f, 1.0f);
	glm::vec4 farpoint = inverse * glm::vec4(nx, ny, 1.0f, 1.0f);
	nearpoint /= nearpoint.w;
	farpoint /= farpoint.w;
	glm::vec3 direction = glm::vec3(farpoint - nearpoint);
	if(std::fabs(direction.y) < 0.000001f) return false;
	float t = (planey - nearpoint.y) / direction.y;
	hit = glm::vec3(nearpoint) + direction * t;
	return true;
}
