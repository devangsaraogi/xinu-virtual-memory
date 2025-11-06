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

    // DEBUG
    // kprintf("bsm_lookup: pid=%d, vaddr=0x%lx, vpn=0x%x\n", pid, vaddr, vpn);
    // kprintf("  proctab[%d]: store=%d, vhpno=0x%x\n", pid, proctab[pid].store, proctab[pid].vhpno);  

    /* check if process has bs mapped */
    int bs_id = proctab[pid].store;
    if (bs_id == -1 || bs_id >= NBS) {
        restore(ps);
        return SYSERR;
    }

    /* check if vpn is within mapped range */
    int vhpno = proctab[pid].vhpno;
    int npages = bsm_tab[bs_id].bs_npages;

    if (vpn < vhpno || vpn >= vhpno + npages) {
        restore(ps);
        return SYSERR;
    }

    /* set out variables */
    *store = bs_id;
    *pageth = vpn - vhpno;

    // DEBUG
    // kprintf("  Found: store=%d, pageth=%d\n", *store, *pageth);

    restore(ps);
    return OK;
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

    /* configure entry */
    bs_map_t *entry = &bsm_tab[source];
    entry->bs_status = BSM_MAPPED;
    entry->bs_pid = pid;
    entry->bs_vpno = vpno;
    entry->bs_npages = npages;

    proctab[currpid].vhpno = vpno;             /* virtual heap info */
    proctab[currpid].store = source;

    // DEBUG
    // kprintf("bsm_map: pid=%d, vpno=0x%x, source=%d, npages=%d\n", pid, vpno, source, npages);
    // kprintf("  bsm_tab[%d]: bs_pid=%d, bs_vpno=0x%x\n", source, entry->bs_pid, entry->bs_vpno);
    // kprintf("  proctab[%d]: store=%d, vhpno=0x%x\n", currpid, proctab[currpid].store, proctab[currpid].vhpno);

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
            return OK;
        }
    }

    /* mapping not found */
    return SYSERR;    
}


