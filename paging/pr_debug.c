/* policy.c = srpolicy*/

#include <conf.h>
#include <kernel.h>
#include <paging.h>

/*-------------------------------------------------------------------------
 * enable_pr_debugging - turn on page replacement debug logging.
 *-------------------------------------------------------------------------
 */
SYSCALL enable_pr_debug()
{
  /* sanity check ! */

  kprintf("To be implemented!\n");

  return OK;
}

/*-------------------------------------------------------------------------
 * disable_pr_debugging - turn off page replacement debug logging.
 *-------------------------------------------------------------------------
 */
SYSCALL disable_pr_debug()
{
  /* sanity check ! */

  kprintf("To be implemented!\n");

  return OK;
}