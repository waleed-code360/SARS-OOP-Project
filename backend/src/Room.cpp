
#include "../include/Room.h"

// Constructor
Room::Room(std::string roomName, int roomCapacity)
    : name(roomName), capacity(roomCapacity) {
}

// Return room name
std::string Room::getName() const {
    return name;
}

// Return room capacity
int Room::getCapacity() const {
    return capacity;
}

// Check if students can fit in the room
bool Room::canFit(int studentCount) const {
    return studentCount > 0 && studentCount <= capacity;
}
