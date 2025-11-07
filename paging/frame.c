/* frame.c - manage physical frames */

#include <conf.h>
#include <kernel.h>
#include <proc.h>
#include <paging.h>

fr_map_t frm_tab[NFRAMES];          /* inverted page table */

/* frame queue */
int frm_queue[NFRAMES];
int frm_head = -1;
int frm_tail = -1;

int evict(void);
void insert_frame(int frame_idx);
int initialize_queue(void);

/*-------------------------------------------------------------------------
 * init_frm - initialize frm_tab (the inverted page table)
 *-------------------------------------------------------------------------
 */
SYSCALL init_frm()
{
  // kprintf("To be implemented!\n");
  STATWORD(ps);
  disable(ps);

  /* initialize frame tab entries */
  for(int i=0; i<NFRAMES; i++) {
    frm_tab[i].fr_status = FRM_UNMAPPED;
    frm_tab[i].fr_pid = -1;
    frm_tab[i].fr_vpno = 4096;  
    frm_tab[i].fr_refcnt = 0;
    frm_tab[i].fr_type = FR_PAGE;
    frm_tab[i].fr_dirty = 0;
  }

  /* initialize frame queue */
  initialize_queue();

  restore(ps);
  return OK;
}

/*-------------------------------------------------------------------------
 * get_frm - get a free frame according page replacement policy
 * 
 * out variables: avail
 * 
 * If a frame is available, return OK and set avail to the available frame.
 * 
 * If no frames are available, return SYSERR and set avail to any value or 
 * not set it at all, since callers should always check the return code prior 
 * to making use of out variables.
 *-------------------------------------------------------------------------
 */
SYSCALL get_frm(int* avail)
{
  // kprintf("To be implemented!\n");
  STATWORD(ps);
  disable(ps);

  /* find free frame */
  for(int i=0; i<NFRAMES; i++) {
    if (frm_tab[i].fr_status == FRM_UNMAPPED) {
        *avail = i;
        restore(ps);
        return OK;
    }
  }

  /* if no frame found, evict */
  int victim = evict();
  if (victim < 0) {
    restore(ps);
    return SYSERR;
  }

  if(evict_debug) kprintf("Evicted Frame: %d\n", victim);

  free_frm(victim);
  *avail = victim;

  restore(ps);
  return OK;
}

/*-------------------------------------------------------------------------
 * free_frm - free frame i
 *-------------------------------------------------------------------------
 */
SYSCALL free_frm(int i)
{
  // kprintf("To be implemented!\n");
  STATWORD(ps);
  disable(ps);

  /* only data pages not page tables/dir */
  if (frm_tab[i].fr_type != FR_PAGE) {
      restore(ps);
      return OK;
  }

  /* if frame is shared, only decrement refcnt */
  if (frm_tab[i].fr_refcnt > 1) {
    // kprintf("free_frm: frame %d is shared (refcnt=%d), decrementing only\n", i, frm_tab[i].fr_refcnt);
    frm_tab[i].fr_refcnt--;
    restore(ps);
    return OK;
  }

  /* get virtual address and process info */
  unsigned long virt_addr = frm_tab[i].fr_vpno * NBPG;
  virt_addr_t *addr_parts = (virt_addr_t *)&virt_addr;

  /* get pid */
  int owner_pid = frm_tab[i].fr_pid;
  struct pentry *owner_proc = &proctab[owner_pid];

  /* get page tables/dir indexs */
  int pt_idx = addr_parts->pt_offset;
  int pd_idx = addr_parts->pd_offset;

  /* get page table */
  pd_t *page_dir = (pd_t *)(owner_proc->pdbr + pd_idx * sizeof(pd_t));

  /* safety check: ensure page directory entry is present */
  if (page_dir->pd_pres == 0) {
    // kprintf("WARNING: free_frm skipping frame %d - page_dir not present!\n", i);
    /* page directory not present, just reset frame */
    frm_tab[i].fr_status = FRM_UNMAPPED;
    frm_tab[i].fr_pid = -1;
    frm_tab[i].fr_vpno = 4096;
    frm_tab[i].fr_refcnt = 0;
    frm_tab[i].fr_type = FR_PAGE;
    frm_tab[i].fr_dirty = 0;
    restore(ps);
    return OK;
  }

  /* get page dir */
  pt_t *page_table = (pt_t *)(page_dir->pd_base * NBPG + pt_idx * sizeof(pt_t));

  /* store page to backing store - use bsm_lookup to find correct backing store */
  int backing_store, page_offset;
  if (bsm_lookup(owner_pid, virt_addr, &backing_store, &page_offset) == OK) {
      /* write back if dirty */
      if (page_table->pt_dirty) {
          write_bs((char *)((i + FRAME0) * NBPG), backing_store, page_offset);
      }
  }

  page_table->pt_pres = 0;      /* mark as not present */

  /* decrement page tab ref count */
  int pt_frame_idx = page_dir->pd_base - FRAME0;
  frm_tab[pt_frame_idx].fr_refcnt--;

  /* free page tab if empty */
  if (frm_tab[pt_frame_idx].fr_refcnt == 0) {
      page_dir->pd_pres = 0;

      /* reset page table frame */
      frm_tab[pt_frame_idx].fr_status = FRM_UNMAPPED;
      frm_tab[pt_frame_idx].fr_pid = -1;
      frm_tab[pt_frame_idx].fr_vpno = 4096;
      frm_tab[pt_frame_idx].fr_refcnt = 0;
      frm_tab[pt_frame_idx].fr_type = FR_PAGE;
      frm_tab[pt_frame_idx].fr_dirty = 0;
  }

  /* reset data frame */
  frm_tab[i].fr_status = FRM_UNMAPPED;
  frm_tab[i].fr_pid = -1;
  frm_tab[i].fr_vpno = 4096;
  frm_tab[i].fr_refcnt = 0;
  frm_tab[i].fr_type = FR_PAGE;
  frm_tab[i].fr_dirty = 0;

  restore(ps);
  return OK;
}

/* initalize queue */
int initialize_queue(void) {
  for(int i=0; i<NFRAMES; i++) frm_queue[i]=-1;
  frm_head=-1;
  frm_tail=-1;

  return OK;
}

/* insert frame */
void insert_frame(int frame_idx) {

  /* if empty frame queue, current frame is only frame */
  if (frm_head == -1) {
      frm_head = frame_idx;
      frm_tail = frame_idx;
      frm_queue[frame_idx] = -1;
      return;
  }

  /* insert at end */
  frm_queue[frm_tail] = frame_idx;
  frm_queue[frame_idx] = -1;
  frm_tail = frame_idx;

  return OK;
}

/* evict frame */
int evict(void) {
  STATWORD(ps);
  disable(ps);

  /* if frame queue empty, can't evict */
  if (frm_head == -1) {
      restore(ps);
      return -1;
  }

  int start_frame = frm_head;
  int current_frame = frm_head;
  int made_full_pass = 0;                        /* flag for checking if full pass is made */

  while(1) {
    /* skip if frame is unmapped (freed by xmunmap) */
    if (frm_tab[current_frame].fr_status == FRM_UNMAPPED) {
      /* move to next frame */
      if (current_frame == frm_tail) {
        /* made full pass, no frame to evict */
        if (made_full_pass) {
            restore(ps);
            return -1;
        }
        made_full_pass = 1;
        current_frame = frm_head;
      } else {
        current_frame = frm_queue[current_frame];
      }
      continue;
    }

    /* skip shared frames (refcnt > 1) */
    if (frm_tab[current_frame].fr_refcnt > 1) {
      /* move to next frame */
      if (current_frame == frm_tail) {
        if (made_full_pass) {
          restore(ps);
          return -1;
        }
        made_full_pass = 1;
        current_frame = frm_head;
      } else {
        current_frame = frm_queue[current_frame];
      }

      continue;
    }

    /* get virtual address */
    unsigned long virt_addr = frm_tab[current_frame].fr_vpno * NBPG;
    virt_addr_t *addr_parts = (virt_addr_t *)&virt_addr;

    /* get page table entry */
    int owner_pid = frm_tab[current_frame].fr_pid;
    struct pentry *owner_proc = &proctab[owner_pid];

    // if (evict_debug)
    //     kprintf("evict: checking frame %d, pid=%d, vpno=0x%x, refcnt=%d\n",
    //             current_frame, owner_pid, frm_tab[current_frame].fr_vpno,
    //             frm_tab[current_frame].fr_refcnt);

    /* get page tables/dir indexs */
    int pt_idx = addr_parts->pt_offset;
    int pd_idx = addr_parts->pd_offset;

    pd_t *page_dir = (pd_t *)(owner_proc->pdbr + pd_idx * sizeof(pd_t));

    if (page_dir->pd_pres == 0) {
        /* page directory not present, skip this frame */
        // kprintf("WARNING: evict skipping frame %d - page_dir not present!\n", current_frame);
        if (current_frame == frm_tail) {
          if (made_full_pass) {
            restore(ps);
            return -1;
          }
          made_full_pass = 1;
          current_frame = frm_head;
        } else {
          current_frame = frm_queue[current_frame];
        }

        continue;
    }
    
    pt_t *page_table = (pt_t *)(page_dir->pd_base * NBPG + pt_idx * sizeof(pt_t));

    /* check access bit */
    if (page_table->pt_acc == 1) {
      page_table->pt_acc = 0;              /* clear accessed bit */
    } else {
      /* not accessed, evict */
      int victim = current_frame;
      // if (evict_debug)
      //     kprintf("evict: selected victim frame %d, pid=%d, vpno=0x%x\n",
      //             victim, frm_tab[victim].fr_pid, frm_tab[victim].fr_vpno);

      if (current_frame == frm_head) {
        /* removing head */
        int next = frm_queue[current_frame];
        frm_queue[current_frame] = -1;
        frm_head = next;

        if (frm_head == frm_tail) frm_tail = next;

      } else {
        /* removing middle/end */
        int next = frm_queue[current_frame];

        /* find prev node */
        int prev = frm_head;
        while (frm_queue[prev] != current_frame) prev = frm_queue[prev];

        /* unlink current node */
        frm_queue[prev] = next;
        frm_queue[current_frame] = -1;

        if (current_frame == frm_tail) frm_tail = prev;
      }

      restore(ps);
      return victim;
    }

    /* move to next frame */
    if (current_frame == frm_tail) {
        /* made full pass, no frame to evict */
        if (made_full_pass) {
            restore(ps);
            return -1;
        }
        made_full_pass = 1;
        current_frame = frm_head;
      } else {
        current_frame = frm_queue[current_frame];
      }
  }

  restore(ps);
  return -1;
}

