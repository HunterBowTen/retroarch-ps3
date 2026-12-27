/* The clock, the lock and the socket of the network share (ns_port.h), on
 * the PS3 and on a POSIX host. The socket code is the same on both but
 * for how a socket is made non-blocking and closed. */
#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef __PSL1GHT__
#include <ppu-types.h>
#include <net/net.h>
#include <net/netdb.h>
#include <net/poll.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <lv2/systime.h>
#include <lv2/mutex.h>
#include <sys/systime.h>
#include <sys/thread.h>
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <pthread.h>
#include <sys/socket.h>
#include <time.h>
#include <unistd.h>
#endif

#include "ns_port.h"

int (*ns_port_network_init)(void) = NULL;
unsigned long ns_port_connects    = 0;
/* Threads inside ns_port_lock that do not hold the lock yet */
static int ns_waiters;

bool ns_port_contended(void)
{
   return __sync_fetch_and_add(&ns_waiters, 0) > 0;
}

#ifdef __PSL1GHT__

/* lv2's TCP_NODELAY; PSL1GHT has no netinet/tcp.h */
#ifndef TCP_NODELAY
#define TCP_NODELAY 1
#endif
#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif

static sys_lwmutex_t ns_lock, ns_mem;
static bool ns_lock_made;

/* Made by the first caller: the share is set up from one thread, before
 * any other thread can reach it */
static void ns_locks_make(void)
{
   static const sys_lwmutex_attr_t attr = {
      SYS_LWMUTEX_ATTR_PROTOCOL, SYS_LWMUTEX_ATTR_RECURSIVE, "netshr"
   };
   static const sys_lwmutex_attr_t mem = {
      SYS_LWMUTEX_ATTR_PROTOCOL, SYS_LWMUTEX_ATTR_RECURSIVE, "netshm"
   };
   sysLwMutexCreate(&ns_lock, &attr);
   sysLwMutexCreate(&ns_mem, &mem);
   ns_lock_made = true;
}

int64_t ns_port_now(void)
{
   return (int64_t)(sysGetSystemTime() / 1000);
}

void ns_port_lock(void)
{
   if (!ns_lock_made)
      ns_locks_make();
   __sync_fetch_and_add(&ns_waiters, 1);
   sysLwMutexLock(&ns_lock, 0);
   __sync_fetch_and_sub(&ns_waiters, 1);
}

void ns_port_unlock(void)
{
   sysLwMutexUnlock(&ns_lock);
}

void ns_port_mem_lock(void)
{
   if (!ns_lock_made)
      ns_locks_make();
   sysLwMutexLock(&ns_mem, 0);
}

void ns_port_mem_unlock(void)
{
   sysLwMutexUnlock(&ns_mem);
}

void ns_port_sleep(unsigned ms)
{
   sysUsleep(ms * 1000);
}

static void ns_thread_entry(void *arg)
{
   ((void (*)(void))arg)();
   sysThreadExit(0);
}

bool ns_port_thread(void (*fn)(void))
{
   sys_ppu_thread_t id;
   /* Just ahead of the program's first thread (1001; a lower number runs
    * first): it sleeps but for the moments in which it takes a piece off
    * the network, and a game that waits for that piece waits longer */
   return sysThreadCreate(&id, ns_thread_entry, (void*)fn, 1000, 128 * 1024, 0,
         (char*)"netshr") == 0;
}

static bool ns_nonblock(int s)
{
   int on = 1;
   return setsockopt(s, SOL_SOCKET, SO_NBIO, &on, sizeof(on)) == 0;
}

/* The address of a host name, in network order; 0 when unknown */
static uint32_t ns_resolve(const char *host)
{
   struct hostent *he = gethostbyname(host);
   uint32_t addr      = 0;
   if (he && he->h_addrtype == AF_INET && he->h_addr_list && he->h_addr_list[0])
      memcpy(&addr, he->h_addr_list[0], sizeof(addr));
   return addr;
}

#else

static pthread_mutex_t ns_lock, ns_mem;
static pthread_once_t ns_lock_once = PTHREAD_ONCE_INIT;

static void ns_lock_make(void)
{
   pthread_mutexattr_t attr;
   pthread_mutexattr_init(&attr);
   pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
   pthread_mutex_init(&ns_lock, &attr);
   pthread_mutex_init(&ns_mem, &attr);
   pthread_mutexattr_destroy(&attr);
}

int64_t ns_port_now(void)
{
   struct timespec ts;
   clock_gettime(CLOCK_MONOTONIC, &ts);
   return (int64_t)ts.tv_sec * 1000 + ts.tv_nsec / 1000000;
}

void ns_port_lock(void)
{
   pthread_once(&ns_lock_once, ns_lock_make);
   __sync_fetch_and_add(&ns_waiters, 1);
   pthread_mutex_lock(&ns_lock);
   __sync_fetch_and_sub(&ns_waiters, 1);
}

void ns_port_unlock(void)
{
   pthread_mutex_unlock(&ns_lock);
}

void ns_port_mem_lock(void)
{
   pthread_once(&ns_lock_once, ns_lock_make);
   pthread_mutex_lock(&ns_mem);
}

void ns_port_mem_unlock(void)
{
   pthread_mutex_unlock(&ns_mem);
}

void ns_port_sleep(unsigned ms)
{
   usleep(ms * 1000);
}

static void *ns_thread_entry(void *arg)
{
   ((void (*)(void))arg)();
   return NULL;
}

bool ns_port_thread(void (*fn)(void))
{
   pthread_t id;
   if (pthread_create(&id, NULL, ns_thread_entry, (void*)fn))
      return false;
   pthread_detach(id);
   return true;
}

static bool ns_nonblock(int s)
{
   int flags = fcntl(s, F_GETFL);
   return flags >= 0 && fcntl(s, F_SETFL, flags | O_NONBLOCK) == 0;
}

static uint32_t ns_resolve(const char *host)
{
   struct addrinfo hints, *res = NULL;
   uint32_t addr = 0;
   memset(&hints, 0, sizeof(hints));
   hints.ai_family   = AF_INET;
   hints.ai_socktype = SOCK_STREAM;
   if (getaddrinfo(host, NULL, &hints, &res) == 0 && res)
      addr = ((struct sockaddr_in*)res->ai_addr)->sin_addr.s_addr;
   if (res)
      freeaddrinfo(res);
   return addr;
}

#endif

/* "192.168.1.20" as an address in network order; false for anything
 * that is not four numbers */
static bool ns_dotted(const char *host, uint32_t *addr)
{
   unsigned part[4];
   char rest;
   uint8_t b[4];
   int i;
   if (sscanf(host, "%3u.%3u.%3u.%3u%c", &part[0], &part[1], &part[2],
            &part[3], &rest) != 4)
      return false;
   for (i = 0; i < 4; i++)
   {
      if (part[i] > 255)
         return false;
      b[i] = (uint8_t)part[i];
   }
   memcpy(addr, b, 4);
   return true;
}

/* Waits until the socket can be read or written, or the deadline: 1, 0
 * when the time is up, -1 when the socket failed */
static int ns_wait(int s, bool writing, int64_t deadline)
{
   for (;;)
   {
      struct pollfd p;
      int64_t left = deadline - ns_port_now();
      int n;
      if (left <= 0)
         return 0;
      p.fd      = s;
      p.events  = writing ? POLLOUT : POLLIN;
      p.revents = 0;
      /* In slices: a clock change or a lost wake-up costs half a second
       * at most */
      n = poll(&p, 1, left > 500 ? 500 : (int)left);
      if (n < 0 && errno != EINTR)
         return -1;
      if (n > 0)
         return 1;
   }
}

enum ns_port_connect ns_port_connect(const char *host, unsigned port,
      int64_t deadline, int *sock)
{
   struct sockaddr_in sa;
   uint32_t addr = 0;
   int s, on = 1, err = 0, w;
   socklen_t len = sizeof(err);

   ns_port_connects++;
   if (ns_port_network_init && !ns_port_network_init())
      return NS_PORT_NO_NETWORK;
   if (!ns_dotted(host, &addr) && !(addr = ns_resolve(host)))
      return NS_PORT_BAD_ADDRESS;
   if ((s = socket(AF_INET, SOCK_STREAM, 0)) < 0)
      return NS_PORT_NO_NETWORK;
   memset(&sa, 0, sizeof(sa));
#ifdef __PSL1GHT__
   sa.sin_len    = sizeof(sa);
#endif
   sa.sin_family = AF_INET;
   sa.sin_port   = htons((uint16_t)port);
   memcpy(&sa.sin_addr, &addr, sizeof(addr));
   if (!ns_nonblock(s))
   {
      ns_port_close(s);
      return NS_PORT_NO_NETWORK;
   }
   /* Requests are small and each waits for its reply: sent at once */
   setsockopt(s, IPPROTO_TCP, TCP_NODELAY, &on, sizeof(on));
   if (connect(s, (struct sockaddr*)&sa, sizeof(sa)) == 0)
   {
      *sock = s;
      return NS_PORT_CONNECTED;
   }
   if (errno != EINPROGRESS && errno != EAGAIN && errno != EINTR
#ifdef EALREADY
         && errno != EALREADY
#endif
      )
   {
      err = errno;
      ns_port_close(s);
      return err == ECONNREFUSED ? NS_PORT_REFUSED : NS_PORT_TIMEOUT;
   }
   w = ns_wait(s, true, deadline);
   if (w > 0 && getsockopt(s, SOL_SOCKET, SO_ERROR, &err, &len) == 0 && !err)
   {
      /* A refused connection can come back as "ready, no error" (seen in
       * RPCS3): only a socket that has a peer is connected */
      struct sockaddr_in peer;
      socklen_t plen = sizeof(peer);
      if (getpeername(s, (struct sockaddr*)&peer, &plen) == 0)
      {
         *sock = s;
         return NS_PORT_CONNECTED;
      }
      err = ECONNREFUSED;
   }
   ns_port_close(s);
   return (w != 0 && err == ECONNREFUSED) ? NS_PORT_REFUSED : NS_PORT_TIMEOUT;
}

int ns_port_send(int sock, const void *data, size_t len, int64_t deadline)
{
   const char *p = (const char*)data;
   while (len)
   {
      long n = (long)send(sock, p, len, MSG_NOSIGNAL);
      if (n > 0)
      {
         p   += n;
         len -= (size_t)n;
         continue;
      }
      if (n < 0 && errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)
         return -1;
      if (ns_wait(sock, true, deadline) <= 0)
         return -1;
   }
   return 0;
}

int ns_port_recv(int sock, void *data, size_t len, int64_t deadline)
{
   char *p = (char*)data;
   while (len)
   {
      long n = (long)recv(sock, p, len, 0);
      if (n > 0)
      {
         p   += n;
         len -= (size_t)n;
         continue;
      }
      /* 0: the server closed the connection */
      if (n == 0)
         return -1;
      if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)
         return -1;
      if (ns_wait(sock, false, deadline) <= 0)
         return -1;
   }
   return 0;
}

void ns_port_close(int sock)
{
   if (sock < 0)
      return;
   shutdown(sock, SHUT_RDWR);
   close(sock);
}
