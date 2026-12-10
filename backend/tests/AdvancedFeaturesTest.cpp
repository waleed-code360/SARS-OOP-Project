#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <vector>
#include "../include/BookingManager.h"
#include "../include/FileManager.h"
#include "../include/ScheduleAdvisor.h"

int main() {
    int passed = 0;
    int failed = 0;
    auto check = [&](const std::string& name, bool ok) {
        std::cout << (ok ? "PASS: " : "FAIL: ") << name << '\n';
        ok ? ++passed : ++failed;
    };

    std::vector<std::unique_ptr<Room>> rooms;
    rooms.push_back(std::make_unique<Classroom>("Classroom 1", 60));
    rooms.push_back(std::make_unique<LabRoom>("Lab A", 35));
    const Room& classroom = *rooms[0];
    const Room& lab = *rooms[1];
    const Section section(1, "CS-A", 30);
    std::string reason;
    BookingManager manager;

    check("polymorphic room types", classroom.getType() == "Classroom" &&
          lab.getType() == "Laboratory");
    check("polymorphic lab suitability", !classroom.canHost("Lab") &&
          lab.canHost("Lab") && lab.canHost("Theory"));

    Lecture practical(1, "OOP Practical", 101, 1, "Classroom 1",
                      "2026-12-07", "08:15", "10:15", "Lab");
    check("lab class rejected in theory classroom",
          !manager.addLecture(practical, section, classroom, reason) &&
          reason.find("Room type") != std::string::npos);

    Lecture labLecture(1, "OOP Practical", 101, 1, "Lab A",
                       "2026-12-07", "08:15", "10:15", "Lab");
    check("lab booking accepted in lab room",
          manager.addLecture(labLecture, section, lab, reason));

    Lecture badType(2, "Other", 102, 1, "Lab A",
                    "2026-12-07", "10:15", "12:15", "Workshop");
    check("unknown session type rejected",
          !manager.addLecture(badType, section, lab, reason));

    Lecture invalidLeap(2, "Other", 102, 1, "Lab A",
                        "2026-02-29", "10:15", "12:15");
    check("invalid leap date rejected",
          !manager.addLecture(invalidLeap, section, lab, reason));

    Lecture validLeap(2, "Other", 102, 1, "Lab A",
                      "2028-02-29", "10:15", "12:15");
    check("valid leap date accepted",
          manager.addLecture(validLeap, section, lab, reason));

    Lecture duplicate(1, "Another", 102, 1, "Classroom 1",
                      "2026-12-09", "08:15", "10:15");
    check("duplicate lecture ID rejected",
          !manager.addLecture(duplicate, section, classroom, reason));

    LabRoom labB("Lab B", 32);
    std::vector<const Room*> roomCatalog{&classroom, &lab, &labB};
    const auto alternatives = ScheduleAdvisor::findAlternatives(
        manager, roomCatalog, section, 101, "2026-12-07",
        "08:15", "10:15", "Lab");
    check("advisor suggests room avoiding conflict",
          !alternatives.empty() &&
          alternatives[0].roomName == "Lab B" &&
          alternatives[0].startTime == "10:15");
    check("advisor excludes theory classrooms for practical labs",
          std::all_of(alternatives.begin(), alternatives.end(),
                      [](const SuggestedSlot& slot) {
                          return slot.roomType == "Laboratory";
                      }));
    check("advisor supplies only valid capacity and duration",
          std::all_of(alternatives.begin(), alternatives.end(),
                      [](const SuggestedSlot& slot) {
                          return slot.capacity >= 30 &&
                                 slot.startTime < slot.endTime;
                      }));

    const auto testDir = std::filesystem::temp_directory_path() /
                         "sars_advanced_test";
    std::filesystem::create_directories(testDir);
    const auto newFile = (testDir / "bookings.txt").string();
    check("save current session types", manager.saveBookings(reason, newFile));

    BookingManager loaded;
    check("reload session type without losing data",
          loaded.loadBookings(reason, newFile) &&
          loaded.getLectures().size() == 2 &&
          loaded.getLectures()[0].getSessionType() == "Lab");

    std::ifstream saved(newFile);
    const std::string savedText((std::istreambuf_iterator<char>(saved)),
                                 std::istreambuf_iterator<char>());
    check("temporary file cleaned after atomic save",
          !std::filesystem::exists(newFile + ".tmp"));

    const auto oldFile = testDir / "old_format.txt";
    {
        std::ofstream old(oldFile);
        old << "9 \"Old lecture\" 101 1 \"Lab A\" "
               "\"2026-12-08\" \"09:00\" \"10:00\"\n";
    }
    BookingManager oldManager;
    check("backward compatible with original data file",
          oldManager.loadBookings(reason, oldFile.string()) &&
          oldManager.getLectures()[0].getSessionType() == "Theory");

    const auto broken = testDir / "broken.txt";
    {
        std::ofstream file(broken);
        file << "10 \"Incomplete lecture\" 101\n";
    }
    check("incomplete record rejected without replacing bookings",
          !loaded.loadBookings(reason, broken.string()) &&
          loaded.getLectures().size() == 2);

    const auto impossible = testDir / "cannot_replace";
    std::filesystem::create_directory(impossible);
    FileManager fileManager(impossible.string());
    check("failed file replacement reports an error",
          !fileManager.saveLectures(loaded.getLectures(), reason) &&
          !reason.empty() && std::filesystem::is_directory(impossible) &&
          !std::filesystem::exists(impossible.string() + ".tmp"));

    std::ifstream after(newFile);
    const std::string afterText((std::istreambuf_iterator<char>(after)),
                                 std::istreambuf_iterator<char>());
    check("a failed separate save does not corrupt earlier saved data",
          afterText == savedText);

    std::filesystem::remove_all(testDir);
    std::cout << "\n" << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
