/* Reproduce FreeBSD accept inheritance only for nonblocking listeners.
 * Keep the main control API listener's behavior unchanged. Test-only. */
#include <sys/socket.h>
#include <fcntl.h>
#include <assert.h>
int __real_accept(int fd,struct sockaddr *addr,socklen_t *len);
int __wrap_accept(int fd,struct sockaddr *addr,socklen_t *len)
{
 int accepted=__real_accept(fd,addr,len);if(accepted<0)return accepted;
 int listener=fcntl(fd,F_GETFL,0);assert(listener>=0);
 if(listener&O_NONBLOCK){int flags=fcntl(accepted,F_GETFL,0);assert(flags>=0);assert(fcntl(accepted,F_SETFL,flags|O_NONBLOCK)==0);}
 return accepted;
}
