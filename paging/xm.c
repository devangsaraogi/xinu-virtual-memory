/* xm.c = xmmap xmunmap */

#include <conf.h>
#include <kernel.h>
#include <proc.h>
#include <paging.h>

/* 
   D: KT
   
*/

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

  /* validate */
  if (virtpage < 4096) return SYSERR;  /* cannot un=map global memory region */

  /* no mapping found */
  if (bsm_unmap(currpid, virtpage) == SYSERR) return SYSERR; 

  return OK;
}
