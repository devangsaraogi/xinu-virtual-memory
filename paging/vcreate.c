/* vcreate.c - vcreate */
    
#include <conf.h>
#include <i386.h>
#include <kernel.h>
#include <proc.h>
#include <sem.h>
#include <mem.h>
#include <io.h>
#include <paging.h>

/*
static unsigned long esp;
*/

LOCAL	newpid();
/*------------------------------------------------------------------------
 * vcreate - create a process similar to the create syscall, but with a 
 * virtual heap rather than using the shared physical heap.
 *------------------------------------------------------------------------
 */
SYSCALL vcreate(procaddr,ssize,hsize,priority,name,nargs,args)
	int	*procaddr;		/* procedure address		*/
	int	ssize;			/* stack size in words		*/
	int	hsize;			/* virtual heap size in pages	*/
	int	priority;		/* process priority > 0		*/
	char *name;			/* name (for debugging)		*/
	int	nargs;			/* number of args that follow	*/
	long args;			/* arguments (treated like an	*/
						/* array in the code)		*/
{
	// kprintf("To be implemented!\n");
	STATWORD ps;
  	disable(ps);

	/* allocate backing store for vheap */
	int bs_id;
	if (get_bsm(&bs_id) == SYSERR) {
		restore(ps);
		return SYSERR;
	}

	/* create process */
	int newpid = create(procaddr,ssize,hsize,priority,name,nargs,args);
	if (newpid == SYSERR) {
		restore(ps);
		return SYSERR;
	}

	struct pentry *new_proc = &proctab[newpid];

	/* map backing store to virtual page */
	int vheap_start = 4096;
	if(bsm_map(newpid, vheap_start, bs_id, hsize) == SYSERR) {
		restore(ps);
		return SYSERR;
	}

	/* configure proc vheap field */
	new_proc->store = bs_id;
	new_proc->vhpno = vheap_start;
	new_proc->vhpnpages = hsize;

	new_proc->vmemlist = (struct mblock *)getmem(sizeof(struct mblock));
	if (new_proc->vmemlist == (struct mblock *)SYSERR) {
		free_bsm(bs_id);
		restore(ps);
		return SYSERR;
	}

	/* Point vmemlist to the virtual heap address */
	new_proc->vmemlist->mnext = (struct mblock *)(NBPG * vheap_start);
	new_proc->vmemlist->mlen = 0;  /* Header has no size */

	/* initialize vmemlist */
	// new_proc->vmemlist->mnext = (struct mblock *)(NBPG * vheap_start_page);
	// new_proc->vmemlist->mnext->mlen = NBPG * hsize;

	/* initialize backing store memory structure */
	struct mblock *bs_block = (struct mblock *)(BACKING_STORE_BASE + (bs_id * BACKING_STORE_UNIT_SIZE));
	bs_block->mlen = NBPG * hsize;
	bs_block->mnext = NULL;

	// new_process->vmemlist->mnext = (struct mblock *)(NBPG * vheap_start_page);

	// kprintf("vcreate: created pid %d, pdbr=0x%x, pstate=%d\n",
	//         newpid, new_proc->pdbr, new_proc->pstate);

	restore(ps);
	return newpid;
}

/*------------------------------------------------------------------------
 * newpid  --  obtain a new (free) process id
 *------------------------------------------------------------------------
 */
LOCAL	newpid()
{
	int	pid;			/* process id to return		*/
	int	i;

	for (i=0 ; i<NPROC ; i++) {	/* check all NPROC slots	*/
		if ( (pid=nextproc--) <= 0)
			nextproc = NPROC-1;
		if (proctab[pid].pstate == PRFREE)
			return(pid);
	}
	return(SYSERR);
}
