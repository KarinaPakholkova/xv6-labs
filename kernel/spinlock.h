// Mutual exclusion lock.
struct spinlock {
  uint locked;       // Is the lock held?

  // For debugging:
  char *name;        // Name of lock.
  struct cpu *cpu;   // The cpu holding the lock.
#ifdef LAB_LOCK
  int nts;
  int n;
#endif
};

#ifdef LAB_LOCK
// Reader-writer lock.
struct rwspinlock {
  uint32 state;        // Младшие биты - число читателей, 31-й бит (0x80000000) - флаг писателя
  uint32 wait_writers; // Количество ожидающих писателей (для приоритета писателей)
};
#endif