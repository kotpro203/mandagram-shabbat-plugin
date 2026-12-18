#include "mandagram_plugin.h"
#include <assert.h>
#include <stddef.h>

static int registered_hooks;

static int32_t register_hook(MessageBeforeSendFn before, MessageAfterSendFn after,
                             uintptr_t user_data) {
    (void)after;
    (void)user_data;
    assert(before != NULL);
    return ++registered_hooks;
}

int main(void) {
    PluginApi api = { .register_message_send_hook = register_hook };
    assert(mandagram_plugin_metadata() != NULL);

    assert(mandagram_plugin_init(&api));
    assert(mandagram_plugin_init(&api));
    assert(registered_hooks == 1);

    mandagram_plugin_deinit();
    mandagram_plugin_deinit();
    assert(mandagram_plugin_init(&api));
    assert(registered_hooks == 2);
    mandagram_plugin_deinit();
    return 0;
}
