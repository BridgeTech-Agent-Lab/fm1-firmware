/* SPDX-License-Identifier: MPL-2.0 */
#ifndef FM1_FRAMEWORK_CONTROL_H
#define FM1_FRAMEWORK_CONTROL_H

#include <stdint.h>

enum {
    FM_CONTROL_EDITABLE = 1u << 0,
    FM_CONTROL_SIGNED = 1u << 1
};

typedef struct {
    uint16_t id;
    const char *name;
    const char *unit;
    int32_t minimum;
    int32_t maximum;
    int32_t initial;
    uint32_t flags;
} FmControlDescriptor;

static inline const FmControlDescriptor *fm_control_find(
    const FmControlDescriptor *controls, uint32_t count, uint16_t id)
{
    if (!controls)
        return 0;
    for (uint32_t index = 0; index < count; ++index) {
        if (controls[index].id == id)
            return &controls[index];
    }
    return 0;
}

static inline int fm_control_value_valid(const FmControlDescriptor *control,
                                         int32_t value)
{
    return control && value >= control->minimum && value <= control->maximum;
}

static inline int32_t fm_control_clamp(const FmControlDescriptor *control,
                                       int32_t value)
{
    if (!control)
        return value;
    if (value < control->minimum)
        return control->minimum;
    if (value > control->maximum)
        return control->maximum;
    return value;
}

#endif
