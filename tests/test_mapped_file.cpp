#include <flashcsv/mapped_file.hpp>
#include <fstream>
#include <iostream>
#include <cassert>

using namespace std;

int main() {
    using namespace flashcsv;
    
    {
        ofstream temp1("data/test_valid.csv");
        temp1 << "a,b,c\n1,2,3\n";
    }

    {
        ofstream temp2("data/test_empty.csv");
    }

    auto res = flashcsv::MappedFile::open("data/test_valid.csv");
    assert(res.has_value());
    assert(res.value().size() == 12);
    assert(res.value().view() == "a,b,c\n1,2,3\n");
    auto res2 = flashcsv::MappedFile::open("data/does_not_exist.csv");
    assert(!res2);
    assert(res2.error() == Error::FileNotFound);
    auto res3 = flashcsv::MappedFile::open(".");
    assert(!res3);
    assert(res3.error() == Error::InvalidFile);
    auto res4 = flashcsv::MappedFile::open("data/test_empty.csv");
    assert(res4.has_value());
    assert(res4.value().size() == 0);
    assert(res4.value().view().empty());
    flashcsv::MappedFile moved = std::move(res.value());
    assert(moved.view() == "a,b,c\n1,2,3\n");
    assert(res.value().size() == 0);

    {
        ofstream temp3("data/test_valid2.csv");
        temp3 << "x,y\n";
    }

    auto a = flashcsv::MappedFile::open("data/test_valid.csv");
    auto b = flashcsv::MappedFile::open("data/test_valid2.csv");
    assert(a && b);
    flashcsv::MappedFile f1 = std::move(a.value());
    flashcsv::MappedFile f2 = std::move(b.value());

    f1 = std::move(f2);
    assert(f1.view() == "x,y\n");
    assert(f1.size() == 4);
    assert(f2.size() == 0);
    assert(f2.view().empty());

}