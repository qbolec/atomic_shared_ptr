This is a header-only atomic_shared_ptr<T> template.

There are various implementations of an atomic shared ptr out there, each offering a different trade-off between various properties and goals.
In particular as of 2025, implementations of `std::atomic<std::shared_ptr<T>>` used by GCC and Visual Studio use a mutex, which means one thread might block another.
There are lock-free implementations, but some of them do not support the case where the pointer you get() is not the same pointer as the one used to construct/destruct the managed object, as is the case implicitly when (multiple) inheritance is involved, or when you wish to point to a member of a refcounted object.
Some have limits on how many "copies" you can make.
Some are not compatible with std::shared_ptr, others are compatible, but achieve it by hackery relying on private implementation details of control block.

The implementation in this library:
- is compatible with `std::shared_ptr`, by offering `std::shared_ptr<T> load()` and `void store(const std::shared<T>& val)`
- in particular, supports inheritance and more general case where the ptr is different than the one in the control block
- assumes only the lowest 48-bits of any address are non-zero as is the case in modern 64-bit OSes (one could lift this restriction at the cost of using 128-bit CAS)
- permits up to `1<<19` threads to call `load()` on the same `atomic_shared_ptr<T>` instance concurrently
- permits unlimited number of calls to `load()` during the liftime of `atomic_shared_ptr<T>` and "copies" floating around
- allocates memory in `store()`, which (in addition to obvious performance cost) means the call might block, but crucially it will not block other threads calling `store()` or `load()`

