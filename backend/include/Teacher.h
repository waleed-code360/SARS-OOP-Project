
#pragma once
#include <string>

class Teacher {
private:
    int id;
    std::string name;

public:
    Teacher(int teacherId, std::string teacherName);

    int getId() const;
    std::string getName() const;
};
