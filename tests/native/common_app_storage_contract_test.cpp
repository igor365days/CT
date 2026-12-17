#include <assert.h>
#include <stddef.h>
#include "../../projects/ct_transition_v0_1/ct_app_storage_contract.h"

int main()
{
    assert(!commonAppStorageKeyValid(nullptr));
    assert(!commonAppStorageKeyValid(""));
    assert(commonAppStorageKeyValid("profiles"));
    assert(commonAppStorageKeyValid("123456789012345"));
    assert(!commonAppStorageKeyValid("1234567890123456"));

    assert(!commonAppStorageLengthValid(0));
    assert(commonAppStorageLengthValid(1));
    assert(commonAppStorageLengthValid(COMMON_APP_STORAGE_BLOB_MAX));
    assert(!commonAppStorageLengthValid(COMMON_APP_STORAGE_BLOB_MAX + 1));
    return 0;
}
