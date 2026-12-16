// what the host lacks or refuses, as the guest's own signals: a branch to a misaligned address (SIGBUS),
// SB and MSR SSBS where the hardware has them not (SIGILL, as Hypervisor.framework's guest gets it), and
// a PSTATE flag write that is there. Under the translator none of them may take the engine down.
#define _GNU_SOURCE
#include <setjmp.h>
#include <signal.h>
#include <stdio.h>
#include <string.h>
#include <ucontext.h>
static sigjmp_buf jb;
static volatile int signo, code;
static volatile unsigned long addr;
static void on(int s, siginfo_t *i, void *uc) { signo = s; code = i->si_code; addr = (unsigned long)i->si_addr; siglongjmp(jb, 1); }
#define TRY(n, ...) do { if (!sigsetjmp(jb, 1)) { __VA_ARGS__; printf("%s ok\n", n); } else printf("%s sig=%d code=%d addr=%s\n", n, signo, code, addr == 1 ? "1" : "pc"); } while (0)
int main(void) {
  struct sigaction sa = {0}; sa.sa_sigaction = on; sa.sa_flags = SA_SIGINFO;
  sigaction(SIGILL, &sa, 0); sigaction(SIGBUS, &sa, 0); sigaction(SIGSEGV, &sa, 0);
  setbuf(stdout, NULL);
  TRY("br1", __asm__ volatile("br %0" ::"r"(1ul) : "memory"));
  TRY("sb", __asm__ volatile(".inst 0xd50331ff" ::: "memory"));
  TRY("ssbs", __asm__ volatile(".inst 0xd503413f" ::: "memory"));
  TRY("flag", __asm__ volatile(".inst 0xd500411f" ::: "memory", "cc"));
  return 0;
}
