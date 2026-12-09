#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "defs.h"

volatile static int started = 0;

// start() jumps here in supervisor mode on all CPUs.
// lab4
// backtrace:目的是打印一条函数的调用链，首先要知道fp就是s0，是这个栈帧的顶部，fp-8的位置是用来记录返回地址ra，就是函数用完回到的地方，fp-16的值是上一层函数的fp，创建一个函数r_fp(riscv.h)用来读取当前函数的帧指针，创建backreace(printf.c)输出fp-8的值，并把fp赋值为fp-16的值，fp指向父帧指针。在panic(printf.c)出错知道函数链哪一步错了和sys_sleep(sysproc.c)测试的样例需要。
// alarm:添加一个新的系统调用sigalarm(interval,handler)，sigreturn,修改(user.h,usys.pl,syscall.h,syscall.h)，增加proc结构体的字段(proc.h)，用于跟踪上一次调用或到下一次调用到进程的处理程序中间经历了多少次滴答，在allocproc(proc.c)中初始化这些字段，修改usertrap(trap.c)因为每一次时钟滴答都会使进程进入这个函数，which_dev==2使devintr的返回值，代表这一次中断是时钟中断，这时候判断interval是否为0，然后当前滴答声计数有没有大于这个数，如果没有大于就自身加一，如果大于就清空，准备跳转到trapframe->epc这是下一个执行指令的地址，因为跳转过去了就没办法跳回来，继续在proc结构体里面添加trapframecopy这个记录原来trapframe的东西，实现sys_sigreturn(sysproc.c)逻辑是将这个copy指向trapframe的下一页位置，然后把trapframe移到copy位置，然后trapframe的epc值变为handler地址，执行完handler会执行sys_sigreturn这个函数，把trapframe值从copy那换回来并清空tick值。
// 测试:bttest,riscv64-linux-gnu-addr2line -e kernel/kernel 0x0000000080002d86 0x0000000080002be8 0x0000000080002898,alarmtest,usertests

void main()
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
