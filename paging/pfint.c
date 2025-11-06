/* pfint.c - pfint */

#include <conf.h>
#include <kernel.h>
#include <paging.h>
#include <proc.h>


/*-------------------------------------------------------------------------
 * pfint - paging fault ISR
 *-------------------------------------------------------------------------
 */
SYSCALL pfint()
{
  // kprintf("To be implemented!\n");
  STATWORD ps;
  disable(ps);

  /* get faulted address from cr2 */
  unsigned int faulted_addr = read_cr2();
  //DEBUG
  // kprintf("Page fault at addr 0x%x, pid=%d\n", faulted_addr, currpid);
  virt_addr_t *addr_components = (virt_addr_t *)&faulted_addr;

  /* get current proc page dir */
  unsigned long page_dir_base = proctab[currpid].pdbr;

  /* validate faulted addr */
  if (addr_components->pd_offset>=1024) {
    /* invalid offset, kill process */
    kprintf("pfint: Invalid Address 0x%08x for pid %d\n", faulted_addr, currpid);
    kill(currpid);
    
    restore(ps);
    return SYSERR;
  }

  /* get page dir entry */
  pd_t *pd_entry = (pd_t *)(page_dir_base + addr_components->pd_offset * sizeof(pd_t));

  /* validate table existence */
  if (pd_entry->pd_pres == 0) {
    /* create page table bcoz doesn't exist */
    int pt_frame_idx;

    if (get_frm(&pt_frame_idx) == SYSERR) {
        restore(ps);
        return SYSERR;
    }

    /* init new page table; all entries not present */
    pt_t *new_page_table = (pt_t *)((FRAME0 + pt_frame_idx) * NBPG);
    for (int i = 0; i < 1024; i++) {
      pt_t *pt = &new_page_table[i];
      pt->pt_pres = 0;
      pt->pt_write = 0;
      pt->pt_user = 0;
      pt->pt_pwt = 0;
      pt->pt_pcd = 0;
      pt->pt_acc = 0;
      pt->pt_dirty = 0;
      pt->pt_mbz = 0;
      pt->pt_global = 0;
      pt->pt_avail = 0;
      pt->pt_base = 0;
    }

    /* update frame table for this page table */
    frm_tab[pt_frame_idx].fr_status = FRM_MAPPED;
    frm_tab[pt_frame_idx].fr_pid = currpid;
    frm_tab[pt_frame_idx].fr_type = FR_TBL;
    frm_tab[pt_frame_idx].fr_refcnt = 0; 

    /* update page directory entry */
    pd_entry->pd_base = FRAME0 + pt_frame_idx;
    pd_entry->pd_pres = 1;
    pd_entry->pd_write = 1;
    pd_entry->pd_user = 0;
    pd_entry->pd_pwt = 0;
    pd_entry->pd_pcd = 0;
    pd_entry->pd_acc = 0;
    pd_entry->pd_mbz = 0;
    pd_entry->pd_fmb = 0;
    pd_entry->pd_global = 0;
    pd_entry->pd_avail = 0;
  }

  /* get page table entry for faulted addr */
  pt_t *pt_entry = (pt_t *)(pd_entry->pd_base * NBPG + addr_components->pt_offset * sizeof(pt_t));

  /* validate page existence */
  if (pt_entry->pt_pres == 0) {
    /* get backing store id for page */
    int bs_id, page_within_store;

    if (bsm_lookup(currpid, faulted_addr, &bs_id, &page_within_store) == SYSERR) {
      kprintf("pfint: No Backing Store Mapping for Addr 0x%08x\n", faulted_addr);
      restore(ps);
      return SYSERR;
    }

    /* check if bs page is already loaded */
    int data_frame_idx = -1;
    for (int frame_idx = 0; frame_idx < NFRAMES; frame_idx++) {
        if (frm_tab[frame_idx].fr_status == FRM_MAPPED &&
            frm_tab[frame_idx].fr_type == FR_PAGE) {

            /* check if fr contains the same bs_page */
            int existing_bs_id, existing_page;
            unsigned long existing_vaddr = frm_tab[frame_idx].fr_vpno * NBPG;

            if (bsm_lookup(frm_tab[frame_idx].fr_pid, existing_vaddr,
                          &existing_bs_id, &existing_page) == OK) {
                if (existing_bs_id == bs_id &&
                    existing_page == page_within_store) {
                    /* frame found; reuse */
                    data_frame_idx = frame_idx;
                    // kprintf("pfint: SHARING frame %d (BS %d, page %d) with pid %d\n",
                    //        frame_idx, bs_id, page_within_store, frm_tab[frame_idx].fr_pid);
                    break;
                }
            }
        }
    }

    /* frame not found, allocate new frame */
    if (data_frame_idx == -1) {
        if (get_frm(&data_frame_idx) == SYSERR) {
          restore(ps);
          return SYSERR;
        }

        /* update frame table for data page */
        frm_tab[data_frame_idx].fr_status = FRM_MAPPED;
        frm_tab[data_frame_idx].fr_pid = currpid;
        frm_tab[data_frame_idx].fr_type = FR_PAGE;
        frm_tab[data_frame_idx].fr_vpno = faulted_addr / NBPG;
        frm_tab[data_frame_idx].fr_refcnt = 1;

        /* load page from backing store */
        char *frame_addr = (char *)((FRAME0 + data_frame_idx) * NBPG);
        read_bs(frame_addr, bs_id, page_within_store);

        // kprintf("pfint: LOADED frame %d (BS %d, page %d) for pid %d\n",
        //        data_frame_idx, bs_id, page_within_store, currpid);

        /* add frame to frame queue */
        insert_frame(data_frame_idx);
    } else {
        /* update ref count for shared */
        frm_tab[data_frame_idx].fr_refcnt++;
    }

    /* update page table entry */
    pt_entry->pt_pres = 1;
    pt_entry->pt_base = FRAME0 + data_frame_idx;
    pt_entry->pt_write = 1;

    /* increment page table's ref count */
    int pt_frame_idx = pd_entry->pd_base - FRAME0;
    frm_tab[pt_frame_idx].fr_refcnt++;
  }

  /* mark access bit */
  pt_entry->pt_acc = 1;

  /* reload cr3 */
  write_cr3(page_dir_base);

  restore(ps);
  return OK;
}


