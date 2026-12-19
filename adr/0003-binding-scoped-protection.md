# Scope protection to bindings rather than values

Protection modifiers (`@protect_ignore` and `@protect_error`) apply to the binding of a name to a value, not to the value itself.
An enclosing protected binding prevents modification of nested entries accessed through that binding, while leaving the nested entries' own stored protection unchanged so copying or splicing the table (`@local::`, `@table::`) does not silently promote unprotected members into protected ones.
Explicitly weaker protection on a nested binding (such as `@protect_ignore` inside `@protect_error`) remains an error.

## Considered Options

- **Propagate protection into nested elements:** Mutate children's stored protection to match an enclosing table or sequence binding, making `a @protect_ignore: { b: 13 }` equivalent to `a @protect_ignore: { b @protect_ignore: 13 }`.
  Rejected to preserve the Redmine #21322/#25898 semantics (`protect_ignore_23`, `protect_local_07`), where reusing a protected table's value through `@local::` creates a fresh unprotected binding rather than locking down the copy's members.
