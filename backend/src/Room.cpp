#include "../include/Room.h"

Room::Room(std::string roomName, int roomCapacity)
    : name(roomName), capacity(roomCapacity) {
}

std::string Room::getName() const {
    return name;
}

int Room::getCapacity() const {
    return capacity;
}

bool Room::canFit(int studentCount) const {
    return studentCount > 0 && studentCount <= capacity;
}

std::string Room::getType() const {
    return "Classroom";
}

bool Room::canHost(const std::string& sessionType) const {
    return sessionType == "Theory";
}

std::string Classroom::getType() const {
    return "Classroom";
}

bool Classroom::canHost(const std::string& sessionType) const {
    return sessionType == "Theory";
}

std::string LabRoom::getType() const {
    return "Laboratory";
}

bool LabRoom::canHost(const std::string& sessionType) const {
    return sessionType == "Theory" || sessionType == "Lab";
}
