/* What the network share needs from the system: a clock, two locks, a
 * thread and a TCP socket with deadlines. ns_port.c gives them on the PS3 (PSL1GHT) and on
 * a POSIX host, where the tests run. */
#ifndef NS_PORT_H
#define NS_PORT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum ns_port_connect
{
   NS_PORT_CONNECTED = 0,
   NS_PORT_NO_NETWORK,   /* the console has no network connection */
   NS_PORT_BAD_ADDRESS,  /* the name of the server is not known */
   NS_PORT_REFUSED,      /* the computer answers, the port does not */
   NS_PORT_TIMEOUT       /* nothing answered in time */
};

/* Milliseconds on a clock that never goes back */
int64_t ns_port_now(void);

/* The lock of the connection and of everything that is not under the
 * second lock: held for a whole request to the server. The same thread
 * may take it twice. */
void ns_port_lock(void);
void ns_port_unlock(void);
/* Whether another thread waits for that lock right now. A thread that is
 * about to take it again at once (one request after another) gives way
 * first with ns_port_sleep(1): neither a game, a scan nor the thread that
 * reads ahead of a game keeps the others out. */
bool ns_port_contended(void);
/* The second lock: for what a read needs when the data is already in
 * memory. Never held during a request, so such a read never waits for
 * the network. Taken after the first lock, never before it. */
void ns_port_mem_lock(void);
void ns_port_mem_unlock(void);
void ns_port_sleep(unsigned ms);
/* Starts a thread that runs fn once; false when it could not start */
bool ns_port_thread(void (*fn)(void));

/* Brings the network up at the first call (see ns_port_network_init);
 * tries until deadline. On success *sock is the socket. */
enum ns_port_connect ns_port_connect(const char *host, unsigned port,
      int64_t deadline, int *sock);
/* The whole length before the deadline: 0, or -1 */
int ns_port_send(int sock, const void *data, size_t len, int64_t deadline);
int ns_port_recv(int sock, void *data, size_t len, int64_t deadline);
void ns_port_close(int sock);

/* Called before the first connection, to start the console's network
 * (RetroArch's network_init); returns whether there is one. None by
 * default: the network is taken to be up. */
extern int (*ns_port_network_init)(void);

/* How many connections were attempted (the tests count them) */
extern unsigned long ns_port_connects;

#ifdef __cplusplus
}
#endif

#endif
