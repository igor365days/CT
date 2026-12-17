#include <assert.h>
#include <string.h>
#include "../../projects/ct_transition_v0_1/ct_app_web_action_contract.h"

int main()
{
    CommonApplicationWebAction action = {};
    assert(COMMON_APP_WEB_ACTION_RESPONSE_CAPACITY == 516);
    assert(!commonAppWebActionNameValid(nullptr));
    assert(!commonAppWebActionNameValid(""));
    assert(!commonAppWebActionNameValid("bad action"));
    assert(!commonAppWebActionNameValid("bad/action"));
    assert(commonAppWebActionNameValid("profile-save_1"));
    assert(!commonAppWebActionNameValid("123456789012345678901234"));

    assert(commonAppWebActionPayloadValid(nullptr, 0));
    assert(commonAppWebActionPayloadValid("x", 1));
    assert(commonAppWebActionPayloadValid("123456789012345678901234567890", 30));
    assert(!commonAppWebActionPayloadValid(nullptr, 1));
    assert(!commonAppWebActionPayloadValid("x", COMMON_APP_WEB_ACTION_PAYLOAD_MAX + 1));
    const char embeddedNull[] = {'a', '\0', 'b'};
    assert(!commonAppWebActionPayloadValid(embeddedNull, sizeof(embeddedNull)));

    assert(!commonAppWebActionPrepare(action, 0, "ping", nullptr, 0));
    assert(!commonAppWebActionPrepare(action, 1, "bad action", nullptr, 0));
    assert(commonAppWebActionPrepare(action, 7, "profile-save", "id=1", 4));
    assert(action.sequence == 7);
    assert(strcmp(action.name, "profile-save") == 0);
    assert(strcmp(action.payload, "id=1") == 0);
    assert(action.payloadLength == 4);
    assert(commonAppWebActionPrepare(action, 8, "refresh", nullptr, 0));
    assert(action.sequence == 8);
    assert(action.payload[0] == '\0');
    assert(action.payloadLength == 0);
    return 0;
}
