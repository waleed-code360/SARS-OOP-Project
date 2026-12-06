#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include "../include/BookingManager.h"

namespace {
int passed = 0;
int failed = 0;

void check(const std::string& name, bool condition) {
    if (condition) {
        ++passed;
        std::cout << "PASS: " << name << "\n";
    } else {
        ++failed;
        std::cout << "FAIL: " << name << "\n";
    }
}

Lecture makeLecture(int id, int teacherId, int sectionId,
                    const std::string& subject, const std::string& room,
                    const std::string& start, const std::string& end) {
    return Lecture(id, subject, teacherId, sectionId, room, "2026-12-07",
                   start, end);
}
}

int main() {
    const std::string uniqueName =
        "data/lecture_bookings_test_" +
        std::to_string(std::chrono::steady_clock::now()
                           .time_since_epoch()
                           .count()) +
        ".txt";
    const std::string missingFile = uniqueName + ".missing";
    const Section sectionA(1, "Section A", 30);
    const Section sectionB(2, "Section B", 25);
    const Room roomA("Room A", 40);
    const Room roomB("Room B", 35);
    std::string reason;

    BookingManager manager;
    check("missing file loads as an empty timetable",
          manager.loadBookings(reason, missingFile) &&
              manager.getLectures().empty());

    const Lecture first = makeLecture(
        1, 101, 1, "Object Oriented Programming", "Room A", "09:00", "10:00");
    check("booking added before saving",
          manager.addLecture(first, sectionA, roomA, reason));
    check("bookings saved to a file",
          manager.saveBookings(reason, uniqueName));

    BookingManager loadedManager;
    check("saved lecture loads with all details",
          loadedManager.loadBookings(reason, uniqueName) &&
              loadedManager.getLectures().size() == 1 &&
              loadedManager.getLectures()[0].getSubject() ==
                  "Object Oriented Programming" &&
              loadedManager.getLectures()[0].getRoomName() == "Room A" &&
              loadedManager.getLectures()[0].getTeacherId() == 101 &&
              loadedManager.getLectures()[0].getSectionId() == 1 &&
              loadedManager.getLectures()[0].getDate() == "2026-12-07" &&
              loadedManager.getLectures()[0].getStartTime() == "09:00" &&
              loadedManager.getLectures()[0].getEndTime() == "10:00");

    const Lecture moved = makeLecture(
        1, 101, 1, "Object Oriented Programming", "Room B", "10:00", "11:00");
    check("lecture rescheduled",
          loadedManager.rescheduleLecture(1, moved, sectionA, roomB, reason));
    check("rescheduled timetable saved",
          loadedManager.saveBookings(reason, uniqueName));

    BookingManager reloadedManager;
    check("rescheduled details persist after reloading",
          reloadedManager.loadBookings(reason, uniqueName) &&
              reloadedManager.getLectures().size() == 1 &&
              reloadedManager.getLectures()[0].getRoomName() == "Room B" &&
              reloadedManager.getLectures()[0].getStartTime() == "10:00");

    const Lecture roomConflict = makeLecture(
        2, 102, 2, "Mathematics", "Room B", "10:30", "11:30");
    check("loaded timetable still rejects conflicting bookings",
          !reloadedManager.addLecture(roomConflict, sectionB, roomB, reason) &&
              reason.find("Room conflict") != std::string::npos);

    {
        std::ofstream malformed(uniqueName, std::ios::trunc);
        malformed << "this is not a valid lecture record\n";
    }
    check("malformed file is rejected without replacing loaded timetable",
          !reloadedManager.loadBookings(reason, uniqueName) &&
              !reason.empty() && reloadedManager.getLectures().size() == 1 &&
              reloadedManager.getLectures()[0].getRoomName() == "Room B");

    std::error_code removeError;
    std::filesystem::remove(uniqueName, removeError);
    if (removeError) {
        std::cerr << "Could not remove test file: " << removeError.message()
                  << "\n";
        ++failed;
    }

    std::cout << "\n" << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
