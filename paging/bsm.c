/* bsm.c - manage the backing store mapping*/

#include <conf.h>
#include <kernel.h>
#include <paging.h>
#include <proc.h>

/*-------------------------------------------------------------------------
 * init_bsm - initialize bsm_tab
 *-------------------------------------------------------------------------
 */
SYSCALL init_bsm()
{
}

/*-------------------------------------------------------------------------
 * get_bsm - get a free entry from bsm_tab
 * 
 * out variables: avail
 *
 * If a backing store is available, the call returns OK and sets avail
 * to the index of the free backing store.
 * 
 * If no backing stores are available, return SYSERR. You may set avail
 * to any value or not set it at all, since callers should always check
 * the return code prior to making use of out variables.
 *-------------------------------------------------------------------------
 */
SYSCALL get_bsm(int* avail)
{
}


/*-------------------------------------------------------------------------
 * free_bsm - free backing store i in the bsm_tab
 *
 * Returns OK if the backing store was successfully freed or if the backing
 * store was already free.
 * 
 * Returns SYSERR if the backing store could not be successfully freed.
 *-------------------------------------------------------------------------
 */
SYSCALL free_bsm(int i)
{
}

/*-------------------------------------------------------------------------
 * bsm_lookup - find the backing store and page corresponding to the given
 * pid and vaddr.
 * 
 * out variables: store, pageth
 * 
 * If there is a corresponding backing store and the vaddr is valid,
 * return OK, set store to the backing store index, and pageth to the 
 * relative page number within the backing store.
 * 
 * If no mapping exists or the vaddr is invalid, return SYSERR. You
 * may set store and pageth to any value or not set them at all, since 
 * callers should always check the return code prior to making use of 
 * out variables.
 *-------------------------------------------------------------------------
 */
SYSCALL bsm_lookup(int pid, long vaddr, int* store, int* pageth)
{
}


/*-------------------------------------------------------------------------
 * bsm_map - add a mapping into bsm_tab for the given pid starting at the
 * vpno.
 *-------------------------------------------------------------------------
 */
SYSCALL bsm_map(int pid, int vpno, int source, int npages)
{
}



/*-------------------------------------------------------------------------
 * bsm_unmap - delete the mapping from bsm_tab that corresponds to the 
 * given pid, vpno pair.
 *-------------------------------------------------------------------------
 */
SYSCALL bsm_unmap(int pid, int vpno)
{
}


