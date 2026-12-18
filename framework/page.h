/* SPDX-License-Identifier: MPL-2.0 */
#ifndef FM1_FRAMEWORK_PAGE_H
#define FM1_FRAMEWORK_PAGE_H

#include <stdint.h>

enum {
    FM_PAGE_NONE = 0u,
    FM_PAGE_MAX = 32u,
    FM_PAGE_SHORT = 1u << 0,
    FM_PAGE_MODAL = 1u << 1
};

typedef struct {
    uint8_t id;
    uint8_t family;
    uint8_t entry_button;
    uint8_t exit_button;
    uint8_t flags;
    uint32_t performance_buttons;
} FmPageDescriptor;

typedef struct {
    uint8_t active_id;
} FmPageRouter;

static inline void fm_page_router_init(FmPageRouter *router)
{
    if (router)
        router->active_id = FM_PAGE_NONE;
}

static inline const FmPageDescriptor *fm_page_find(
    const FmPageDescriptor *pages, uint32_t count, uint8_t id)
{
    if (!pages || count > FM_PAGE_MAX)
        return 0;
    for (uint32_t index = 0; index < count; ++index)
        if (pages[index].id == id)
            return &pages[index];
    return 0;
}

/* Select the first page registered to a button, or advance to the next page
 * in that button's family when the family is already active. The descriptor
 * array is ordered, so adding ENV 2..5 is just adding four descriptors. */
static inline uint8_t fm_page_router_select(
    FmPageRouter *router, const FmPageDescriptor *pages, uint32_t count,
    uint8_t button)
{
    const FmPageDescriptor *current;
    uint8_t family = 0u;
    uint32_t first = count;

    if (!router || !pages || count > FM_PAGE_MAX)
        return FM_PAGE_NONE;
    current = fm_page_find(pages, count, router->active_id);
    if (current && (current->flags & FM_PAGE_SHORT) &&
        current->entry_button == button)
        family = current->family;

    for (uint32_t index = 0; index < count; ++index) {
        if (!(pages[index].flags & FM_PAGE_SHORT) ||
            pages[index].entry_button != button)
            continue;
        if (first == count)
            first = index;
        if (family && pages[index].family == family &&
            pages[index].id == router->active_id) {
            for (uint32_t next = index + 1u; next < count; ++next) {
                if ((pages[next].flags & FM_PAGE_SHORT) &&
                    pages[next].family == family) {
                    router->active_id = pages[next].id;
                    return router->active_id;
                }
            }
            break;
        }
    }
    if (first == count)
        return FM_PAGE_NONE;
    router->active_id = pages[first].id;
    return router->active_id;
}

static inline void fm_page_router_exit(FmPageRouter *router)
{
    if (router)
        router->active_id = FM_PAGE_NONE;
}

static inline uint8_t fm_page_router_entry_button(
    const FmPageRouter *router, const FmPageDescriptor *pages, uint32_t count)
{
    const FmPageDescriptor *page;

    if (!router)
        return 0xFFu;
    page = fm_page_find(pages, count, router->active_id);
    return page ? page->entry_button : 0xFFu;
}

/* Return the registered short-page entry button represented by a button
 * press.  Products should use this for page dispatch instead of writing one
 * handler per button: every declared short-page family then remains
 * reachable while another short page is active.  PLAY/STOP remains outside
 * the contract unless a product explicitly registers it as an entry button;
 * the normal product policy reserves it for transport and panic. */
static inline uint8_t fm_page_router_pressed_entry(
    const FmPageDescriptor *pages, uint32_t count, uint32_t pressed)
{
    if (!pages || count > FM_PAGE_MAX)
        return 0xFFu;
    for (uint32_t index = 0; index < count; ++index) {
        const FmPageDescriptor *page = &pages[index];
        if ((page->flags & FM_PAGE_SHORT) && page->entry_button < 32u &&
            (pressed & (1u << page->entry_button)))
            return page->entry_button;
    }
    return 0xFFu;
}

static inline uint8_t fm_page_router_exit_button(
    const FmPageRouter *router, const FmPageDescriptor *pages, uint32_t count)
{
    const FmPageDescriptor *page;

    if (!router)
        return 0xFFu;
    page = fm_page_find(pages, count, router->active_id);
    return page ? page->exit_button : 0xFFu;
}

static inline uint32_t fm_page_router_performance_buttons(
    const FmPageRouter *router, const FmPageDescriptor *pages, uint32_t count)
{
    const FmPageDescriptor *page;

    if (!router)
        return 0u;
    page = fm_page_find(pages, count, router->active_id);
    return page ? page->performance_buttons : 0u;
}

#endif
