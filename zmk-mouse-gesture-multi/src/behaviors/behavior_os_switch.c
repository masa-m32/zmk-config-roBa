/*
 * OS switch behavior
 *
 * Invokes the first binding normally (Mac), and the second binding when the
 * keyboard is currently sending to the BLE profile given in `alt-profile`
 * (XREAL AURA / Android XR). The decision is made at key press time from the
 * selected output endpoint, so it follows BT profile changes automatically
 * and survives reboots / deep sleep without any stored state.
 *
 * SPDX-License-Identifier: MIT
 */

#define DT_DRV_COMPAT zmk_behavior_os_switch

#include <zephyr/device.h>
#include <drivers/behavior.h>
#include <zephyr/logging/log.h>
#include <zmk/behavior.h>
#include <zmk/endpoints.h>

LOG_MODULE_DECLARE(zmk, CONFIG_ZMK_LOG_LEVEL);

#if DT_HAS_COMPAT_STATUS_OKAY(DT_DRV_COMPAT)

struct behavior_os_switch_config {
    struct zmk_behavior_binding default_binding;
    struct zmk_behavior_binding alt_binding;
    int alt_profile;
};

struct behavior_os_switch_data {
    const struct zmk_behavior_binding *pressed_binding;
};

static bool os_switch_alt_active(const struct behavior_os_switch_config *cfg) {
    struct zmk_endpoint_instance ep = zmk_endpoints_selected();
    return ep.transport == ZMK_TRANSPORT_BLE && ep.ble.profile_index == cfg->alt_profile;
}

static int on_os_switch_binding_pressed(struct zmk_behavior_binding *binding,
                                        struct zmk_behavior_binding_event event) {
    const struct device *dev = zmk_behavior_get_binding(binding->behavior_dev);
    const struct behavior_os_switch_config *cfg = dev->config;
    struct behavior_os_switch_data *data = dev->data;

    data->pressed_binding =
        os_switch_alt_active(cfg) ? &cfg->alt_binding : &cfg->default_binding;

    return zmk_behavior_invoke_binding(data->pressed_binding, event, true);
}

static int on_os_switch_binding_released(struct zmk_behavior_binding *binding,
                                         struct zmk_behavior_binding_event event) {
    const struct device *dev = zmk_behavior_get_binding(binding->behavior_dev);
    const struct behavior_os_switch_config *cfg = dev->config;
    struct behavior_os_switch_data *data = dev->data;

    const struct zmk_behavior_binding *pressed = data->pressed_binding;
    if (pressed == NULL) {
        pressed = os_switch_alt_active(cfg) ? &cfg->alt_binding : &cfg->default_binding;
    }
    data->pressed_binding = NULL;

    return zmk_behavior_invoke_binding(pressed, event, false);
}

static const struct behavior_driver_api behavior_os_switch_driver_api = {
    .binding_pressed = on_os_switch_binding_pressed,
    .binding_released = on_os_switch_binding_released,
#if IS_ENABLED(CONFIG_ZMK_BEHAVIOR_METADATA)
    .get_parameter_metadata = zmk_behavior_get_empty_param_metadata,
#endif
};

#define _OS_SWITCH_ENTRY(idx, node)                                                                \
    {                                                                                              \
        .behavior_dev = DEVICE_DT_NAME(DT_INST_PHANDLE_BY_IDX(node, bindings, idx)),               \
        .param1 = COND_CODE_0(DT_INST_PHA_HAS_CELL_AT_IDX(node, bindings, idx, param1), (0),       \
                              (DT_INST_PHA_BY_IDX(node, bindings, idx, param1))),                  \
        .param2 = COND_CODE_0(DT_INST_PHA_HAS_CELL_AT_IDX(node, bindings, idx, param2), (0),       \
                              (DT_INST_PHA_BY_IDX(node, bindings, idx, param2))),                  \
    }

#define OS_SWITCH_INST(n)                                                                          \
    BUILD_ASSERT(DT_INST_PROP_LEN(n, bindings) == 2,                                               \
                 "os-switch needs exactly two bindings: <mac>, <alt>");                            \
    static const struct behavior_os_switch_config behavior_os_switch_config_##n = {                \
        .default_binding = _OS_SWITCH_ENTRY(0, n),                                                 \
        .alt_binding = _OS_SWITCH_ENTRY(1, n),                                                     \
        .alt_profile = DT_INST_PROP(n, alt_profile),                                               \
    };                                                                                             \
    static struct behavior_os_switch_data behavior_os_switch_data_##n = {};                        \
    BEHAVIOR_DT_INST_DEFINE(n, NULL, NULL, &behavior_os_switch_data_##n,                           \
                            &behavior_os_switch_config_##n, POST_KERNEL,                           \
                            CONFIG_KERNEL_INIT_PRIORITY_DEFAULT, &behavior_os_switch_driver_api);

DT_INST_FOREACH_STATUS_OKAY(OS_SWITCH_INST)

#endif
