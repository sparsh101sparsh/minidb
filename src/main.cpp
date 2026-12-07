#include "minidb/shell.hpp"

#include <iostream>

int main() {
    return minidb::shell(std::cin, std::cout);
}
