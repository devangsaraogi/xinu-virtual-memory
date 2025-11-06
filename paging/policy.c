/* policy.c - set/get page replacement policy */

#include <conf.h>
#include <kernel.h>
#include <paging.h>


/* global variable to store page replacement policy */
extern int page_replace_policy;

/* set page replacement policy */
SYSCALL set_policy(int policy) {
    STATWORD ps;
    disable(ps);

    //************ALERT: DON"T KNOW IF THIS IS NEEDED */
    evict_debug = 1 - evict_debug;

    restore(ps);
    return OK;
}

/* get page replacement policy */
SYSCALL get_policy(int policy) {
    return page_replace_policy;
}