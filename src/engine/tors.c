/* SN Systems runtime constructor and destructor tables (the SN runtime library's tors.c): the
   empty, zero-terminated _ctors and _dtors lists that the Nintendo SDK's start-up and exit code
   walk (__init_cpp and exit in src/dolphin/os/__ppc_eabi_init.c). The game's own global
   constructors and destructors run through the GCC lists that __do_global_ctors and
   __do_global_dtors walk instead, so these two tables hold only their terminators. */

typedef void (*voidfunctionptr)(void);

voidfunctionptr _ctors[2] = { 0, 0 };
voidfunctionptr _dtors[2] = { 0, 0 };
