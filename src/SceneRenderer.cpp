/*
 * SceneRenderer.cpp
 *
 *  Created on: Oct 21, 2026
 *      Author: Hasan Cem Eren
 */

#include "SceneRenderer.h"
#include "gRenderObject.h"
#include <cmath>

static const char* carfiles[] = {"sedan", "taxi", "suv", "van", "hatchback-sports", "police", "truck", "delivery"};
static const char* roadfiles[] = {"road-square", "road-end-round", "road-straight", "road-bend", "road-intersection", "road-crossroad", "road-intersection-path", "road-crossroad-path"};
static const int roadbasemasks[] = {0, 2, 10, 12, 14, 15, 14, 15};
static const float carscale = 0.17f;
static const float lightscale = 1.4f;
static const float lensheights[3] = {0.478f, 0.437f, 0.396f};
static const float gridline = 0.012f;
static const glm::vec3 lightdirection = glm::normalize(glm::vec3(-0.35f, -1.0f, -0.55f));

static gColor rgb(int r, int g, int b, int a = 255) {
	return gColor(r / 255.0f, g / 255.0f, b / 255.0f, a / 255.0f);
}

static glm::mat4 makeTransform(const glm::vec3& position, const glm::vec2& forward) {
	glm::mat4 transform = glm::translate(glm::mat4(1.0f), position);
	return glm::rotate(transform, std::atan2(forward.x, forward.y), glm::vec3(0.0f, 1.0f, 0.0f));
}

static int findRotation(int basemask, int mask) {
	for(int steps = 0; steps < 4; steps++) {
		if((((basemask >> steps) | (basemask << (4 - steps))) & 15) == mask) return steps;
	}
	return 0;
}

SceneRenderer::SceneRenderer() : sun(gLight::LIGHTTYPE_DIRECTIONAL) {
	camera = nullptr;
	backgroundloaded = false;
	backgroundopacity = 0.7f;
}

SceneRenderer::~SceneRenderer() {
}

void SceneRenderer::setup(IsoCamera* camera) {
	this->camera = camera;
	renderer->setGlobalAmbientColor(255, 255, 255);
	sun.setAmbientColor(140, 138, 134);
	sun.setDiffuseColor(150, 144, 130);
	sun.setSpecularColor(0, 0, 0);
	glm::vec3 from(0.0f, 0.0f, -1.0f);
	float angle = std::acos(glm::clamp(glm::dot(from, lightdirection), -1.0f, 1.0f));
	sun.setOrientation(glm::angleAxis(angle, glm::normalize(glm::cross(from, lightdirection))));
	for(int i = 0; i < ROADMODEL_NUM; i++) {
		roadmodels[i].loadModel(std::string("kenny_city/") + roadfiles[i] + ".obj");
		roadmodels[i].setEnableFrustumCulling(false);
	}
	for(int i = 0; i < carmodelnum; i++) {
		carmodels[i].loadModel(std::string("kenney_car_kit/") + carfiles[i] + ".obj");
		carmodels[i].setEnableFrustumCulling(false);
	}
	trafficlightmodel.loadModel("kenny_city/traffic-light.obj");
	trafficlightmodel.setEnableFrustumCulling(false);
}

void SceneRenderer::addBox(std::vector<ColoredBox>& boxes, const glm::mat4& parent, const glm::vec3& center, const glm::vec3& size, const gColor& color) {
	glm::mat4 transform = glm::translate(parent, center);
	boxes.push_back({glm::scale(transform, size * 0.5f), color});
}

void SceneRenderer::rebuildNetwork(const RoadNetwork& network) {
	glm::mat4 identity(1.0f);
	staticboxes.clear();
	addBox(staticboxes, identity, glm::vec3(0.0f, -0.02f, 0.0f), glm::vec3(network.getWidth(), 0.03f, network.getHeight()), rgb(138, 172, 110));
	for(int i = 0; i < ROADMODEL_NUM; i++) roadinstances[i].clear();
	poleinstances.clear();
	signalarms.clear();
	for(int cell = 0; cell < network.getCellNum(); cell++) {
		glm::vec3 center = network.getCellCenter(cell);
		bool even = (network.getCellX(cell) + network.getCellZ(cell)) % 2 == 0;
		addBox(staticboxes, identity, center + glm::vec3(0.0f, -0.007f, 0.0f), glm::vec3(1.0f - gridline * 2.0f, 0.01f, 1.0f - gridline * 2.0f), even ? rgb(170, 206, 138) : rgb(160, 199, 131));
		if(!network.isRoad(cell)) continue;
		int degree = network.getDegree(cell);
		bool signalized = network.isSignalized(cell);
		int model = ROADMODEL_SQUARE;
		if(degree == 1) model = ROADMODEL_END;
		else if(degree == 2) model = network.isStraight(cell) ? ROADMODEL_STRAIGHT : ROADMODEL_BEND;
		else if(degree == 3) model = signalized ? ROADMODEL_JUNCTIONSIGNAL : ROADMODEL_JUNCTION;
		else if(degree == 4) model = signalized ? ROADMODEL_CROSSROADSIGNAL : ROADMODEL_CROSSROAD;
		int steps = findRotation(roadbasemasks[model], network.getCell(cell).connections);
		roadinstances[model].push_back(glm::rotate(glm::translate(identity, center), glm::radians(90.0f * steps), glm::vec3(0.0f, 1.0f, 0.0f)));
		int exit = network.getOneWay(cell);
		if(exit >= 0) {
			glm::vec2 travel = RoadNetwork::sideDirection(exit);
			glm::vec3 position = center + glm::vec3(0.0f, 0.03f, 0.0f);
			if(!network.isStraight(cell)) {
				glm::vec2 inward = RoadNetwork::sideDirection(network.getOtherSide(cell, exit));
				glm::vec2 corner = (inward + travel) * 0.12f;
				position += glm::vec3(corner.x, 0.0f, corner.y);
				travel = glm::normalize(travel - inward);
			}
			glm::mat4 arrow = makeTransform(position, travel);
			addBox(staticboxes, arrow, glm::vec3(0.0f, 0.0f, -0.08f), glm::vec3(0.07f, 0.004f, 0.28f), rgb(250, 246, 232));
			glm::mat4 head = glm::rotate(glm::translate(arrow, glm::vec3(0.0f, 0.0f, 0.1f)), glm::radians(45.0f), glm::vec3(0.0f, 1.0f, 0.0f));
			addBox(staticboxes, head, glm::vec3(0.0f), glm::vec3(0.15f, 0.004f, 0.15f), rgb(250, 246, 232));
		}
		if(network.isCrossing(cell)) addCrossing(network, cell);
		if(!signalized && !network.isCrossing(cell)) continue;
		for(int side = 0; side < 4; side++) {
			if(!network.hasInflow(cell, side)) continue;
			glm::vec2 sidedirection = RoadNetwork::sideDirection(side);
			glm::vec2 travel = RoadNetwork::sideDirection(RoadNetwork::opposite(side));
			glm::vec2 right = RoadNetwork::rightOf(travel);
			glm::vec2 offset = sidedirection * 0.44f + right * 0.44f;
			glm::mat4 pole = glm::translate(identity, center + glm::vec3(offset.x, 0.0f, offset.y));
			pole = glm::rotate(pole, glm::radians(90.0f * ((7 - side) % 4)), glm::vec3(0.0f, 1.0f, 0.0f));
			pole = glm::scale(pole, glm::vec3(lightscale));
			poleinstances.push_back(pole);
			glm::vec2 stop = sidedirection * 0.46f + right * RoadNetwork::laneoffset;
			signalarms.push_back({cell, side, pole, makeTransform(center + glm::vec3(stop.x, 0.026f, stop.y), travel)});
		}
	}
	placeBackground(network);
	const gColor pincolors[3] = {rgb(255, 146, 64), rgb(92, 196, 104), rgb(84, 140, 230)};
	for(int endpoint : network.getEndpoints()) {
		int role = network.getEndpointRole(endpoint);
		int variant = 0;
		if(role == RoadNetwork::ENDPOINT_SOURCE) variant = 1;
		else if(role == RoadNetwork::ENDPOINT_SINK) variant = 2;
		glm::mat4 pin = glm::translate(identity, network.getCellCenter(endpoint) + glm::vec3(0.0f, 0.62f, 0.0f));
		addBox(staticboxes, glm::rotate(pin, glm::radians(45.0f), glm::vec3(0.0f, 0.0f, 1.0f)), glm::vec3(0.0f), glm::vec3(0.16f), pincolors[variant]);
	}
}

void SceneRenderer::updateDynamic(const RoadNetwork& network, const TrafficSimulation* simulation, float alpha, int hovercell) {
	for(int i = 0; i < carmodelnum; i++) carinstances[i].clear();
	dynamicboxes.clear();
	if(simulation) {
		const std::vector<Trip>& trips = simulation->getTrips();
		for(const Vehicle& vehicle : simulation->getState().vehicles) {
			glm::vec2 position, direction;
			simulation->getVehiclePose(vehicle, alpha, position, direction);
			glm::mat4 car = makeTransform(glm::vec3(position.x, 0.02f, position.y), direction);
			carinstances[trips[vehicle.trip].variant % carmodelnum].push_back(glm::scale(car, glm::vec3(carscale)));
		}
	}
	const gColor lampcolors[3] = {rgb(255, 64, 52), rgb(255, 196, 40), rgb(70, 226, 96)};
	for(const SignalArm& arm : signalarms) {
		int lamp = TrafficSimulation::LAMP_RED;
		if(simulation) lamp = simulation->getLampState(simulation->getSignalIndex(arm.cell), arm.side);
		else if(arm.side % 2 == 0) lamp = TrafficSimulation::LAMP_GREEN;
		for(int i = 0; i < 3; i++) {
			addBox(dynamicboxes, arm.pole, glm::vec3(-0.056f, lensheights[i], 0.0f), glm::vec3(0.012f, 0.03f, 0.03f), i == lamp ? lampcolors[i] : rgb(70, 66, 62));
		}
		if(simulation && lamp != TrafficSimulation::LAMP_NONE) addBox(dynamicboxes, arm.stopbar, glm::vec3(0.0f), glm::vec3(0.34f, 0.008f, 0.045f), lampcolors[lamp]);
	}
	if(simulation) {
		for(int signal = 0; signal < simulation->getSignalNum(); signal++) {
			if(simulation->isCrossingSignal(signal)) addPedestrians(network, *simulation, signal);
		}
	}
	if(hovercell >= 0) addBox(dynamicboxes, glm::mat4(1.0f), network.getCellCenter(hovercell) + glm::vec3(0.0f, 0.03f, 0.0f), glm::vec3(0.98f, 0.012f, 0.98f), rgb(255, 255, 255, 110));
	int problemcell = network.getProblemCell();
	if(!simulation && problemcell >= 0) addBox(dynamicboxes, glm::mat4(1.0f), network.getCellCenter(problemcell) + glm::vec3(0.0f, 0.04f, 0.0f), glm::vec3(0.98f, 0.012f, 0.98f), rgb(255, 80, 70, 150));
}

void SceneRenderer::addCrossing(const RoadNetwork& network, int cell) {
	glm::vec3 center = network.getCellCenter(cell);
	bool northsouth = network.isConnected(cell, RoadNetwork::SIDE_NORTH);
	glm::vec3 stripe = northsouth ? glm::vec3(0.06f, 0.004f, 0.34f) : glm::vec3(0.34f, 0.004f, 0.06f);
	for(int i = 0; i < 6; i++) {
		float across = -0.3f + i * 0.12f;
		glm::vec3 offset = northsouth ? glm::vec3(across, 0.028f, 0.0f) : glm::vec3(0.0f, 0.028f, across);
		addBox(staticboxes, glm::mat4(1.0f), center + offset, stripe, rgb(250, 248, 240));
	}
}

void SceneRenderer::addPedestrians(const RoadNetwork& network, const TrafficSimulation& simulation, int signal) {
	int cell = simulation.getState().signals[signal].cell;
	glm::vec3 center = network.getCellCenter(cell);
	bool northsouth = network.isConnected(cell, RoadNetwork::SIDE_NORTH);
	glm::vec3 across = northsouth ? glm::vec3(1.0f, 0.0f, 0.0f) : glm::vec3(0.0f, 0.0f, 1.0f);
	glm::vec3 along = northsouth ? glm::vec3(0.0f, 0.0f, 1.0f) : glm::vec3(1.0f, 0.0f, 0.0f);
	const gColor clothes[3] = {rgb(70, 110, 190), rgb(200, 80, 70), rgb(90, 150, 90)};
	glm::vec3 size(0.08f, 0.2f, 0.08f);
	int waiting = std::min(simulation.getWaitingPedestrians(signal), 6);
	for(int i = 0; i < waiting; i++) {
		float side = i % 2 == 0 ? 0.47f : -0.47f;
		addBox(dynamicboxes, glm::mat4(1.0f), center + across * side + along * (-0.12f + (i / 2) * 0.1f) + glm::vec3(0.0f, 0.1f, 0.0f), size, clothes[i % 3]);
	}
	bool walking = simulation.isPedestrianGreen(signal);
	if(walking) {
		float progress = simulation.getPedestrianProgress(signal);
		addBox(dynamicboxes, glm::mat4(1.0f), center + across * (-0.47f + 0.94f * progress) + along * 0.06f + glm::vec3(0.0f, 0.1f, 0.0f), size, clothes[0]);
		addBox(dynamicboxes, glm::mat4(1.0f), center + across * (0.47f - 0.94f * progress) - along * 0.06f + glm::vec3(0.0f, 0.1f, 0.0f), size, clothes[1]);
	}
	for(float side : {0.47f, -0.47f}) {
		addBox(dynamicboxes, glm::mat4(1.0f), center + across * side + along * 0.26f + glm::vec3(0.0f, 0.28f, 0.0f), glm::vec3(0.08f), walking ? rgb(70, 226, 96) : rgb(255, 64, 52));
	}
}

void SceneRenderer::addHeatMap(const RoadNetwork& network, const std::vector<float>& cellwait) {
	float maxwait = 0.0f;
	for(float wait : cellwait) maxwait = std::max(maxwait, wait);
	if(maxwait <= 0.0f) return;
	for(int cell = 0; cell < (int)cellwait.size(); cell++) {
		float value = cellwait[cell] / maxwait;
		if(value < 0.02f) continue;
		gColor color = value < 0.5f ? rgb(80 + 340 * value, 200 + 20 * value, 80 - 40 * value, 110) : rgb(250 - 40 * (value - 0.5f), 210 - 300 * (value - 0.5f), 60 - 20 * (value - 0.5f), 110 + 100 * (value - 0.5f));
		addBox(dynamicboxes, glm::mat4(1.0f), network.getCellCenter(cell) + glm::vec3(0.0f, 0.06f, 0.0f), glm::vec3(0.96f, 0.02f, 0.96f), color);
	}
}

void SceneRenderer::addMarker(const RoadNetwork& network, const glm::vec3& position) {
	addBox(dynamicboxes, glm::mat4(1.0f), position + glm::vec3(0.0f, 0.3f, 0.0f), glm::vec3(0.08f, 0.6f, 0.08f), rgb(220, 50, 160));
}

bool SceneRenderer::loadBackground(const std::string& fullpath) {
	backgroundsource = gImage();
	backgroundsource.loadData(fullpath);
	if(backgroundsource.getImageData() == nullptr || backgroundsource.getWidth() <= 0) {
		backgroundloaded = false;
		return false;
	}
	backgroundloaded = true;
	setBackgroundOpacity(backgroundopacity);
	backgroundplane.setTexture(&backgroundtexture);
	return true;
}

void SceneRenderer::clearBackground() {
	backgroundloaded = false;
}

void SceneRenderer::setBackgroundOpacity(float opacity) {
	backgroundopacity = glm::clamp(opacity, 0.1f, 1.0f);
	if(!backgroundloaded) return;
	int width = backgroundsource.getWidth();
	int height = backgroundsource.getHeight();
	int components = backgroundsource.getComponentNum();
	const unsigned char* source = backgroundsource.getImageData();
	unsigned char* pixels = new unsigned char[width * height * 4];
	for(int i = 0; i < width * height; i++) {
		for(int c = 0; c < 3; c++) pixels[i * 4 + c] = source[i * components + std::min(c, components - 1)];
		pixels[i * 4 + 3] = (unsigned char)(backgroundopacity * 255.0f);
	}
	backgroundtexture.setData(pixels, width, height, 4, true, false);
}

float SceneRenderer::getBackgroundOpacity() const {
	return backgroundopacity;
}

bool SceneRenderer::hasBackground() const {
	return backgroundloaded;
}

void SceneRenderer::placeBackground(const RoadNetwork& network) {
	if(!backgroundloaded) return;
	float gridwidth = network.getWidth();
	float griddepth = network.getHeight();
	float aspect = (float)backgroundsource.getWidth() / backgroundsource.getHeight();
	float halfwidth = gridwidth * 0.5f;
	float halfdepth = halfwidth / aspect;
	if(halfdepth > griddepth * 0.5f) {
		halfdepth = griddepth * 0.5f;
		halfwidth = halfdepth * aspect;
	}
	backgroundplane.setPosition(0.0f, -0.001f, 0.0f);
	backgroundplane.setOrientation(glm::angleAxis(glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f)));
	backgroundplane.setScale(halfwidth, halfdepth, 1.0f);
}

void SceneRenderer::drawBoxes(const std::vector<ColoredBox>& boxes) {
	for(const ColoredBox& box : boxes) {
		renderer->setColor(box.color);
		gDrawBox(box.transform);
	}
}

void SceneRenderer::draw() {
	camera->begin();
	renderer->enableDepthTest();
	renderer->setColor(255, 255, 255);
	sun.enable();
	for(int i = 0; i < ROADMODEL_NUM; i++) {
		if(!roadinstances[i].empty()) roadmodels[i].drawInstanced(roadinstances[i]);
	}
	for(int i = 0; i < carmodelnum; i++) {
		if(!carinstances[i].empty()) carmodels[i].drawInstanced(carinstances[i]);
	}
	if(!poleinstances.empty()) trafficlightmodel.drawInstanced(poleinstances);
	drawBoxes(staticboxes);
	sun.disable();
	if(backgroundloaded) {
		renderer->enableAlphaBlending();
		renderer->setColor(255, 255, 255);
		backgroundplane.draw();
		renderer->disableAlphaBlending();
	}
	renderer->enableAlphaBlending();
	drawBoxes(dynamicboxes);
	renderer->disableAlphaBlending();
	renderer->setColor(255, 255, 255);
	renderer->disableDepthTest();
	camera->end();
}
