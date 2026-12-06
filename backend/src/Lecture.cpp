#include "../include/Lecture.h"

Lecture::Lecture(int lectureId, std::string lectureSubject,
                 int lectureTeacherId, int lectureSectionId,
                 std::string lectureRoomName, std::string lectureDate,
                 std::string lectureStartTime, std::string lectureEndTime)
    : id(lectureId), subject(lectureSubject), teacherId(lectureTeacherId),
      sectionId(lectureSectionId), roomName(lectureRoomName),
      date(lectureDate), startTime(lectureStartTime), endTime(lectureEndTime) {
}

int Lecture::getId() const {
    return id;
}

std::string Lecture::getSubject() const {
    return subject;
}

int Lecture::getTeacherId() const {
    return teacherId;
}

int Lecture::getSectionId() const {
    return sectionId;
}

std::string Lecture::getRoomName() const {
    return roomName;
}

std::string Lecture::getDate() const {
    return date;
}

std::string Lecture::getStartTime() const {
    return startTime;
}

std::string Lecture::getEndTime() const {
    return endTime;
}
