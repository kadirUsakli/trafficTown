/*
 * RoadNetwork.h
 *
 *  Created on: Oct 7, 2026
 *      Author: Hasan Cem Eren
 */

#ifndef ROADNETWORK_H_
#define ROADNETWORK_H_

#include <vector>
#include <string>
#include <glm/glm.hpp>

struct RoadCell {
	bool isroad = false;
	int connections = 0;
	bool hassignal = false;
	int endpointrole = 0;
	int oneway = -1;
};

struct LaneGroup {
	int cell = -1;
	int inside = -1;
	int outside = -1;
	float length = 0.0f;
	std::vector<glm::vec2> points;
	std::vector<float> distances;
};

struct RouteLeg {
	int group = -1;
	int cell = -1;
	int inside = -1;
	int outside = -1;
	float startx = 0.0f;
	float endx = 0.0f;
};

class RoadNetwork {
public:
	static constexpr int SIDE_NORTH = 0;
	static constexpr int SIDE_EAST = 1;
	static constexpr int SIDE_SOUTH = 2;
	static constexpr int SIDE_WEST = 3;
	static constexpr int SIDE_CENTER = 4;
	static constexpr float laneoffset = 0.2f;

	enum {
		DEMO_TOWN,
		DEMO_SINGLE,
		DEMO_CORRIDOR,
		DEMO_GRID,
		DEMO_CROSSING,
		DEMO_NUM
	};

	enum {
		ENDPOINT_NONE,
		ENDPOINT_BOTH,
		ENDPOINT_SOURCE,
		ENDPOINT_SINK
	};

	enum {
		SIGNALRULE_INTERSECTION,
		SIGNALRULE_NOTROAD,
		SIGNALRULE_ISOLATED,
		SIGNALRULE_DEADEND,
		SIGNALRULE_ONEWAY,
		SIGNALRULE_BEND,
		SIGNALRULE_CROSSING,
		SIGNALRULE_SINGLEINFLOW,
		SIGNALRULE_NEARJUNCTION
	};

	enum {
		PROBLEM_NONE,
		PROBLEM_NOENDPOINTS,
		PROBLEM_DISCONNECTED,
		PROBLEM_SOURCEBLOCKED,
		PROBLEM_SINKUNREACHED
	};

	RoadNetwork();
	virtual ~RoadNetwork();

	void setup(int width, int height);
	void clear();
	void createDemo(int demo);

	int getWidth() const;
	int getHeight() const;
	int getCellNum() const;
	int getCellIndex(int x, int z) const;
	int getCellX(int cell) const;
	int getCellZ(int cell) const;
	int getNeighbor(int cell, int side) const;
	const RoadCell& getCell(int cell) const;
	glm::vec3 getCellCenter(int cell) const;

	void placeRoad(int cell);
	bool connect(int cell1, int cell2);
	void connectLine(int from, int to);
	void erase(int cell);
	int checkSignalPlacement(int cell) const;
	int toggleSignal(int cell);
	int cycleEndpointRole(int cell);
	int cycleOneWay(int cell);
	bool setOneWay(int cell, int exitside);

	bool isRoad(int cell) const;
	bool isConnected(int cell, int side) const;
	int getDegree(int cell) const;
	bool isStraight(int cell) const;
	bool isIntersection(int cell) const;
	bool isSignalized(int cell) const;
	bool isCrossing(int cell) const;
	bool isControlled(int cell) const;
	bool canBeEndpoint(int cell) const;
	int getOtherSide(int cell, int side) const;
	int getOneWay(int cell) const;
	bool hasInflow(int cell, int side) const;
	int getInflowArmNum(int cell) const;

	void build();
	int getRoadCellNum() const;
	int getIntersectionNum() const;
	int getSignalNum() const;
	int getOneWayCellNum() const;
	const std::vector<int>& getEndpoints() const;
	const std::vector<int>& getSources() const;
	const std::vector<int>& getSinks() const;
	const std::vector<int>& getReachableSinks(int sourceindex) const;
	bool usesExplicitEndpoints() const;
	int getEndpointRole(int cell) const;
	int getProblem() const;
	int getProblemCell() const;
	const std::vector<int>& getIntersections() const;

	int getGroup(int cell, int inside, int outside) const;
	int getLaneGroupNum() const;
	const LaneGroup& getLaneGroup(int group) const;
	void samplePose(int group, float x, glm::vec2& position, glm::vec2& direction) const;
	bool isConflicting(int inside1, int outside1, int inside2, int outside2) const;
	bool findRoute(int origin, int destination, std::vector<RouteLeg>& legs) const;

	std::string serialize() const;
	bool deserialize(const std::string& text);

	static int findDemo(const std::string& name);
	static std::string getDemoName(int demo);
	static int opposite(int side);
	static glm::vec2 sideDirection(int side);
	static glm::vec2 rightOf(const glm::vec2& direction);
	static bool isPerpendicular(int side1, int side2);

private:
	void addStreet(int x1, int z1, int x2, int z2);
	int searchFrom(int origin, int target, std::vector<float>& distance, std::vector<int>& previous) const;
	int getStartGroup(int cell, int outside) const;
	int getFinalGroup(int cell, int inside) const;
	void buildLocalPath(int inside, int outside, std::vector<glm::vec2>& points) const;
	void addLaneGroup(int cell, int inside, int outside);
	void buildConflicts();
	void buildComponents();
	void buildEndpoints();

	int width, height;
	std::vector<RoadCell> cells;
	std::vector<LaneGroup> lanegroups;
	std::vector<int> grouplookup;
	std::vector<int> components;
	std::vector<int> endpoints;
	std::vector<int> sources;
	std::vector<int> sinks;
	std::vector<std::vector<int>> reachablesinks;
	std::vector<int> intersections;
	bool explicitendpoints;
	int problem;
	int problemcell;
	int roadcellnum;
	int signalnum;
	int onewaycellnum;
	std::vector<bool> conflicts;
};

#endif /* ROADNETWORK_H_ */
