/*
 * SceneRenderer.h
 *
 *  Created on: Oct 21, 2026
 *      Author: Hasan Cem Eren
 */

#ifndef SCENERENDERER_H_
#define SCENERENDERER_H_

#include "gModel.h"
#include "gLight.h"
#include "gImage.h"
#include "gPlane.h"
#include "IsoCamera.h"
#include "RoadNetwork.h"
#include "TrafficSimulation.h"

class SceneRenderer {
public:
	SceneRenderer();
	virtual ~SceneRenderer();

	void setup(IsoCamera* camera);
	void rebuildNetwork(const RoadNetwork& network);
	void updateDynamic(const RoadNetwork& network, const TrafficSimulation* simulation, float alpha, int hovercell);
	void addHeatMap(const RoadNetwork& network, const std::vector<float>& cellwait);
	void addMarker(const RoadNetwork& network, const glm::vec3& position);
	void draw();

	bool loadBackground(const std::string& fullpath);
	void clearBackground();
	void setBackgroundOpacity(float opacity);
	float getBackgroundOpacity() const;
	bool hasBackground() const;

private:
	enum {
		ROADMODEL_SQUARE,
		ROADMODEL_END,
		ROADMODEL_STRAIGHT,
		ROADMODEL_BEND,
		ROADMODEL_JUNCTION,
		ROADMODEL_CROSSROAD,
		ROADMODEL_JUNCTIONSIGNAL,
		ROADMODEL_CROSSROADSIGNAL,
		ROADMODEL_NUM
	};

	static const int carmodelnum = 8;

	struct ColoredBox {
		glm::mat4 transform;
		gColor color;
	};

	struct SignalArm {
		int cell;
		int side;
		glm::mat4 pole;
		glm::mat4 stopbar;
	};

	void addBox(std::vector<ColoredBox>& boxes, const glm::mat4& parent, const glm::vec3& center, const glm::vec3& size, const gColor& color);
	void drawBoxes(const std::vector<ColoredBox>& boxes);
	void addCrossing(const RoadNetwork& network, int cell);
	void addPedestrians(const RoadNetwork& network, const TrafficSimulation& simulation, int signal);
	void placeBackground(const RoadNetwork& network);

	IsoCamera* camera;
	gLight sun;
	gModel roadmodels[ROADMODEL_NUM];
	gModel carmodels[carmodelnum];
	gModel trafficlightmodel;
	std::vector<glm::mat4> roadinstances[ROADMODEL_NUM];
	std::vector<glm::mat4> carinstances[carmodelnum];
	std::vector<glm::mat4> poleinstances;
	std::vector<SignalArm> signalarms;
	std::vector<ColoredBox> staticboxes;
	std::vector<ColoredBox> dynamicboxes;
	gImage backgroundsource;
	gTexture backgroundtexture;
	gPlane backgroundplane;
	bool backgroundloaded;
	float backgroundopacity;
};

#endif /* SCENERENDERER_H_ */
