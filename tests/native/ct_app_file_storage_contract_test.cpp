#include <cassert>
#include "../../projects/ct_transition_v0_1/ct_app_file_storage_contract.h"

int main()
{
    assert(commonAppFilePathValid("/records.json"));
    assert(commonAppFilePathValid("/data/sample.bin"));
    assert(!commonAppFilePathValid(nullptr));
    assert(!commonAppFilePathValid(""));
    assert(!commonAppFilePathValid("records.json"));
    assert(!commonAppFilePathValid("/../config"));
    assert(!commonAppFilePathValid("/data/../config"));
    assert(!commonAppFilePathValid("/data\\\\escape"));
    assert(!commonAppFilePathValid("/bad:name"));
    char longPath[66];
    for (unsigned i = 0; i < sizeof(longPath) - 1; ++i) longPath[i] = 'a';
    longPath[0] = '/';
    longPath[sizeof(longPath) - 1] = '\0';
    assert(!commonAppFilePathValid(longPath));
    return 0;
}
