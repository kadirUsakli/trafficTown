/*
 * RoadNetwork.cpp
 *
 *  Created on: Oct 7, 2026
 *      Author: Hasan Cem Eren
 */

#include "RoadNetwork.h"
#include "json.hpp"
#include <algorithm>
#include <cstdlib>
#include <limits>
#include <queue>

static const int pathsamplenum = 16;
static const char* demonames[] = {"town", "single", "corridor", "grid", "crossing"};
static const std::vector<int> emptylist;

RoadNetwork::RoadNetwork() {
	width = 0;
	height = 0;
	explicitendpoints = false;
	problem = PROBLEM_NOENDPOINTS;
	problemcell = -1;
	roadcellnum = 0;
	signalnum = 0;
	onewaycellnum = 0;
}

RoadNetwork::~RoadNetwork() {
}

void RoadNetwork::setup(int width, int height) {
	this->width = std::max(width, 2);
	this->height = std::max(height, 2);
	cells.assign(this->width * this->height, RoadCell());
	build();
}

void RoadNetwork::clear() {
	cells.assign(width * height, RoadCell());
	build();
}

void RoadNetwork::createDemo(int demo) {
	if(demo == DEMO_SINGLE) {
		setup(9, 9);
		addStreet(4, 0, 4, 8);
		addStreet(0, 4, 8, 4);
		cells[getCellIndex(4, 4)].hassignal = true;
	} else if(demo == DEMO_CORRIDOR) {
		setup(17, 9);
		addStreet(0, 4, 16, 4);
		for(int x = 4; x <= 12; x += 4) {
			addStreet(x, 0, x, 8);
			cells[getCellIndex(x, 4)].hassignal = true;
		}
	} else if(demo == DEMO_GRID) {
		setup(13, 13);
		for(int i = 2; i <= 10; i += 4) {
			addStreet(i, 0, i, 12);
			addStreet(0, i, 12, i);
		}
		for(int x = 2; x <= 10; x += 4) {
			for(int z = 2; z <= 10; z += 4) cells[getCellIndex(x, z)].hassignal = true;
		}
	} else if(demo == DEMO_CROSSING) {
		setup(13, 9);
		addStreet(0, 3, 12, 3);
		addStreet(6, 3, 6, 8);
		cells[getCellIndex(6, 3)].hassignal = true;
		cells[getCellIndex(2, 3)].hassignal = true;
		cells[getCellIndex(10, 3)].hassignal = true;
		cells[getCellIndex(6, 6)].hassignal = true;
	} else {
		setup(16, 16);
		addStreet(1, 5, 14, 5);
		addStreet(1, 10, 14, 10);
		addStreet(5, 1, 5, 14);
		addStreet(10, 1, 10, 14);
		addStreet(13, 10, 13, 14);
		cells[getCellIndex(5, 5)].hassignal = true;
		cells[getCellIndex(10, 5)].hassignal = true;
		cells[getCellIndex(5, 10)].hassignal = true;
		cells[getCellIndex(10, 10)].hassignal = true;
	}
	build();
}

void RoadNetwork::addStreet(int x1, int z1, int x2, int z2) {
	connectLine(getCellIndex(x1, z1), getCellIndex(x2, z2));
}

int RoadNetwork::getWidth() const {
	return width;
}

int RoadNetwork::getHeight() const {
	return height;
}

int RoadNetwork::getCellNum() const {
	return width * height;
}

int RoadNetwork::getCellIndex(int x, int z) const {
	if(x < 0 || z < 0 || x >= width || z >= height) return -1;
	return z * width + x;
}

int RoadNetwork::getCellX(int cell) const {
	return cell % width;
}

int RoadNetwork::getCellZ(int cell) const {
	return cell / width;
}

int RoadNetwork::getNeighbor(int cell, int side) const {
	if(cell < 0 || side < 0 || side > 3) return -1;
	glm::vec2 d = sideDirection(side);
	return getCellIndex(getCellX(cell) + (int)d.x, getCellZ(cell) + (int)d.y);
}

const RoadCell& RoadNetwork::getCell(int cell) const {
	return cells[cell];
}

glm::vec3 RoadNetwork::getCellCenter(int cell) const {
	return glm::vec3(getCellX(cell) - (width - 1) * 0.5f, 0.0f, getCellZ(cell) - (height - 1) * 0.5f);
}

void RoadNetwork::placeRoad(int cell) {
	if(cell >= 0 && cell < getCellNum()) cells[cell].isroad = true;
}

bool RoadNetwork::connect(int cell1, int cell2) {
	if(cell1 < 0 || cell2 < 0 || cell1 == cell2) return false;
	for(int side = 0; side < 4; side++) {
		if(getNeighbor(cell1, side) != cell2) continue;
		placeRoad(cell1);
		placeRoad(cell2);
		cells[cell1].connections |= 1 << side;
		cells[cell2].connections |= 1 << opposite(side);
		if(getDegree(cell1) != 2) cells[cell1].oneway = -1;
		if(getDegree(cell2) != 2) cells[cell2].oneway = -1;
		return true;
	}
	return false;
}

void RoadNetwork::connectLine(int from, int to) {
	placeRoad(from);
	int current = from;
	for(int guard = 0; current != to && current >= 0 && to >= 0 && guard < getCellNum(); guard++) {
		int dx = getCellX(to) - getCellX(current);
		int dz = getCellZ(to) - getCellZ(current);
		int next = std::abs(dx) >= std::abs(dz) ? getCellIndex(getCellX(current) + (dx > 0) - (dx < 0), getCellZ(current)) : getCellIndex(getCellX(current), getCellZ(current) + (dz > 0) - (dz < 0));
		connect(current, next);
		current = next;
	}
}

void RoadNetwork::erase(int cell) {
	if(cell < 0 || cell >= getCellNum() || !cells[cell].isroad) return;
	for(int side = 0; side < 4; side++) {
		if(!isConnected(cell, side)) continue;
		int neighbor = getNeighbor(cell, side);
		if(neighbor < 0) continue;
		cells[neighbor].connections &= ~(1 << opposite(side));
		cells[neighbor].oneway = -1;
	}
	cells[cell] = RoadCell();
}

int RoadNetwork::checkSignalPlacement(int cell) const {
	if(!isRoad(cell)) return SIGNALRULE_NOTROAD;
	int degree = getDegree(cell);
	if(degree == 0) return SIGNALRULE_ISOLATED;
	if(degree == 1) return SIGNALRULE_DEADEND;
	if(degree == 2) {
		if(getOneWay(cell) >= 0) return SIGNALRULE_ONEWAY;
		if(!isStraight(cell)) return SIGNALRULE_BEND;
		for(int side = 0; side < 4; side++) {
			if(isIntersection(getNeighbor(cell, side))) return SIGNALRULE_NEARJUNCTION;
		}
		return SIGNALRULE_CROSSING;
	}
	if(getInflowArmNum(cell) < 2) return SIGNALRULE_SINGLEINFLOW;
	return SIGNALRULE_INTERSECTION;
}

int RoadNetwork::toggleSignal(int cell) {
	if(cell >= 0 && cell < getCellNum() && cells[cell].hassignal) {
		cells[cell].hassignal = false;
		return SIGNALRULE_INTERSECTION;
	}
	int rule = checkSignalPlacement(cell);
	if(rule != SIGNALRULE_INTERSECTION && rule != SIGNALRULE_CROSSING) return rule;
	cells[cell].hassignal = true;
	return rule;
}

int RoadNetwork::cycleEndpointRole(int cell) {
	if(cell < 0 || !canBeEndpoint(cell)) return -1;
	int role = (cells[cell].endpointrole + 1) % 4;
	cells[cell].endpointrole = role;
	return role;
}

int RoadNetwork::cycleOneWay(int cell) {
	if(getDegree(cell) != 2) return -2;
	std::vector<int> sides;
	for(int side = 0; side < 4; side++) if(isConnected(cell, side)) sides.push_back(side);
	int current = getOneWay(cell);
	int next = -1;
	if(current < 0) next = sides[1];
	else if(current == sides[1]) next = sides[0];
	setOneWay(cell, next);
	return next;
}

bool RoadNetwork::setOneWay(int cell, int exitside) {
	if(getDegree(cell) != 2) return false;
	if(exitside >= 0 && !isConnected(cell, exitside)) return false;
	cells[cell].oneway = exitside;
	int first = exitside >= 0 ? exitside : getOtherSide(cell, -1);
	int sides[2] = {first, getOtherSide(cell, first)};
	for(int k = 0; k < 2; k++) {
		int current = cell;
		int out = sides[k];
		for(int guard = 0; guard < getCellNum(); guard++) {
			int next = getNeighbor(current, out);
			if(next < 0 || next == cell || getDegree(next) != 2) break;
			int in = opposite(out);
			out = getOtherSide(next, in);
			if(exitside < 0) cells[next].oneway = -1;
			else cells[next].oneway = k == 0 ? out : in;
			current = next;
		}
	}
	return true;
}

bool RoadNetwork::isRoad(int cell) const {
	return cell >= 0 && cell < getCellNum() && cells[cell].isroad;
}

bool RoadNetwork::isConnected(int cell, int side) const {
	if(!isRoad(cell) || side < 0 || side > 3) return false;
	return (cells[cell].connections & (1 << side)) != 0;
}

int RoadNetwork::getDegree(int cell) const {
	if(!isRoad(cell)) return 0;
	int degree = 0;
	for(int side = 0; side < 4; side++) if(isConnected(cell, side)) degree++;
	return degree;
}

bool RoadNetwork::isStraight(int cell) const {
	if(getDegree(cell) != 2) return false;
	int mask = cells[cell].connections;
	return mask == 5 || mask == 10;
}

bool RoadNetwork::isIntersection(int cell) const {
	return getDegree(cell) >= 3;
}

bool RoadNetwork::isSignalized(int cell) const {
	return isIntersection(cell) && cells[cell].hassignal;
}

bool RoadNetwork::isCrossing(int cell) const {
	return isRoad(cell) && cells[cell].hassignal && isStraight(cell) && getOneWay(cell) < 0;
}

bool RoadNetwork::isControlled(int cell) const {
	return isIntersection(cell) || isCrossing(cell);
}

bool RoadNetwork::canBeEndpoint(int cell) const {
	int degree = getDegree(cell);
	return degree == 1 || degree == 2;
}

int RoadNetwork::getOtherSide(int cell, int side) const {
	if(getDegree(cell) != 2) return -1;
	for(int other = 0; other < 4; other++) {
		if(other != side && isConnected(cell, other)) return other;
	}
	return -1;
}

int RoadNetwork::getOneWay(int cell) const {
	if(getDegree(cell) != 2) return -1;
	int exit = cells[cell].oneway;
	if(exit < 0 || !isConnected(cell, exit)) return -1;
	return exit;
}

bool RoadNetwork::hasInflow(int cell, int side) const {
	if(!isConnected(cell, side)) return false;
	int neighbor = getNeighbor(cell, side);
	if(!isRoad(neighbor)) return false;
	int exit = getOneWay(neighbor);
	if(exit < 0) return true;
	return exit == opposite(side);
}

int RoadNetwork::getInflowArmNum(int cell) const {
	int count = 0;
	for(int side = 0; side < 4; side++) if(hasInflow(cell, side)) count++;
	return count;
}

void RoadNetwork::build() {
	lanegroups.clear();
	grouplookup.assign(getCellNum() * 25, -1);
	intersections.clear();
	roadcellnum = 0;
	signalnum = 0;
	onewaycellnum = 0;
	for(int cell = 0; cell < getCellNum(); cell++) {
		if(!isRoad(cell)) continue;
		roadcellnum++;
		int degree = getDegree(cell);
		std::vector<int> sides;
		for(int side = 0; side < 4; side++) if(isConnected(cell, side)) sides.push_back(side);
		if(degree >= 3) {
			intersections.push_back(cell);
			if(cells[cell].hassignal) signalnum++;
			for(int inside : sides) {
				for(int outside : sides) {
					if(inside != outside) addLaneGroup(cell, inside, outside);
				}
			}
		} else if(degree == 2) {
			if(isCrossing(cell)) signalnum++;
			int exit = getOneWay(cell);
			if(exit >= 0) {
				onewaycellnum++;
				addLaneGroup(cell, getOtherSide(cell, exit), exit);
			} else {
				addLaneGroup(cell, sides[0], sides[1]);
				addLaneGroup(cell, sides[1], sides[0]);
			}
		} else if(degree == 1) {
			addLaneGroup(cell, sides[0], SIDE_CENTER);
			addLaneGroup(cell, SIDE_CENTER, sides[0]);
		}
	}
	if(conflicts.empty()) buildConflicts();
	buildComponents();
	buildEndpoints();
}

int RoadNetwork::getRoadCellNum() const {
	return roadcellnum;
}

int RoadNetwork::getIntersectionNum() const {
	return intersections.size();
}

int RoadNetwork::getSignalNum() const {
	return signalnum;
}

int RoadNetwork::getOneWayCellNum() const {
	return onewaycellnum;
}

const std::vector<int>& RoadNetwork::getEndpoints() const {
	return endpoints;
}

const std::vector<int>& RoadNetwork::getSources() const {
	return sources;
}

const std::vector<int>& RoadNetwork::getSinks() const {
	return sinks;
}

const std::vector<int>& RoadNetwork::getReachableSinks(int sourceindex) const {
	if(sourceindex < 0 || sourceindex >= (int)reachablesinks.size()) return emptylist;
	return reachablesinks[sourceindex];
}

bool RoadNetwork::usesExplicitEndpoints() const {
	return explicitendpoints;
}

int RoadNetwork::getEndpointRole(int cell) const {
	if(!canBeEndpoint(cell)) return ENDPOINT_NONE;
	if(explicitendpoints) return cells[cell].endpointrole;
	return getDegree(cell) == 1 ? ENDPOINT_BOTH : ENDPOINT_NONE;
}

int RoadNetwork::getProblem() const {
	return problem;
}

int RoadNetwork::getProblemCell() const {
	return problemcell;
}

const std::vector<int>& RoadNetwork::getIntersections() const {
	return intersections;
}

int RoadNetwork::getGroup(int cell, int inside, int outside) const {
	if(cell < 0 || cell >= getCellNum() || inside < 0 || inside > 4 || outside < 0 || outside > 4) return -1;
	return grouplookup[cell * 25 + inside * 5 + outside];
}

int RoadNetwork::getLaneGroupNum() const {
	return lanegroups.size();
}

const LaneGroup& RoadNetwork::getLaneGroup(int group) const {
	return lanegroups[group];
}

void RoadNetwork::samplePose(int group, float x, glm::vec2& position, glm::vec2& direction) const {
	const LaneGroup& lane = lanegroups[group];
	x = glm::clamp(x, 0.0f, lane.length);
	int segment = std::upper_bound(lane.distances.begin(), lane.distances.end(), x) - lane.distances.begin() - 1;
	segment = glm::clamp(segment, 0, (int)lane.points.size() - 2);
	float span = lane.distances[segment + 1] - lane.distances[segment];
	float t = span > 0.0f ? (x - lane.distances[segment]) / span : 0.0f;
	glm::vec3 center = getCellCenter(lane.cell);
	position = glm::vec2(center.x, center.z) + glm::mix(lane.points[segment], lane.points[segment + 1], t);
	glm::vec2 delta = lane.points[segment + 1] - lane.points[segment];
	float deltalength = glm::length(delta);
	direction = deltalength > 0.0f ? delta / deltalength : glm::vec2(0.0f, 1.0f);
}

bool RoadNetwork::isConflicting(int inside1, int outside1, int inside2, int outside2) const {
	if(inside1 > 3 || outside1 > 3 || inside2 > 3 || outside2 > 3) return false;
	if(inside1 < 0 || outside1 < 0 || inside2 < 0 || outside2 < 0) return false;
	return conflicts[((inside1 * 5 + outside1) * 5 + inside2) * 5 + outside2];
}

int RoadNetwork::searchFrom(int origin, int target, std::vector<float>& distance, std::vector<int>& previous) const {
	int statenum = getCellNum() * 5;
	distance.assign(statenum, std::numeric_limits<float>::max());
	previous.assign(statenum, -1);
	std::priority_queue<std::pair<float, int>, std::vector<std::pair<float, int>>, std::greater<std::pair<float, int>>> open;
	int start = origin * 5 + SIDE_CENTER;
	distance[start] = 0.0f;
	open.push(std::make_pair(0.0f, start));
	while(!open.empty()) {
		std::pair<float, int> top = open.top();
		open.pop();
		int state = top.second;
		if(top.first > distance[state]) continue;
		int cell = state / 5;
		int inside = state % 5;
		if(target >= 0 && cell == target && inside != SIDE_CENTER && getFinalGroup(cell, inside) >= 0) return state;
		for(int outside = 0; outside < 4; outside++) {
			if(outside == inside || !isConnected(cell, outside)) continue;
			int neighbor = getNeighbor(cell, outside);
			if(!isRoad(neighbor)) continue;
			float cost = 0.5f;
			if(inside == SIDE_CENTER) {
				if(getStartGroup(cell, outside) < 0) continue;
			} else {
				int group = getGroup(cell, inside, outside);
				if(group < 0) continue;
				cost = lanegroups[group].length;
			}
			int next = neighbor * 5 + opposite(outside);
			float candidate = top.first + cost;
			if(candidate < distance[next]) {
				distance[next] = candidate;
				previous[next] = state;
				open.push(std::make_pair(candidate, next));
			}
		}
	}
	return -1;
}

int RoadNetwork::getStartGroup(int cell, int outside) const {
	int degree = getDegree(cell);
	if(degree == 2) return getGroup(cell, getOtherSide(cell, outside), outside);
	if(degree == 1) return getGroup(cell, SIDE_CENTER, outside);
	return -1;
}

int RoadNetwork::getFinalGroup(int cell, int inside) const {
	int degree = getDegree(cell);
	if(degree == 2) return getGroup(cell, inside, getOtherSide(cell, inside));
	if(degree == 1) return getGroup(cell, inside, SIDE_CENTER);
	return -1;
}

bool RoadNetwork::findRoute(int origin, int destination, std::vector<RouteLeg>& legs) const {
	legs.clear();
	if(origin == destination || !canBeEndpoint(origin) || !canBeEndpoint(destination) || components[origin] != components[destination]) return false;
	std::vector<float> distance;
	std::vector<int> previous;
	int goal = searchFrom(origin, destination, distance, previous);
	if(goal < 0) return false;
	std::vector<int> states;
	for(int state = goal; state >= 0; state = previous[state]) states.push_back(state);
	std::reverse(states.begin(), states.end());
	if(states.size() < 2) return false;
	for(int i = 0; i < (int)states.size(); i++) {
		int cell = states[i] / 5;
		int inside = states[i] % 5;
		RouteLeg leg;
		leg.cell = cell;
		if(i == 0) {
			int outside = opposite(states[1] % 5);
			leg.group = getStartGroup(cell, outside);
			leg.inside = getDegree(cell) == 2 ? getOtherSide(cell, outside) : SIDE_CENTER;
			leg.outside = outside;
			leg.startx = getDegree(cell) == 2 ? lanegroups[leg.group].length * 0.5f : 0.0f;
			leg.endx = lanegroups[leg.group].length;
		} else if(i == (int)states.size() - 1) {
			leg.inside = inside;
			leg.group = getFinalGroup(cell, inside);
			leg.outside = getDegree(cell) == 2 ? getOtherSide(cell, inside) : SIDE_CENTER;
			leg.startx = 0.0f;
			leg.endx = getDegree(cell) == 2 ? lanegroups[leg.group].length * 0.5f : lanegroups[leg.group].length;
		} else {
			leg.inside = inside;
			leg.outside = opposite(states[i + 1] % 5);
			leg.group = getGroup(cell, inside, leg.outside);
			leg.startx = 0.0f;
			leg.endx = lanegroups[leg.group].length;
		}
		if(leg.group < 0) {
			legs.clear();
			return false;
		}
		legs.push_back(leg);
	}
	return true;
}

std::string RoadNetwork::serialize() const {
	nlohmann::json root;
	root["width"] = width;
	root["height"] = height;
	root["cells"] = nlohmann::json::array();
	for(int cell = 0; cell < getCellNum(); cell++) {
		const RoadCell& c = cells[cell];
		if(c.isroad) root["cells"].push_back({getCellX(cell), getCellZ(cell), c.connections, c.hassignal, c.endpointrole, c.oneway});
	}
	return root.dump();
}

bool RoadNetwork::deserialize(const std::string& text) {
	try {
		nlohmann::json root = nlohmann::json::parse(text);
		int w = root.at("width");
		int h = root.at("height");
		if(w < 2 || h < 2) return false;
		std::vector<RoadCell> loaded(w * h);
		for(const nlohmann::json& item : root.at("cells")) {
			int x = item.at(0);
			int z = item.at(1);
			if(x < 0 || z < 0 || x >= w || z >= h) continue;
			RoadCell& cell = loaded[z * w + x];
			cell.isroad = true;
			cell.connections = item.at(2).get<int>() & 15;
			cell.hassignal = item.at(3);
			cell.endpointrole = glm::clamp(item.at(4).get<int>(), 0, 3);
			cell.oneway = item.at(5);
		}
		width = w;
		height = h;
		cells = loaded;
	} catch(const std::exception&) {
		return false;
	}
	build();
	return true;
}

int RoadNetwork::findDemo(const std::string& name) {
	for(int demo = 0; demo < DEMO_NUM; demo++) {
		if(name == demonames[demo]) return demo;
	}
	return -1;
}

std::string RoadNetwork::getDemoName(int demo) {
	if(demo < 0 || demo >= DEMO_NUM) return "";
	return demonames[demo];
}

int RoadNetwork::opposite(int side) {
	if(side < 0 || side > 3) return side;
	return (side + 2) % 4;
}

glm::vec2 RoadNetwork::sideDirection(int side) {
	switch(side) {
	case SIDE_NORTH: return glm::vec2(0.0f, -1.0f);
	case SIDE_EAST: return glm::vec2(1.0f, 0.0f);
	case SIDE_SOUTH: return glm::vec2(0.0f, 1.0f);
	case SIDE_WEST: return glm::vec2(-1.0f, 0.0f);
	default: return glm::vec2(0.0f);
	}
}

glm::vec2 RoadNetwork::rightOf(const glm::vec2& direction) {
	return glm::vec2(-direction.y, direction.x);
}

bool RoadNetwork::isPerpendicular(int side1, int side2) {
	if(side1 < 0 || side1 > 3 || side2 < 0 || side2 > 3) return false;
	return (side1 % 2) != (side2 % 2);
}

void RoadNetwork::buildLocalPath(int inside, int outside, std::vector<glm::vec2>& points) const {
	glm::vec2 p0, p1, p2, p3;
	if(inside == SIDE_CENTER) {
		glm::vec2 travel = sideDirection(outside);
		p0 = rightOf(travel) * laneoffset;
		p3 = sideDirection(outside) * 0.5f + rightOf(travel) * laneoffset;
		p1 = glm::mix(p0, p3, 1.0f / 3.0f);
		p2 = glm::mix(p0, p3, 2.0f / 3.0f);
	} else if(outside == SIDE_CENTER) {
		glm::vec2 travel = sideDirection(opposite(inside));
		p0 = sideDirection(inside) * 0.5f + rightOf(travel) * laneoffset;
		p3 = rightOf(travel) * laneoffset;
		p1 = glm::mix(p0, p3, 1.0f / 3.0f);
		p2 = glm::mix(p0, p3, 2.0f / 3.0f);
	} else {
		glm::vec2 travelin = sideDirection(opposite(inside));
		glm::vec2 travelout = sideDirection(outside);
		p0 = sideDirection(inside) * 0.5f + rightOf(travelin) * laneoffset;
		p3 = sideDirection(outside) * 0.5f + rightOf(travelout) * laneoffset;
		if(outside == opposite(inside)) {
			p1 = glm::mix(p0, p3, 1.0f / 3.0f);
			p2 = glm::mix(p0, p3, 2.0f / 3.0f);
		} else {
			glm::vec2 corner = p0 + travelin * glm::dot(p3 - p0, travelin);
			const float kappa = 0.5523f;
			p1 = p0 + (corner - p0) * kappa;
			p2 = p3 + (corner - p3) * kappa;
		}
	}
	points.clear();
	for(int i = 0; i <= pathsamplenum; i++) {
		float t = (float)i / pathsamplenum;
		float u = 1.0f - t;
		points.push_back(p0 * (u * u * u) + p1 * (3.0f * u * u * t) + p2 * (3.0f * u * t * t) + p3 * (t * t * t));
	}
}

void RoadNetwork::addLaneGroup(int cell, int inside, int outside) {
	LaneGroup lane;
	lane.cell = cell;
	lane.inside = inside;
	lane.outside = outside;
	buildLocalPath(inside, outside, lane.points);
	lane.distances.assign(lane.points.size(), 0.0f);
	for(int i = 1; i < (int)lane.points.size(); i++) {
		lane.distances[i] = lane.distances[i - 1] + glm::length(lane.points[i] - lane.points[i - 1]);
	}
	lane.length = lane.distances.back();
	grouplookup[cell * 25 + inside * 5 + outside] = lanegroups.size();
	lanegroups.push_back(lane);
}

void RoadNetwork::buildConflicts() {
	conflicts.assign(625, false);
	const float threshold = 0.25f;
	std::vector<glm::vec2> path1, path2;
	for(int inside1 = 0; inside1 < 4; inside1++) {
		for(int outside1 = 0; outside1 < 4; outside1++) {
			if(inside1 == outside1) continue;
			buildLocalPath(inside1, outside1, path1);
			for(int inside2 = 0; inside2 < 4; inside2++) {
				if(inside2 == inside1) continue;
				for(int outside2 = 0; outside2 < 4; outside2++) {
					if(inside2 == outside2) continue;
					buildLocalPath(inside2, outside2, path2);
					bool conflict = false;
					for(int i = 0; i < (int)path1.size() && !conflict; i++) {
						for(int j = 0; j < (int)path2.size(); j++) {
							if(glm::length(path1[i] - path2[j]) < threshold) {
								conflict = true;
								break;
							}
						}
					}
					conflicts[((inside1 * 5 + outside1) * 5 + inside2) * 5 + outside2] = conflict;
				}
			}
		}
	}
}

void RoadNetwork::buildComponents() {
	components.assign(getCellNum(), -1);
	int component = 0;
	for(int cell = 0; cell < getCellNum(); cell++) {
		if(!isRoad(cell) || components[cell] >= 0) continue;
		std::vector<int> stack;
		stack.push_back(cell);
		components[cell] = component;
		while(!stack.empty()) {
			int current = stack.back();
			stack.pop_back();
			for(int side = 0; side < 4; side++) {
				if(!isConnected(current, side)) continue;
				int neighbor = getNeighbor(current, side);
				if(!isRoad(neighbor) || components[neighbor] >= 0) continue;
				components[neighbor] = component;
				stack.push_back(neighbor);
			}
		}
		component++;
	}
}

void RoadNetwork::buildEndpoints() {
	endpoints.clear();
	sources.clear();
	sinks.clear();
	for(int cell = 0; cell < getCellNum(); cell++) {
		if(cells[cell].endpointrole != ENDPOINT_NONE && canBeEndpoint(cell)) endpoints.push_back(cell);
	}
	explicitendpoints = !endpoints.empty();
	if(!explicitendpoints) {
		for(int cell = 0; cell < getCellNum(); cell++) {
			if(getDegree(cell) == 1) endpoints.push_back(cell);
		}
	}
	for(int cell : endpoints) {
		int role = getEndpointRole(cell);
		if(role == ENDPOINT_BOTH || role == ENDPOINT_SOURCE) sources.push_back(cell);
		if(role == ENDPOINT_BOTH || role == ENDPOINT_SINK) sinks.push_back(cell);
	}
	reachablesinks.assign(sources.size(), std::vector<int>());
	std::vector<bool> sinkreached(sinks.size(), false);
	std::vector<float> distance;
	std::vector<int> previous;
	for(int i = 0; i < (int)sources.size(); i++) {
		int source = sources[i];
		searchFrom(source, -1, distance, previous);
		for(int j = 0; j < (int)sinks.size(); j++) {
			int sink = sinks[j];
			if(sink == source || components[sink] != components[source]) continue;
			for(int side = 0; side < 4; side++) {
				if(distance[sink * 5 + side] == std::numeric_limits<float>::max()) continue;
				if(getFinalGroup(sink, side) < 0) continue;
				reachablesinks[i].push_back(sink);
				sinkreached[j] = true;
				break;
			}
		}
	}
	problem = PROBLEM_NONE;
	problemcell = -1;
	if(sources.empty() || sinks.empty()) problem = PROBLEM_NOENDPOINTS;
	std::vector<int> componentsizes(getCellNum(), 0);
	for(int cell = 0; cell < getCellNum(); cell++) {
		if(components[cell] >= 0) componentsizes[components[cell]]++;
	}
	int maincomponent = std::max_element(componentsizes.begin(), componentsizes.end()) - componentsizes.begin();
	for(int cell = 0; cell < getCellNum() && problem == PROBLEM_NONE; cell++) {
		if(isRoad(cell) && components[cell] != maincomponent) {
			problem = PROBLEM_DISCONNECTED;
			problemcell = cell;
		}
	}
	for(int i = 0; i < (int)sources.size() && problem == PROBLEM_NONE; i++) {
		if(reachablesinks[i].empty()) {
			problem = PROBLEM_SOURCEBLOCKED;
			problemcell = sources[i];
		}
	}
	for(int j = 0; j < (int)sinks.size() && problem == PROBLEM_NONE; j++) {
		if(!sinkreached[j]) {
			problem = PROBLEM_SINKUNREACHED;
			problemcell = sinks[j];
		}
	}
}
