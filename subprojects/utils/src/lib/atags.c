#include <stdlib.h>
#include <string.h>

#include "lib/atags.h"


void *build_atags(const char *cmdline, size_t cmdline_len)
{
    size_t offset = 0;

    /* core atag */
    size_t size = sizeof(struct atag_core);
    void *head = malloc(offset + size);
    if (head == NULL) {
        return NULL;
    }
    struct atag_core *atag_core = head + offset;
    atag_core->hdr.size = size >> 2;
    atag_core->hdr.tag = ATAG_CORE;
    atag_core->flags = 0;
    atag_core->pagesize = 0;
    atag_core->rootdev = 0;
    offset += size;

    /* memory atag */
    size = sizeof(struct atag_mem32);
    struct atag *new_head = realloc(head, offset + size);
    if (new_head == NULL) {
        free(head);
        return NULL;
    }
    head = new_head;
    struct atag_mem32 *atag_mem32 = head + offset;
    atag_mem32->hdr.size = size >> 2;
    atag_mem32->hdr.tag = ATAG_MEM;
    atag_mem32->start = 0x00000000;
    atag_mem32->size = 16 << 20;
    offset += size;

    if (cmdline_len == 0) {
        goto skip_cmdline;
    }

    /* cmdline atag */
    size = sizeof(struct atag_cmdline) + cmdline_len + 4;
    new_head = realloc(head, offset + size);
    if (new_head == NULL) {
        free(head);
        return NULL;
    }
    head = new_head;
    struct atag_cmdline *atag_cmdline = head + offset;
    atag_cmdline->hdr.size = size >> 2;
    atag_cmdline->hdr.tag = ATAG_CMDLINE;
    memcpy(atag_cmdline->cmdline, cmdline, cmdline_len);
    atag_cmdline->cmdline[cmdline_len] = '\0';
    offset += size;

skip_cmdline:
    /* end atag */
    size = sizeof(struct atag_header);
    new_head = realloc(head, offset + size);
    if (new_head == NULL) {
        free(head);
        return NULL;
    }
    head = new_head;
    struct atag_none *atag_none = head + offset;
    atag_none->hdr.size = size >> 2;
    atag_none->hdr.tag = ATAG_NONE;

    return head;
}
