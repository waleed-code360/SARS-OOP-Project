#pragma once
#include <string>
#include <vector>
#include "BookingManager.h"
#include "Room.h"
#include "Section.h"

struct SuggestedSlot {
    std::string date;
    std::string startTime;
    std::string endTime;
    std::string roomName;
    std::string roomType;
    int capacity;
};

class ScheduleAdvisor {
public:
    static std::vector<SuggestedSlot> findAlternatives(
        const BookingManager& manager,
        const std::vector<const Room*>& rooms,
        const Section& section,
        int teacherId,
        const std::string& date,
        const std::string& startTime,
        const std::string& endTime,
        const std::string& sessionType);
};
