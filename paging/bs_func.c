/* bs_func.c - declares GLOBAL backing store arrays */

#include <conf.h>
#include <kernel.h>
#include <paging.h>
#include <proc.h>

/* global backing store mapping table - tracks all 8 backing stores */
bs_map_t bsm_tab[NBS];

/* initialized the backing store - called during system initialization */
void init_bs(void) {
    for (int i=0; i<NBS; i++) {
        bsm_tab[i].bs_status = BSM_UNMAPPED;   // unmapped
        bsm_tab[i].bs_pid = -1;                // no process owns it
        bsm_tab[i].bs_vpno = 0;                // no vp mapping
        bsm_tab[i].bs_npages = 0;              // zero pages allocated
        bsm_tab[i].bs_sem = 0;                 // semaphore mechanism ?
    }
}