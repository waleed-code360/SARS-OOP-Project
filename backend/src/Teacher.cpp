#include "../include/Teacher.h"

Teacher::Teacher(int teacherId, std::string teacherName)
    : id(teacherId), name(teacherName) {
}

int Teacher::getId() const {
    return id;
}

std::string Teacher::getName() const {
    return name;
}
