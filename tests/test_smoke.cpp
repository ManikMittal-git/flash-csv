#include <cassert>
#include <flashcsv/flashcsv.hpp>

int main() {
    flashcsv::Parser parser("a,b\n1,2\n");
    int rows = 0;
    for (auto row : parser) {
        (void)row;
        ++rows;
    }
    assert(rows == 2);
    return 0;
}