
#include <iostream>
#include <string>
#include "../include/BookingManager.h"
#include "../include/Room.h"

int main() {
    BookingManager bookingManager;
    std::string reason;
    if (!bookingManager.loadBookings(reason)) {
        std::cerr << "Could not load saved bookings: " << reason << "\n";
    } else {
        std::cout << "Loaded " << bookingManager.getLectures().size()
                  << " saved lecture(s)\n";
    }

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
