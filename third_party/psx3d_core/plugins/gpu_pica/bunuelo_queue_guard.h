/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once
#include <stdbool.h>
#include <stdint.h>
/* Each renderer split can enqueue a list and one copy. Eight splits leave
 * room even with the final list, movie transfer, screen composition and swap. */
static inline bool bunuelo_queue_pressure(uint32_t capacity,uint32_t size,uint32_t offset)
{
    return capacity && (size<offset || size-offset<capacity*35/100);
}
static inline bool bunuelo_queue_submit(unsigned splits,uint32_t capacity,uint32_t size,uint32_t offset)
{
    return splits>=8 || bunuelo_queue_pressure(capacity,size,offset);
}
