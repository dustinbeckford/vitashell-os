#ifndef VSHL_STORE_NETWORK_H
#define VSHL_STORE_NETWORK_H

/* Starts one asynchronous refresh of the public Homebrew catalog.
 * Returns 0 when started, negative when already running or unavailable. */
int vshl_store_network_start(void);
int vshl_store_network_status(void);
/* Failure details; meaningful only while status is negative. */
const char *vshl_store_network_stage(void);
unsigned int vshl_store_network_ssl_detail(void);

#endif
