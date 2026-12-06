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
                    const std::string& room, const std::string& date,
                    const std::string& start, const std::string& end) {
    return Lecture(id, "Computer Science", teacherId, sectionId, room, date,
                   start, end);
}
}

int main() {
    BookingManager manager;
    const Section sectionA(1, "Section A", 30);
    const Section sectionB(2, "Section B", 25);
    const Room roomA("Room A", 40);
    const Room roomB("Room B", 35);
    const Room smallRoom("Small Room", 20);
    std::string reason;

    const Lecture first = makeLecture(1, 101, 1, "Room A", "2026-12-07",
                                      "09:00", "10:00");
    check("valid booking",
          manager.addLecture(first, sectionA, roomA, reason));

    const Lecture roomConflict = makeLecture(2, 102, 2, "Room A",
                                               "2026-12-07", "09:30", "10:30");
    check("room conflict rejected",
          !manager.addLecture(roomConflict, sectionB, roomA, reason) &&
              reason.find("Room conflict") != std::string::npos);

    const Lecture teacherConflict = makeLecture(3, 101, 2, "Room B",
                                                  "2026-12-07", "09:30", "10:30");
    check("teacher conflict rejected",
          !manager.addLecture(teacherConflict, sectionB, roomB, reason) &&
              reason.find("Teacher conflict") != std::string::npos);

    const Lecture sectionConflict = makeLecture(4, 102, 1, "Room B",
                                                  "2026-12-07", "09:30", "10:30");
    check("section conflict rejected",
          !manager.addLecture(sectionConflict, sectionA, roomB, reason) &&
              reason.find("Section conflict") != std::string::npos);

    const Lecture capacityConflict = makeLecture(5, 103, 2, "Small Room",
                                                   "2026-12-07", "11:00", "12:00");
    check("insufficient capacity rejected",
          !manager.addLecture(capacityConflict, sectionB, smallRoom, reason) &&
              reason.find("capacity") != std::string::npos);

    const Lecture invalidTiming = makeLecture(6, 104, 2, "Room B",
                                                "2026-12-07", "13:00", "12:00");
    check("invalid timing rejected",
          !manager.addLecture(invalidTiming, sectionB, roomB, reason) &&
              reason.find("Times") != std::string::npos);

    const Lecture moved = makeLecture(1, 101, 1, "Room B", "2026-12-07",
                                      "10:00", "11:00");
    check("reschedule succeeds when there is no conflict",
          manager.rescheduleLecture(1, moved, sectionA, roomB, reason) &&
              manager.getLectures()[0].getRoomName() == "Room B" &&
              manager.getLectures()[0].getStartTime() == "10:00");

    const Lecture secondBooking = makeLecture(7, 103, 2, "Room A",
                                               "2026-12-07", "11:00", "12:00");
    check("second independent booking",
          manager.addLecture(secondBooking, sectionB, roomA, reason));

    const Lecture conflictingMove = makeLecture(1, 101, 1, "Room A",
                                                  "2026-12-07", "11:30", "12:30");
    check("conflicting reschedule is rejected without changing lecture",
          !manager.rescheduleLecture(1, conflictingMove, sectionA, roomA, reason) &&
              reason.find("Room conflict") != std::string::npos &&
              manager.getLectures()[0].getRoomName() == "Room B");

    std::cout << "\n" << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
