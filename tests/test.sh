#!/usr/bin/env bash

set -u

run_test() {
    ((total_tests++))

    cat "$@" > "$test_dir/expected.out"
    local expected_status=$?

    ./mycat "$@" > "$test_dir/actual.out" 2> "$test_dir/actual.err"
    local actual_status=$?

    diff "$test_dir/expected.out" "$test_dir/actual.out"
    local diff_status=$?

    if [[ "$expected_status" -eq "$actual_status" && "$diff_status" -eq 0 ]]; then
        if [[ "$expected_status" -eq 0 && ! -s "$test_dir/actual.err" || "$expected_status" -eq 1 && -s "$test_dir/actual.err" ]]; then
            printf 'test %s: success\n' "$*"
            ((passed_tests++))
            return 0
        fi
    fi

    printf 'test %s: failure\n' "$*"
    ((failed_tests++))
    return 1
}

run_stdin_test() {
    ((total_tests++))

    cat "$@" < "$test_dir/test1.txt" > "$test_dir/expected.out"
    local expected_status=$?

    ./mycat "$@" < "$test_dir/test1.txt" > "$test_dir/actual.out"
    local actual_status=$?

    diff "$test_dir/expected.out" "$test_dir/actual.out"
    local diff_status=$?

    if [[ "$expected_status" -eq "$actual_status" && "$diff_status" -eq 0 ]]; then
        printf 'test %s: success\n' "$*"
        ((passed_tests++))
        return 0
    else
        printf 'test %s: failure\n' "$*"
        ((failed_tests++))
        return 1
    fi
}

run_write_error_test() {
    ((total_tests++))

    local expected_status="$1"
    shift

    ./mycat "$@" > /dev/full
    local actual_status=$?

    if [ "$actual_status" -eq "$expected_status" ]; then
        printf 'write error test %s: success\n' "$*"
        ((passed_tests++))
        return 0
    else
        printf 'write error test %s: failure\n' "$*"
        ((failed_tests++))
        return 1
    fi
}

run_info_test() {
    ((total_tests++))

    local expected_text="$1"
    shift

    ./mycat "$@" > "$test_dir/actual.out"
    local actual_status=$?

    grep -Fq "$expected_text" "$test_dir/actual.out"
    local grep_status=$?

    if [[ "$actual_status" -eq 0 && "$grep_status" -eq 0 ]]; then
        printf 'informational test %s: success\n' "$*"
        ((passed_tests++))
        return 0
    else
        printf 'informational test %s: failure\n' "$*"
        ((failed_tests++))
        return 1
    fi
}

test_dir=$(mktemp -d) || exit 1
trap 'rm -rf -- "$test_dir"' EXIT

printf 'hello kitty\n\n\nhello world\n\nbye' > "$test_dir/test1.txt"
printf 'second file\n\n\nend\n' > "$test_dir/test2.txt"
printf '' > "$test_dir/empty.txt"
printf 'hello\0kitty\xff\n' > "$test_dir/binary.bin"
dd if=/dev/urandom of="$test_dir/large.bin" bs=1M count=1 status=none
printf 'hello kitty\n' > "$test_dir/file with spaces.txt"

error_occurred=0

total_tests=0
passed_tests=0
failed_tests=0

# basic file operations
run_test "$test_dir/test1.txt" || error_occurred=1

# individual options
run_test -n "$test_dir/test1.txt" || error_occurred=1
run_test -b "$test_dir/test1.txt" || error_occurred=1
run_test -s "$test_dir/test1.txt" || error_occurred=1
run_test -E "$test_dir/test1.txt" || error_occurred=1

# multiple file processing
run_test "$test_dir/test1.txt" "$test_dir/test2.txt" || error_occurred=1
run_test "$test_dir/test2.txt" "$test_dir/test1.txt" || error_occurred=1
run_test -n "$test_dir/test1.txt" "$test_dir/test2.txt" || error_occurred=1
run_test -b "$test_dir/test1.txt" "$test_dir/test2.txt" || error_occurred=1

# empty file handling
run_test "$test_dir/empty.txt" || error_occurred=1
run_test "$test_dir/test1.txt" "$test_dir/empty.txt" "$test_dir/test2.txt" || error_occurred=1

# combined options
run_test -nb "$test_dir/test1.txt" "$test_dir/empty.txt" "$test_dir/test2.txt" || error_occurred=1
run_test -nsE "$test_dir/test1.txt" "$test_dir/empty.txt" "$test_dir/test2.txt" || error_occurred=1
run_test -nbsE "$test_dir/test1.txt" "$test_dir/empty.txt" "$test_dir/test2.txt" || error_occurred=1

# long options
run_test --number --show-ends "$test_dir/test1.txt" "$test_dir/empty.txt" "$test_dir/test2.txt" || error_occurred=1

# standard input handling
run_stdin_test || error_occurred=1
run_stdin_test -n || error_occurred=1
run_stdin_test -bsE || error_occurred=1
run_stdin_test - || error_occurred=1
run_stdin_test "$test_dir/test1.txt" - "$test_dir/test2.txt" || error_occurred=1
run_stdin_test -- || error_occurred=1

# verify that stdin is not read twice
run_stdin_test - - || error_occurred=1

# error handling
run_test "$test_dir/nonex.txt" || error_occurred=1
run_test "$test_dir" || error_occurred=1

# verify that processing continues after a failed file
run_test "$test_dir/nonex.txt" "$test_dir/test1.txt" || error_occurred=1

run_test "$test_dir/test1.txt" "$test_dir/nonex.txt" || error_occurred=1
run_test -x "$test_dir/test1.txt" || error_occurred=1

# edge cases
run_test "$test_dir/binary.bin" || error_occurred=1
run_test -n "$test_dir/binary.bin" || error_occurred=1
run_test "$test_dir/large.bin" || error_occurred=1
run_test "$test_dir/file with spaces.txt" || error_occurred=1

# write error handling
run_write_error_test 1 "$test_dir/test1.txt" || error_occurred=1
run_write_error_test 1 -n "$test_dir/test1.txt" || error_occurred=1

# empty file does not cause a write error
run_write_error_test 0 "$test_dir/empty.txt" || error_occurred=1

# informational options
run_info_test 'usage: mycat' --help || error_occurred=1
run_info_test 'mycat 0.1.0' --version || error_occurred=1

printf '\ntotal tests: %s' "$total_tests"
printf '\npassed: %s' "$passed_tests"
printf '\nfailed: %s\n' "$failed_tests"
exit "$error_occurred"
