#include "kernel/types.h"
#include "kernel/stat.h"
#include "user/user.h"
#include "kernel/fs.h"

void
find(char *path, char *filename)
{
  char buf[512], *p;
  int fd;
  struct dirent de;
  struct stat st;

  if((fd = open(path, 0)) < 0){
    fprintf(2, "find: cannot open %s\n", path);
    return;
  }

  if(fstat(fd, &st) < 0){
    fprintf(2, "find: cannot stat %s\n", path);
    close(fd);
    return;
  }

  switch(st.type){
  case T_FILE:
    // path'in son parçasını (dosya adını) bul
    p = path + strlen(path);
    while(p >= path && *p != '/')
      p--;
    p++; // '/' karakterinin bir sonrasına git

    if(strcmp(p, filename) == 0){
      printf("%s\n", path);
    }
    break;

  case T_DIR:
    if(strlen(path) + 1 + DIRSIZ + 1 > sizeof buf){
      printf("find: path too long\n");
      close(fd);
      return;
    }

    strcpy(buf, path);
    p = buf + strlen(buf);
    *p++ = '/';

    while(read(fd, &de, sizeof(de)) == sizeof(de)){
      if(de.inum == 0)
        continue;

      memmove(p, de.name, DIRSIZ);
      p[DIRSIZ] = 0;  // p artık null-terminated isim

      // "." ve ".." dizinlerini atla
      if(strcmp(p, ".") == 0 || strcmp(p, "..") == 0)
        continue;

      if(stat(buf, &st) < 0){
        fprintf(2, "find: cannot stat %s\n", buf);
        continue;
      }

      // Dosya ise ve isim eşleşiyorsa yazdır
      if(st.type == T_FILE && strcmp(p, filename) == 0){
        printf("%s\n", buf);
      }

      // Dizin ise recursive devam et
      if(st.type == T_DIR){
        find(buf, filename);
      }
    }
    break;
  }

  close(fd);
}

int
main(int argc, char *argv[])
{
  if(argc != 3){
    fprintf(2, "Usage: find <directory> <filename>\n");
    exit(1);
  }

  find(argv[1], argv[2]);
  exit(0);
}

