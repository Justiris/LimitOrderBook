#include "../include/OrderPipeline.hpp"
#include "../include/Book.hpp"
#include "../include/Limit.hpp"
#include "../include/Order.hpp"
#include <chrono>
#include <iostream>

int main() {
    Book* book = new Book();

    OrderPipeline orderPipeline(book);

    // Start measuring time
    auto start = std::chrono::high_resolution_clock::now();

    orderPipeline.processOrdersFromFile("../data/input.txt");

    // Stop measuring time
    auto stop = std::chrono::high_resolution_clock::now();

    // Calculate the duration
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(stop - start);

    std::cout << "Time taken to process orders: " << duration.count() << " milliseconds" << std::endl;

    delete book;
    return 0;
}