/*
 * HistoryManager.cpp
 *
 *  Created on: Nov 20, 2026
 *      Author: Semih Arda Pirlioğlu
 */

#include "HistoryManager.h"
#include <locale>
#include <sstream>

static const int recordcolumnnum = 13;

HistoryManager::HistoryManager() {
	ready = false;
}

HistoryManager::~HistoryManager() {
}

bool HistoryManager::open(const std::string& filename) {
	ready = false;
	if(!database.loadDatabase(filename)) {
		error = "geçmiş kayıt dosyası açılamadı";
		return false;
	}
	if(!check("PRAGMA quick_check", "ok")) {
		error = "geçmiş kayıt dosyası bozuk";
		return false;
	}
	database.execute("CREATE TABLE IF NOT EXISTS simulation (id INTEGER PRIMARY KEY AUTOINCREMENT, created TEXT DEFAULT (datetime('now', 'localtime')), map TEXT, seed INTEGER, profile TEXT, starttime REAL, duration REAL, controller INTEGER)");
	database.execute("CREATE TABLE IF NOT EXISTS run (id INTEGER PRIMARY KEY AUTOINCREMENT, simulation INTEGER REFERENCES simulation(id), status INTEGER, simtime REAL, arrived INTEGER, tripnum INTEGER, meanwait REAL, meantravel REAL, meanqueue REAL, maxqueue INTEGER, collisions INTEGER)");
	if(!check("SELECT COUNT(*) FROM sqlite_master WHERE name IN ('simulation', 'run')", "2")) {
		error = "geçmiş kayıt tabloları oluşturulamadı (dosya kilitli olabilir)";
		return false;
	}
	ready = true;
	error = "";
	return true;
}

bool HistoryManager::isReady() const {
	return ready;
}

const std::string& HistoryManager::getError() const {
	return error;
}

bool HistoryManager::save(const RoadNetwork& network, const ScenarioConfig& config, int controller, const SimResults& results) {
	if(!ready) return false;
	std::ostringstream sql;
	sql.imbue(std::locale::classic());
	sql << "INSERT INTO simulation (map, seed, profile, starttime, duration, controller) VALUES (" << quote(network.serialize()) << ", " << config.seed << ", " << quote(config.profile.name) << ", " << config.starttime << ", " << config.duration << ", " << controller << ");";
	sql << "INSERT INTO run (simulation, status, simtime, arrived, tripnum, meanwait, meantravel, meanqueue, maxqueue, collisions) VALUES (last_insert_rowid(), " << results.status << ", " << results.simtime << ", " << results.arrived << ", " << results.tripnum << ", " << results.meanwaittime << ", " << results.meantraveltime << ", " << results.meanqueue << ", " << results.maxqueue << ", " << results.collisions << ")";
	database.execute(sql.str());
	if(!check("SELECT changes()", "1")) {
		error = "kayıt yazılamadı (dosya kilitli veya salt okunur olabilir)";
		return false;
	}
	return true;
}

std::vector<HistoryRecord> HistoryManager::getRecent(int count) {
	std::vector<HistoryRecord> records;
	if(!ready) return records;
	database.execute("SELECT s.id, s.created, s.map, s.seed, s.profile, s.starttime, s.duration, s.controller, r.status, r.meanwait, r.meantravel, r.arrived, r.tripnum FROM simulation s JOIN run r ON r.simulation = s.id ORDER BY s.id DESC LIMIT " + std::to_string(count));
	while(database.hasSelectData()) {
		std::vector<std::string> columns = gSplitString(database.getSelectData(), database.getDelimiter());
		if((int)columns.size() < recordcolumnnum + 1) continue;
		HistoryRecord record;
		record.id = gToInt(columns[1]);
		record.created = columns[2];
		record.map = columns[3];
		record.seed = gToInt(columns[4]);
		record.profile = columns[5];
		record.starttime = parseFloat(columns[6]);
		record.duration = parseFloat(columns[7]);
		record.controller = gToInt(columns[8]);
		record.status = gToInt(columns[9]);
		record.meanwait = parseFloat(columns[10]);
		record.meantravel = parseFloat(columns[11]);
		record.arrived = gToInt(columns[12]);
		record.tripnum = gToInt(columns[13]);
		records.push_back(record);
	}
	return records;
}

bool HistoryManager::check(const std::string& query, const std::string& expected) {
	database.execute(query);
	if(!database.hasSelectData()) return false;
	std::vector<std::string> columns = gSplitString(database.getSelectData(), database.getDelimiter());
	while(database.hasSelectData()) database.getSelectData();
	return columns.size() > 1 && columns[1] == expected;
}

std::string HistoryManager::quote(const std::string& text) {
	std::string quoted = "'";
	for(char c : text) quoted += c == '\'' ? std::string("''") : std::string(1, c);
	return quoted + "'";
}

float HistoryManager::parseFloat(const std::string& text) {
	std::istringstream stream(text);
	stream.imbue(std::locale::classic());
	float value = 0.0f;
	stream >> value;
	return value;
}
