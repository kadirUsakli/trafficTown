/*
 * CsvWriter.h
 *
 *  Created on: Nov 20, 2026
 *      Author: Semih Arda Pirlioğlu
 */

#ifndef CSVWRITER_H_
#define CSVWRITER_H_

#include <string>
#include <vector>

class CsvWriter {
public:
	CsvWriter();
	virtual ~CsvWriter();

	void addRow(const std::vector<std::string>& cells);
	const std::string& getText() const;
	bool save(const std::string& fullpath) const;

	static std::string number(double value, int decimals);

private:
	std::string text;
};

#endif /* CSVWRITER_H_ */
