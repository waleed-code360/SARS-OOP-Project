#pragma once
#include <string>
#include <vector>
#include "Lecture.h"

class FileManager {
private:
    std::string filePath;

public:
    explicit FileManager(std::string path = "data/lecture_bookings.txt");

    bool saveLectures(const std::vector<Lecture>& lectures,
                      std::string& reason) const;
    bool loadLectures(std::vector<Lecture>& lectures,
                      std::string& reason) const;
};
