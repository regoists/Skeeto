# Skeeto offline native fixtures

Run a focused test directly from the repository root, for example:

    python tools/test_feedback_dispatch.py
    python tools/verify_refactor.py --check test-harness --check test-mutations

The Python fixtures use `skeeto_test_harness.py` for production block
extraction and the Windows x86 toolchain. Install MSVC with the C++ workload
and a complete Windows SDK. Test-specific compiler and linker flags belong
in each fixture; build and run from temporary directories. The product build
and independent SDK/plugin build entry points are deliberately separate.

Prefer importing a production declaration or compiling the production module
over restating its behavior in a stub. Stub only the external boundary.
A missing required source or block is an error, not a skip. If a regression
needs a negative control, mutate a temporary copy and check the specific
failure, not merely whether the process returned nonzero. Mutation checks
are opt-in; the normal and historical verification presets are unchanged.
