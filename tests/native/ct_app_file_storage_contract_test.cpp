#include <cassert>
#include "../../projects/ct_transition_v0_1/ct_app_file_storage_contract.h"

int main()
{
    assert(commonAppFilePathValid("/products.json"));
    assert(commonAppFilePathValid("/templates/working.zpl"));
    assert(!commonAppFilePathValid(nullptr));
    assert(!commonAppFilePathValid(""));
    assert(!commonAppFilePathValid("products.json"));
    assert(!commonAppFilePathValid("/../config"));
    assert(!commonAppFilePathValid("/templates/../config"));
    assert(!commonAppFilePathValid("/templates\\\\escape"));
    assert(!commonAppFilePathValid("/bad:name"));
    char longPath[66];
    for (unsigned i = 0; i < sizeof(longPath) - 1; ++i) longPath[i] = 'a';
    longPath[0] = '/';
    longPath[sizeof(longPath) - 1] = '\0';
    assert(!commonAppFilePathValid(longPath));
    return 0;
}
