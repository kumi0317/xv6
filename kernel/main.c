#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "defs.h"

volatile static int started = 0;

// start() jumps here in supervisor mode on all CPUs.
// largefile:kernel/fs.h（修改MAXFILE宏以支持二级间接块）、修改bmap(fs.c)增加了二级间接块的情况，如果逻辑块bn大于了一级间接块+直接块的范围，那么就处于二级间接块区域，先从磁盘中读出二级间接块的内容，转换为记录块号的数组，一共256个一级间接块，然后用bn/ninderect来算出到底算哪个一级间接块，找到一级间接块，用bn%ninderect算出在这个一级间接块的偏移，然后读出这个一级间接块指向叶子磁盘块，返回这个块号。修改itrunc，增加二级页表释放，先找到一级间接表，全部赋值为0，然后一级间接表没了，去二级间接表把指向这个块的项清0，等二级页表全部项为0，让记录页表磁盘块的值为0.
//bigfile
// symbolic link:kernel/stat.h(新增T_SYMLINK文件类型)、kernel/fcntl.h(新增O_NOFOLLOW不追踪标志)、kernel/fs.c(在bmap中增加二级间接块映射逻辑并在itrunc中增加二级间接块的释放逻辑)、kernel/sysfile.c(新增sys_symlink和follow_symlink函数并在sys_open中增加软链接识别与追踪逻辑)、kernel/syscall.h(分配新系统调用号)、kernel/syscall.c(注册新系统调用)、user/usys.pl(生成用户态汇编存根)、user/user.h(声明symlink函数)以及Makefile(将symlinktest测试程序加入编译列表)。
//注册sys_symlink，增加文件类型T_SYMLINK和新的文件标志位O_NOFOLLOW,实现sys_symlink，传入目标文件名和符号名，然后用target接收目标文件名，path接收符号名，然后用create创建一个文件的inode，并上锁，再用writei把target的值写进indoe的文件里，释放锁并提交事务。修改sys_open，传入打开的文件，还有权限，增加一个当文件类型是软链接且权限是跟随的，再实现一个工具函数follow_symlink,传进去一个inode，然后循环十次，readi把内容读进target，然后把target作为参数传进namei找到target的文件inode，判断inode是否在inums数组(记录到达过的inode的inum)出现过,出现就成环报错返回，没有就记录一下当前的inum，查看当前的inode是不是也是软链接，如果是那就继续循环，如果不是就是目的文件，直接返回这个inode。
//symblinktest，usertests
void
main()
{
  if(cpuid() == 0){
    consoleinit();
    printfinit();
    printf("\n");
    printf("xv6 kernel is booting\n");
    printf("\n");
    kinit();         // physical page allocator
    kvminit();       // create kernel page table
    kvminithart();   // turn on paging
    procinit();      // process table
    trapinit();      // trap vectors
    trapinithart();  // install kernel trap vector
    plicinit();      // set up interrupt controller
    plicinithart();  // ask PLIC for device interrupts
    binit();         // buffer cache
    iinit();         // inode cache
    fileinit();      // file table
    virtio_disk_init(); // emulated hard disk
    userinit();      // first user process
    __sync_synchronize();
    started = 1;
  } else {
    while(started == 0)
      ;
    __sync_synchronize();
    printf("hart %d starting\n", cpuid());
    kvminithart();    // turn on paging
    trapinithart();   // install kernel trap vector
    plicinithart();   // ask PLIC for device interrupts
  }

  scheduler();        
}
