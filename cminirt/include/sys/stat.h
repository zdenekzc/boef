/* sys/stat.h - C-- (Linux x86-64) */
#ifndef CMM_SYS_STAT_H
#define CMM_SYS_STAT_H
/* (the layout of the kernel and of glibc for x86-64: 144 bytes; stat64 is the same) */
struct __cm_struct_stat
{
   unsigned long st_dev; unsigned long st_ino; unsigned long st_nlink;
   unsigned int st_mode; unsigned int st_uid; unsigned int st_gid; int __pad0;
   unsigned long st_rdev; long st_size; long st_blksize; long st_blocks;
   long st_atime; long st_atimensec; long st_mtime; long st_mtimensec; long st_ctime; long st_ctimensec;
   long __unused [3];
};
struct __cm_struct_stat64
{
   unsigned long st_dev; unsigned long st_ino; unsigned long st_nlink;
   unsigned int st_mode; unsigned int st_uid; unsigned int st_gid; int __pad0;
   unsigned long st_rdev; long st_size; long st_blksize; long st_blocks;
   long st_atime; long st_atimensec; long st_mtime; long st_mtimensec; long st_ctime; long st_ctimensec;
   long __unused [3];
};
#define S_IFMT 0170000
#define S_IFDIR 0040000
#define S_IFCHR 0020000
#define S_IFBLK 0060000
#define S_IFREG 0100000
#define S_IFIFO 0010000
#define S_IFLNK 0120000
#define S_IFSOCK 0140000
#define S_ISDIR(m) (((m) & S_IFMT) == S_IFDIR)
#define S_ISREG(m) (((m) & S_IFMT) == S_IFREG)
#define S_ISLNK(m) (((m) & S_IFMT) == S_IFLNK)
#define S_ISCHR(m) (((m) & S_IFMT) == S_IFCHR)
#define S_ISBLK(m) (((m) & S_IFMT) == S_IFBLK)
#define S_ISFIFO(m) (((m) & S_IFMT) == S_IFIFO)
#define S_ISSOCK(m) (((m) & S_IFMT) == S_IFSOCK)
#define S_IRUSR 0400
#define S_IWUSR 0200
#define S_IXUSR 0100
#define S_IRGRP 0040
#define S_IWGRP 0020
#define S_IXGRP 0010
#define S_IROTH 0004
#define S_IWOTH 0002
#define S_IXOTH 0001
int chmod (const char * name, unsigned int mode);
int mkdir (const char * name, unsigned int mode);
/* (a structure and a function of the same name, as in C: cmm has one space of names, so the
   structures are declared as __cm_struct_stat, __cm_struct_stat64 - the name that the parser
   uses for "struct stat", "struct stat64" with --lib-headers) */
int stat (const char * name, void * buf);
int fstat (int fd, void * buf);
int lstat (const char * name, void * buf);
int stat64 (const char * name, void * buf);
int fstat64 (int fd, void * buf);
int lstat64 (const char * name, void * buf);
#endif
