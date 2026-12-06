#include "../include/FileManager.h"
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>

namespace {
bool containsLineBreak(const std::string& value) {
    return value.find('\n') != std::string::npos ||
           value.find('\r') != std::string::npos;
}
}

FileManager::FileManager(std::string path) : filePath(path) {
}

bool FileManager::saveLectures(const std::vector<Lecture>& lectures,
                               std::string& reason) const {
    for (const Lecture& lecture : lectures) {
        if (containsLineBreak(lecture.getSubject()) ||
            containsLineBreak(lecture.getRoomName()) ||
            containsLineBreak(lecture.getDate()) ||
            containsLineBreak(lecture.getStartTime()) ||
            containsLineBreak(lecture.getEndTime())) {
            reason = "Lecture text fields cannot contain line breaks.";
            return false;
        }
    }

    const std::filesystem::path path(filePath);
    const std::filesystem::path parentPath = path.parent_path();
    std::error_code fileError;
    if (!parentPath.empty()) {
        std::filesystem::create_directories(parentPath, fileError);
        if (fileError) {
            reason = "Could not create data folder: " + fileError.message();
            return false;
        }
    }

    std::ofstream output(filePath, std::ios::out | std::ios::trunc);
    if (!output.is_open()) {
        reason = "Could not open booking file for writing: " + filePath;
        return false;
    }

    for (const Lecture& lecture : lectures) {
        output << lecture.getId() << ' '
               << std::quoted(lecture.getSubject()) << ' '
               << lecture.getTeacherId() << ' '
               << lecture.getSectionId() << ' '
               << std::quoted(lecture.getRoomName()) << ' '
               << std::quoted(lecture.getDate()) << ' '
               << std::quoted(lecture.getStartTime()) << ' '
               << std::quoted(lecture.getEndTime()) << '\n';
    }

    output.flush();
    if (!output) {
        reason = "Could not finish writing booking file: " + filePath;
        return false;
    }

    reason.clear();
    return true;
}

bool FileManager::loadLectures(std::vector<Lecture>& lectures,
                               std::string& reason) const {
    std::error_code fileError;
    const bool fileExists = std::filesystem::exists(filePath, fileError);
    if (fileError) {
        reason = "Could not check booking file: " + fileError.message();
        return false;
    }
    if (!fileExists) {
        lectures.clear();
        reason.clear();
        return true;
    }

    std::ifstream input(filePath);
    if (!input.is_open()) {
        reason = "Could not open booking file for reading: " + filePath;
        return false;
    }

    std::vector<Lecture> loadedLectures;
    std::string line;
    std::size_t lineNumber = 0;
    while (std::getline(input, line)) {
        ++lineNumber;
        std::istringstream row(line);

        int id;
        int teacherId;
        int sectionId;
        std::string subject;
        std::string roomName;
        std::string date;
        std::string startTime;
        std::string endTime;

        if (!(row >> id >> std::quoted(subject) >> teacherId >> sectionId >>
              std::quoted(roomName) >> std::quoted(date) >>
              std::quoted(startTime) >> std::quoted(endTime))) {
            row >> std::ws;
            if (row.eof()) {
                continue;
            }
            reason = "Malformed booking file at line " +
                     std::to_string(lineNumber) + ".";
            return false;
        }

        row >> std::ws;
        if (!row.eof()) {
            reason = "Unexpected extra data at line " +
                     std::to_string(lineNumber) + ".";
            return false;
        }

        loadedLectures.emplace_back(id, subject, teacherId, sectionId,
                                    roomName, date, startTime, endTime);
    }

    if (input.bad()) {
        reason = "An error occurred while reading booking file: " + filePath;
        return false;
    }

    lectures = loadedLectures;
    reason.clear();
    return true;
}
