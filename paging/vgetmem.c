/* vgetmem.c - vgetmem */

#include <conf.h>
#include <kernel.h>
#include <mem.h>
#include <proc.h>
#include <paging.h>

extern struct pentry proctab[];
/*------------------------------------------------------------------------
 * vgetmem - allocate virtual heap storage, returning lowest WORD address
 *------------------------------------------------------------------------
 */
WORD	*vgetmem(nbytes)
	unsigned nbytes;
{
	// kprintf("To be implemented!\n");
	STATWORD ps;
	disable(ps);

	struct pentry *curr_proc = &proctab[currpid];

	/* validate request */
	if(nbytes==0 || curr_proc-> vmemlist == NULL) {
		restore(ps);
		return((WORD*)SYSERR);
	}

	/* round memory block boundary */
	nbytes = (unsigned int)roundmb(nbytes);

	/* search vmemlist for a block large enough */
	struct mblock *prev_block = curr_proc -> vmemlist;
	struct mblock *curr_block;

	for (curr_block=prev_block->mnext; 
		 curr_block!=NULL; 
		 prev_block=curr_block, 
		 curr_block=curr_block->mnext) {
			
		/* check if block is large enough */
		if (curr_block->mlen==nbytes) {
			/* pefect fit; remove block from free list */
			prev_block->mnext = curr_block->mnext;
			restore(ps);
			return (WORD*)curr_block;
		} else if (curr_block->mlen>nbytes) {
			/* block is large; split it */
			struct mblock *remainder = (struct mblock *)((unsigned)curr_block + nbytes);
			remainder->mlen = curr_block->mlen - nbytes;
			remainder->mnext = curr_block->mnext;

			/* update freelist */
			prev_block->mnext = remainder;

			restore(ps);
			return (WORD*)curr_block;
		}
	}

	restore(ps);
	return((WORD*)SYSERR);
}


