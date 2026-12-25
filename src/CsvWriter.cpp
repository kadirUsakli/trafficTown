/*
 * CsvWriter.cpp
 *
 *  Created on: Nov 20, 2026
 *      Author: Semih Arda Pirlioğlu
 */

#include "CsvWriter.h"
#include <cstdio>
#include <fstream>

static const char separator = ';';
static const char* utf8bom = "\xEF\xBB\xBF";

CsvWriter::CsvWriter() {
	text = utf8bom;
}

CsvWriter::~CsvWriter() {
}

void CsvWriter::addRow(const std::vector<std::string>& cells) {
	for(int i = 0; i < (int)cells.size(); i++) {
		if(i > 0) text += separator;
		bool quote = cells[i].find(separator) != std::string::npos || cells[i].find('"') != std::string::npos;
		if(!quote) {
			text += cells[i];
			continue;
		}
		text += '"';
		for(char c : cells[i]) text += c == '"' ? std::string("\"\"") : std::string(1, c);
		text += '"';
	}
	text += "\r\n";
}

const std::string& CsvWriter::getText() const {
	return text;
}

bool CsvWriter::save(const std::string& fullpath) const {
	std::ofstream file(fullpath, std::ios::binary);
	if(!file) return false;
	file << text;
	return (bool)file;
}

std::string CsvWriter::number(double value, int decimals) {
	char buffer[64];
	std::snprintf(buffer, sizeof(buffer), "%.*f", decimals, value);
	std::string result = buffer;
	for(char& c : result) {
		if(c == '.') c = ',';
	}
	return result;
}
