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

  /* get virtual address and process info */
  unsigned long virt_addr = frm_tab[i].fr_vpno * NBPG;
  virt_addr_t *addr_parts = (virt_addr_t *)&virt_addr;

  /* get pid */
  int owner_pid = frm_tab[i].fr_pid;
  struct pentry *owner_proc = &proctab[owner_pid];

  /* get page tables/dir indexs */
  int pt_idx = addr_parts->pt_offset;
  int pd_idx = addr_parts->pd_offset;

  /* get page table and dir */
  pd_t *page_dir = (pd_t *)(owner_proc->pdbr + pd_idx * sizeof(pd_t));
  pt_t *page_table = (pt_t *)(page_dir->pd_base * NBPG + pt_idx * sizeof(pt_t));

  /* store page to backing store */
  int backing_store = owner_proc->store;
  int page_offset = frm_tab[i].fr_vpno - owner_proc->vhpno;
  write_bs((char *)((i + FRAME0) * NBPG), backing_store, page_offset);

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

  int current_frame = frm_head;
  while(current_frame != -1) {
    /* get virtual address */
    unsigned long virt_addr = frm_tab[current_frame].fr_vpno * NBPG;
    virt_addr_t *addr_parts = (virt_addr_t *)&virt_addr;

    /* get page table entry */
    int owner_pid = frm_tab[current_frame].fr_pid;
    struct pentry *owner_proc = &proctab[owner_pid];

    /* get page tables/dir indexs */
    int pt_idx = addr_parts->pt_offset;
    int pd_idx = addr_parts->pd_offset;

    pd_t *page_dir = (pd_t *)(owner_proc->pdbr + pd_idx * sizeof(pd_t));
    pt_t *page_table = (pt_t *)(page_dir->pd_base * NBPG + pt_idx * sizeof(pt_t));

    /* check access bit */
    if (page_table->pt_acc == 1) {
      page_table->pt_acc = 0;              /* clear accessed bit */
    } else {
      /* not accessed, evict */
      int victim = current_frame;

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
  }

  /* move to next frame */
  if (current_frame == frm_tail) {
      current_frame = frm_head;
  } else {
      current_frame = frm_queue[current_frame];
  }

  restore(ps);
  return -1;
}

