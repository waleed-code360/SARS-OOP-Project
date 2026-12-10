#pragma once
#include <string>

class Room {
private:
    std::string name;
    int capacity;

public:
    Room(std::string roomName, int roomCapacity);
    virtual ~Room() = default;

    std::string getName() const;
    int getCapacity() const;
    bool canFit(int studentCount) const;
    virtual std::string getType() const;
    virtual bool canHost(const std::string& sessionType) const;
};

class Classroom : public Room {
public:
    using Room::Room;
    std::string getType() const override;
    bool canHost(const std::string& sessionType) const override;
};

class LabRoom : public Room {
public:
    using Room::Room;
    std::string getType() const override;
    bool canHost(const std::string& sessionType) const override;
};
