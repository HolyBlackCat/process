# Since the library is header-only, this makefile is only for running tests.
# Set `WINDOWS=1` on Windows, or `WINE=1` on Wine. You can also set `CXX=...` to customize the compiler.

OUTPUT_DIR := test/output-$(CXX)

WINE := 0
override WINE := $(filter-out 0,$(WINE))
WINDOWS := $(WINE)
override WINDOWS := $(filter-out 0,$(WINDOWS))

ifneq ($(WINDOWS),)
# Silence some Wine BS.
export WINEDEBUG := fixme-all
endif

EXT_EXE := $(if $(WINDOWS),.exe)

EXECUTABLES := file_io redirects simple_io scripted_io scripted_pipes async_basics async_output async_input
# Converts a name of one of the text executables (one of `EXECUTABLES`) to a path to it.
override exe_name = $(OUTPUT_DIR)/$1$(EXT_EXE)

FLAGS := -Iinclude -std=c++23 -Wall -Wextra -pedantic-errors -Wconversion -D_GLIBCXX_DEBUG -g

override define lf :=
$(strip)
$(strip)
endef

# Runs a shell command and checks for errors, returns the output.
override safe_shell = $(shell $1)$(if $(filter-out 0,$(.SHELLSTATUS)),$(error Command failed with code $(.SHELLSTATUS):$(lf)$1$(lf)))
# Same, but returs nothing.
override safe_shell_exec = $(call,$(call safe_shell,$1))

# `\r` literally on Windows (the escape sequence, not the CR character), empty string elsewhere.
override maybe_cr := $(if $(WINDOWS),\r)

override quote = '$(subst ','"'"',$1)'

override rm_file = $(call safe_shell_exec,rm -f $(call quote,$(DUMMY_FILE)))


# Don't forget to add all test targets here.
.PHONY: test_all
test_all: test_file_io test_redirects test_pipes test_async

ifneq ($(WINDOWS),)
EXECUTABLES += win_arg_escaping
test_all: test_win_arg_escaping
endif


.PHONY: test_file_io
test_file_io: DUMMY_DIR := $(OUTPUT_DIR)/test_file_io/dir
test_file_io: DUMMY_FILE := $(DUMMY_DIR)/1.txt
test_file_io: $(call exe_name,file_io)
	# Read:

	# * The file is missing.
	rm -rf $(call quote,$(DUMMY_DIR))
	$< read $(DUMMY_FILE) expect_error $(if $(WINDOWS),'`CreateFileW()` failed: Path not found.','`open()` failed: No such file or directory.')

	# * The file exists.
	mkdir -p $(call quote,$(DUMMY_DIR))
	echo -n blah >$(call quote,$(DUMMY_FILE))
	$< read $(DUMMY_FILE) expect_contents "blah"

	# * Since the test executable reads in blocks of 3 bytes, try giving it an exact multiple of that.
	echo -n blabla >$(call quote,$(DUMMY_FILE))
	$< read $(DUMMY_FILE) expect_contents "blabla"

	# * Now an empty file.
	echo -n '' >$(call quote,$(DUMMY_FILE))
	$< read $(DUMMY_FILE) expect_contents ""

	# * Also try passing zero size to read.
	$< read $(DUMMY_FILE) zero_bytes
	# * This also passes a null pointer as the buffer.
	$< read $(DUMMY_FILE) read_zero_bytes_null

	# Write simple:

	# * The directory is missing.
	rm -rf $(call quote,$(DUMMY_DIR))
	$< write $(DUMMY_FILE) simple expect_error $(if $(WINDOWS),'`CreateFileW()` failed: Path not found.','`open()` failed: No such file or directory.')

	# * The directory exists.
	mkdir -p $(call quote,$(DUMMY_DIR))
	$< write $(DUMMY_FILE) simple value "blah" expect_contents "blah"

	# * Zero bytes.
	$< write $(DUMMY_FILE) simple zero_bytes
	$< write $(DUMMY_FILE) simple read_zero_bytes_null

	# Write with params:

	# Need `set -e` to correctly detect errors in subcommands.
	set -e && for params_mode in params params_struct; do \
		for existing in keep overwrite error; do \
			for allow_creating in 0 1; do \
				for flags in "" no_append; do \
					for provide in nothing dir file; do \
						if [[ $$provide != nothing ]]; then \
							mkdir -p $(call quote,$(DUMMY_DIR)); \
							if [[ $$provide == file ]]; then \
								echo -n blahblah >$(DUMMY_FILE); \
							fi \
						else \
							rm -rf $(call quote,$(DUMMY_DIR)); \
						fi; \
						\
						CMD=( $< write $(DUMMY_FILE) $$params_mode existing:$$existing allow_creating:$$allow_creating "$$flags" ); \
						if [[ $$allow_creating == 0 && $$existing == error ]]; then \
							CMD+=( expect_error 'Illegal mode combination for a file: `allow_creating == false && existing == error`.' ); \
						elif [[ $$existing == error && $$provide == file ]]; then \
							CMD+=( expect_error $(if $(WINDOWS),'`CreateFileW()` failed: File exists.','`open()` failed: File exists.') ); \
						elif [[ $$provide == nothing ]]; then \
							CMD+=( expect_error $(if $(WINDOWS),'`CreateFileW()` failed: Path not found.','`open()` failed: No such file or directory.') ); \
						elif [[ $$provide == dir && $$allow_creating == 0 ]]; then \
							CMD+=( expect_error $(if $(WINDOWS),'`CreateFileW()` failed: File not found.','`open()` failed: No such file or directory.') ); \
						elif [[ $$provide != file || $$existing == overwrite ]]; then \
							CMD+=( value "123" expect_contents "123" ); \
						elif [[ $$provide == file && $$flags == no_append ]]; then \
							CMD+=( value "123" expect_contents "123hblah" ); \
						else \
							CMD+=( value "123" expect_contents "blahblah123" ); \
						fi; \
						\
						echo "--- providing $$provide --- $${CMD[@]}"; \
						"$${CMD[@]}"; \
					done \
				done \
			done \
		done \
	done

.PHONY: test_redirects
test_redirects: TEST_DIR := $(OUTPUT_DIR)/test_redirects
test_redirects: stdout := $(TEST_DIR)/stdout.txt
test_redirects: stderr := $(TEST_DIR)/stderr.txt
test_redirects: $(call exe_name,redirects) $(call exe_name,simple_io)
	mkdir -p $(call quote,$(TEST_DIR))

	# Input:

	# * Null input.
	$< null inherit inherit $(call exe_name,simple_io) >$(stdout) 2>$(stderr)
	diff $(stdout) <(echo -e 'stdout[]$(maybe_cr)')
	diff $(stderr) <(echo -e 'stderr[]$(maybe_cr)')

	# * Inherited input.
	echo -n blah | $< inherit inherit inherit $(call exe_name,simple_io) >$(stdout) 2>$(stderr)
	diff $(stdout) <(echo -e 'stdout[blah]$(maybe_cr)')
	diff $(stderr) <(echo -e 'stderr[blah]$(maybe_cr)')

	echo -n bleh >$(TEST_DIR)/in.txt

	# * File name input.
	$< file $(TEST_DIR)/in.txt inherit inherit $(call exe_name,simple_io) >$(stdout) 2>$(stderr)
	diff $(stdout) <(echo -e 'stdout[bleh]$(maybe_cr)')
	diff $(stderr) <(echo -e 'stderr[bleh]$(maybe_cr)')

	# * File stream input.
	echo -n bleh >$(TEST_DIR)/in.txt
	$< file_stream $(TEST_DIR)/in.txt inherit inherit $(call exe_name,simple_io) >$(stdout) 2>$(stderr)
	diff $(stdout) <(echo -e 'stdout[bleh]$(maybe_cr)')
	diff $(stderr) <(echo -e 'stderr[bleh]$(maybe_cr)')

	# Output:

	# * Null:

	#   * Null stdout.
	$< null null inherit $(call exe_name,simple_io) >$(stdout) 2>$(stderr)
	diff $(stdout) <(true)
	diff $(stderr) <(echo -e 'stderr[]$(maybe_cr)')
	#   * Null stderr.
	$< null inherit null $(call exe_name,simple_io) >$(stdout) 2>$(stderr)
	diff $(stdout) <(echo -e 'stdout[]$(maybe_cr)')
	diff $(stderr) <(true)

	#   * Null stdout with stderr merged.
	$< null null merge $(call exe_name,simple_io) >$(stdout) 2>$(stderr)
	diff $(stdout) <(true)
	diff $(stderr) <(true)
	#   * Null stderr with stdout merged.
	$< null merge null $(call exe_name,simple_io) >$(stdout) 2>$(stderr)
	diff $(stdout) <(true)
	diff $(stderr) <(true)


	# * File:

	# Need `set -e` to correctly detect errors in subcommands.
	set -e && for file_method in file file_stream file_desc; do \
		echo '------ Method:' $$file_method; \
		echo '--- File stdout.'; \
		rm -f $(TEST_DIR)/out.txt; \
		$< null $$file_method $(TEST_DIR)/out.txt inherit $(call exe_name,simple_io) >$(stdout) 2>$(stderr); \
		diff $(stdout) <(true); \
		diff $(stderr) <(echo -e 'stderr[]$(maybe_cr)'); \
		diff $(TEST_DIR)/out.txt <(echo -e 'stdout[]$(maybe_cr)'); \
		\
		echo '--- File stderr.'; \
		rm -f $(TEST_DIR)/out.txt; \
		$< null inherit $$file_method $(TEST_DIR)/out.txt $(call exe_name,simple_io) >$(stdout) 2>$(stderr); \
		diff $(stdout) <(echo -e 'stdout[]$(maybe_cr)'); \
		diff $(stderr) <(true); \
		diff $(TEST_DIR)/out.txt <(echo -e 'stderr[]$(maybe_cr)'); \
		\
		echo '--- File stdout with stderr merged.'; \
		rm -f $(TEST_DIR)/out.txt; \
		$< null $$file_method $(TEST_DIR)/out.txt merge $(call exe_name,simple_io) >$(stdout) 2>$(stderr); \
		diff $(stdout) <(true); \
		diff $(stderr) <(true); \
		diff $(TEST_DIR)/out.txt <(echo -e 'stdout[]$(maybe_cr)\nstderr[]$(maybe_cr)'); \
		\
		echo '--- File stderr with stdout merged.'; \
		rm -f $(TEST_DIR)/out.txt; \
		$< null merge $$file_method $(TEST_DIR)/out.txt $(call exe_name,simple_io) >$(stdout) 2>$(stderr); \
		diff $(stdout) <(true); \
		diff $(stderr) <(true); \
		diff $(TEST_DIR)/out.txt <(echo -e 'stdout[]$(maybe_cr)\nstderr[]$(maybe_cr)'); \
	done

.PHONY: test_pipes
test_pipes: $(call exe_name,scripted_pipes) $(call exe_name,scripted_io)
	# stdin:
	# * Write then read.
	$< pipe_stdin -- $(call exe_name,scripted_io) wait 100 read Hello -- wait 50 write Hello end_of_buffer
	# * Blocking read, then write.
	$< pipe_stdin -- $(call exe_name,scripted_io) read Hello -- wait 100 write Hello end_of_buffer
	# * Closing stdin.
	$< pipe_stdin -- $(call exe_name,scripted_io) read Hello read_fails -- write Hello end_of_buffer close_write_pipe
	# * Writing into a closed stdin.
	$< pipe_stdin -- $(call exe_name,scripted_io) -- wait 100 write . end_of_stream
	# * Filling the pipe buffer.
	$< pipe_stdin -- $(call exe_name,scripted_io) wait 100 read long -- write long end_of_buffer
	# * Filling the pipe buffer on a non-blocking pipe.
	$< pipe_stdin -- $(call exe_name,scripted_io) wait 100 -- nonblocking_writes write long not_ready

	# stdout:
	# * Write then read.
	$< pipe_stdout -- $(call exe_name,scripted_io) write Hello -- wait 100 read Hello end_of_buffer read . end_of_stream
	# * Blocking read, then write.
	$< pipe_stdout -- $(call exe_name,scripted_io) wait 100 write Hello -- read Hello end_of_buffer read . end_of_stream
	# * Non-blocking read with no input.
	$< pipe_stdout -- $(call exe_name,scripted_io) wait 100 -- nonblocking_reads read . not_ready
	# * Closing stdout. On POSIX this would crash if `scripted_io` didn't ignore `SIGPIPE`. We ignore it to make the results consistent with Windows.
	$< pipe_stdout -- $(call exe_name,scripted_io) write Hello wait 100 write_fails -- read Hello end_of_buffer close_read_pipe

	# stderr:
	# * Write then read.
	$< pipe_stderr -- $(call exe_name,scripted_io) use_stderr write Hello -- use_stderr wait 100 read Hello end_of_buffer read . end_of_stream
	# * Blocking read, then write.
	$< pipe_stderr -- $(call exe_name,scripted_io) use_stderr wait 100 write Hello -- use_stderr read Hello end_of_buffer read . end_of_stream
	# * Non-blocking read with no input.
	$< pipe_stderr -- $(call exe_name,scripted_io) use_stderr wait 100 -- use_stderr nonblocking_reads read . not_ready
	# * Closing stderr. On POSIX this would crash if `scripted_io` didn't ignore `SIGPIPE`. We ignore it to make the results consistent with Windows.
	$< pipe_stderr -- $(call exe_name,scripted_io) use_stderr write Hello wait 100 write_fails -- use_stderr read Hello end_of_buffer close_read_pipe

test_async: TEST_DIR := $(OUTPUT_DIR)/test_async
test_async: stdout := $(TEST_DIR)/async_stdout.txt
test_async: $(call exe_name,async_basics) $(call exe_name,async_output) $(call exe_name,async_input) $(call exe_name,scripted_io)
	mkdir -p $(call quote,$(TEST_DIR))

	# Basics.
	$(call exe_name,async_basics)

	# Output:
	# * Simple.
	$(call exe_name,async_output) -- $(call exe_name,scripted_io) wait 100 use_stderr write "Hello stderr!" wait 100 use_stdout write "Hello st" wait 100 write "dout!" >$(stdout)
	$(if $(WINE),dos2unix $(stdout))
	diff $(stdout) test/async_output_1_ref1.txt || diff $(stdout) test/async_output_1_ref2.txt
	# * Closing a stream while an async operation on it is active.
	$(call exe_name,async_output) 0 -- $(call exe_name,scripted_io) wait 100 use_stderr write "Hello stderr!" wait 100 use_stdout write "Hello st" wait 100 write "dout!" >$(stdout)
	$(if $(WINE),dos2unix $(stdout))
	diff $(stdout) test/async_output_2_closing_handle_ref1.txt || diff $(stdout) test/async_output_2_closing_handle_ref2.txt
	# * Closing a stream while an async operation on it is considered active, but has actually already finished.
	$(call exe_name,async_output) 200 -- $(call exe_name,scripted_io) wait 100 use_stderr write "Hello stderr!" wait 100 use_stdout write "Hello st" wait 100 write "dout!" >$(stdout)
	$(if $(WINE),dos2unix $(stdout))
	diff $(stdout) test/async_output_2_closing_handle_ref1.txt || diff $(stdout) test/async_output_2_closing_handle_ref2.txt

	# Input:
	$(call exe_name,async_input) -- $(call exe_name,scripted_io) wait 100 read long >$(stdout)
	$(if $(WINE),dos2unix $(stdout))
	diff $(stdout) test/async_input_ref.txt

ifneq ($(WINDOWS),)
.PHONY: test_win_arg_escaping
test_win_arg_escaping: $(call exe_name,win_arg_escaping)
	$<
endif

# Build the test executables.
$(foreach x,$(EXECUTABLES),$(eval\
$(call exe_name,$x): test/$x.cpp include/em/process.hpp | $(OUTPUT_DIR)/ ; $(CXX) $(FLAGS) $$< -o $$@ \
))

# Create any directory.
%/:
	mkdir -p $@
