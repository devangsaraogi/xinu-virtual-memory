/* release_bs.c - deallocate backing store */

#include <conf.h>
#include <kernel.h>
#include <paging.h>
#include <proc.h>

/* deallocate backing store with ID*/
SYSCALL release_bs(bsd_t bs_id) {

    /* check bound on no. of backing stores */
    if (bs_id < 0 || bs_id >= NBS) return SYSERR;

    /* get backing store entry */
    bs_map_t *bs = &bsm_tab[bs_id];

    /* can't release if not mapped */
    if(bs->bs_status == BSM_UNMAPPED) return SYSERR;

    /* reset the entry */
    bs->bs_status = BSM_UNMAPPED;
    bs->bs_pid = -1;
    bs->bs_vpno = 0;      
    bs->bs_npages = 0;
    bs->bs_sem = -1;             /* semaphore mechanism ?	*/

    return OK;
}