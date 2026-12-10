#include "../include/BookingManager.h"
#include "../include/FileManager.h"

namespace {
bool isDigits(const std::string& value, std::size_t start, std::size_t count) {
    for (std::size_t index = start; index < start + count; ++index) {
        if (value[index] < '0' || value[index] > '9') {
            return false;
        }
    }
    return true;
}

bool isValidDate(const std::string& date) {
    if (date.size() != 10 || date[4] != '-' || date[7] != '-' ||
        !isDigits(date, 0, 4) || !isDigits(date, 5, 2) ||
        !isDigits(date, 8, 2)) {
        return false;
    }

    const int year = std::stoi(date.substr(0, 4));
    const int month = std::stoi(date.substr(5, 2));
    const int day = std::stoi(date.substr(8, 2));
    if (year < 1 || month < 1 || month > 12) {
        return false;
    }

    const bool leapYear = year % 400 == 0 || (year % 4 == 0 && year % 100 != 0);
    const int daysInMonth[] = {31, leapYear ? 29 : 28, 31, 30, 31, 30,
                               31, 31, 30, 31, 30, 31};
    return day >= 1 && day <= daysInMonth[month - 1];
}

bool isValidTime(const std::string& time) {
    if (time.size() != 5 || time[2] != ':' ||
        !isDigits(time, 0, 2) || !isDigits(time, 3, 2)) {
        return false;
    }

    const int hour = std::stoi(time.substr(0, 2));
    const int minute = std::stoi(time.substr(3, 2));
    return hour >= 0 && hour < 24 && minute >= 0 && minute < 60;
}

bool timesOverlap(const Lecture& first, const Lecture& second) {
    return first.getStartTime() < second.getEndTime() &&
           second.getStartTime() < first.getEndTime();
}
}

bool BookingManager::canBook(const Lecture& lecture, const Section& section,
                             const Room& room, std::string& reason,
                             int ignoredLectureId, bool ignoreLecture) const {
    if (!isValidDate(lecture.getDate())) {
        reason = "Date must be a valid calendar date in YYYY-MM-DD format.";
        return false;
    }
    if (!isValidTime(lecture.getStartTime()) ||
        !isValidTime(lecture.getEndTime()) ||
        lecture.getStartTime() >= lecture.getEndTime()) {
        reason = "Times must be valid HH:MM values, with start time before end time.";
        return false;
    }
    if (lecture.getSectionId() != section.getId()) {
        reason = "Lecture section ID does not match the supplied section.";
        return false;
    }
    if (lecture.getRoomName() != room.getName()) {
        reason = "Lecture room name does not match the supplied room.";
        return false;
    }
    if (lecture.getSessionType() != "Theory" &&
        lecture.getSessionType() != "Lab") {
        reason = "Session type must be Theory or Lab.";
        return false;
    }
    if (!room.canHost(lecture.getSessionType())) {
        reason = "Room type is unsuitable for this session.";
        return false;
    }
    if (!room.canFit(section.getStudentCount())) {
        reason = "Room capacity is insufficient for the section.";
        return false;
    }

    for (const Lecture& existing : lectures) {
        if ((ignoreLecture && existing.getId() == ignoredLectureId) ||
            existing.getDate() != lecture.getDate() ||
            !timesOverlap(lecture, existing)) {
            continue;
        }

        if (existing.getRoomName() == lecture.getRoomName()) {
            reason = "Room conflict: this room already has an overlapping lecture.";
            return false;
        }
        if (existing.getTeacherId() == lecture.getTeacherId()) {
            reason = "Teacher conflict: this teacher already has an overlapping lecture.";
            return false;
        }
        if (existing.getSectionId() == lecture.getSectionId()) {
            reason = "Section conflict: this section already has an overlapping lecture.";
            return false;
        }
    }

    reason.clear();
    return true;
}

bool BookingManager::addLecture(const Lecture& lecture, const Section& section,
                                const Room& room, std::string& reason) {
    for (const Lecture& existing : lectures) {
        if (existing.getId() == lecture.getId()) {
            reason = "A lecture with this ID already exists.";
            return false;
        }
    }

    if (!canBook(lecture, section, room, reason, 0, false)) {
        return false;
    }

    lectures.push_back(lecture);
    return true;
}

bool BookingManager::rescheduleLecture(int lectureId,
                                       const Lecture& updatedLecture,
                                       const Section& section,
                                       const Room& room,
                                       std::string& reason) {
    std::size_t lectureIndex = lectures.size();
    for (std::size_t index = 0; index < lectures.size(); ++index) {
        if (lectures[index].getId() == lectureId) {
            lectureIndex = index;
            break;
        }
    }

    if (lectureIndex == lectures.size()) {
        reason = "Lecture to reschedule was not found.";
        return false;
    }
    if (updatedLecture.getId() != lectureId) {
        reason = "Rescheduled lecture must keep its original ID.";
        return false;
    }
    if (!canBook(updatedLecture, section, room, reason, lectureId, true)) {
        return false;
    }

    lectures[lectureIndex] = updatedLecture;
    reason.clear();
    return true;
}

bool BookingManager::checkLectureAvailability(const Lecture& lecture,
                                             const Section& section,
                                             const Room& room,
                                             std::string& reason) const {
    return canBook(lecture, section, room, reason, 0, false);
}

const std::vector<Lecture>& BookingManager::getLectures() const {
    return lectures;
}

bool BookingManager::saveBookings(std::string& reason,
                                  const std::string& filePath) const {
    FileManager fileManager(filePath);
    return fileManager.saveLectures(lectures, reason);
}

bool BookingManager::loadBookings(std::string& reason,
                                  const std::string& filePath) {
    FileManager fileManager(filePath);
    std::vector<Lecture> loadedLectures;
    if (!fileManager.loadLectures(loadedLectures, reason)) {
        return false;
    }

    for (std::size_t currentIndex = 0;
         currentIndex < loadedLectures.size(); ++currentIndex) {
        const Lecture& current = loadedLectures[currentIndex];
        if (current.getSessionType() != "Theory" &&
            current.getSessionType() != "Lab") {
            reason = "Saved lecture has an invalid session type.";
            return false;
        }
        if (!isValidDate(current.getDate()) ||
            !isValidTime(current.getStartTime()) ||
            !isValidTime(current.getEndTime()) ||
            current.getStartTime() >= current.getEndTime()) {
            reason = "Saved lecture " + std::to_string(current.getId()) +
                     " has an invalid date or time.";
            return false;
        }

        for (std::size_t previousIndex = 0;
             previousIndex < currentIndex; ++previousIndex) {
            const Lecture& previous = loadedLectures[previousIndex];
            if (current.getId() == previous.getId()) {
                reason = "Saved timetable contains duplicate lecture IDs.";
                return false;
            }
            if (current.getDate() != previous.getDate() ||
                !timesOverlap(current, previous)) {
                continue;
            }

            if (current.getRoomName() == previous.getRoomName()) {
                reason = "Saved timetable contains an overlapping room booking.";
                return false;
            }
            if (current.getTeacherId() == previous.getTeacherId()) {
                reason = "Saved timetable contains an overlapping teacher booking.";
                return false;
            }
            if (current.getSectionId() == previous.getSectionId()) {
                reason = "Saved timetable contains an overlapping section booking.";
                return false;
            }
        }
    }

    lectures = loadedLectures;
    reason.clear();
    return true;
}
