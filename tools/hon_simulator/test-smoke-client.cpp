// Smoke test: hOn simulator on a pseudo-terminal; the client sends GET_DEVICE_VERSION (0x61) and waits for 0x62.
#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <unistd.h>
#include <termios.h>
#include <signal.h>
#include <sys/wait.h>
#include "transport/haier_frame.h"
using namespace haier_protocol;
int main(int argc, char** argv) {
  int m = posix_openpt(O_RDWR | O_NOCTTY); grantpt(m); unlockpt(m);
  const char* slave = ptsname(m);
  termios t; tcgetattr(m, &t); cfmakeraw(&t); tcsetattr(m, TCSANOW, &t);
  printf("pty: %s\n", slave); fflush(stdout);
  pid_t pid = fork();
  if (pid == 0) { int nul = open("/tmp/hs-test/sim.log", O_WRONLY|O_CREAT|O_TRUNC, 0644); dup2(nul,1); dup2(nul,2);
                  execl(argv[1], argv[1], slave, (char*)nullptr); _exit(127); }
  sleep(2);
  HaierFrame f(0x61, nullptr, 0, true);
  uint8_t buf[256]; size_t n = f.fill_buffer(buf, sizeof buf);
  write(m, buf, n);
  printf("sent %zu B:", n); for (size_t i=0;i<n;i++) printf(" %02X", buf[i]); printf("\n");
  int fl = fcntl(m, F_GETFL); fcntl(m, F_SETFL, fl | O_NONBLOCK);
  uint8_t in[512]; size_t got = 0;
  for (int i = 0; i < 30 && got < sizeof in; i++) { usleep(100000); ssize_t r = read(m, in+got, sizeof in - got); if (r > 0) got += r; }
  printf("received %zu B:", got); for (size_t i=0;i<got;i++) printf(" %02X", in[i]); printf("\n");
  for (size_t i = 0; i + 9 < got; i++) if (in[i]==0xFF && in[i+1]==0xFF) {
    HaierFrame r; FrameError e; r.parse_buffer(in+i+2, got-i-2, e);
    printf("frame: type 0x%02X, data %u B, parse error %d\n", r.get_frame_type(), r.get_data_size(), (int)e);
    if (r.get_frame_type()==0x62) { printf("Device name: %.8s\n", (const char*)r.get_data()+28); }
    break; }
  kill(pid, SIGTERM); waitpid(pid, nullptr, 0);
  return 0;
}
