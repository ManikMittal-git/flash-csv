#include <cassert>
#include <memory>
#include <flashcsv/result.hpp>

using namespace std;

int main() {
    using namespace flashcsv;
    Result<int,Error> ok(42);
    assert(ok.has_value() && "error1");
    assert(ok.value() == 42 && "error2");

    Result<int,Error> err(Error::FileNotFound);
    assert(!err.has_value() && "error3");
    assert(err.error() == Error::FileNotFound && "error4");

    Result< unique_ptr<int>,Error> ptr_res(make_unique<int>(99));
    assert(ptr_res.has_value() && "error5");
    assert(*ptr_res.value() == 99 && "error6");

    const Result<int> idk(49);
    assert(idk && "error7");
    assert(idk.value() == 49 && "error8");
}
