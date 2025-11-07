/* xm.c = xmmap xmunmap */

#include <conf.h>
#include <kernel.h>
#include <proc.h>
#include <paging.h>

/*-------------------------------------------------------------------------
 * xmmap - map the virtual page to the backing store source with a 
 * permitted access range of npages (<= 256) for the calling process.
 * 
 * Return OK if the call succeeded and SYSERR if it failed for any reason.
 *-------------------------------------------------------------------------
 */
SYSCALL xmmap(int virtpage, bsd_t source, int npages)
{
  // kprintf("xmmap - to be implemented!\n");

  /* validate */
  if (virtpage < 4096) return SYSERR;  /* cannot map global memory region */
  if (source < 0 || source >= NBS) return SYSERR;  /* invalid backing store ID */
  if (npages <= 0 || npages > 256) return SYSERR;  /* invlaid page count */

  /* create mapping */
  if (bsm_map(currpid, virtpage, source, npages) == SYSERR) return SYSERR;

  return OK;
}

/*-------------------------------------------------------------------------
 * xmunmap - free the xmmapping corresponding to virtpage for the calling 
 * process.
 * 
 * This call should not affect any other processes' xmmappings.
 * 
 * Return OK if the unmapping succeeded. Return SYSERR if the unmapping
 * failed or virtpage did not correspond to an existing xmmapping for
 * the calling process.
 *-------------------------------------------------------------------------
 */
SYSCALL xmunmap(int virtpage)
{
  // kprintf("To be implemented!");
  STATWORD ps;
  disable(ps);

  /* validate */
  if (virtpage < 4096) {
    restore(ps);
    return SYSERR;  /* cannot un=map global memory region */
  }

  /* backing store mapping to get npages */
  int bs_id = -1;
  int npages = 0;
  for (int i=0; i<NBS; i++) {
    if (bsm_tab[i].bs_status == BSM_MAPPED &&
        bsm_tab[i].bs_pid == currpid &&
        bsm_tab[i].bs_vpno == virtpage) {
      bs_id = i;
      npages = bsm_tab[i].bs_npages;
      break;
    }
  }

  if (bs_id==-1) {
    restore(ps);
    return SYSERR;  /* no mapping found */
  }

  /* free all frames in virt page range */
  for (int i=0; i<NFRAMES; i++) {
    if (frm_tab[i].fr_status == FRM_MAPPED &&
        frm_tab[i].fr_pid == currpid &&
        frm_tab[i].fr_type == FR_PAGE &&
        frm_tab[i].fr_vpno >= virtpage &&
        frm_tab[i].fr_vpno < virtpage + npages) {
      /* free frame */
      free_frm(i);
    }
  }

  /* Remove the backing store mapping */
  if (bsm_unmap(currpid, virtpage) == SYSERR) {
    restore(ps);
    return SYSERR;
  }

  restore(ps);
  return OK;
}
