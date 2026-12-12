#include "types.h"
#include "stat.h"
#include "user.h"
#include "fs.h"
#include "fcntl.h"

static void
fail(char *message)
{
  printf(2, "fs regression: %s\n", message);
  exit();
}

static void
check(int blocks, int pass)
{
  int buf[BSIZE / sizeof(int)];
  int fd, i, j;
  struct stat st;

  fd = open("fsreg.tmp", O_CREATE | O_WRONLY);
  if(fd < 0)
    fail("cannot create file");
  for(i = 0; i < blocks; i++){
    for(j = 0; j < NINDIRECT; j++)
      buf[j] = (i * NINDIRECT + j) ^ (pass << 24);
    if(write(fd, buf, sizeof(buf)) != sizeof(buf))
      fail("short write");
  }
  if(blocks == MAXFILE){
    if(write(fd, buf, sizeof(buf)) != -1 || write(fd, buf, 1) != -1)
      fail("write beyond MAXFILE was not rejected");
  }
  if(fstat(fd, &st) < 0 || st.size != blocks * BSIZE)
    fail("wrong file size");
  close(fd);

  fd = open("fsreg.tmp", O_RDONLY);
  if(fd < 0)
    fail("cannot reopen file");
  for(i = 0; i < blocks; i++){
    if(read(fd, buf, sizeof(buf)) != sizeof(buf))
      fail("short read");
    for(j = 0; j < NINDIRECT; j++){
      if(buf[j] != ((i * NINDIRECT + j) ^ (pass << 24)))
        fail("wrong file data");
    }
  }
  if(read(fd, buf, sizeof(buf)) != 0)
    fail("expected end of file");
  close(fd);
  if(unlink("fsreg.tmp") < 0)
    fail("cannot unlink file");
  fd = open("fsreg.tmp", O_RDONLY);
  if(fd >= 0){
    close(fd);
    fail("unlinked file still exists");
  }
  printf(1, "fs regression: pass %d blocks %d ok\n", pass, blocks);
}

int
main(void)
{
  int sizes[] = {0, NDIRECT-1, NDIRECT, NDIRECT+1,
    NDIRECT+NINDIRECT-1, NDIRECT+NINDIRECT, NDIRECT+NINDIRECT+1,
    NDIRECT+2*NINDIRECT-1, NDIRECT+2*NINDIRECT,
    NDIRECT+2*NINDIRECT+1, MAXFILE};
  int pass, i;

  unlink("fsreg.tmp");
  for(pass = 0; pass < 3; pass++){
    for(i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++)
      check(sizes[i], pass);
  }
  printf(1, "fs regression: all tests passed\n");
  exit();
}
