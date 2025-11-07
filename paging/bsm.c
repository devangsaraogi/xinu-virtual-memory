/* bsm.c - manage the backing store mapping */

#include <conf.h>
#include <kernel.h>
#include <paging.h>
#include <proc.h>

/* helper macro to check if backing store index is valid */
#define VALID_BS_ID(id) ((id) >= 0 && (id) < NBS)

/* helper macro to get vpn from address */
#define VADDR_TO_VPN(addr) ((addr) >> 12)

/*-------------------------------------------------------------------------
 * init_bsm - initialize bsm_tab
 *-------------------------------------------------------------------------
 */
SYSCALL init_bsm()
{
    STATWORD(ps);
    disable(ps);

    /* clear all bs entries */
    for (int i=0; i<NBS; i++) {
        bs_map_t *entry = &bsm_tab[i];
        entry->bs_status = BSM_UNMAPPED;
        entry->bs_pid = -1;
        entry->bs_vpno = 4096;
        entry->bs_npages = 0;
        entry->bs_sem = 0;
        entry->bs_id = -1;
    }

    restore(ps);
    return OK;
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
    STATWORD(ps);
    disable(ps);

    /* search for free space */
    for (int i=0; i<NBS; i++) {
        bs_map_t *entry = &bsm_tab[i];
        if(entry->bs_status == BSM_UNMAPPED) {
            *avail = entry - bsm_tab;
            restore(ps);
            return OK;
        }
    }

    /* no free space */
    restore(ps);
    return SYSERR;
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
    STATWORD(ps);
    disable(ps);

    /* validate backing store index */
    if(!VALID_BS_ID(i)) {
        restore(ps);
        return SYSERR;
    }

    /* reset entry */
    bs_map_t *entry = &bsm_tab[i];
    entry->bs_status = BSM_UNMAPPED;
    entry->bs_pid = -1;
    entry->bs_vpno = 4096;
    entry->bs_npages = 0;
    entry->bs_sem = 0;
    entry->bs_id = -1;

    restore(ps);
    return OK;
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
SYSCALL bsm_lookup(int pid, unsigned long vaddr, int* store, int* pageth)
{
    STATWORD(ps);
    disable(ps);

    /* convert virtual address to vpn */
    unsigned int vpn = vaddr / NBPG;

    /* search all bs mappings */
    for (int i=0; i<NBS; i++) {
        bs_map_t *entry = &bsm_tab[i];

        /* check if bs is map to proc and vpn inrange */
        if (entry->bs_status == BSM_MAPPED &&
            entry->bs_pid == pid &&
            vpn >= entry->bs_vpno &&
            vpn < entry->bs_vpno + entry->bs_npages) {

            /* found correct backing store for virt page */
            *store = entry->bs_id;
            *pageth = vpn - entry->bs_vpno;

            restore(ps);
            return OK;
        }
    }

    /* no mapping for virt page */
    restore(ps);
    return SYSERR;
}

/*-------------------------------------------------------------------------
 * bsm_map - add a mapping into bsm_tab for the given pid starting at the
 * vpno.
 *-------------------------------------------------------------------------
 */
SYSCALL bsm_map(int pid, int vpno, int source, int npages)
{
    STATWORD(ps);
    disable(ps);

    /* validate backing store index */
    if(!VALID_BS_ID(source)) {
        restore(ps);
        return SYSERR;
    }

    /* find a free bsm_tab entry */
    int free_entry = -1;
    for (int i=0; i<NBS; i++) {
        if (bsm_tab[i].bs_status==BSM_UNMAPPED) {
            free_entry = i;
            break;
        }
    }

    /* no free bsm_tab entries */
    if (free_entry == -1) {
        restore(ps);
        return SYSERR;
    }

    /* configure entry */
    bs_map_t *entry = &bsm_tab[free_entry];
    entry->bs_status = BSM_MAPPED;
    entry->bs_pid = pid;
    entry->bs_vpno = vpno;
    entry->bs_npages = npages;
    entry->bs_id = source;                     /* set backing store id */

    proctab[currpid].vhpno = vpno;             /* virtual heap info */
    proctab[currpid].store = source;

    restore(ps);
    return OK;
}

/*-------------------------------------------------------------------------
 * bsm_unmap - delete the mapping from bsm_tab that corresponds to the 
 * given pid, vpno pair.
 *-------------------------------------------------------------------------
 */
SYSCALL bsm_unmap(int pid, int vpno)
{
    /* search for the mapping */
    for (int i=0; i<NBS; i++) {
        bs_map_t *entry = &bsm_tab[i];

        /* get correct mapping */
        if (entry->bs_pid == pid && entry->bs_vpno == vpno) {
            /* clear mapping */
            entry->bs_status = BSM_UNMAPPED;
            entry->bs_pid = -1;
            entry->bs_vpno = 0;
            entry->bs_npages = 0;
            entry->bs_id = -1;
            return OK;
        }
    }

    /* mapping not found */
    return SYSERR;    
}


