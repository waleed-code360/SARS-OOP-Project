#pragma once
#include <string>
#include <vector>
#include "Lecture.h"
#include "Room.h"
#include "Section.h"

class BookingManager {
private:
    std::vector<Lecture> lectures;

    bool canBook(const Lecture& lecture, const Section& section,
                 const Room& room, std::string& reason,
                 int ignoredLectureId, bool ignoreLecture) const;

public:
    bool addLecture(const Lecture& lecture, const Section& section,
                    const Room& room, std::string& reason);
    bool rescheduleLecture(int lectureId, const Lecture& updatedLecture,
                           const Section& section, const Room& room,
                           std::string& reason);

    const std::vector<Lecture>& getLectures() const;
};
