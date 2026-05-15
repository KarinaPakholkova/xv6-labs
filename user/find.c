#include "kernel/types.h"
#include "kernel/stat.h"
#include "kernel/fs.h"
#include "kernel/param.h"
#include "user/user.h"

static char*
fmtname(char *path)
{
  char *p;
  for(p = path + strlen(path); p >= path && *p != '/'; p--)
    ;
  return p + 1;
}

static void
run_exec(char *file, char **cmdargv, int cmdargc)
{
  // Собираем argv для exec: cmdargv[0..cmdargc-1] + file + 0
  char *argv[MAXARG];
  int i = 0;

  for(; i < cmdargc && i < MAXARG - 2; i++)
    argv[i] = cmdargv[i];

  argv[i++] = file;
  argv[i] = 0;

  int pid = fork();
  if(pid == 0){
    exec(argv[0], argv);
    // Если exec вернулся — значит не получилось запустить
    fprintf(2, "find: exec %s failed\n", argv[0]);
    exit(1);
  }
  wait(0);
}

static void
find(char *path, char *target, int do_exec, char **cmdargv, int cmdargc)
{
  int fd;
  struct stat st;

  if((fd = open(path, 0)) < 0){
    // можно молча return, но лучше хоть так
    fprintf(2, "find: cannot open %s\n", path);
    return;
  }

  if(fstat(fd, &st) < 0){
    fprintf(2, "find: cannot stat %s\n", path);
    close(fd);
    return;
  }

  // Проверяем текущее имя (последний компонент пути)
  if(strcmp(fmtname(path), target) == 0){
    if(do_exec){
      run_exec(path, cmdargv, cmdargc);
    } else {
      printf("%s\n", path);
    }
  }

  // Если это не директория — дальше углубляться некуда
  if(st.type != T_DIR){
    close(fd);
    return;
  }

  // Читаем директорию как в ls.c
  struct dirent de;
  char buf[512];

  strcpy(buf, path);
  char *p = buf + strlen(buf);
  *p++ = '/';

  while(read(fd, &de, sizeof(de)) == sizeof(de)){
    if(de.inum == 0)
      continue;

    char name[DIRSIZ + 1];
    memmove(name, de.name, DIRSIZ);
    name[DIRSIZ] = 0;

    // Не заходим в "." и ".."
    if(strcmp(name, ".") == 0 || strcmp(name, "..") == 0)
      continue;

    // buf = path + "/" + name
    memmove(p, name, DIRSIZ + 1);

    // Рекурсивно идём дальше
    find(buf, target, do_exec, cmdargv, cmdargc);
  }

  close(fd);
}

int
main(int argc, char *argv[])
{
  // Варианты:
  // 1) find <path> <name>
  // 2) find <path> <name> -exec <cmd> [args...]
  if(argc != 3 && !(argc >= 5 && strcmp(argv[3], "-exec") == 0)){
    fprintf(2, "usage: find <path> <name> [-exec <cmd> [args...]]\n");
    exit(1);
  }

  int do_exec = 0;
  char **cmdargv = 0;
  int cmdargc = 0;

  if(argc >= 5 && strcmp(argv[3], "-exec") == 0){
    do_exec = 1;
    cmdargv = &argv[4];      // команда начинается с argv[4]
    cmdargc = argc - 4;      // количество слов команды
  }

  find(argv[1], argv[2], do_exec, cmdargv, cmdargc);
  exit(0);
}

