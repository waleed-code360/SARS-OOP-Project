#include "../include/ScheduleAdvisor.h"
#include <algorithm>
#include <ctime>
#include <iomanip>
#include <set>
#include <sstream>

namespace {
int asMinutes(const std::string& time) {
    return std::stoi(time.substr(0, 2)) * 60 +
           std::stoi(time.substr(3, 2));
}

std::string asTime(int minutes) {
    std::ostringstream output;
    output << std::setw(2) << std::setfill('0') << minutes / 60
           << ':' << std::setw(2) << minutes % 60;
    return output.str();
}

std::string afterDays(const std::string& date, int days) {
    std::tm day{};
    day.tm_year = std::stoi(date.substr(0, 4)) - 1900;
    day.tm_mon = std::stoi(date.substr(5, 2)) - 1;
    day.tm_mday = std::stoi(date.substr(8, 2)) + days;
    day.tm_hour = 12;
    std::mktime(&day);
    std::ostringstream output;
    output << std::put_time(&day, "%Y-%m-%d");
    return output.str();
}
}

std::vector<SuggestedSlot> ScheduleAdvisor::findAlternatives(
    const BookingManager& manager,
    const std::vector<const Room*>& rooms,
    const Section& section,
    int teacherId,
    const std::string& date,
    const std::string& startTime,
    const std::string& endTime,
    const std::string& sessionType) {

    const int duration = asMinutes(endTime) - asMinutes(startTime);
    if (duration <= 0 || duration > 180) {
        return {};
    }

    std::vector<const Room*> suitable;
    for (const Room* room : rooms) {
        if (room->canFit(section.getStudentCount()) &&
            room->canHost(sessionType)) {
            suitable.push_back(room);
        }
    }
    std::sort(suitable.begin(), suitable.end(), [&section](const Room* a,
                                                            const Room* b) {
        const int extraA = a->getCapacity() - section.getStudentCount();
        const int extraB = b->getCapacity() - section.getStudentCount();
        return extraA == extraB
                   ? a->getName() < b->getName()
                   : extraA < extraB;
    });

    const std::vector<int> times{asMinutes(startTime), 495, 615, 735, 855};
    std::vector<SuggestedSlot> suggestions;
    std::string reason;

    for (int day = 0; day < 3 && suggestions.size() < 6; ++day) {
        const std::string currentDate = afterDays(date, day);
        std::set<int> checked;
        for (int start : times) {
            if (start < 495 || start + duration > 975 ||
                !checked.insert(start).second) {
                continue;
            }
            int matches = 0;
            for (const Room* room : suitable) {
                const Lecture candidate(-1, "Suggestion", teacherId,
                                        section.getId(), room->getName(),
                                        currentDate, asTime(start),
                                        asTime(start + duration), sessionType);
                if (!manager.checkLectureAvailability(
                        candidate, section, *room, reason)) {
                    continue;
                }
                suggestions.push_back({currentDate, candidate.getStartTime(),
                                       candidate.getEndTime(), room->getName(),
                                       room->getType(), room->getCapacity()});
                ++matches;
                if (matches == 2 || suggestions.size() == 6) {
                    break;
                }
            }
            if (suggestions.size() == 6) {
                break;
            }
        }
    }
    return suggestions;
}
