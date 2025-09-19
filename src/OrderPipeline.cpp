#include "../include/Limit.hpp"
#include "../include/Order.hpp"
#include "../include/Book.hpp"
#include "../include/OrderPipeline.hpp"
#include <fstream>
#include <sstream>
#include <string>
#include <chrono>
#include <iostream>
// Logging stream used to write CSV-style execution traces. Set during
// processing to write output to a file.
std::ostream* OrderPipeline::logStream = nullptr;

OrderPipeline::OrderPipeline(Book* book) : book(book) {}

void OrderPipeline::processOrdersFromFile(const std::string& filename) 
{
        /*
        Process orders from a text file where each line is a space-separated
        record. The first token is a numeric message type:
            0: AddOrderRequest (input: orderId buyOrSell shares limitPrice)
            1: CancelOrderRequest (input: orderId)

        The implementation writes output events to ../data/output.txt using a
        simple CSV-style trace format understood by the project's tests.
        */
    std::ifstream file(filename);
    if (!file.is_open()) {
        std::cerr << "Error opening file: " << filename << std::endl;
        return;
    }

    // Truncate and open the output trace file for this run. The path is
    // relative to the binary; tests assume ../data/output.txt for
    // comparison with expected traces.
    std::ofstream os("../data/output.txt", std::ios::trunc);
    if (!os.is_open()) {
        std::cerr << "Error opening CSV file for writing." << std::endl;
        return;
    }

    // Initialize the module-wide logStream and propagate it to the core
    // data structures so they can emit execution trace records.
    logStream = &os;
    Book::setLogStream(logStream);
    Limit::setLogStream(logStream);
    Order::setLogStream(logStream);

    std::string line;
    while (std::getline(file, line)) {
        std::istringstream iss(line);
        std::string orderType;
        iss >> orderType;

        if (orderType == "0") processAddOrderRequest(iss);
        else if (orderType == "1") processCancelOrderRequest(iss);
        else std::cerr << "Unknown order type: " << orderType << std::endl;
    }

    std::cout << "Total executed orders: " << book->executedOrdersCount << std::endl;
    std::cout << "Total AVL tree balance operations: " << book->AVLTreeBalanceCount << std::endl;
    file.close();
    os.close();
}

void OrderPipeline::processAddOrderRequest(std::istringstream& iss) {
    int orderId, shares;
    bool buyOrSell;
    float limitPrice;
    iss >> orderId >> buyOrSell >> shares >> limitPrice;
    book->addOrderRequest(orderId, buyOrSell, shares, limitPrice);
}

void OrderPipeline::processCancelOrderRequest(std::istringstream& iss) {
    int orderId;
    iss >> orderId;
    book->cancelOrderRequest(orderId);
}