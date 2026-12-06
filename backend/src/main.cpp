
#include <iostream>
#include "../include/Room.h"

int main() {
    // Create a Room object
    Room labA("LAB A", 65);

    // Display room information
    std::cout << "Room: " << labA.getName() << "\n";
    std::cout << "Capacity: " << labA.getCapacity() << "\n";

    // Test room capacity
    if (labA.canFit(58)) {
        std::cout << "58 students: Booking allowed\n";
    } else {
        std::cout << "58 students: Room too small\n";
    }

    if (labA.canFit(70)) {
        std::cout << "70 students: Booking allowed\n";
    } else {
        std::cout << "70 students: Room too small\n";
    }

    return 0;
}
