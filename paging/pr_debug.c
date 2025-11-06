/* policy.c = srpolicy*/
/* pr_debug.c - debugging control for page replacement */

#include <conf.h>
#include <kernel.h>
#include <paging.h>

/* global debug flags */
int debug = 0;            /* general paging debug output */
int evict_debug = 0;      /* page replacement/eviction debug output */

/*-------------------------------------------------------------------------
 * enable_pr_debugging - turn on page replacement debug logging.
 *-------------------------------------------------------------------------
 */
SYSCALL enable_pr_debug()
{
  /* sanity check ! */

  STATWORD ps;
  disable(ps);

  evict_debug = 1;
  kprintf("PAGE REPLACEMENT DEBUGGING ENABLED\n");

  restore(ps);

  // kprintf("To be implemented!\n");
  return OK;
}

/*-------------------------------------------------------------------------
 * disable_pr_debugging - turn off page replacement debug logging.
 *-------------------------------------------------------------------------
 */
SYSCALL disable_pr_debug()
{
  /* sanity check ! */

  STATWORD ps;
  disable(ps);

  evict_debug = 0;
  kprintf("PAGE REPLACEMENT DEBUGGING DISABLED\n");

  restore(ps);

  // kprintf("To be implemented!\n");
  return OK;
}