#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "riscv.h"
#include "defs.h"

volatile static int started = 0;

// start() jumps here in supervisor mode on all CPUs.
// lab7
// 前置准备:设置好上下文结构体ctx(uthread.c)，并在线程结果体添加这个结构体，再修改thread_create(uthread.c)，找到空闲的线程，设置线程为运行然后初始ra和sp的值，ra指向传入的函数地址，sp指向线程栈的底部(栈高地址往低地址走，底部是最高地址),修改thread_scheudler如果选到的线程和当前线程不一样，那切换上下文，用thread_switch,函数调用汇编实现uthread.switch.S
// 因为多线程不安全，在put(ph.c)函数里面插入数值，如果不加锁，会造成多个线程同时对一个值修改，那么先修改的会被后修改的更改造成数据丢失，设定桶的数量为7，搞个锁的数组，大小为7，在insert前加锁，并在main函数初始化锁。
// barrier实现一个屏障的功能，首先得抢一把锁，然后加一个计数，如果这个计数和我们要求等待的线程一样那就直接清空计数，增加轮次，然后唤醒在barrier_cond睡眠的线程，如果没有，就等待并释放锁。
// 测试make ph->./ph 2
//./grade-lab-thread ph_safe
//./grade-lab-thread ph_fast
// make barrier->./barrier 2/5/8
//./grade-lab-thread barrier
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
