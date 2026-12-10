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
    bool checkLectureAvailability(const Lecture& lecture,
                                  const Section& section, const Room& room,
                                  std::string& reason) const;
    bool saveBookings(
        std::string& reason,
        const std::string& filePath = "data/lecture_bookings.txt") const;
    bool loadBookings(
        std::string& reason,
        const std::string& filePath = "data/lecture_bookings.txt");

    const std::vector<Lecture>& getLectures() const;
};
