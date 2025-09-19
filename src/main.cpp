#include "../include/OrderPipeline.hpp"
#include "../include/Book.hpp"
#include "../include/Limit.hpp"
#include "../include/Order.hpp"
#include <chrono>
#include <iostream>

int main() {
    Book* book = new Book();

    OrderPipeline orderPipeline(book);

    // Start wall-clock timing to measure processing performance of the
    // input trace. This is a simple benchmark used by the README.
    auto start = std::chrono::high_resolution_clock::now();

    orderPipeline.processOrdersFromFile("../data/input.txt");

    // End timing and compute elapsed milliseconds.
    auto end = std::chrono::high_resolution_clock::now();
    auto duration = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);

    std::cout << "Time taken to process orders: " << duration.count() << " milliseconds" << std::endl;

    // Clean up heap-allocated Book instance. All internally owned Orders and
    // Limits will be deleted by Book's destructor.
    delete book;
    return 0;
}