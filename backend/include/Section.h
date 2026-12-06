#pragma once
#include <string>

class Section {
private:
    int id;
    std::string name;
    int studentCount;

public:
    Section(int sectionId, std::string sectionName, int count);

    int getId() const;
    std::string getName() const;
    int getStudentCount() const;
};
