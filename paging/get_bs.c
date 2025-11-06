/* get_bs.c - allocate backing store */

#include <conf.h>
#include <kernel.h>
#include <paging.h>
#include <proc.h>

/* allocate backing store with ID*/
int get_bs(bsd_t bs_id, unsigned int npages) {

    /* check bound on no. of backing stores */
    if (bs_id < 0 || bs_id >= NBS) return SYSERR;

    /* check bound on no. of pages in backing store; maxes out @ 256 */
    if (npages < 1 || npages > 256) return SYSERR;

    /* configure backing store entry */
    bs_map_t *bs = &bsm_tab[bs_id];
    bs->bs_status = BSM_MAPPED;
    bs->bs_npages = npages;
    bs->bs_pid = currpid;
    bs->bs_vpno = 0;      
    bs->bs_sem = 0;             /* semaphore mechanism ?	*/

    return npages;
}