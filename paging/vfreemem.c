/* vfreemem.c - vfreemem */

#include <conf.h>
#include <kernel.h>
#include <mem.h>
#include <proc.h>

extern struct pentry proctab[];
/*------------------------------------------------------------------------
 * vfreemem - free a virtual memory block, returning it to vmemlist
 *------------------------------------------------------------------------
 */
SYSCALL	vfreemem(block, size)
	struct	mblock	*block;
	unsigned size;
{
	// kprintf("To be implemented!\n");
	STATWORD ps;
	disable(ps);
	
	struct pentry *curr_proc = &proctab[currpid];

	/* validate */
	if (size==0) {
		restore(ps);
		return SYSERR;
	}

	/* round memory size */
	size = (unsigned)roundmb(size);

	/* find insertion point in list */
	struct mblock *prev_block = curr_proc->vmemlist;
	struct mblock *next_block;

	for (next_block = prev_block->mnext;
	     next_block != NULL && next_block < block;
	     prev_block = next_block, next_block = next_block->mnext)
		;

	/* check overlapping blocks (error condition) */
	unsigned block_end = (unsigned)block + size;
	unsigned prev_end = (unsigned)prev_block + prev_block->mlen;

	if ((prev_block != curr_proc->vmemlist && prev_end > (unsigned)block) ||
	    (next_block != NULL && block_end > (unsigned)next_block)) {
		restore(ps);
		return SYSERR;
	}

	/* combine with prev block */
	if (prev_block != curr_proc->vmemlist && prev_end == (unsigned)block) {
		/* merge with prev block */
		prev_block->mlen += size;
	} else {
		/* insert */
		block->mlen = size;
		block->mnext = next_block;
		prev_block->mnext = block;
		prev_block = block;
	}

	/* combine with next block */
	unsigned merged_end = (unsigned)prev_block + prev_block->mlen;
	if (merged_end == (unsigned)next_block) {
		/* merge with next block */
		prev_block->mlen += next_block->mlen;
		prev_block->mnext = next_block->mnext;
	}
	
	restore(ps);
	return(OK);
}
