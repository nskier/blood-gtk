// Internal, non-owning GListModel item index shared by VList and VirtualView.
// Zero-initialize before use. Surviving items detach on tail removal or clear.
#ifndef BLOOD_GTK_LIVE_H
#define BLOOD_GTK_LIVE_H
#include <stdint.h>

typedef struct BloodLiveItem BloodLiveItem;
typedef struct BloodLiveIndex {
    uint32_t count;
    uint32_t cap;
    BloodLiveItem **buckets;
} BloodLiveIndex;

void *blood_gtk_live_get(BloodLiveIndex *index, uint32_t pos);
void blood_gtk_live_drop_tail(BloodLiveIndex *index, uint32_t len);
void blood_gtk_live_clear(BloodLiveIndex *index);
#endif
