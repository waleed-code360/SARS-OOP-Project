#include "../include/Section.h"

Section::Section(int sectionId, std::string sectionName, int count)
    : id(sectionId), name(sectionName), studentCount(count) {
}

int Section::getId() const {
    return id;
}

std::string Section::getName() const {
    return name;
}

int Section::getStudentCount() const {
    return studentCount;
}
