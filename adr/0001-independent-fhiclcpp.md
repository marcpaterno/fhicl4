# Keep fhicl-cpp independent of sibling source packages

`fhicl-cpp` will no longer depend on other packages checked out under `srcs`; it will own the lookup, exception, and utility behavior it needs while retaining approved external dependencies. This creates a standalone package that can evolve without requiring the sibling package sources, at the cost of targeted source and ABI breaks where public interfaces exposed sibling-package types.
