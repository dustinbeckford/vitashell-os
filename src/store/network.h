#ifndef VSHL_STORE_NETWORK_H
#define VSHL_STORE_NETWORK_H

/* Starts one asynchronous refresh of the public Homebrew catalog.
 * Returns 0 when started, negative when already running or unavailable. */
int vshl_store_network_start(void);
int vshl_store_network_status(void);

#endif
