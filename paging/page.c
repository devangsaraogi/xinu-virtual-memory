/* paging.c - page table/dir management */

#include <kernel.h>
#include <proc.h>
#include <i386.h>
#include <stdio.h>
#include <paging.h>

/* store frame nos for four global page tables */
int global_pt_frames[4];

/* initialize global page tables for all processes */
void init_globalpt(void) {

    /* four global page tables */
    for (int i = 0; i < 4; i++) {
        int frame_idx;
        /* allocate a frame from page table */
        get_frm(&frame_idx);

        /* save frame no. for later use */
        global_pt_frames[i] = frame_idx;

        /* mark frame */
        frm_tab[frame_idx].fr_status = FRM_MAPPED;
        frm_tab[frame_idx].fr_type = FR_TBL;
        frm_tab[frame_idx].fr_pid = NULLPROC;

        /* ptr to page table */
        pt_t *page_table = (pt_t *)((FRAME0 + frame_idx) * NBPG);

        /* init all entries */
        for (int j = 0; j < 1024; j++) {
            pt_t *pt = &page_table[j];

            pt->pt_pres = 1;
            pt->pt_write = 1;
            pt->pt_user = 0;
            pt->pt_pwt = 0;
            pt->pt_pcd = 0;
            pt->pt_acc = 0;
            pt->pt_dirty = 0;
            pt->pt_mbz = 0;
            pt->pt_global = 1;
            pt->pt_avail = 0;
            pt->pt_base = (i * 1024) + j;
        }
    }
}

/* create page dir for process */
void create_ptdir(int pid) {
    int dir_frame_idx;
    struct pentry *process = &proctab[pid];

    /* allocate frame for page dir */
    get_frm(&dir_frame_idx);

    /* mark frame */
    frm_tab[dir_frame_idx].fr_status = FRM_MAPPED;
    frm_tab[dir_frame_idx].fr_pid = NULLPROC;
    frm_tab[dir_frame_idx].fr_type = FR_DIR;
    frm_tab[dir_frame_idx].fr_refcnt = 4;

    /* process pdbr */
    process->pdbr = (FRAME0 + dir_frame_idx) * NBPG;

    /* ptr to page dir */
    pd_t *page_dir = (pd_t *)process->pdbr;

    /* init all entries */
    for (int i = 0; i < 1024; i++) {
        pd_t *pt = &page_dir[i];

        if (i<4) {
            /* first four entries: global page tables */
            pt->pd_base = FRAME0 + global_pt_frames[i];  
            pt->pd_pres = 1;                   /* present */
        } else {
            /* rest entries create on demand */
            pt->pd_base = 0;
            pt->pd_pres = 0;                   /* not present */
        }

        /* init entries */
        pt->pd_write = 1;
        pt->pd_user = 0;
        pt->pd_pwt = 0;
        pt->pd_pcd = 0;
        pt->pd_acc = 0;
        pt->pd_mbz = 0;
        pt->pd_fmb = 0;
        pt->pd_global = 1;
        pt->pd_avail = 0;

    }
    // DEBUG
    // kprintf("Created page dir for pid %d at frame %d (pdbr=0x%x)\n", pid, dir_frame_idx, process->pdbr);
    // kprintf("  PD[0].base=0x%x (should be frame for PT0)\n", page_dir[0].pd_base);
    // kprintf("  PD[0].pres=%d\n", page_dir[0].pd_pres);
}

/* create single page table */
int create_pt(unsigned int *pt_frame) {
    int frame_idx;

    /* allocate frame for page table */
    if(get_frm(&frame_idx)==SYSERR) return SYSERR;

    /* ptr to page table */
    pt_t *page_table = (pt_t *)((FRAME0 + frame_idx) * NBPG);

    /* init all entries */
    for (int i = 0; i < 1024; i++) {
        pt_t *pt = &page_table[i];

        /* clear fields */
        pt->pt_pres = 0;       
        pt->pt_write = 1;      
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

    *pt_frame = frame_idx;
    return OK;
}