
#pragma once
#include <string>

class Room {
private:
    std::string name;
    int capacity;

public:
    Room(std::string roomName, int roomCapacity);

    std::string getName() const;
    int getCapacity() const;

    bool canFit(int studentCount) const;
};
