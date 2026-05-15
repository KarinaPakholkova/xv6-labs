#include "types.h"
#include "param.h"
#include "memlayout.h"
#include "spinlock.h"
#include "riscv.h"
#include "defs.h"

void freerange(void *pa_start, void *pa_end);

extern char end[]; // first address after kernel.

struct run {
  struct run *next;
};

#define PA2REFIDX(pa) (((uint64)(pa)) / PGSIZE)

struct {
  struct spinlock lock;
  struct run *freelist;
  int refcnt[PHYSTOP / PGSIZE];
} kmem;

void
kinit()
{
  initlock(&kmem.lock, "kmem");
  for(int i = 0; i < PHYSTOP / PGSIZE; i++)
    kmem.refcnt[i] = 0;
  freerange(end, (void*)PHYSTOP);
}

void
freerange(void *pa_start, void *pa_end)
{
  char *p;

  p = (char*)PGROUNDUP((uint64)pa_start);
  for(; p + PGSIZE <= (char*)pa_end; p += PGSIZE){
    acquire(&kmem.lock);
    kmem.refcnt[PA2REFIDX(p)] = 1;
    release(&kmem.lock);
    kfree(p);
  }
}

void
kaddref(void *pa)
{
  acquire(&kmem.lock);
  kmem.refcnt[PA2REFIDX(pa)]++;
  release(&kmem.lock);
}

int
kgetref(void *pa)
{
  int n;

  acquire(&kmem.lock);
  n = kmem.refcnt[PA2REFIDX(pa)];
  release(&kmem.lock);
  return n;
}

void
kfree(void *pa)
{
  struct run *r;

  if(((uint64)pa % PGSIZE) != 0 || (char*)pa < end || (uint64)pa >= PHYSTOP)
    panic("kfree");

  acquire(&kmem.lock);

  if(kmem.refcnt[PA2REFIDX(pa)] < 1){
    release(&kmem.lock);
    panic("kfree ref");
  }

  kmem.refcnt[PA2REFIDX(pa)]--;

  if(kmem.refcnt[PA2REFIDX(pa)] > 0){
    release(&kmem.lock);
    return;
  }

  memset(pa, 1, PGSIZE); // fill with junk to catch dangling refs

  r = (struct run*)pa;
  r->next = kmem.freelist;
  kmem.freelist = r;

  release(&kmem.lock);
}

void *
kalloc(void)
{
  struct run *r;

  acquire(&kmem.lock);
  r = kmem.freelist;
  if(r){
    kmem.freelist = r->next;
    kmem.refcnt[PA2REFIDX(r)] = 1;
  }
  release(&kmem.lock);

  if(r)
    memset((char*)r, 5, PGSIZE); // fill with junk

  return (void*)r;
}
