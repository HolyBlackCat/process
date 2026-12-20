Some old windows tests are now failing!

Does AsyncManager need a dense list of keys even on Windows, so the user can iterate over them?

Should `AsyncManager::{ReadUnbuffered,WriteUnbuffered}` also return a stream pointer?



Function to apply all process settings at once, to be called at startup.
Do we still want to remove the error messageboxes?


Document that when pipe2 is missing on posix, the pipe creation is racy

Tests:
    environment
    chdir

Test that `hidden` vs `none` console modes indeed do what we say they do (related to console functions erroring or not)


Pipes on Windows:
  * Must use a named pipe if at least one end is async
  * `PIPE_REJECT_REMOTE_CLIENTS` for named pipes?
  * For named pipes, create the read end with `CreateNamedPipe` and the write end with `CreateFile`.
    It seems to work both ways, but if someone wants to break our app, they could try to connect to the pipe themselves after `CreateNamedPipe` but before I do `CreateFile`, and it's apparently harder to do if `CreateNamedPipe` creates the read end, since the permissions to connect to the write end are harder to come by, at least if Claude is to be trusted.
    Use inline relaxed atomci as a counter, and also add the address of the atomic to the name in case there are multiple dlls.
  * `FILE_SKIP_COMPLETION_PORT_ON_SUCCESS` to only signal IOCP if the op was delayed.

  * Prevent cloning async handles? Claude says the IOCP attachment is per underlying file object, not per handle.
    If we do this, do we still want the inheritable list use the true base class? Or the sync base?



* Async/polling:

    MakePipe needs async variants

    OpenFile needs async variants

Compilation tests:
    with and without EM_PROC_HAVE_PIPE2
    with and without EM_PROC_CAN_DETECT_CORE_DUMPS


* Test builds without exceptions.

* Async waiting for process termination: jobs (with IOCP) on Windows, fdpid_open on Linux if supported and enabled, dummy pipes on POSIX otherwise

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
