#include <string_view>
#include <vector>
#include <flashcsv/parser.hpp>
#include <cassert>
#include <cstdint>
#include <cmath>
#include <flashcsv/mapped_file.hpp>

using namespace std;

vector < vector < string_view >> collect (const flashcsv::Parser& parser) {
    vector < vector < string_view >> temp;
    for (flashcsv::Row row : parser) {
        vector < string_view > temp2;
        for (flashcsv::Field field : row) {
            temp2.push_back(field.view());
        }
        temp.push_back(temp2);
    }
    return temp;
}

int main() {
    using namespace flashcsv;
    Row temp1("AAPL,182.5,100");
    Row temp2("only_one");
    Row temp3("a,,c");
    Row temp4("a,b,");
    Row temp5("");
    vector < string_view > one,two,three,four,five;
    for (Field field : temp1) {
        one.push_back(field.view());
    }
    for (Field field : temp2) {
        two.push_back(field.view());
    }
    for (Field field : temp3) {
        three.push_back(field.view());
    }
    for (Field field : temp4) {
        four.push_back(field.view());
    }
    for (Field field : temp5) {
        five.push_back(field.view());
    }

    assert((one == vector <string_view >{"AAPL","182.5","100"}));
    assert((two == vector < string_view > {"only_one"}));
    assert((three == vector < string_view > {"a","","c"}));
    assert((four == vector < string_view > {"a","b",""}));
    assert((five == vector < string_view > {}));

    assert((collect(Parser("ticker,price\nAAPL,182.5\nNVDA,950.2\n")) == vector<vector<string_view>>{{"ticker","price"},{"AAPL","182.5"},{"NVDA","950.2"}}));
    assert((collect(Parser("a,b\nc,d")) == vector<vector<string_view>>{{"a","b"},{"c","d"}}));
    assert((collect(Parser("a,b\r\nc,d\r\n")) == vector<vector<string_view>>{{"a","b"},{"c","d"}}));
    assert((collect(Parser("")) == vector<vector<string_view>>{}));

    auto res = MappedFile::open("data/test_valid.csv");
    assert(res.has_value());
    assert((collect(Parser(res.value().view())) == vector<vector<string_view>>{{"a","b","c"},{"1","2","3"}}));

    auto i1 = Field("42").as<int>();
    assert(i1.has_value() && i1.value() == 42);
    auto i2 = Field("-100").as<int64_t>();
    assert(i2.has_value() && i2.value() == -100);
    auto i3 = Field("0").as<int>();
    assert(i3.has_value() && i3.value() == 0);

    auto d1 = Field("182.5").as<double>();
    assert(d1.has_value() && d1.value() == 182.5);
    auto d2 = Field("-0.0025").as<double>();
    assert(d2.has_value() && std::abs(d2.value() - (-0.0025)) < 1e-12);
    auto d3 = Field("1e5").as<double>();
    assert(d3.has_value() && d3.value() == 100000.0);

    auto e1 = Field("").as<int>();
    assert(!e1 && e1.error() == Error::InvalidNumber);
    auto e2 = Field("AAPL").as<double>();
    assert(!e2 && e2.error() == Error::InvalidNumber);

    auto g1 = Field("123abc").as<int>();
    assert(!g1 && g1.error() == Error::InvalidNumber);
    auto g2 = Field("12.5xyz").as<double>();
    assert(!g2 && g2.error() == Error::InvalidNumber);

    auto flow = Field("99999999999999999999999999").as<int64_t>();
    assert(!flow && flow.error() == Error::InvalidNumber);

    Row trade("AAPL,182.5,100");
    auto it = trade.begin();
    assert((*it).view() == "AAPL");
    ++it;
    auto price = (*it).as<double>();
    it++;
    auto quantity = (*it).as<int64_t>();
    assert(price.has_value() && quantity.has_value());
    assert(std::abs(price.value() * quantity.value() - 18250.0) < 1e-9);

    

    return 0;
}
