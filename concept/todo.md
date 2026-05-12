## What We Need Next

We should now formalize:

1. Ownership rules
2. Move semantics
3. Aliasing rules
4. Lifetime rules
5. Stack vs heap semantics
6. Async scheduling model
7. ABI
8. Unsafe boundary rules

Those matter much more than syntax now.

## Open questions

Question: How do you handle cases where a thread needs to temporarily lend ownership (e.g., for a callback)? Would you introduce borrowing (like Rust’s & and &mut), or is the explicit transfer (@x) the only way?

