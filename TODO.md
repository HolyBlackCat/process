

Throwing and non-throwing versions of functions. (Tags as first arguments, both versions require tag?)
    The `if (HasError())` at the beginning of functions also has to throw, when enabled.



Exception safety review?

Function to apply all process settings at once, to be called at startup.
Do we still want to remove the error messageboxes?



in debug mode, the pointers inside of vectors are at a wrong offset! (on msvc stl when iter_debug_lvl>0, and on libstdc++ when _GLIBCXX_DEBUG)


Document racy scenarios:
    When pipe2 is missing on posix (MacOS before 27)
    `AsyncProcessStream` when `MiscParams::inherit_handles == all_handles`

Tests:
    environment
    chdir
Compilation tests:
    without exceptions
    with and without EM_PROC_HAVE_PIPE2
    with and without EM_PROC_CAN_DETECT_CORE_DUMPS




* Async waiting for process termination: ~~jobs (with IOCP)~~ dummy pipes on Windows, fdpid_open on Linux if supported and enabled, dummy pipes on POSIX otherwise



Maybe later:

* Test what happens if parent dies before child on Windows and on POSIX. Do we need to configure that?

* Polling.

  Windows vs POSIX api is different: POSIX checks which pipes are ready, while Windows IO Completion Ports try to read/write asynchronously and report when done.

  Reproc is weird: they use sockets instead of pipes on Windows, to replicate posix-style poll.

  Reproc also creates an extra socket per process so that it can track when it exits by polling on that socket. We should be able to do this with a pipe./

* Ability to pass true null IO handles?

* Escaping strings:

  * To debug print POSIX command lines in a way runnable from shell.

  * To print names of env variables in error messages on encoding failures.

* Linux: Just need to implement group detach
