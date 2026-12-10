#pragma once
#include <string>

class Lecture {
private:
    int id;
    std::string subject;
    int teacherId;
    int sectionId;
    std::string roomName;
    std::string date;
    std::string startTime;
    std::string endTime;
    std::string sessionType;

public:
    Lecture(int lectureId, std::string lectureSubject, int lectureTeacherId,
            int lectureSectionId, std::string lectureRoomName,
            std::string lectureDate, std::string lectureStartTime,
            std::string lectureEndTime,
            std::string lectureSessionType = "Theory");

    int getId() const;
    std::string getSubject() const;
    int getTeacherId() const;
    int getSectionId() const;
    std::string getRoomName() const;
    std::string getDate() const;
    std::string getStartTime() const;
    std::string getEndTime() const;
    std::string getSessionType() const;
};
